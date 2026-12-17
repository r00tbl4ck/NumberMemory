#include "TestFramework.h"
#include "core/Config.h"
#include "curses/CurseRegistry.h"
#include "curses/Curses.h"
#include "modes/schizo/SchizoSession.h"
#include <algorithm>
#include <set>

using namespace nm;

namespace {
struct Fx {
    GameConfig cfg;
    ManualTimeSource time;
    Rng rng;
    SchizoSession s;
    explicit Fx(std::vector<CurseId> manual, std::uint64_t seed = 77) : rng(seed), s(cfg, rng, time) {
        s.startRun(manual, false);
    }
    CurseContext& ctx() { return s.context(); }
    void phase(RoundPhase p) {
        ctx().phase = p;
        s.curses().onPhaseChanged(ctx(), p);
    }
    void step(double dt, int frames) {
        for (int i = 0; i < frames; ++i) {
            time.advance(dt);
            ctx().resetFrameOutputs();
            s.curses().update(ctx(), dt);
        }
    }
    template <typename T>
    T* curse(CurseId id) { return dynamic_cast<T*>(s.curses().get(id)); }
};
bool inside(const SDL_FRect& inner, const SDL_FRect& outer) {
    return inner.x >= outer.x - 0.01f && inner.y >= outer.y - 0.01f && inner.x + inner.w <= outer.x + outer.w + 0.01f &&
           inner.y + inner.h <= outer.y + outer.h + 0.01f;
}
} // namespace

TEST(curse_letters) {
    Fx f({CurseId::Letters});
    for (int i = 0; i < 50; ++i) {
        f.s.beginRound();
        CHECK(std::any_of(f.s.sequence().begin(), f.s.sequence().end(), charset::isLetter));
    }
}

TEST(curse_special_characters) {
    Fx f({CurseId::SpecialCharacters});
    for (int i = 0; i < 50; ++i) {
        f.s.beginRound();
        CHECK(std::any_of(f.s.sequence().begin(), f.s.sequence().end(), charset::isSpecial));
    }
}

TEST(curse_case_sensitive) {
    Fx f({CurseId::CaseSensitive});
    CHECK(f.s.caseSensitive());
    for (int i = 0; i < 30; ++i) {
        f.s.beginRound();
        const auto& q = f.s.sequence();
        CHECK(std::any_of(q.begin(), q.end(), [](char c) { return c >= 'A' && c <= 'Z'; }));
        CHECK(std::any_of(q.begin(), q.end(), [](char c) { return c >= 'a' && c <= 'z'; }));
    }
    std::string swapped = f.s.sequence();
    for (auto& c : swapped) c = std::isupper(static_cast<unsigned char>(c)) ? static_cast<char>(std::tolower(c)) : static_cast<char>(std::toupper(c));
    CHECK(!f.s.submit(swapped).correct);
}

TEST(curse_reverse_input) {
    Fx f({CurseId::ReverseInput});
    f.s.beginRound();
    std::string rev = f.s.sequence();
    std::reverse(rev.begin(), rev.end());
    CHECK(f.s.expectedAnswer() == rev);
    if (rev != f.s.sequence()) {
        // Forward answer must be rejected unless palindromic.
        Fx g({CurseId::ReverseInput}, 5);
        g.s.beginRound();
        std::string fwd = g.s.sequence();
        std::string r2 = fwd;
        std::reverse(r2.begin(), r2.end());
        if (fwd != r2) CHECK(!g.s.submit(fwd).correct);
    }
    CHECK(f.s.submit(rev).correct);
}

TEST(curse_extra_digit) {
    Fx f({CurseId::ExtraDigit});
    f.s.beginRound();
    CHECK(static_cast<int>(f.s.sequence().size()) == 4 + f.cfg.schizo.extraDigitAmount);
}

TEST(curse_upside_down) {
    Fx f({CurseId::UpsideDown});
    for (int i = 0; i < 20; ++i) {
        f.s.beginRound();
        f.step(1.0 / 60, 3);
        const auto& st = f.ctx().sequenceStyle;
        const bool rotated = std::abs(st.angle) > 170.0;
        CHECK(rotated || st.flip != SDL_FLIP_NONE);
    }
}

