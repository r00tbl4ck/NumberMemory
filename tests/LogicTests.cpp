#include "TestFramework.h"
#include "core/Config.h"
#include "core/TimerManager.h"
#include "logic/AnswerField.h"
#include "logic/SequenceGenerator.h"
#include "modes/basic/BasicMemorySession.h"
#include "modes/schizo/SchizoSession.h"
#include "save/SaveManager.h"
#include "curses/CurseRegistry.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <set>

using namespace nm;
namespace fs = std::filesystem;

// ---------------------------------------------------------------- Timer ----
TEST(timer_deadline_countdown) {
    ManualTimeSource t;
    Countdown c(t);
    c.start(3.0);
    CHECK(c.isRunning());
    t.advance(1.0);
    CHECK_NEAR(c.remaining(), 2.0, 1e-9);
    t.advance(1.999);
    CHECK(!c.expired());
    t.advance(0.002);
    CHECK(c.expired());
    CHECK(c.consumeExpiry());
    CHECK(!c.consumeExpiry()); // fires exactly once
    CHECK(!c.isActive());
}

TEST(timer_pause_preserves_exact_remaining) {
    ManualTimeSource t;
    Countdown c(t);
    c.start(5.0);
    t.advance(1.25);
    c.pause();
    CHECK_NEAR(c.remaining(), 3.75, 1e-9);
    t.advance(100.0);
    CHECK_NEAR(c.remaining(), 3.75, 1e-9);
    CHECK(!c.expired());
    c.pause(); // idempotent
    c.resume();
    CHECK_NEAR(c.remaining(), 3.75, 1e-9);
    t.advance(3.0);
    CHECK_NEAR(c.remaining(), 0.75, 1e-9);
    c.resume(); // resume while running is a no-op
    CHECK_NEAR(c.remaining(), 0.75, 1e-9);
    t.advance(0.8);
    CHECK(c.consumeExpiry());
}

TEST(timer_restart_and_stop) {
    ManualTimeSource t;
    Countdown c(t);
    c.start(2.0);
    t.advance(1.5);
    c.start(2.0); // restart resets fully
    CHECK_NEAR(c.remaining(), 2.0, 1e-9);
    c.stop();
    CHECK(!c.isActive());
    CHECK_NEAR(c.remaining(), 0.0, 1e-9);
    t.advance(10.0);
    CHECK(!c.consumeExpiry());
}

TEST(timer_manager_no_duplicates) {
    ManualTimeSource t;
    TimerManager tm(t);
    Countdown& a = tm.acquire("x");
    Countdown& b = tm.acquire("x");
    CHECK(&a == &b);
    a.start(1.0);
    tm.acquire("y").start(2.0);
    CHECK(tm.count() == 2);
    CHECK(tm.activeCount() == 2);
    tm.release("x");
    CHECK(tm.count() == 1);
    tm.releaseAll();
    CHECK(tm.count() == 0);
}

TEST(timer_performance_source_monotonic) {
    PerformanceTimeSource p;
    double prev = p.now();
    for (int i = 0; i < 10000; ++i) {
        const double n = p.now();
        CHECK(n >= prev);
        prev = n;
    }
}

// ------------------------------------------------------------- Sequences ----
TEST(sequence_charsets) {
    Rng rng(1);
    for (int i = 0; i < 300; ++i) {
        SequenceSpec s;
        s.length = rng.range(1, 30);
        auto d = SequenceGenerator::generate(s, rng);
        CHECK(static_cast<int>(d.size()) == s.length);
        CHECK(std::all_of(d.begin(), d.end(), charset::isDigit));

        SequenceSpec l;
        l.length = rng.range(4, 20);
        l.digits = false;
        l.letters = true;
        l.uppercase = true;
        l.lowercase = true;
        l.requireMixedCase = true;
        auto ls = SequenceGenerator::generate(l, rng);
        CHECK(std::all_of(ls.begin(), ls.end(), charset::isLetter));
        CHECK(std::any_of(ls.begin(), ls.end(), [](char c) { return c >= 'A' && c <= 'Z'; }));
        CHECK(std::any_of(ls.begin(), ls.end(), [](char c) { return c >= 'a' && c <= 'z'; }));

        SequenceSpec m;
        m.length = rng.range(4, 20);
        m.letters = m.specials = true;
        m.minLetters = 2;
        m.minSpecials = 1;
        m.extraDigits = 2;
        auto ms = SequenceGenerator::generate(m, rng);
        CHECK(static_cast<int>(ms.size()) == m.length + 2);
        CHECK(std::count_if(ms.begin(), ms.end(), charset::isLetter) >= 2);
        CHECK(std::count_if(ms.begin(), ms.end(), charset::isSpecial) >= 1);
        CHECK(std::count_if(ms.begin(), ms.end(), charset::isDigit) >= 2);
    }
}

