#include "states/SchizoSetupState.h"
#include "core/Game.h"
#include "curses/CurseRegistry.h"
#include "states/Common.h"
#include "states/SchizoPlayState.h"
#include <algorithm>

namespace nm {

SchizoSetupState::SchizoSetupState(Game& g) : GameState(g) {
    for (int i = 0; i < kCurseCount; ++i) {
        const int col = i % 3, row = i / 3;
        auto& c = checks_[static_cast<size_t>(i)];
        c.rect = {60.f + col * 390.f, 150.f + row * 64.f, 376.f, 56.f};
        c.label = std::string(allCurses()[static_cast<size_t>(i)].name);
        c.danger = true;
    }
    hardcore_.rect = {60.f, 488.f, 560.f, 44.f};
    hardcore_.label = "HARDCORE  -  one mistake ends the run";
    hardcore_.danger = true;
    all_.rect = {800.f, 488.f, 180.f, 44.f};
    all_.label = "SELECT ALL";
    none_.rect = {996.f, 488.f, 180.f, 44.f};
    none_.label = "CLEAR";
    start_.rect = {760.f, 600.f, 460.f, 64.f};
    start_.label = "BEGIN DESCENT";
    start_.danger = true;
    back_.rect = {60.f, 608.f, 200.f, 52.f};
    back_.label = "BACK";
}

void SchizoSetupState::onEnter() {
    load();
    game_.audio().setAmbience(true, 0.5f);
}
void SchizoSetupState::onResume() {
    load();
    game_.audio().setAmbience(true, 0.5f);
}
void SchizoSetupState::onExit() {
    store();
    game_.persist();
    game_.audio().setAmbience(false);
}

void SchizoSetupState::load() {
    const auto& s = game_.save().data().schizo;
    for (auto& c : checks_) c.value = false;
    for (const auto& key : s.selectedCurses)
        if (auto id = curseFromKey(key)) checks_[static_cast<size_t>(*id)].value = true;
    hardcore_.value = s.hardcore;
}

void SchizoSetupState::store() {
    auto& s = game_.save().data().schizo;
    s.selectedCurses.clear();
    for (CurseId id : selectedCurses()) s.selectedCurses.emplace_back(curseInfo(id).key);
    s.hardcore = hardcore_.value;
}

std::vector<CurseId> SchizoSetupState::selectedCurses() const {
    std::vector<CurseId> out;
    for (int i = 0; i < kCurseCount; ++i)
        if (checks_[static_cast<size_t>(i)].value) out.push_back(static_cast<CurseId>(i));
    return out;
}

void SchizoSetupState::start() {
    store();
    game_.persist();
    game_.audio().play(Sfx::CurseUnlock, 0.8f);
    game_.states().push(std::make_unique<SchizoPlayState>(game_, selectedCurses(), hardcore_.value));
}

void SchizoSetupState::handleEvent(const SDL_Event& e) {
    if (e.type != SDL_EVENT_KEY_DOWN || e.key.repeat) return;
    if (e.key.key == SDLK_ESCAPE) game_.states().pop();
    if (e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER) start();
}

void SchizoSetupState::update(double dt) {
    t_ += dt;
    auto& in = game_.input();
    hovered_ = -1;
    for (int i = 0; i < kCurseCount; ++i) {
        auto& c = checks_[static_cast<size_t>(i)];
        if (c.update(in)) game_.audio().play(c.value ? Sfx::Glitch : Sfx::Click, 0.5f);
        if (c.hovered) hovered_ = i;
    }
    if (hardcore_.update(in)) game_.audio().play(hardcore_.value ? Sfx::HealthLoss : Sfx::Click, 0.6f);
    if (all_.update(in, dt)) {
        for (auto& c : checks_) c.value = true;
        game_.audio().play(Sfx::Glitch);
    }
    if (none_.update(in, dt)) {
        for (auto& c : checks_) c.value = false;
        game_.audio().play(Sfx::Click);
    }
    if (start_.update(in, dt)) {
        start();
        return;
    }
    if (back_.update(in, dt)) {
        game_.audio().play(Sfx::Click);
        game_.states().pop();
        return;
    }
    const float sel = static_cast<float>(selectedCurses().size()) / kCurseCount;
    game_.postFx().rgbSplit = 1.f + sel * 3.f;
    game_.postFx().glitch = game_.rng().chance(0.02 + sel * 0.05) ? 0.4f : 0.f;
}

void SchizoSetupState::render() {
    auto& ui = game_.ui();
    look::schizoBackground(ui, game_.rng(), t_, 0.6f);
    look::glitchTitle(ui, game_.rng(), "SCHIZOMEM", {640.f, 58.f}, t_, 1.2f, Font::Heading);
    ui.text(Font::Small, "Choose curses to carry from level 1. They never expire. Random curses still arrive every 10 levels.",
            640.f, 100.f, palette::TextDim, Align::Center);
    for (int i = 0; i < kCurseCount; ++i) {
        const auto& c = checks_[static_cast<size_t>(i)];
        const auto& info = allCurses()[static_cast<size_t>(i)];
        ui.fillRect(c.rect, c.value ? Color{60, 8, 16, 220} : Color{16, 12, 14, 210});
        ui.rect(c.rect, c.value ? palette::Red : (c.hovered ? palette::TextDim : palette::Line), c.value ? 2.f : 1.f);
        const SDL_FRect box{c.rect.x + 12.f, c.rect.y + 17.f, 22.f, 22.f};
        ui.fillRect(box, palette::Black);
        ui.rect(box, c.value ? palette::Red : palette::Line, 2.f);
        if (c.value) ui.fillRect({box.x + 5.f, box.y + 5.f, 12.f, 12.f}, palette::Red);
        ui.text(Font::BodyBold, std::string(info.name), c.rect.x + 46.f, c.rect.y + 4.f, c.value ? palette::Text : palette::TextDim);
        ui.text(Font::Small, std::string(info.description), c.rect.x + 46.f, c.rect.y + 31.f, palette::TextFaint);
    }
    hardcore_.render(ui);
    all_.render(ui, Font::Small);
    none_.render(ui, Font::Small);
    const size_t n = selectedCurses().size();
    ui.text(Font::Body, std::to_string(n) + (n == 1 ? " curse selected" : " curses selected") +
                            (hardcore_.value ? "   //   HARDCORE" : "   //   3 HEALTH"),
            300.f, 560.f, n ? palette::Red : palette::TextDim, Align::Center);
    start_.render(ui, Font::Heading);
    back_.render(ui);
}

} // namespace nm