TEST(curse_memory_leak) {
    Fx f({CurseId::MemoryLeak});
    f.s.beginRound();
    f.phase(RoundPhase::Answer);
    for (char c : std::string("12345678")) f.s.typeChar(c);
    auto* ml = f.curse<MemoryLeakCurse>(CurseId::MemoryLeak);
    REQUIRE(ml);
    int changed = 0;
    for (int i = 0; i < 20; ++i) {
        const std::string before = f.s.answer().displayText();
        ml->forceLeakNow();
        f.step(1.0 / 60, 1);
        if (f.s.answer().displayText() != before) ++changed;
        if (f.s.answer().size() < 3) for (char c : std::string("999")) f.s.typeChar(c);
    }
    CHECK(changed >= 18);
    CHECK(ml->leaksTriggered() >= 18);
    // Leaks also happen on their own while typing.
    const int before = ml->leaksTriggered();
    f.step(1.0 / 60, 60 * 10);
    CHECK(ml->leaksTriggered() > before);
    // No leaks outside the answer phase.
    f.phase(RoundPhase::Memorize);
    const int b2 = ml->leaksTriggered();
    f.step(1.0 / 60, 60 * 10);
    CHECK(ml->leaksTriggered() == b2);
}

TEST(curse_phantom_echo) {
    Fx f({CurseId::PhantomEcho});
    f.s.beginRound();
    auto* pe = f.curse<PhantomEchoCurse>(CurseId::PhantomEcho);
    REQUIRE(pe);
    CHECK(!pe->echo().empty()); // decoy on the first round
    const std::string first = f.s.sequence();
    f.s.submit(f.s.expectedAnswer());
    f.s.beginRound();
    CHECK(pe->echo() == first);
}

TEST(curse_corrupted_input) {
    Fx f({CurseId::CorruptedInput});
    f.s.beginRound();
    auto* ci = f.curse<CorruptedInputCurse>(CurseId::CorruptedInput);
    REQUIRE(ci);
    const auto swaps = ci->swaps();
    CHECK(swaps.size() >= 2);
    for (auto [a, b] : swaps) {
        CHECK(ci->transformInput(a) == b);
        CHECK(ci->transformInput(b) == a);
    }
    for (char c = '0'; c <= '9'; ++c) CHECK(ci->transformInput(ci->transformInput(c)) == c);
    CHECK(ci->transformInput('A') == 'A');
    f.phase(RoundPhase::Answer);
    f.s.typeChar(swaps[0].first);
    CHECK(f.s.answer().text() == std::string(1, swaps[0].second));
    // To answer correctly the player types the swapped key.
    f.s.answer().clear();
    for (char c : f.s.expectedAnswer()) f.s.typeChar(ci->transformInput(c));
    CHECK(f.s.submit(f.s.answer().text()).correct);
}

TEST(curse_blindfolded) {
    Fx f({CurseId::Blindfolded});
    f.s.beginRound();
    f.phase(RoundPhase::Answer);
    for (char c : std::string("1234")) f.s.typeChar(c);
    CHECK(f.s.answer().displayText() == "****");
    f.s.typeBackspace();
    CHECK(f.s.answer().text() == "1234");
}

TEST(curse_phantom_cursors) {
    Fx f({CurseId::PhantomCursors});
    auto* pc = f.curse<PhantomCursorsCurse>(CurseId::PhantomCursors);
    REQUIRE(pc);
    REQUIRE(pc->ghosts().size() >= 4);
    const auto start = pc->ghosts();
    for (int i = 0; i < 300; ++i) {
        f.ctx().mouse = {640.f + 200.f * std::sin(i * 0.05f), 360.f};
        f.step(1.0 / 60, 1);
        for (auto& g : pc->ghosts()) CHECK(g.pos.x >= 0 && g.pos.x <= 1280 && g.pos.y >= 0 && g.pos.y <= 720);
    }
    int moved = 0;
    for (size_t i = 0; i < start.size(); ++i)
        if ((pc->ghosts()[i].pos - start[i].pos).length() > 20.f) ++moved;
    CHECK(moved == static_cast<int>(start.size()));
}

TEST(curse_shattered_screen) {
    Fx f({CurseId::ShatteredScreen});
    auto* ss = f.curse<ShatteredScreenCurse>(CurseId::ShatteredScreen);
    REQUIRE(ss);
    CHECK(ss->impactCount() >= 1);
    f.step(1.0 / 60, 1);
    CHECK(f.ctx().distortion > 0.f);
    const size_t before = ss->impactCount();
    f.s.beginRound();
    f.s.submit("wrong");
    CHECK(ss->impactCount() == before + 1);
    bool burst = false;
    for (int i = 0; i < 60 * 8; ++i) {
        f.step(1.0 / 60, 1);
        burst = burst || ss->bursting();
    }
    CHECK(burst);
}

