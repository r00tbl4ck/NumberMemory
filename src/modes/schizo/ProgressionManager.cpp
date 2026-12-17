#include "modes/schizo/ProgressionManager.h"
#include "curses/CurseManager.h"
#include <algorithm>

namespace nm {

int ProgressionManager::baseLength(int successes) const {
    return std::min(cfg_.schizo.maxLength, cfg_.schizo.startLength + successes / cfg_.schizo.lengthIncreaseEvery);
}

bool ProgressionManager::curseUnlockDue(int successes) const {
    return successes >= cfg_.schizo.curseUnlockEvery && successes % cfg_.schizo.curseUnlockEvery == 0;
}

bool ProgressionManager::permanentEligible(int successes) const {
    // The curse unlocked now applies from level successes + 1.
    return successes + 1 >= cfg_.schizo.permanentFromLevel;
}

double ProgressionManager::memorizeTime(int length, int level, int hackDefenses) const {
    const auto& s = cfg_.schizo;
    const double speedup = std::min(s.maxLevelSpeedup, s.levelSpeedup * (level - 1));
    const double t = s.baseMemorizeTime + s.memorizePerChar * length - speedup - s.hackDefensePenalty * hackDefenses;
    return std::max(s.minMemorizeTime, t);
}

std::optional<CurseId> ProgressionManager::pickRandomCurse(Rng& rng, const CurseManager& curses,
                                                           const std::vector<CurseId>& avoid) const {
    std::vector<CurseId> pool, fallback;
    for (int i = 0; i < kCurseCount; ++i) {
        const auto id = static_cast<CurseId>(i);
        if (curses.isActive(id)) continue; // never duplicate an active curse
        if (std::find(avoid.begin(), avoid.end(), id) != avoid.end()) fallback.push_back(id);
        else pool.push_back(id);
    }
    if (pool.empty()) pool = fallback;
    if (pool.empty()) return std::nullopt;
    return rng.pick(pool);
}

int ProgressionManager::hackCodeLength(int level) const {
    const auto& h = cfg_.hack;
    return std::min(h.maxCodeLength, h.codeLength + level / h.codeLengthGrowthEvery);
}

double ProgressionManager::hackTimeLimit(int codeLength) const {
    return cfg_.hack.baseTime + cfg_.hack.timePerChar * codeLength;
}

} // namespace nm