TEST(answer_matching_case) {
    CHECK(answersMatch("aB3", "AB3", false));
    CHECK(!answersMatch("aB3", "AB3", true));
    CHECK(answersMatch("aB3", "aB3", true));
    CHECK(!answersMatch("123", "1234", false));
}

TEST(answer_field_rules) {
    AnswerField a;
    for (char c : std::string("12 3\t4")) a.insert(c);
    CHECK(a.text() == "1234");
    a.setMasked(true);
    CHECK(a.displayText() == "****");
    a.setMasked(false);
    a.hideAt(1);
    CHECK(a.displayText() == "1_34");
    a.setBackspaceAllowed(false);
    CHECK(!a.backspace());
    CHECK(a.text() == "1234");
    a.setBackspaceAllowed(true);
    CHECK(a.backspace());
    CHECK(a.eraseAt(0));
    CHECK(a.text() == "23");
    a.clearHidden();
    CHECK(a.displayText() == "23");
}

// ----------------------------------------------------------- Basic mode ----
TEST(basic_fixed_and_random_settings) {
    Rng rng(2);
    BasicRules rules;
    BasicSettings s;
    s.fixedLength = 7;
    s.memorizeTime = 2.5;
    s.progressive = false;
    BasicMemorySession fixed(s, rules, rng);
    fixed.beginRound();
    CHECK(fixed.sequence().size() == 7);
    CHECK_NEAR(fixed.memorizeTime(), 2.5, 1e-9);

    s.randomLength = true;
    s.minLength = 3;
    s.maxLength = 9;
    s.randomTime = true;
    s.minTime = 1.0;
    s.maxTime = 2.0;
    BasicMemorySession rnd(s, rules, rng);
    std::set<size_t> lengths;
    for (int i = 0; i < 300; ++i) {
        rnd.beginRound();
        CHECK(rnd.sequence().size() >= 3 && rnd.sequence().size() <= 9);
        CHECK(rnd.memorizeTime() >= 1.0 && rnd.memorizeTime() <= 2.0);
        lengths.insert(rnd.sequence().size());
    }
    CHECK(lengths.size() == 7); // the whole range is used
}

TEST(basic_character_options_and_case) {
    Rng rng(3);
    BasicRules rules;
    BasicSettings s;
    s.numbers = false;
    s.letters = true;
    s.uppercase = false;
    s.lowercase = true;
    s.specials = true;
    s.fixedLength = 10;
    s.progressive = false;
    s.caseSensitive = true;
    BasicMemorySession b(s, rules, rng);
    for (int i = 0; i < 100; ++i) {
        b.beginRound();
        const auto& q = b.sequence();
        CHECK(std::none_of(q.begin(), q.end(), charset::isDigit));
        CHECK(std::none_of(q.begin(), q.end(), [](char c) { return c >= 'A' && c <= 'Z'; }));
        CHECK(std::any_of(q.begin(), q.end(), charset::isSpecial));
    }
    b.beginRound();
    std::string upper = b.sequence();
    for (auto& c : upper) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    CHECK(!b.submit(upper).correct); // case-sensitive
    s.caseSensitive = false;
    BasicMemorySession b2(s, rules, rng);
    b2.beginRound();
    upper = b2.sequence();
    for (auto& c : upper) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    CHECK(b2.submit(upper).correct);
}

TEST(basic_streak_and_progression) {
    Rng rng(4);
    BasicRules rules;
    BasicSettings s;
    s.fixedLength = 4;
    s.memorizeTime = 3.0;
    s.progressive = true;
    BasicMemorySession b(s, rules, rng);
    for (int i = 0; i < 6; ++i) {
        b.beginRound();
        CHECK(b.submit(b.sequence()).correct);
    }
    CHECK(b.streak() == 6);
    b.beginRound();
    CHECK(static_cast<int>(b.sequence().size()) == 4 + 6 / rules.progressiveEvery);
    CHECK(b.memorizeTime() < 3.0);
    auto r = b.submit("nope");
    CHECK(!r.correct);
    CHECK(b.streak() == 0);
    CHECK(b.bestStreak() == 6);
    b.beginRound();
    CHECK(b.sequence().size() == 4); // difficulty falls back with the streak
    b.reset();
    CHECK(b.round() == 0 && b.bestStreak() == 0);
}

TEST(basic_settings_sanitize) {
    BasicSettings s;
    s.numbers = s.letters = s.specials = false;
    s.minLength = 9;
    s.maxLength = 3;
    s.letters = true;
    s.uppercase = s.lowercase = false;
    s.memorizeTime = 0.1;
    s.sanitize();
    CHECK(s.minLength == 3 && s.maxLength == 9);
    CHECK(s.uppercase);
    CHECK(s.memorizeTime >= 0.5);
}

