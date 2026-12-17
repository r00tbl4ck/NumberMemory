// End-to-end tests: the real Game (window, renderer, state machine, audio)
// runs offscreen with a manual clock; input is injected as SDL events.
#include "TestFramework.h"
#include "core/Game.h"
#include "curses/CurseRegistry.h"
#include "curses/Curses.h"
#include "states/BasicPlayState.h"
#include "states/BasicSetupState.h"
#include "states/GameOverState.h"
#include "states/HackState.h"
#include "states/MainMenuState.h"
#include "states/SchizoPlayState.h"
#include "states/SchizoSetupState.h"
#include <deque>
#include <filesystem>

using namespace nm;
namespace fs = std::filesystem;

namespace {

fs::path screenshotDir() {
    fs::path p = fs::current_path() / "screens";
    fs::create_directories(p);
    return p;
}

struct Harness {
    ManualTimeSource time;
    fs::path saveDir;
    std::unique_ptr<Game> game;
    std::deque<std::string> textStore;

    explicit Harness(const char* name, bool freshSave = true) {
        saveDir = fs::temp_directory_path() / (std::string("nm_it_") + name);
        if (freshSave) fs::remove_all(saveDir);
        GameOptions o;
        o.assetDir = NM_ASSET_DIR;
        o.saveDir = saveDir;
        o.headless = true;
        o.seed = 1234;
        o.externalTime = &time;
        o.renderInterval = 20;
        game = std::make_unique<Game>(o);
        ok = game->init();
        if (!ok) std::printf("    init failed: %s\n", game->error().c_str());
    }
    ~Harness() { game.reset(); }
    bool ok = false;

    void frames(int n, double dt = 1.0 / 60) {
        for (int i = 0; i < n; ++i) {
            time.advance(dt);
            game->frame();
        }
    }
    void seconds(double s) { frames(static_cast<int>(s * 60.0 + 0.5)); }
    void push(SDL_Event& e) { SDL_PushEvent(&e); }
    void key(SDL_Keycode k) {
        SDL_Event e{};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.key = k;
        e.key.down = true;
        e.key.windowID = SDL_GetWindowID(game->window());
        push(e);
        frames(1);
    }
    void type(const std::string& s) {
        textStore.push_back(s);
        SDL_Event e{};
        e.type = SDL_EVENT_TEXT_INPUT;
        e.text.text = textStore.back().c_str();
        e.text.windowID = SDL_GetWindowID(game->window());
        push(e);
        frames(1);
    }
    void move(float x, float y) {
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_MOTION;
        e.motion.x = x;
        e.motion.y = y;
        e.motion.windowID = SDL_GetWindowID(game->window());
        push(e);
    }
    void click(float x, float y) {
        move(x, y);
        SDL_Event d{};
        d.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        d.button.button = SDL_BUTTON_LEFT;
        d.button.down = true;
        d.button.x = x;
        d.button.y = y;
        d.button.windowID = SDL_GetWindowID(game->window());
        push(d);
        frames(1);
        SDL_Event u = d;
        u.type = SDL_EVENT_MOUSE_BUTTON_UP;
        u.button.down = false;
        push(u);
        frames(1);
    }
    void clickRect(const SDL_FRect& r) { click(r.x + r.w * 0.5f, r.y + r.h * 0.5f); }
    template <typename T>
    T* top() { return dynamic_cast<T*>(game->states().top()); }
    void shot(const std::string& name) {
        game->requestScreenshot(screenshotDir() / (name + ".bmp"));
        frames(1);
    }
};

// Plays the current SchizoMem round correctly from the memorize phase.
bool answerSchizoCorrectly(Harness& h, SchizoPlayState* sp) {
    auto& s = sp->session();
    std::string typed;
    auto* ci = dynamic_cast<CorruptedInputCurse*>(s.curses().get(CurseId::CorruptedInput));
    for (char c : s.expectedAnswer()) typed += ci ? ci->transformInput(c) : c;
    h.type(typed);
    h.key(SDLK_RETURN);
    return sp->phase() == RoundPhase::Feedback && sp->lastResult().correct;
}

// Advances until the given SchizoMem phase is reached (or a timeout).
bool waitPhase(Harness& h, SchizoPlayState* sp, RoundPhase p, double maxSeconds = 15.0) {
    for (int i = 0; i < static_cast<int>(maxSeconds * 60); ++i) {
        if (h.game->states().top() != sp) return false;
        if (sp->phase() == p) return true;
        h.frames(1);
    }
    return sp->phase() == p;
}

} // namespace

