#include "states/StatsState.h"
#include "core/Game.h"
#include "states/Common.h"
#include <cstdio>

namespace nm {

StatsState::StatsState(Game& g) : GameState(g) {
    back_.rect = {530.f, 630.f, 220.f, 50.f};
    back_.label = "BACK";
}

void StatsState::handleEvent(const SDL_Event& e) {
    if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE) game_.states().pop();
}

void StatsState::update(double dt) {
    t_ += dt;
    if (back_.update(game_.input(), dt)) {
        game_.audio().play(Sfx::Click);
        game_.states().pop();
    }
}

void StatsState::render() {
    auto& ui = game_.ui();
    look::menuBackground(ui, game_.rng(), t_);
    ui.text(Font::Heading, "STATISTICS", 640.f, 60.f, palette::Text, Align::Center);
    const auto& b = game_.save().data().basicStats;
    const auto& s = game_.save().data().schizoStats;

    auto column = [&](float x, const char* title, bool danger, std::initializer_list<std::pair<const char*, std::string>> rows) {
        const SDL_FRect r{x, 130.f, 520.f, 470.f};
        look::panel(ui, r, danger);
        ui.text(Font::BodyBold, title, x + 24.f, 148.f, danger ? palette::Red : palette::Text);
        float y = 200.f;
        for (const auto& [k, v] : rows) {
            ui.text(Font::Body, k, x + 24.f, y, palette::TextDim);
            ui.text(Font::BodyBold, v, x + r.w - 24.f, y, palette::Text, Align::Right);
            ui.fillRect({x + 24.f, y + 34.f, r.w - 48.f, 1.f}, Color{255, 255, 255, 12});
            y += 40.f;
        }
    };
    char acc[32];
    std::snprintf(acc, sizeof acc, "%.0f%%", b.roundsPlayed ? 100.0 * b.correctAnswers / b.roundsPlayed : 0.0);
    column(90.f, "BASIC MEMORY", false,
           {{"Games played", std::to_string(b.gamesPlayed)},
            {"Rounds played", std::to_string(b.roundsPlayed)},
            {"Correct answers", std::to_string(b.correctAnswers)},
            {"Accuracy", acc},
            {"Best streak", std::to_string(b.bestStreak)},
            {"Longest sequence", std::to_string(b.longestSequence)}});
    column(670.f, "SCHIZOMEM", true,
           {{"Runs", std::to_string(s.runs)},
            {"Highest level", std::to_string(s.highestLevel)},
            {"Total successful levels", std::to_string(s.totalSuccessfulLevels)},
            {"Best streak", std::to_string(s.bestStreak)},
            {"Hardcore runs", std::to_string(s.hardcoreRuns)},
            {"Hardcore best level", std::to_string(s.hardcoreHighestLevel)},
            {"Hacks defended / failed", std::to_string(s.hacksDefended) + " / " + std::to_string(s.hacksFailed)},
            {"Health lost", std::to_string(s.healthLost)},
            {"Rewards earned", std::to_string(s.rewardsEarned)}});
    back_.render(ui);
}

} // namespace nm
