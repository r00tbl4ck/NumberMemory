#pragma once
#include "core/Config.h"
#include "core/Random.h"
#include "logic/SequenceGenerator.h"
#include "save/SaveData.h"
#include <string>

namespace nm {

struct BasicRoundResult {
    bool correct = false;
    std::string expected;
    std::string given;
    int streak = 0;
    bool newBestStreak = false;
};

// Game logic of Basic Memory. Has no knowledge of rendering, SchizoMem or
// curses, so changes to SchizoMem can never affect it.
class BasicMemorySession {
public:
    BasicMemorySession(const BasicSettings& settings, const BasicRules& rules, Rng& rng);

    void reset();
    void beginRound();
    BasicRoundResult submit(const std::string& answer);

    const std::string& sequence() const { return sequence_; }
    double memorizeTime() const { return memorizeTime_; }
    int streak() const { return streak_; }
    int bestStreak() const { return bestStreak_; }
    int round() const { return round_; }
    int correctCount() const { return correct_; }
    const BasicSettings& settings() const { return settings_; }
    SequenceSpec currentSpec() const;
    int currentLength() const { return static_cast<int>(sequence_.size()); }

private:
    BasicSettings settings_;
    BasicRules rules_;
    Rng& rng_;
    std::string sequence_;
    double memorizeTime_ = 0.0;
    int streak_ = 0;
    int bestStreak_ = 0;
    int round_ = 0;
    int correct_ = 0;
};

} // namespace nm