// ------------------------------------------------------------ Save/config ----
TEST(save_roundtrip_and_corruption) {
    const fs::path dir = fs::temp_directory_path() / "nm_test_save";
    fs::remove_all(dir);
    {
        SaveManager sm(dir);
        CHECK(sm.load());
        sm.data().basicStats.bestStreak = 42;
        sm.data().schizoStats.highestLevel = 17;
        sm.data().schizo.selectedCurses = {"letters", "system_intrusion"};
        sm.data().basic.letters = true;
        sm.data().settings.masterVolume = 0.25f;
        CHECK(sm.save());
        CHECK(sm.save()); // second save creates the .bak
    }
    {
        SaveManager sm(dir);
        CHECK(sm.load());
        CHECK(sm.data().basicStats.bestStreak == 42);
        CHECK(sm.data().schizoStats.highestLevel == 17);
        CHECK(sm.data().schizo.selectedCurses.size() == 2);
        CHECK(sm.data().basic.letters);
        CHECK_NEAR(sm.data().settings.masterVolume, 0.25, 1e-6);
    }
    // Simulate a crash that truncated the main file: the backup must be used.
    {
        std::ofstream(dir / "save.json", std::ios::trunc) << "{\"version\": 1, \"stats\": {";
        SaveManager sm(dir);
        CHECK(sm.load());
        CHECK(sm.data().basicStats.bestStreak == 42);
        CHECK(fs::exists(dir / "save.json.corrupt"));
    }
    CHECK(!fs::exists(dir / "save.json.tmp"));
    fs::remove_all(dir);
}

TEST(config_loading) {
    std::string err;
    auto cfg = GameConfig::load(fs::path(NM_ASSET_DIR) / "config" / "game_config.json", &err);
    CHECK(err.empty());
    CHECK(cfg.schizo.startLength == 4);
    CHECK(cfg.schizo.lengthIncreaseEvery == 15);
    CHECK(cfg.schizo.curseUnlockEvery == 10);
    CHECK_NEAR(cfg.schizo.hackDefensePenalty, 0.2, 1e-9);
    auto missing = GameConfig::load("/nonexistent/x.json", &err);
    CHECK(!err.empty());
    CHECK(missing.schizo.startHealth == 3);
}

// --------------------------------------------------------- SchizoMem ----
namespace {
struct SchizoFixture {
    GameConfig cfg;
    ManualTimeSource time;
    Rng rng;
    SchizoSession s;
    explicit SchizoFixture(std::uint64_t seed) : rng(seed), s(cfg, rng, time) {}
    bool winRound() {
        s.beginRound();
        return s.submit(s.expectedAnswer()).correct;
    }
};
} // namespace

TEST(schizo_starts_with_four_digits) {
    SchizoFixture f(5);
    f.s.startRun({}, false);
    f.s.beginRound();
    CHECK(f.s.sequence().size() == 4);
    CHECK(std::all_of(f.s.sequence().begin(), f.s.sequence().end(), charset::isDigit));
    CHECK(f.s.level() == 1);
    CHECK(f.s.health() == 3);
    CHECK(f.s.curses().count() == 0);
}

TEST(schizo_length_and_curse_progression) {
    SchizoFixture f(6);
    f.s.startRun({}, false);
    std::vector<int> unlockAt;
    for (int i = 1; i <= 60; ++i) {
        f.s.beginRound();
        const auto expected = f.s.expectedAnswer();
        auto r = f.s.submit(expected);
        CHECK(r.correct);
        CHECK(f.s.successes() == i);
        if (r.unlockedCurse) unlockAt.push_back(i);
        CHECK(r.lengthIncreased == (i % 15 == 0));
        // No duplicates ever.
        std::set<CurseId> ids;
        for (auto& a : f.s.curses().active()) CHECK(ids.insert(a.curse->id()).second);
    }
    CHECK((unlockAt == std::vector<int>{10, 20, 30, 40, 50, 60}));
    CHECK(f.s.baseLength() == 4 + 60 / 15);
}

TEST(schizo_curse_duration_ten_levels) {
    SchizoFixture f(7);
    f.s.startRun({}, false);
    for (int i = 0; i < 10; ++i) f.winRound();
    REQUIRE(f.s.curses().count() == 1);
    const CurseId first = f.s.curses().active()[0].curse->id();
    const bool perm = f.s.curses().active()[0].permanent;
    CHECK(!perm); // below level 30 nothing is permanent
    for (int i = 0; i < 9; ++i) {
        f.winRound();
        CHECK(f.s.curses().isActive(first));
    }
    f.winRound(); // level 20 completed: expires and a new one arrives
    CHECK(!f.s.curses().isActive(first));
    CHECK(f.s.curses().count() == 1);
}

