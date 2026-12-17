#pragma once
#include "core/Config.h"
#include "core/Random.h"
#include "curses/Curse.h"
#include <optional>
#include <vector>

namespace nm {

class CurseManager;

// Pure SchizoMem progression rules: lengths, curse unlocks and timings.
class ProgressionManager {
public:
    explicit ProgressionManager(const GameConfig& cfg) : cfg_(cfg) {}

    int baseLength(int successfulLevels) const;
    bool curseUnlockDue(int successfulLevels) const;
    bool permanentEligible(int successfulLevels) const;
    double memorizeTime(int length, int level, int hackDefenses) const;
    std::optional<CurseId> pickRandomCurse(Rng& rng, const CurseManager& curses,
                                           const std::vector<CurseId>& avoid = {}) const;
    int hackCodeLength(int level) const;
    double hackTimeLimit(int codeLength) const;

private:
    const GameConfig& cfg_;
};

} // namespace nm