TEST(curse_flying_distractions) {
    Fx f({CurseId::FlyingDistractions});
    auto* fd = f.curse<FlyingDistractionsCurse>(CurseId::FlyingDistractions);
    REQUIRE(fd);
    const size_t n = fd->flyers().size();
    REQUIRE(n >= 8);
    std::vector<float> minSp(n, 1e9f), maxSp(n, 0.f);
    std::vector<int> turns(n, 0);
    std::vector<Vec2> prevDir(n);
    for (size_t i = 0; i < n; ++i) prevDir[i] = fd->flyers()[i].vel.normalized();
    std::set<int> speedBands;
    for (int frame = 0; frame < 60 * 30; ++frame) {
        f.step(1.0 / 60, 1);
        for (size_t i = 0; i < n; ++i) {
            const auto& fl = fd->flyers()[i];
            const float sp = fl.vel.length();
            CHECK(sp >= fl.minSpeed - 0.5f); // never stationary
            CHECK(fl.pos.x >= 0 && fl.pos.x <= 1280 && fl.pos.y >= 0 && fl.pos.y <= 720);
            minSp[i] = std::min(minSp[i], sp);
            maxSp[i] = std::max(maxSp[i], sp);
            const Vec2 d = fl.vel.normalized();
            if (d.x * prevDir[i].x + d.y * prevDir[i].y < 0.7f) ++turns[i];
            prevDir[i] = d;
        }
    }
    for (size_t i = 0; i < n; ++i) {
        CHECK(fd->flyers()[i].bounces >= 2);   // bounced off boundaries
        CHECK(maxSp[i] - minSp[i] > 120.f);    // accelerates and decelerates
        CHECK(turns[i] >= 5);                  // changes direction unexpectedly
        speedBands.insert(static_cast<int>(fd->flyers()[i].minSpeed / 40.f));
    }
    CHECK(speedBands.size() >= 2); // different movement speeds
}

TEST(curse_unstable_interface_movement_and_hover_pause) {
    Fx f({CurseId::UnstableInterface});
    auto* ui = f.curse<UnstableInterfaceCurse>(CurseId::UnstableInterface);
    REQUIRE(ui);
    f.ctx().mouse = {5.f, 5.f};
    f.s.beginRound();
    f.phase(RoundPhase::Answer);
    const SDL_FRect home = f.ctx().inputBoxHome;
    f.step(1.0 / 60, 120);
    SDL_FRect b = f.ctx().inputBox;
    CHECK(b.x != home.x || b.y != home.y);
    for (int i = 0; i < 60 * 20; ++i) {
        f.step(1.0 / 60, 1);
        CHECK(inside(f.ctx().inputBox, f.ctx().bounds));
    }
    // Enter the box with the mouse: it freezes for exactly one second.
    b = f.ctx().inputBox;
    f.ctx().mouse = {b.x + b.w * 0.5f, b.y + b.h * 0.5f};
    f.step(1.0 / 60, 1);
    CHECK(ui->isHoverPaused());
    const SDL_FRect frozen = f.ctx().inputBox;
    double elapsed = 0.0;
    while (elapsed < 0.99) {
        f.step(0.01, 1);
        elapsed += 0.01;
        CHECK(f.ctx().inputBox.x == frozen.x && f.ctx().inputBox.y == frozen.y);
    }
    f.step(0.02, 1); // pass the 1.0 s deadline
    CHECK(!ui->isHoverPaused());
    // Still inside the box (mouse follows it), but it must keep moving.
    bool moved = false;
    for (int i = 0; i < 30; ++i) {
        const SDL_FRect cur = f.ctx().inputBox;
        f.ctx().mouse = {cur.x + cur.w * 0.5f, cur.y + cur.h * 0.5f};
        f.step(1.0 / 60, 1);
        if (f.ctx().inputBox.x != frozen.x || f.ctx().inputBox.y != frozen.y) moved = true;
        CHECK(!ui->isHoverPaused()); // never re-freezes while staying inside
    }
    CHECK(moved);
    // Leave and re-enter: another one-second pause.
    f.ctx().mouse = {-50.f, -50.f};
    f.step(1.0 / 60, 1);
    const SDL_FRect cur = f.ctx().inputBox;
    f.ctx().mouse = {cur.x + 10.f, cur.y + 10.f};
    f.step(1.0 / 60, 1);
    CHECK(ui->isHoverPaused());
    CHECK_NEAR(ui->hoverPauseRemaining(), 1.0, 1e-9);
}

