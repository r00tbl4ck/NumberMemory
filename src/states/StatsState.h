#pragma once
#include "core/GameState.h"
#include "gfx/Widgets.h"

namespace nm {

class StatsState final : public GameState {
public:
    explicit StatsState(Game& g);
    StateId id() const override { return StateId::Statistics; }
    void handleEvent(const SDL_Event& e) override;
    void update(double dt) override;
    void render() override;

private:
    Button back_;
    double t_ = 0.0;
};

} // namespace nm
