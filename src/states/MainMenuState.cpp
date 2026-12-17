#include "states/MainMenuState.h"
#include "core/Game.h"
#include "states/BasicSetupState.h"
#include "states/Common.h"
#include "states/SchizoSetupState.h"
#include "states/SettingsState.h"
#include "states/StatsState.h"

namespace nm {

MainMenuState::MainMenuState(Game& g) : GameState(g) {
    const char* labels[] = {"BASIC MEMORY", "SCHIZOMEM", "SETTINGS", "STATISTICS", "EXIT"};
    for (int i = 0; i < 5; ++i) {
        Button b;
        b.rect = {490.f, 300.f + i * 66.f, 300.f, 52.f};
        b.label = labels[i];
        b.danger = (i == 1);
        buttons_.push_back(b);
    }
}

void MainMenuState::onEnter() {
    game_.audio().setAmbience(false);
    game_.timers().releaseAll(); // nothing gameplay-related may survive in the menu
}

void MainMenuState::activate(int index) {
    game_.audio().play(Sfx::Click);
    switch (index) {
    case 0: game_.states().push(std::make_unique<BasicSetupState>(game_)); break;
    case 1: game_.states().push(std::make_unique<SchizoSetupState>(game_)); break;
    case 2: game_.states().push(std::make_unique<SettingsState>(game_)); break;
    case 3: game_.states().push(std::make_unique<StatsState>(game_)); break;
    case 4: game_.requestQuit(); break;
    default: break;
    }
}

void MainMenuState::handleEvent(const SDL_Event& e) {
    if (e.type != SDL_EVENT_KEY_DOWN || e.key.repeat) return;
    const int n = static_cast<int>(buttons_.size());
    switch (e.key.key) {
    case SDLK_DOWN: focus_ = (focus_ + 1) % n; game_.audio().play(Sfx::Hover); break;
    case SDLK_UP: focus_ = (focus_ + n - 1) % n; game_.audio().play(Sfx::Hover); break;
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
        if (focus_ >= 0) activate(focus_);
        break;
    case SDLK_ESCAPE: game_.requestQuit(); break;
    default: break;
    }
}

void MainMenuState::update(double dt) {
    t_ += dt;
    for (size_t i = 0; i < buttons_.size(); ++i) {
        auto& b = buttons_[i];
        b.focused = static_cast<int>(i) == focus_;
        if (b.update(game_.input(), dt)) {
            activate(static_cast<int>(i));
            return;
        }
        if (b.justHovered) {
            focus_ = static_cast<int>(i);
            game_.audio().play(Sfx::Hover, 0.6f);
        }
    }
    game_.postFx().rgbSplit = 0.8f;
}

void MainMenuState::render() {
    auto& ui = game_.ui();
    look::menuBackground(ui, game_.rng(), t_);
    look::glitchTitle(ui, game_.rng(), "NUMBER MEMORY", {640.f, 150.f}, t_, 1.f);
    ui.text(Font::Body, "remember.   forget.   repeat.", 640.f, 212.f, palette::TextDim, Align::Center);
    for (const auto& b : buttons_) b.render(ui);

    const auto& d = game_.save().data();
    const std::string best = "BASIC BEST STREAK  " + std::to_string(d.basicStats.bestStreak) +
                             "      SCHIZOMEM BEST LEVEL  " + std::to_string(d.schizoStats.highestLevel) +
                             "      HARDCORE  " + std::to_string(d.schizoStats.hardcoreHighestLevel);
    ui.text(Font::Small, best, 640.f, 650.f, palette::TextDim, Align::Center);
    ui.text(Font::Small, "v0.1.0   F11 fullscreen", 1260.f, 690.f, palette::TextFaint, Align::Right);
}

} // namespace nm