TEST(curse_unstable_interface_damage) {
    Fx f({CurseId::UnstableInterface});
    auto* ui = f.curse<UnstableInterfaceCurse>(CurseId::UnstableInterface);
    REQUIRE(ui);
    const float before = ui->speedMultiplier();
    f.s.beginRound();
    f.phase(RoundPhase::Answer);
    f.s.submit("bad");
    CHECK(ui->damageLevel() == 1);
    CHECK(ui->speedMultiplier() > before);
    f.step(1.0 / 60, 2);
    CHECK(f.ctx().distortion > 0.f); // extra distortion after damage
    f.s.curses().deactivate(CurseId::UnstableInterface, f.ctx());
    CHECK(f.ctx().inputBox.x == f.ctx().inputBoxHome.x && f.ctx().inputBox.y == f.ctx().inputBoxHome.y);
}

TEST(curse_system_intrusion_trigger) {
    Fx f({CurseId::SystemIntrusion});
    auto* si = f.curse<SystemIntrusionCurse>(CurseId::SystemIntrusion);
    REQUIRE(si);
    f.s.beginRound();
    si->forceArm(0.3);
    f.phase(RoundPhase::Memorize);
    f.ctx().memorizeFraction = 0.2;
    f.step(1.0 / 60, 1);
    CHECK(!f.ctx().requestHack);
    f.ctx().memorizeFraction = 0.31;
    f.step(1.0 / 60, 1);
    CHECK(f.ctx().requestHack);
    f.ctx().requestHack = false;
    f.step(1.0 / 60, 5);
    CHECK(!f.ctx().requestHack); // only once per round
    // Over many rounds the trigger chance is roughly the configured value.
    int armed = 0;
    for (int i = 0; i < 400; ++i) {
        f.s.beginRound();
        if (si->armed()) ++armed;
    }
    CHECK(armed > 160 && armed < 280);
}

TEST(curse_every_curse_activation_and_cleanup) {
    GameConfig cfg;
    ManualTimeSource time;
    Rng rng(3);
    for (int i = 0; i < kCurseCount; ++i) {
        SchizoSession s(cfg, rng, time);
        s.startRun({static_cast<CurseId>(i)}, false);
        CHECK(s.curses().count() == 1);
        CHECK(s.curses().isActive(static_cast<CurseId>(i)));
        for (RoundPhase p : {RoundPhase::Intro, RoundPhase::Memorize, RoundPhase::Answer, RoundPhase::Feedback}) {
            s.beginRound();
            s.context().phase = p;
            s.curses().onPhaseChanged(s.context(), p);
            for (int k = 0; k < 120; ++k) {
                time.advance(1.0 / 60);
                s.context().resetFrameOutputs();
                s.curses().update(s.context(), 1.0 / 60);
            }
        }
        s.endRun();
        CHECK(s.curses().count() == 0);
        CHECK(s.context().inputBox.x == s.context().inputBoxHome.x);
        CHECK(!s.answer().masked() || s.answer().empty());
    }
}

TEST(curse_all_combined_with_countdown) {
    // The round countdown is independent from curses: it must reach zero in
    // exactly the expected time with all fifteen curses active.
    GameConfig cfg;
    ManualTimeSource time;
    Rng rng(4);
    SchizoSession s(cfg, rng, time);
    std::vector<CurseId> all;
    for (int i = 0; i < kCurseCount; ++i) all.push_back(static_cast<CurseId>(i));
    s.startRun(all, false);
    Countdown c(time);
    for (int round = 0; round < 10; ++round) {
        s.beginRound();
        s.context().phase = RoundPhase::Memorize;
        s.curses().onPhaseChanged(s.context(), RoundPhase::Memorize);
        c.start(s.memorizeTime());
        double prev = c.remaining();
        int frames = 0;
        while (!c.consumeExpiry()) {
            time.advance(1.0 / 60);
            s.context().resetFrameOutputs();
            s.context().memorizeFraction = 1.0 - c.fractionRemaining();
            s.curses().update(s.context(), 1.0 / 60);
            if (c.isRunning()) {
                CHECK(c.remaining() < prev || c.remaining() == 0.0);
                prev = c.remaining();
            }
            REQUIRE(++frames < 60 * 30);
        }
        CHECK(std::abs(frames / 60.0 - s.memorizeTime()) < 2.0 / 60);
        s.context().phase = RoundPhase::Answer;
        s.curses().onPhaseChanged(s.context(), RoundPhase::Answer);
        for (int k = 0; k < 60; ++k) {
            time.advance(1.0 / 60);
            s.context().resetFrameOutputs();
            s.curses().update(s.context(), 1.0 / 60);
        }
        s.answer().clear();
        auto* ci = dynamic_cast<CorruptedInputCurse*>(s.curses().get(CurseId::CorruptedInput));
        for (char ch : s.expectedAnswer()) s.typeChar(ci->transformInput(ch));
        CHECK(s.submit(s.answer().text()).correct);
    }
}
