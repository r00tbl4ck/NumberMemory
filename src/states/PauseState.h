#pragma once
#include "core/GameState.h"
#include "gfx/Widgets.h"
#include <functional>
#include <string>
#include <vector>

namespace nm {

// Generic pause overlay. Pushing it pauses the state below (and therefore its
// countdown); popping it resumes the exact remaining time.
class PauseState final : public GameState {
public:
    struct Option {
        std::string label;
        std::function<void()> action;
        bool danger = false;
    };
    PauseState(Game& g, std::string title, bool danger, std::vector<Option> options);
    StateId id() const override { return StateId::Pause; }
    bool isOverlay() const override { return true; }
    void handleEvent(const SDL_Event& e) override;
    void update(double dt) override;
    void render() override;

private:
    std::string title_;
    bool danger_;
    std::vector<Option> options_;
    std::vector<Button> buttons_;
    double t_ = 0.0;
};

} // namespace nm
