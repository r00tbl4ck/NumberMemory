#pragma once
#include "core/GameState.h"
#include "gfx/Widgets.h"
#include "rewards/RewardManager.h"
#include <vector>

namespace nm {

// Reward choice screen. Architecture is in place; it is only pushed when
// RewardManager::kSelectionEnabled is turned on in a future update.
class RewardSelectionState final : public GameState {
public:
    RewardSelectionState(Game& g, RewardManager& rewards);
    StateId id() const override { return StateId::RewardSelection; }
    void update(double dt) override;
    void render() override;

private:
    RewardManager& rewards_;
    std::vector<RewardInfo> choices_;
    std::vector<Button> buttons_;
    Button skip_;
    double t_ = 0.0;
};

} // namespace nm