TEST(it_boot_main_menu) {
    Harness h("boot");
    REQUIRE(h.ok);
    REQUIRE(h.top<MainMenuState>() != nullptr);
    h.frames(30);
    h.shot("01_main_menu");
    CHECK(h.game->timers().count() == 0);
}

TEST(it_basic_memory_full_flow) {
    Harness h("basic");
    REQUIRE(h.ok);
    h.click(640.f, 326.f); // BASIC MEMORY
    REQUIRE(h.top<BasicSetupState>() != nullptr);
    h.frames(10);
    h.shot("02_basic_setup");
    h.click(920.f, 629.f); // START
    auto* bp = h.top<BasicPlayState>();
    REQUIRE(bp != nullptr);
    CHECK(bp->phase() == BasicPlayState::Phase::Memorize);
    const double mt = bp->session().memorizeTime();
    CHECK_NEAR(mt, 3.0, 1e-9);
    // Countdown advances every frame (deadline based).
    double prev = bp->timer()->remaining();
    for (int i = 0; i < 60; ++i) {
        h.frames(1);
        CHECK(bp->timer()->remaining() < prev);
        prev = bp->timer()->remaining();
    }
    CHECK_NEAR(bp->timer()->remaining(), mt - 1.0, 1e-6);
    h.shot("03_basic_memorize");
    h.seconds(2.1);
    REQUIRE(bp->phase() == BasicPlayState::Phase::Answer);
    const std::string seq = bp->session().sequence();
    h.type(seq.substr(0, 2));
    h.shot("04_basic_answer");
    h.type(seq.substr(2));
    h.key(SDLK_RETURN);
    REQUIRE(bp->phase() == BasicPlayState::Phase::Result);
    CHECK(bp->lastResult().correct);
    CHECK(bp->session().streak() == 1);
    h.shot("05_basic_correct");
    CHECK(h.game->save().data().basicStats.correctAnswers == 1);
    CHECK(h.game->save().data().basicStats.bestStreak == 1);
    // Auto next round.
    h.seconds(1.5);
    CHECK(bp->phase() == BasicPlayState::Phase::Memorize);
    CHECK(bp->session().round() == 2);
    // Wrong answer resets streak.
    h.seconds(3.2);
    REQUIRE(bp->phase() == BasicPlayState::Phase::Answer);
    h.type("x");
    h.key(SDLK_RETURN);
    CHECK(!bp->lastResult().correct);
    CHECK(bp->session().streak() == 0);
    h.shot("06_basic_wrong");
    h.seconds(2.6);
    REQUIRE(bp->phase() == BasicPlayState::Phase::Memorize);

    // Pause: timer frozen with exact remaining time.
    h.frames(20);
    const double before = bp->timer()->remaining();
    h.key(SDLK_ESCAPE);
    CHECK(h.game->states().top()->id() == StateId::Pause);
    CHECK(bp->timer()->isPaused());
    const double atPause = bp->timer()->remaining();
    CHECK(atPause <= before);
    h.seconds(10.0);
    CHECK_NEAR(bp->timer()->remaining(), atPause, 1e-12);
    h.key(SDLK_ESCAPE); // resume
    CHECK(h.top<BasicPlayState>() == bp);
    CHECK(bp->timer()->isRunning());
    CHECK_NEAR(bp->timer()->remaining(), atPause, 1e-9); // exact remaining time restored

    // Restart via pause menu.
    h.key(SDLK_ESCAPE);
    h.click(640.f, 360.f); // RESTART (second option)
    h.frames(1);
    CHECK(h.top<BasicPlayState>() == bp);
    CHECK(bp->session().round() == 1);
    CHECK(bp->session().streak() == 0);
    CHECK(bp->timer()->isRunning());

    // Leave to setup: timers must be cleaned up.
    h.key(SDLK_ESCAPE);
    h.click(640.f, 428.f); // SETUP (third option)
    h.frames(2);
    REQUIRE(h.top<BasicSetupState>() != nullptr);
    CHECK(!h.game->timers().has(BasicPlayState::kTimerKey));
    // Returning starts a fresh game, never stale gameplay.
    h.click(920.f, 629.f);
    auto* bp2 = h.top<BasicPlayState>();
    REQUIRE(bp2 != nullptr);
    CHECK(bp2->session().round() == 1);
    CHECK(bp2->phase() == BasicPlayState::Phase::Memorize);
    CHECK_NEAR(bp2->timer()->remaining(), bp2->session().memorizeTime(), 1e-6);
    CHECK(h.game->timers().count() == 1);
}

