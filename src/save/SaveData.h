#pragma once
#include <nlohmann/json_fwd.hpp>
#include <string>
#include <vector>

namespace nm {

struct AudioVideoSettings {
    float masterVolume = 0.8f;
    float sfxVolume = 0.8f;
    float ambienceVolume = 0.5f;
    float effectsIntensity = 1.0f; // scales glitch / distortion effects
    bool screenShake = true;
    bool fullscreen = false;
};

struct BasicSettings {
    int fixedLength = 6;
    bool randomLength = false;
    int minLength = 4;
    int maxLength = 8;
    double memorizeTime = 3.0;
    bool randomTime = false;
    double minTime = 1.5;
    double maxTime = 4.0;
    bool numbers = true;
    bool letters = false;
    bool specials = false;
    bool uppercase = true;
    bool lowercase = false;
    bool caseSensitive = false;
    bool autoNext = true;
    bool progressive = true;

    // Makes the settings self-consistent (at least one charset, min <= max ...).
    void sanitize();
};

struct SchizoSettings {
    bool hardcore = false;
    std::vector<std::string> selectedCurses; // curse keys
};

struct BasicStats {
    int gamesPlayed = 0;
    int roundsPlayed = 0;
    int correctAnswers = 0;
    int bestStreak = 0;
    int longestSequence = 0;
};

struct SchizoStats {
    int runs = 0;
    int totalSuccessfulLevels = 0;
    int highestLevel = 0;
    int bestStreak = 0;
    int hardcoreRuns = 0;
    int hardcoreHighestLevel = 0;
    int hacksDefended = 0;
    int hacksFailed = 0;
    int healthLost = 0;
    int rewardsEarned = 0;
};

struct SaveData {
    static constexpr int kVersion = 1;
    AudioVideoSettings settings;
    BasicSettings basic;
    SchizoSettings schizo;
    BasicStats basicStats;
    SchizoStats schizoStats;
};

void to_json(nlohmann::json& j, const SaveData& d);
void from_json(const nlohmann::json& j, SaveData& d);

} // namespace nm
