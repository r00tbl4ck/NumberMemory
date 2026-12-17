#include "rewards/RewardManager.h"
#include <algorithm>

namespace nm {

const std::vector<RewardInfo>& RewardManager::pool() {
    static const std::vector<RewardInfo> p{
        {RewardId::SecondWind, "second_wind", "Second Wind", "Restore one health point."},
        {RewardId::Clarity, "clarity", "Clarity", "Remove one random temporary curse."},
        {RewardId::TimeDilation, "time_dilation", "Time Dilation", "+1.0s memorization for 5 levels."},
        {RewardId::CurseWard, "curse_ward", "Curse Ward", "Block the next curse unlock."},
        {RewardId::Insight, "insight", "Insight", "Reveal the first character during input."},
    };
    return p;
}

std::vector<RewardInfo> RewardManager::rollChoices(Rng& rng, int count) const {
    std::vector<RewardInfo> all = pool();
    rng.shuffle(all.begin(), all.end());
    all.resize(static_cast<size_t>(std::clamp(count, 0, static_cast<int>(all.size()))));
    return all;
}

bool RewardManager::consume(RewardId) {
    if (!kSelectionEnabled || pending_ <= 0) return false;
    --pending_;
    // Effects will be applied here in a future update.
    return true;
}

} // namespace nm
