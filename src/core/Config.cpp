#include "core/Config.h"
#include <fstream>
#include <nlohmann/json.hpp>

namespace nm {

namespace {
template <typename T>
void read(const nlohmann::json& j, const char* key, T& out) {
    if (j.contains(key) && !j[key].is_null()) out = j[key].get<T>();
}
} // namespace

GameConfig GameConfig::load(const std::filesystem::path& file, std::string* error) {
    GameConfig cfg;
    std::ifstream in(file);
    if (!in) {
        if (error) *error = "config not found: " + file.string();
        return cfg;
    }
    try {
        const auto j = nlohmann::json::parse(in);
        if (j.contains("schizomem")) {
            const auto& s = j["schizomem"];
            auto& r = cfg.schizo;
            read(s, "startLength", r.startLength);
            read(s, "lengthIncreaseEvery", r.lengthIncreaseEvery);
            read(s, "curseUnlockEvery", r.curseUnlockEvery);
            read(s, "curseDuration", r.curseDuration);
            read(s, "permanentFromLevel", r.permanentFromLevel);
            read(s, "permanentChance", r.permanentChance);
            read(s, "startHealth", r.startHealth);
            read(s, "baseMemorizeTime", r.baseMemorizeTime);
            read(s, "memorizePerChar", r.memorizePerChar);
            read(s, "levelSpeedup", r.levelSpeedup);
            read(s, "maxLevelSpeedup", r.maxLevelSpeedup);
            read(s, "hackDefensePenalty", r.hackDefensePenalty);
            read(s, "minMemorizeTime", r.minMemorizeTime);
            read(s, "extraDigitAmount", r.extraDigitAmount);
            read(s, "maxLength", r.maxLength);
        }
        if (j.contains("hack")) {
            const auto& h = j["hack"];
            auto& r = cfg.hack;
            read(h, "triggerChance", r.triggerChance);
            read(h, "codeLength", r.codeLength);
            read(h, "codeLengthGrowthEvery", r.codeLengthGrowthEvery);
            read(h, "maxCodeLength", r.maxCodeLength);
            read(h, "baseTime", r.baseTime);
            read(h, "timePerChar", r.timePerChar);
        }
        if (j.contains("basic")) {
            const auto& b = j["basic"];
            auto& r = cfg.basic;
            read(b, "progressiveEvery", r.progressiveEvery);
            read(b, "progressiveTimeFactor", r.progressiveTimeFactor);
            read(b, "maxLength", r.maxLength);
            read(b, "minMemorizeTime", r.minMemorizeTime);
        }
    } catch (const std::exception& e) {
        if (error) *error = std::string("config parse error: ") + e.what();
        return GameConfig{};
    }
    // Guard against nonsensical values that would break progression math.
    cfg.schizo.lengthIncreaseEvery = std::max(1, cfg.schizo.lengthIncreaseEvery);
    cfg.schizo.curseUnlockEvery = std::max(1, cfg.schizo.curseUnlockEvery);
    cfg.schizo.startHealth = std::max(1, cfg.schizo.startHealth);
    cfg.basic.progressiveEvery = std::max(1, cfg.basic.progressiveEvery);
    cfg.hack.codeLengthGrowthEvery = std::max(1, cfg.hack.codeLengthGrowthEvery);
    return cfg;
}

} // namespace nm
