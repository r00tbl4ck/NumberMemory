#pragma once
#include "core/Config.h"
#include "core/Random.h"
#include "curses/CurseManager.h"
#include "logic/AnswerField.h"
#include "modes/schizo/ProgressionManager.h"
#include "rewards/RewardManager.h"
#include <optional>
#include <string>
#include <vector>

namespace nm {

struct SchizoRoundResult {
    bool correct = false;
    std::string expected;
    std::string given;
    bool lengthIncreased = false;
    std::optional<CurseId> unlockedCurse;
    bool unlockedPermanent = false;
    std::vector<CurseId> expiredCurses;
    bool gameOver = false;
};

struct HackResolution {
    bool success = false;
    bool gameOver = false;
    bool rewardEarned = false;
};

// SchizoMem game rules. Independent of rendering and of Basic Memory.
class SchizoSession {
public:
    SchizoSession(const GameConfig& cfg, Rng& rng, const TimeSource& time);
    ~SchizoSession();

    void startRun(const std::vector<CurseId>& manualCurses, bool hardcore);
    void endRun(); // deactivates curses (cleanup)
    void beginRound();
    SchizoRoundResult submit(const std::string& answer);
    HackResolution resolveHack(bool success);

    // Expected answer (reversed when Reverse Input is active).
    std::string expectedAnswer() const;
    bool caseSensitive() const { return curses_.caseSensitive(); }

    int level() const { return successes_ + 1; }
    int successes() const { return successes_; }
    int health() const { return health_; }
    int maxHealth() const { return maxHealth_; }
    bool hardcore() const { return hardcore_; }
    bool gameOver() const { return gameOver_; }
    int streak() const { return streak_; }
    int bestStreak() const { return bestStreak_; }
    int hackDefenses() const { return hackDefenses_; }
    int hacksFailed() const { return hacksFailed_; }
    double hackTimePenalty() const;
    double memorizeTime() const { return memorizeTime_; }
    const std::string& sequence() const { return context_.sequence; }
    int baseLength() const { return progression_.baseLength(successes_); }
    const std::vector<CurseId>& manualCurses() const { return manual_; }

    CurseManager& curses() { return curses_; }
    const CurseManager& curses() const { return curses_; }
    CurseContext& context() { return context_; }
    AnswerField& answer() { return answer_; }
    RewardManager& rewards() { return rewards_; }
    const ProgressionManager& progression() const { return progression_; }
    const GameConfig& config() const { return cfg_; }
    Rng& rng() { return rng_; }

    // Applies curse input rules (corruption, masking, backspace) to typing.
    void typeChar(char c);
    void typeBackspace();

private:
    void takeDamage();

    const GameConfig& cfg_;
    Rng& rng_;
    ProgressionManager progression_;
    CurseManager curses_;
    CurseContext context_;
    AnswerField answer_;
    RewardManager rewards_;
    std::vector<CurseId> manual_;
    double memorizeTime_ = 0.0;
    int successes_ = 0;
    int health_ = 3;
    int maxHealth_ = 3;
    bool hardcore_ = false;
    bool gameOver_ = false;
    int streak_ = 0;
    int bestStreak_ = 0;
    int hackDefenses_ = 0;
    int hacksFailed_ = 0;
};

} // namespace nm
