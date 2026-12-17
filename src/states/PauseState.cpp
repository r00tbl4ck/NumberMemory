#include "states/PauseState.h"
#include "core/Game.h"
#include "states/Common.h"

namespace nm {

PauseState::PauseState(Game& g, std::string title, bool danger, std::vector<Option> options)
    : GameState(g), title_(std::move(title)), danger_(danger), options_(std::move(options)) {
    const float h = 56.f;
    const float y0 = 360.f - (static_cast<float>(options_.size()) * (h + 12.f)) * 0.5f + 40.f;
    for (size_t i = 0; i < options_.size(); ++i) {
        Button b;
        b.rect = {500.f, y0 + static_cast<float>(i) * (h + 12.f), 280.f, h};
        b.label = options_[i].label;
        b.danger = options_[i].danger;
        buttons_.push_back(b);
    }
}

void PauseState::handleEvent(const SDL_Event& e) {
    if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat && e.key.key == SDLK_ESCAPE && !options_.empty()) {
        game_.audio().play(Sfx::Click);
        options_.front().action(); // first option is always "Resume"
    }
}

void PauseState::update(double dt) {
    t_ += dt;
    for (size_t i = 0; i < buttons_.size(); ++i) {
        if (buttons_[i].update(game_.input(), dt)) {
            game_.audio().play(Sfx::Click);
            options_[i].action();
            return;
        }
    }
}

void PauseState::render() {
    auto& ui = game_.ui();
    // Fully opaque so a paused SchizoMem round cannot be studied.
    ui.fillRect({0, 0, kLogicalWidth, kLogicalHeight}, Color{4, 4, 6, 252});
    ui.noise(game_.rng(), 300, Color{255, 255, 255, 14});
    look::glitchTitle(ui, game_.rng(), title_, {640.f, 200.f}, t_, danger_ ? 1.f : 0.3f, Font::Heading);
    ui.text(Font::Small, "Timers are frozen. Remaining time is preserved.", 640.f, 240.f, palette::TextDim, Align::Center);
    for (const auto& b : buttons_) b.render(ui);
}

} // namespace nm