TEST(it_basic_settings_applied) {
    Harness h("basic_settings");
    REQUIRE(h.ok);
    auto& b = h.game->save().data().basic;
    b.numbers = false;
    b.letters = true;
    b.uppercase = true;
    b.lowercase = true;
    b.specials = true;
    b.randomLength = true;
    b.minLength = 5;
    b.maxLength = 6;
    b.randomTime = true;
    b.minTime = 1.0;
    b.maxTime = 1.5;
    b.autoNext = false;
    b.progressive = false;
    h.click(640.f, 326.f);
    h.click(920.f, 629.f);
    auto* bp = h.top<BasicPlayState>();
    REQUIRE(bp);
    for (int r = 0; r < 5; ++r) {
        const auto& q = bp->session().sequence();
        CHECK(q.size() >= 5 && q.size() <= 6);
        CHECK(std::none_of(q.begin(), q.end(), charset::isDigit));
        CHECK(bp->session().memorizeTime() >= 1.0 && bp->session().memorizeTime() <= 1.5);
        h.seconds(1.6);
        REQUIRE(bp->phase() == BasicPlayState::Phase::Answer);
        h.type(bp->session().sequence());
        h.key(SDLK_RETURN);
        CHECK(bp->lastResult().correct);
        h.seconds(3.0);
        CHECK(bp->phase() == BasicPlayState::Phase::Result); // auto-next off: waits
        h.key(SDLK_RETURN);
        CHECK(bp->phase() == BasicPlayState::Phase::Memorize);
    }
}

