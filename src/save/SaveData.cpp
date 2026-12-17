#include "save/SaveData.h"
#include <algorithm>
#include <nlohmann/json.hpp>

namespace nm {

void BasicSettings::sanitize() {
    fixedLength = std::clamp(fixedLength, 1, 40);
    minLength = std::clamp(minLength, 1, 40);
    maxLength = std::clamp(maxLength, 1, 40);
    if (minLength > maxLength) std::swap(minLength, maxLength);
    memorizeTime = std::clamp(memorizeTime, 0.5, 30.0);
    minTime = std::clamp(minTime, 0.5, 30.0);
    maxTime = std::clamp(maxTime, 0.5, 30.0);
    if (minTime > maxTime) std::swap(minTime, maxTime);
    if (!numbers && !letters && !specials) numbers = true;
    if (letters && !uppercase && !lowercase) uppercase = true;
}

namespace {
template <typename T>
void opt(const nlohmann::json& j, const char* k, T& v) {
    if (j.is_object() && j.contains(k)) {
        try { v = j.at(k).get<T>(); } catch (...) { /* keep default on type mismatch */ }
    }
}
} // namespace

void to_json(nlohmann::json& j, const SaveData& d) {
    const auto& s = d.settings;
    const auto& b = d.basic;
    const auto& bs = d.basicStats;
    const auto& ss = d.schizoStats;
    j = nlohmann::json{
        {"version", SaveData::kVersion},
        {"settings", {{"masterVolume", s.masterVolume}, {"sfxVolume", s.sfxVolume},
                      {"ambienceVolume", s.ambienceVolume}, {"effectsIntensity", s.effectsIntensity},
                      {"screenShake", s.screenShake}, {"fullscreen", s.fullscreen}}},
        {"basicMemory", {{"fixedLength", b.fixedLength}, {"randomLength", b.randomLength},
                         {"minLength", b.minLength}, {"maxLength", b.maxLength},
                         {"memorizeTime", b.memorizeTime}, {"randomTime", b.randomTime},
                         {"minTime", b.minTime}, {"maxTime", b.maxTime},
                         {"numbers", b.numbers}, {"letters", b.letters}, {"specials", b.specials},
                         {"uppercase", b.uppercase}, {"lowercase", b.lowercase},
                         {"caseSensitive", b.caseSensitive}, {"autoNext", b.autoNext},
                         {"progressive", b.progressive}}},
        {"schizoMem", {{"hardcore", d.schizo.hardcore}, {"selectedCurses", d.schizo.selectedCurses}}},
        {"stats",
         {{"basic", {{"gamesPlayed", bs.gamesPlayed}, {"roundsPlayed", bs.roundsPlayed},
                     {"correctAnswers", bs.correctAnswers}, {"bestStreak", bs.bestStreak},
                     {"longestSequence", bs.longestSequence}}},
          {"schizo", {{"runs", ss.runs}, {"totalSuccessfulLevels", ss.totalSuccessfulLevels},
                      {"highestLevel", ss.highestLevel}, {"bestStreak", ss.bestStreak},
                      {"hardcoreRuns", ss.hardcoreRuns}, {"hardcoreHighestLevel", ss.hardcoreHighestLevel},
                      {"hacksDefended", ss.hacksDefended}, {"hacksFailed", ss.hacksFailed},
                      {"healthLost", ss.healthLost}, {"rewardsEarned", ss.rewardsEarned}}}}}};
}

void from_json(const nlohmann::json& j, SaveData& d) {
    d = SaveData{};
    if (j.contains("settings")) {
        const auto& s = j["settings"];
        opt(s, "masterVolume", d.settings.masterVolume);
        opt(s, "sfxVolume", d.settings.sfxVolume);
        opt(s, "ambienceVolume", d.settings.ambienceVolume);
        opt(s, "effectsIntensity", d.settings.effectsIntensity);
        opt(s, "screenShake", d.settings.screenShake);
        opt(s, "fullscreen", d.settings.fullscreen);
    }
    if (j.contains("basicMemory")) {
        const auto& b = j["basicMemory"];
        auto& o = d.basic;
        opt(b, "fixedLength", o.fixedLength);
        opt(b, "randomLength", o.randomLength);
        opt(b, "minLength", o.minLength);
        opt(b, "maxLength", o.maxLength);
        opt(b, "memorizeTime", o.memorizeTime);
        opt(b, "randomTime", o.randomTime);
        opt(b, "minTime", o.minTime);
        opt(b, "maxTime", o.maxTime);
        opt(b, "numbers", o.numbers);
        opt(b, "letters", o.letters);
        opt(b, "specials", o.specials);
        opt(b, "uppercase", o.uppercase);
        opt(b, "lowercase", o.lowercase);
        opt(b, "caseSensitive", o.caseSensitive);
        opt(b, "autoNext", o.autoNext);
        opt(b, "progressive", o.progressive);
        o.sanitize();
    }
    if (j.contains("schizoMem")) {
        opt(j["schizoMem"], "hardcore", d.schizo.hardcore);
        opt(j["schizoMem"], "selectedCurses", d.schizo.selectedCurses);
    }
    if (j.contains("stats")) {
        const auto& st = j["stats"];
        if (st.contains("basic")) {
            const auto& b = st["basic"];
            opt(b, "gamesPlayed", d.basicStats.gamesPlayed);
            opt(b, "roundsPlayed", d.basicStats.roundsPlayed);
            opt(b, "correctAnswers", d.basicStats.correctAnswers);
            opt(b, "bestStreak", d.basicStats.bestStreak);
            opt(b, "longestSequence", d.basicStats.longestSequence);
        }
        if (st.contains("schizo")) {
            const auto& s = st["schizo"];
            auto& o = d.schizoStats;
            opt(s, "runs", o.runs);
            opt(s, "totalSuccessfulLevels", o.totalSuccessfulLevels);
            opt(s, "highestLevel", o.highestLevel);
            opt(s, "bestStreak", o.bestStreak);
            opt(s, "hardcoreRuns", o.hardcoreRuns);
            opt(s, "hardcoreHighestLevel", o.hardcoreHighestLevel);
            opt(s, "hacksDefended", o.hacksDefended);
            opt(s, "hacksFailed", o.hacksFailed);
            opt(s, "healthLost", o.healthLost);
            opt(s, "rewardsEarned", o.rewardsEarned);
        }
    }
}

} // namespace nm
