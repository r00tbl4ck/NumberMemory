#include "states/GameOverState.h"
#include "core/Game.h"
#include "curses/CurseRegistry.h"
#include "states/Common.h"
#include "states/MainMenuState.h"
#include "states/SchizoPlayState.h"

namespace nm {

GameOverState::GameOverState(Game& g, GameOverSummary s) : GameState(g), s_(std::move(s)) {
    retry_.rect = {250.f, 600.f, 240.f, 56.f};
    retry_.label = "RETRY";
    retry_.danger = true;
    select_.rect = {520.f, 600.f, 240.f, 56.f};
    select_.label = "CURSE SELECT";
    menu_.rect = {790.f, 600.f, 240.f, 56.f};
    menu_.label = "MAIN MENU";
}

void GameOverState::onEnter() {
    game_.timers().release(SchizoPlayState::kTimerKey);
    game_.audio().setAmbience(false);
    game_.audio().play(Sfx::GameOver);
}

void GameOverState::retry() {
    game_.audio().play(Sfx::CurseUnlock, 0.7f);
    game_.states().replaceTop(std::make_unique<SchizoPlayState>(game_, s_.manualCurses, s_.hardcore));
}

void GameOverState::handleEvent(const SDL_Event& e) {
    if (e.type != SDL_EVENT_KEY_DOWN || e.key.repeat) return;
    if (e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER) retry();
    if (e.key.key == SDLK_ESCAPE) game_.states().pop();
}

void GameOverState::update(double dt) {
    t_ += dt;
    auto& in = game_.input();
    if (retry_.update(in, dt)) retry();
    else if (select_.update(in, dt)) {
        game_.audio().play(Sfx::Click);
        game_.states().pop(); // back to curse selection
    } else if (menu_.update(in, dt)) {
        game_.audio().play(Sfx::Click);
        game_.states().replaceAll(std::make_unique<MainMenuState>(game_));
    }
    game_.postFx().rgbSplit = 3.f;
    game_.postFx().glitch = t_ < 0.6 ? 1.f - static_cast<float>(t_ / 0.6) : (game_.rng().chance(0.02) ? 0.4f : 0.f);
}

void GameOverState::render() {
    auto& ui = game_.ui();
    look::schizoBackground(ui, game_.rng(), t_, 1.f);
    look::glitchTitle(ui, game_.rng(), "RUN TERMINATED", {640.f, 120.f}, t_, 2.f);
    if (s_.hardcore) ui.text(Font::BodyBold, "HARDCORE", 640.f, 180.f, palette::Red, Align::Center);
    const SDL_FRect p{340.f, 220.f, 600.f, 340.f};
    look::panel(ui, p, true);
    auto row = [&](float y, const std::string& k, const std::string& v, Color c = palette::Text) {
        ui.text(Font::Body, k, p.x + 30.f, y, palette::TextDim);
        ui.text(Font::BodyBold, v, p.x + p.w - 30.f, y, c, Align::Right);
    };
    row(240.f, "Level reached", std::to_string(s_.level), s_.level >= s_.record ? palette::Amber : palette::Text);
    row(280.f, "Successful levels", std::to_string(s_.successes));
    row(320.f, "Best streak", std::to_string(s_.bestStreak));
    row(360.f, "Hacks repelled", std::to_string(s_.hacksDefended));
    row(400.f, std::string("Record") + (s_.hardcore ? " (hardcore)" : ""), std::to_string(s_.record));
    if (s_.level >= s_.record && s_.level > 1) ui.text(Font::BodyBold, "NEW RECORD", 640.f, 440.f, palette::Amber, Align::Center);
    std::string curses;
    for (CurseId id : s_.activeAtDeath) {
        if (!curses.empty()) curses += ", ";
        curses += std::string(curseInfo(id).name);
    }
    ui.text(Font::Small, "Cursed by:", p.x + 30.f, 476.f, palette::TextDim);
    ui.textWrapped(Font::Small, curses.empty() ? "nothing but your own mind" : curses, p.x + 30.f, 498.f, p.w - 60.f, palette::Red);
    retry_.render(ui);
    select_.render(ui);
    menu_.render(ui);
}

} // namespace nm
