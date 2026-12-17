#include "states/RewardSelectionState.h"
#include "core/Game.h"
#include "states/Common.h"

namespace nm {

RewardSelectionState::RewardSelectionState(Game& g, RewardManager& rewards) : GameState(g), rewards_(rewards) {
    choices_ = rewards_.rollChoices(game_.rng(), 3);
    for (size_t i = 0; i < choices_.size(); ++i) {
        Button b;
        b.rect = {190.f + i * 310.f, 260.f, 280.f, 200.f};
        b.label = std::string(choices_[i].name);
        b.enabled = RewardManager::kSelectionEnabled;
        buttons_.push_back(b);
    }
    skip_.rect = {540.f, 560.f, 200.f, 52.f};
    skip_.label = "CONTINUE";
}

void RewardSelectionState::update(double dt) {
    t_ += dt;
    for (size_t i = 0; i < buttons_.size(); ++i) {
        if (buttons_[i].update(game_.input(), dt) && rewards_.consume(choices_[i].id)) {
            game_.states().pop();
            return;
        }
    }
    if (skip_.update(game_.input(), dt)) game_.states().pop();
}

void RewardSelectionState::render() {
    auto& ui = game_.ui();
    look::schizoBackground(ui, game_.rng(), t_, 0.3f);
    ui.text(Font::Heading, "CHOOSE A BLESSING", 640.f, 140.f, palette::Cyan, Align::Center);
    for (size_t i = 0; i < buttons_.size(); ++i) {
        buttons_[i].render(ui);
        ui.textWrapped(Font::Small, std::string(choices_[i].description), buttons_[i].rect.x + 20.f, buttons_[i].rect.y + 130.f,
                       buttons_[i].rect.w - 40.f, palette::TextDim);
    }
    skip_.render(ui);
}

} // namespace nm