TEST(schizo_permanent_curses_about_25_percent) {
    int unlocks = 0, permanent = 0, permanentBefore30 = 0;
    for (std::uint64_t seed = 1; seed <= 150; ++seed) {
        SchizoFixture f(seed);
        f.s.startRun({}, false);
        for (int i = 1; i <= 100; ++i) {
            f.s.beginRound();
            auto r = f.s.submit(f.s.expectedAnswer());
            if (r.unlockedCurse) {
                if (i >= 30) {
                    ++unlocks;
                    if (r.unlockedPermanent) ++permanent;
                } else if (r.unlockedPermanent) {
                    ++permanentBefore30;
                }
            }
        }
    }
    const double ratio = static_cast<double>(permanent) / unlocks;
    std::printf("    permanent ratio from level 30: %.3f (%d/%d)\n", ratio, permanent, unlocks);
    CHECK(ratio > 0.18 && ratio < 0.32);
    CHECK(permanentBefore30 == 0);
}

TEST(schizo_permanent_curses_stack) {
    // With enough levels, permanent curses accumulate and stack with new ones.
    SchizoFixture f(11);
    f.s.startRun({}, false);
    size_t maxStack = 0;
    for (int i = 0; i < 200; ++i) {
        f.winRound();
        maxStack = std::max(maxStack, f.s.curses().count());
    }
    CHECK(maxStack >= 2);
}

TEST(schizo_health_and_hardcore) {
    SchizoFixture f(8);
    f.s.startRun({}, false);
    for (int i = 0; i < 2; ++i) {
        f.s.beginRound();
        auto r = f.s.submit("x");
        CHECK(!r.correct && !r.gameOver);
    }
    CHECK(f.s.health() == 1);
    f.s.beginRound();
    CHECK(f.s.submit("x").gameOver);
    CHECK(f.s.health() == 0);

    f.s.startRun({}, true);
    CHECK(f.s.hardcore());
    CHECK(f.s.health() == 1);
    f.s.beginRound();
    CHECK(f.s.submit("x").gameOver);
}

TEST(schizo_manual_curses_whole_run) {
    SchizoFixture f(9);
    std::vector<CurseId> manual;
    for (int i = 0; i < kCurseCount; ++i) manual.push_back(static_cast<CurseId>(i));
    f.s.startRun(manual, false);
    CHECK(f.s.curses().count() == static_cast<size_t>(kCurseCount));
    for (int i = 0; i < 45; ++i) CHECK(f.winRound());
    CHECK(f.s.curses().count() == static_cast<size_t>(kCurseCount)); // never expire
    for (auto& a : f.s.curses().active()) CHECK(a.source == CurseSource::Manual);
    // Restarting with no curses must clean everything up.
    f.s.startRun({}, false);
    CHECK(f.s.curses().count() == 0);
}

TEST(schizo_hack_penalty_and_rewards) {
    SchizoFixture f(10);
    f.s.startRun({}, false);
    f.s.beginRound();
    const double t0 = f.s.memorizeTime();
    auto h = f.s.resolveHack(true);
    CHECK(h.success && h.rewardEarned && !h.gameOver);
    CHECK(f.s.rewards().pending() == 1);
    CHECK(!f.s.rewards().selectionAvailable()); // positive rewards disabled for now
    f.s.beginRound();
    CHECK_NEAR(f.s.memorizeTime(), t0 - 0.2, 1e-9);
    f.s.resolveHack(true);
    f.s.beginRound();
    CHECK_NEAR(f.s.memorizeTime(), t0 - 0.4, 1e-9);
    for (int i = 0; i < 100; ++i) f.s.resolveHack(true);
    f.s.beginRound();
    CHECK_NEAR(f.s.memorizeTime(), 0.5, 1e-9); // floor
    auto fail = f.s.resolveHack(false);
    CHECK(!fail.success);
    CHECK(f.s.health() == 2);
}

TEST(curse_registry_complete) {
    GameConfig cfg;
    std::set<std::string_view> keys;
    for (int i = 0; i < kCurseCount; ++i) {
        const auto id = static_cast<CurseId>(i);
        auto c = createCurse(id, cfg);
        REQUIRE(c != nullptr);
        CHECK(c->id() == id);
        CHECK(curseInfo(id).id == id);
        CHECK(keys.insert(curseInfo(id).key).second);
        CHECK(curseFromKey(curseInfo(id).key) == id);
    }
    CHECK(keys.size() == 15);
}
