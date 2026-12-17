#pragma once
#include "core/GameState.h"
#include "gfx/Widgets.h"

namespace nm {

class BasicSetupState final : public GameState {
public:
    explicit BasicSetupState(Game& g);
    StateId id() const override { return StateId::BasicSetup; }
    void onExit() override;
    void onResume() override;
    void handleEvent(const SDL_Event& e) override;
    void update(double dt) override;
    void render() override;

private:
    void pullFromSettings();
    void pushToSettings();
    void start();

    Stepper fixedLength_, minLength_, maxLength_, memTime_, minTime_, maxTime_;
    Checkbox randomLength_, randomTime_, numbers_, letters_, specials_, upper_, lower_, caseSensitive_, autoNext_, progressive_;
    Button start_, back_;
    double t_ = 0.0;
};

} // namespace nm
