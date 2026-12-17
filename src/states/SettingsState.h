#pragma once
#include "core/GameState.h"
#include "gfx/Widgets.h"

namespace nm {

class SettingsState final : public GameState {
public:
    explicit SettingsState(Game& g);
    StateId id() const override { return StateId::Settings; }
    void onExit() override;
    void handleEvent(const SDL_Event& e) override;
    void update(double dt) override;
    void render() override;

private:
    Slider master_, sfx_, ambience_, effects_;
    Checkbox shake_, fullscreen_;
    Button back_, test_;
    double t_ = 0.0;
};

} // namespace nm
