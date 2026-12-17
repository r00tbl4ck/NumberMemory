#pragma once
#include "core/Random.h"
#include <string_view>
#include <vector>

namespace nm {

// Positive "anti-curses" earned by defending against hacks. The pool and the
// earning flow are implemented; actually choosing / applying a reward is
// switched off until a future update (kSelectionEnabled).
enum class RewardId { SecondWind, Clarity, TimeDilation, CurseWard, Insight, Count };

struct RewardInfo {
    RewardId id;
    std::string_view key;
    std::string_view name;
    std::string_view description;
};

class RewardManager {
public:
    static constexpr bool kSelectionEnabled = false;

    static const std::vector<RewardInfo>& pool();

    void reset() { pending_ = earned_ = 0; }
    void grantOpportunity() { ++pending_; ++earned_; }
    int pending() const { return pending_; }
    int earnedThisRun() const { return earned_; }
    bool selectionAvailable() const { return kSelectionEnabled && pending_ > 0; }

    // Future-update hooks: roll choices and consume a pending opportunity.
    std::vector<RewardInfo> rollChoices(Rng& rng, int count) const;
    bool consume(RewardId id);

private:
    int pending_ = 0;
    int earned_ = 0;
};

} // namespace nm
