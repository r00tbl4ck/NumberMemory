#pragma once
#include <filesystem>
#include <string>

namespace nm {

// Tunable design values loaded from assets/config/game_config.json.
// Every field has a sane default so the game still runs without the file.
struct SchizoRules {
    int startLength = 4;
    int lengthIncreaseEvery = 15;   // successful levels per +1 base length
    int curseUnlockEvery = 10;      // successful levels per new random curse
    int curseDuration = 10;         // levels a random curse stays active
    int permanentFromLevel = 30;    // curses unlocked from here may become permanent
    double permanentChance = 0.25;
    int startHealth = 3;
    double baseMemorizeTime = 1.6;
    double memorizePerChar = 0.55;
    double levelSpeedup = 0.015;    // seconds removed per level
    double maxLevelSpeedup = 1.5;
    double hackDefensePenalty = 0.2;
    double minMemorizeTime = 0.5;
    int extraDigitAmount = 2;
    int maxLength = 40;
};

struct HackRules {
    double triggerChance = 0.55;    // per round while System Intrusion is active
    int codeLength = 6;
    int codeLengthGrowthEvery = 20; // levels per +1 code character
    int maxCodeLength = 10;
    double baseTime = 6.0;
    double timePerChar = 0.7;
};

struct BasicRules {
    int progressiveEvery = 3;       // streak per +1 length with progressive difficulty
    double progressiveTimeFactor = 0.97;
    int maxLength = 40;
    double minMemorizeTime = 0.5;
};

struct GameConfig {
    SchizoRules schizo;
    HackRules hack;
    BasicRules basic;

    // Loads values that exist in the file; missing keys keep their default.
    static GameConfig load(const std::filesystem::path& file, std::string* error = nullptr);
};

} // namespace nm