TEST(it_schizo_manual_curses_and_hack) {
    Harness h("schizo_hack");
    REQUIRE(h.ok);
    h.click(640.f, 392.f); // SCHIZOMEM
    auto* setup = h.top<SchizoSetupState>();
    REQUIRE(setup);
    // Select curses by clicking their checkboxes.
    h.click(60.f + 188.f, 150.f + 28.f);                 // Letters
    h.click(60.f + 390.f * 2 + 188.f, 150.f + 64.f * 4 + 28.f); // System Intrusion
    h.click(60.f + 390.f * 1 + 188.f, 150.f + 64.f * 4 + 28.f); // Unstable Interface
    h.click(60.f + 390.f * 2 + 188.f, 150.f + 64.f * 2 + 28.f); // Corrupted Input
    h.frames(5);
    h.shot("07_schizo_setup");
    auto sel = setup->selectedCurses();
    CHECK(sel.size() == 4);
    h.click(990.f, 632.f); // BEGIN
    auto* sp = h.top<SchizoPlayState>();
    REQUIRE(sp);
    auto& s = sp->session();
    for (CurseId id : sel) CHECK(s.curses().isActive(id)); // active from level 1
    CHECK(s.level() == 1);
    CHECK(h.game->save().data().schizoStats.runs == 1);

    // Force a hack in this round.
    auto* si = dynamic_cast<SystemIntrusionCurse*>(s.curses().get(CurseId::SystemIntrusion));
    REQUIRE(si);
    si->forceArm(0.4);
    REQUIRE(waitPhase(h, sp, RoundPhase::Memorize));
    h.shot("08_schizo_memorize");
    int guard = 0;
    while (!h.top<HackState>() && guard++ < 600) h.frames(1);
    auto* hack = h.top<HackState>();
    REQUIRE(hack);
    const Countdown* rt = sp->timer();
    CHECK(rt->isPaused());
    const double saved = sp->remainingAtHackStart();
    CHECK(saved > 0.0);
    CHECK_NEAR(rt->remaining(), saved, 1e-12);
    h.seconds(2.0);
    CHECK_NEAR(rt->remaining(), saved, 1e-12); // never runs in the background
    h.shot("09_hack");
    const std::string code = hack->event().code();
    h.type("ZZ");
    h.key(SDLK_RETURN); // wrong attempt
    CHECK(hack->event().failedAttempts() == 1);
    std::string lower = code;
    for (auto& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    h.type(lower);
    h.key(SDLK_RETURN);
    CHECK(hack->resolved());
    guard = 0;
    while (h.top<SchizoPlayState>() != sp && guard++ < 120) h.frames(1);
    REQUIRE(h.top<SchizoPlayState>() == sp);
    CHECK_NEAR(rt->remaining(), saved, 1e-9); // exact remaining time restored on resume
    h.frames(6);
    CHECK(sp->phase() == RoundPhase::Memorize); // same round continues
    CHECK(rt->isRunning());
    // Exact remaining time restored (minus the frames since resuming).
    CHECK(rt->remaining() <= saved && rt->remaining() > saved - 0.2);
    CHECK(s.hackDefenses() == 1);
    CHECK(s.rewards().pending() == 1);
    CHECK(h.game->save().data().schizoStats.hacksDefended == 1);
    CHECK(!h.game->timers().has(HackState::kTimerKey));

    // Finish the round; next memorize time includes the -0.2 s penalty.
    REQUIRE(waitPhase(h, sp, RoundPhase::Answer));
    h.frames(30);
    h.shot("10_schizo_answer_unstable");
    CHECK(answerSchizoCorrectly(h, sp));
    h.shot("11_schizo_feedback");
    REQUIRE(waitPhase(h, sp, RoundPhase::Memorize));
    const double expected = s.progression().memorizeTime(static_cast<int>(s.sequence().size()), s.level(), 1);
    CHECK_NEAR(s.memorizeTime(), expected, 1e-9);
    const double noPenalty = s.progression().memorizeTime(static_cast<int>(s.sequence().size()), s.level(), 0);
    CHECK(noPenalty - expected > 0.19 || expected == 0.5);
}

TEST(it_schizo_hack_failure_and_game_over) {
    Harness h("schizo_fail");
    REQUIRE(h.ok);
    h.click(640.f, 392.f);
    auto* setup = h.top<SchizoSetupState>();
    REQUIRE(setup);
    setup->setSelected(CurseId::SystemIntrusion, true);
    setup->start();
    h.frames(1);
    auto* sp = h.top<SchizoPlayState>();
    REQUIRE(sp);
    auto& s = sp->session();
    auto* si = dynamic_cast<SystemIntrusionCurse*>(s.curses().get(CurseId::SystemIntrusion));
    REQUIRE(si);
    si->forceArm(0.2);
    int guard = 0;
    while (!h.top<HackState>() && guard++ < 900) h.frames(1);
    auto* hack = h.top<HackState>();
    REQUIRE(hack);
    const double saved = sp->remainingAtHackStart();
    h.seconds(hack->event().timeLimit() + 0.5); // let it expire
    guard = 0;
    while (h.top<SchizoPlayState>() != sp && guard++ < 120) h.frames(1);
    REQUIRE(h.top<SchizoPlayState>() == sp);
    CHECK_NEAR(sp->timer()->remaining(), saved, 1e-9);
    CHECK(s.health() == 2);
    CHECK(s.hacksFailed() == 1);
    CHECK(sp->phase() == RoundPhase::Memorize);

    // Lose the remaining health through wrong answers -> game over.
    for (int i = 0; i < 2; ++i) {
        REQUIRE(waitPhase(h, sp, RoundPhase::Answer));
        h.type("0");
        h.key(SDLK_RETURN);
        CHECK(!sp->lastResult().correct);
        if (i == 0) h.shot("12_schizo_damage");
    }
    CHECK(s.gameOver());
    guard = 0;
    while (!h.top<GameOverState>() && guard++ < 600) h.frames(1);
    auto* go = h.top<GameOverState>();
    REQUIRE(go);
    h.frames(30);
    h.shot("13_game_over");
    CHECK(!h.game->timers().has(SchizoPlayState::kTimerKey));
    // Retry starts a brand new run.
    go->retry();
    h.frames(1);
    auto* sp2 = h.top<SchizoPlayState>();
    REQUIRE(sp2);
    CHECK(sp2->session().level() == 1);
    CHECK(sp2->session().health() == 3);
    CHECK(sp2->session().curses().isActive(CurseId::SystemIntrusion));
    CHECK(h.game->save().data().schizoStats.runs == 2);
}

TEST(it_schizo_hardcore) {
    Harness h("hardcore");
    REQUIRE(h.ok);
    h.click(640.f, 392.f);
    auto* setup = h.top<SchizoSetupState>();
    REQUIRE(setup);
    setup->setHardcore(true);
    setup->start();
    h.frames(1);
    auto* sp = h.top<SchizoPlayState>();
    REQUIRE(sp);
    CHECK(sp->session().hardcore());
    CHECK(sp->session().health() == 1);
    REQUIRE(waitPhase(h, sp, RoundPhase::Answer));
    h.type("x");
    h.key(SDLK_RETURN);
    CHECK(sp->session().gameOver());
    int guard = 0;
    while (!h.top<GameOverState>() && guard++ < 600) h.frames(1);
    REQUIRE(h.top<GameOverState>());
    CHECK(h.game->save().data().schizoStats.hardcoreRuns == 1);
    CHECK(h.game->save().data().schizoStats.hardcoreHighestLevel == 1);
}

TEST(it_schizo_progression_real_game) {
    Harness h("progression");
    REQUIRE(h.ok);
    h.click(640.f, 392.f);
    h.top<SchizoSetupState>()->start();
    h.frames(1);
    auto* sp = h.top<SchizoPlayState>();
    REQUIRE(sp);
    auto& s = sp->session();
    for (int lvl = 1; lvl <= 32; ++lvl) {
        REQUIRE(waitPhase(h, sp, RoundPhase::Memorize));
        CHECK(s.level() == lvl);
        CHECK(s.baseLength() == 4 + (lvl - 1) / 15);
        // Hacks may happen once a System Intrusion curse is unlocked.
        while (true) {
            if (auto* hk = h.top<HackState>()) {
                h.type(hk->event().code());
                h.key(SDLK_RETURN);
                h.seconds(1.0);
                continue;
            }
            if (sp->phase() == RoundPhase::Answer) break;
            h.frames(1);
        }
        REQUIRE(answerSchizoCorrectly(h, sp));
        if (lvl == 10 || lvl == 20 || lvl == 30) {
            CHECK(sp->lastResult().unlockedCurse.has_value());
            if (lvl == 30) h.shot("14_curse_unlock_banner");
        }
        if (lvl == 9) CHECK(s.curses().count() == 0);
    }
    CHECK(s.curses().count() >= 1);
    CHECK(h.game->save().data().schizoStats.highestLevel >= 33);
    CHECK(h.game->save().data().schizoStats.totalSuccessfulLevels == 32);
}

TEST(it_each_curse_individually_timer_never_freezes) {
    for (int i = 0; i < kCurseCount; ++i) {
        const auto id = static_cast<CurseId>(i);
        Harness h("each_curse");
        REQUIRE(h.ok);
        h.click(640.f, 392.f);
        auto* setup = h.top<SchizoSetupState>();
        REQUIRE(setup);
        setup->setSelected(id, true);
        setup->start();
        h.frames(1);
        auto* sp = h.top<SchizoPlayState>();
        REQUIRE(sp);
        REQUIRE(sp->session().curses().isActive(id));
        for (int round = 0; round < 3; ++round) {
            REQUIRE(waitPhase(h, sp, RoundPhase::Memorize));
            // Timer must strictly decrease every frame while memorizing.
            double prev = sp->timer()->remaining();
            int frames = 0;
            while (sp->phase() == RoundPhase::Memorize && frames < 60 * 20) {
                if (auto* hk = h.top<HackState>()) {
                    CHECK(sp->timer()->isPaused());
                    h.type(hk->event().code());
                    h.key(SDLK_RETURN);
                    h.seconds(1.0);
                    prev = sp->timer()->remaining();
                    continue;
                }
                h.frames(1);
                ++frames;
                if (sp->phase() == RoundPhase::Memorize) {
                    if (!(sp->timer()->remaining() < prev)) {
                        std::printf("    timer froze with curse %s\n", std::string(curseInfo(id).name).c_str());
                        CHECK(false);
                        break;
                    }
                    prev = sp->timer()->remaining();
                }
            }
            REQUIRE(sp->phase() == RoundPhase::Answer);
            h.frames(20);
            CHECK(answerSchizoCorrectly(h, sp));
        }
        h.frames(5);
        h.shot(std::string("curse_") + std::string(curseInfo(id).key));
    }
}

TEST(it_all_curses_combined) {
    Harness h("all_curses");
    REQUIRE(h.ok);
    h.click(640.f, 392.f);
    auto* setup = h.top<SchizoSetupState>();
    REQUIRE(setup);
    h.click(890.f, 510.f); // SELECT ALL
    CHECK(setup->selectedCurses().size() == static_cast<size_t>(kCurseCount));
    setup->start();
    h.frames(1);
    auto* sp = h.top<SchizoPlayState>();
    REQUIRE(sp);
    CHECK(sp->session().curses().count() == static_cast<size_t>(kCurseCount));
    int hacks = 0;
    for (int round = 0; round < 8; ++round) {
        REQUIRE(waitPhase(h, sp, RoundPhase::Memorize));
        if (round == 1) {
            h.frames(10);
            h.shot("15_all_curses_memorize");
        }
        double prev = sp->timer()->remaining();
        int frames = 0;
        while (sp->phase() == RoundPhase::Memorize && frames < 60 * 20) {
            if (auto* hk = h.top<HackState>()) {
                ++hacks;
                h.type(hk->event().code());
                h.key(SDLK_RETURN);
                h.seconds(1.0);
                prev = sp->timer()->remaining();
                continue;
            }
            h.frames(1);
            ++frames;
            if (sp->phase() == RoundPhase::Memorize) {
                CHECK(sp->timer()->remaining() < prev);
                prev = sp->timer()->remaining();
            }
        }
        REQUIRE(sp->phase() == RoundPhase::Answer);
        h.frames(40);
        if (round == 1) h.shot("16_all_curses_answer");
        CHECK(answerSchizoCorrectly(h, sp));
    }
    std::printf("    hacks during combined run: %d\n", hacks);
    CHECK(hacks >= 1);
}

TEST(it_unstable_interface_mouse_interaction) {
    Harness h("unstable");
    REQUIRE(h.ok);
    h.click(640.f, 392.f);
    auto* setup = h.top<SchizoSetupState>();
    setup->setSelected(CurseId::UnstableInterface, true);
    setup->setSelected(CurseId::FlyingDistractions, true);
    setup->start();
    h.frames(1);
    auto* sp = h.top<SchizoPlayState>();
    REQUIRE(sp);
    auto& ctx = sp->session().context();
    auto* uc = dynamic_cast<UnstableInterfaceCurse*>(sp->session().curses().get(CurseId::UnstableInterface));
    REQUIRE(uc);
    h.move(5.f, 700.f);
    REQUIRE(waitPhase(h, sp, RoundPhase::Answer));
    h.frames(90);
    const SDL_FRect b = ctx.inputBox;
    CHECK(b.x != ctx.inputBoxHome.x || b.y != ctx.inputBoxHome.y);
    // Hover the box: it freezes.
    h.move(b.x + 40.f, b.y + b.h * 0.5f);
    h.frames(1);
    CHECK(uc->isHoverPaused());
    const SDL_FRect frozen = ctx.inputBox;
    h.seconds(0.9);
    CHECK(ctx.inputBox.x == frozen.x && ctx.inputBox.y == frozen.y);
    h.seconds(0.2);
    CHECK(!uc->isHoverPaused());
    h.frames(10);
    CHECK(ctx.inputBox.x != frozen.x || ctx.inputBox.y != frozen.y);
    // Type, then click the moving submit button directly.
    h.type(sp->session().expectedAnswer());
    const SDL_FRect now = ctx.inputBox;
    h.click(now.x + now.w - 62.f, now.y + now.h * 0.5f);
    CHECK(sp->phase() == RoundPhase::Feedback);
    CHECK(sp->lastResult().correct);
}

TEST(it_leave_and_return_cleans_up) {
    Harness h("leave_return");
    REQUIRE(h.ok);
    h.click(640.f, 392.f);
    auto* setup = h.top<SchizoSetupState>();
    setup->setSelected(CurseId::FlyingDistractions, true);
    setup->start();
    h.frames(1);
    auto* sp = h.top<SchizoPlayState>();
    REQUIRE(sp);
    REQUIRE(waitPhase(h, sp, RoundPhase::Memorize));
    h.frames(30);
    // Pause -> abandon to menu.
    h.key(SDLK_ESCAPE);
    REQUIRE(h.game->states().top()->id() == StateId::Pause);
    CHECK(sp->timer()->isPaused());
    h.click(640.f, 496.f); // ABANDON TO MENU (4th)
    h.frames(2);
    REQUIRE(h.top<MainMenuState>());
    CHECK(h.game->states().size() == 1);
    CHECK(h.game->timers().count() == 0);
    // Returning gives a fresh run.
    h.click(640.f, 392.f);
    h.top<SchizoSetupState>()->start();
    h.frames(1);
    auto* sp2 = h.top<SchizoPlayState>();
    REQUIRE(sp2);
    CHECK(sp2->phase() == RoundPhase::Intro);
    CHECK(sp2->session().level() == 1);
    CHECK(h.game->timers().count() == 1);
}

TEST(it_save_persists_between_launches) {
    {
        Harness h("persist");
        REQUIRE(h.ok);
        h.game->save().data().basicStats.bestStreak = 9;
        h.game->save().data().settings.masterVolume = 0.33f;
        h.game->persist();
    }
    {
        Harness h("persist", false);
        REQUIRE(h.ok);
        CHECK(h.game->save().data().basicStats.bestStreak == 9);
        CHECK_NEAR(h.game->save().data().settings.masterVolume, 0.33, 1e-6);
    }
}

TEST(it_menus_render) {
    Harness h("menus");
    REQUIRE(h.ok);
    h.click(640.f, 458.f); // SETTINGS
    REQUIRE(h.game->states().top()->id() == StateId::Settings);
    h.frames(5);
    h.shot("17_settings");
    h.key(SDLK_ESCAPE);
    h.click(640.f, 524.f); // STATISTICS
    REQUIRE(h.game->states().top()->id() == StateId::Statistics);
    h.frames(5);
    h.shot("18_statistics");
    h.key(SDLK_ESCAPE);
    h.click(640.f, 590.f); // EXIT
    CHECK(!h.game->running());
}
