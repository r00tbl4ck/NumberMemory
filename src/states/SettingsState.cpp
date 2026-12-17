#include "states/SettingsState.h"
#include "core/Game.h"
#include "states/Common.h"

namespace nm {

SettingsState::SettingsState(Game& g) : GameState(g) {
    const auto& s = game_.save().data().settings;
    float y = 190.f;
    auto row = [&](Slider& sl, const char* label, float v) {
        sl.rect = {290.f, y, 700.f, 48.f};
        sl.label = label;
        sl.value = v;
        y += 60.f;
    };
    row(master_, "Master volume", s.masterVolume);
    row(sfx_, "Effects volume", s.sfxVolume);
    row(ambience_, "Ambience volume", s.ambienceVolume);
    row(effects_, "Visual distortion", s.effectsIntensity);
    shake_ = {{290.f, y, 700.f, 44.f}, "Screen shake", "", s.screenShake};
    y += 52.f;
    fullscreen_ = {{290.f, y, 700.f, 44.f}, "Fullscreen (F11)", "", s.fullscreen};
    back_.rect = {290.f, 600.f, 220.f, 50.f};
    back_.label = "BACK";
    test_.rect = {770.f, 600.f, 220.f, 50.f};
    test_.label = "TEST SOUND";
}

void SettingsState::onExit() { game_.persist(); }

void SettingsState::handleEvent(const SDL_Event& e) {
    if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE) game_.states().pop();
}

void SettingsState::update(double dt) {
    t_ += dt;
    auto& s = game_.save().data().settings;
    auto& in = game_.input();
    bool changed = false;
    if (master_.update(in)) { s.masterVolume = master_.value; changed = true; }
    if (sfx_.update(in)) { s.sfxVolume = sfx_.value; changed = true; }
    if (ambience_.update(in)) { s.ambienceVolume = ambience_.value; changed = true; }
    if (effects_.update(in)) { s.effectsIntensity = effects_.value; }
    if (shake_.update(in)) { s.screenShake = shake_.value; game_.audio().play(Sfx::Click); }
    if (fullscreen_.update(in)) { s.fullscreen = fullscreen_.value; changed = true; game_.audio().play(Sfx::Click); }
    fullscreen_.value = s.fullscreen; // F11 may toggle it externally
    if (changed) game_.applySettings();
    if (back_.update(in, dt)) {
        game_.audio().play(Sfx::Click);
        game_.states().pop();
    }
    if (test_.update(in, dt)) game_.audio().play(Sfx::Correct);
    // Preview the distortion amount live.
    game_.postFx().rgbSplit = 3.f * s.effectsIntensity;
}

void SettingsState::render() {
    auto& ui = game_.ui();
    look::menuBackground(ui, game_.rng(), t_);
    ui.text(Font::Heading, "SETTINGS", 640.f, 90.f, palette::Text, Align::Center);
    look::panel(ui, {270.f, 170.f, 740.f, 410.f});
    master_.render(ui);
    sfx_.render(ui);
    ambience_.render(ui);
    effects_.render(ui);
    shake_.render(ui);
    fullscreen_.render(ui);
    back_.render(ui);
    test_.render(ui);
}

} // namespace nm
