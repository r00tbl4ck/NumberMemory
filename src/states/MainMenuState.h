#pragma once
#include "core/GameState.h"
#include "gfx/Widgets.h"
#include <vector>

namespace nm {

class MainMenuState final : public GameState {
public:
    explicit MainMenuState(Game& g);
    StateId id() const override { return StateId::MainMenu; }
    void onEnter() override;
    void handleEvent(const SDL_Event& e) override;
    void update(double dt) override;
    void render() override;

private:
    void activate(int index);
    std::vector<Button> buttons_;
    int focus_ = -1;
    double t_ = 0.0;
};

} // namespace nm
