#include "states/BasicSetupState.h"
#include "core/Game.h"
#include "states/BasicPlayState.h"
#include "states/Common.h"

namespace nm {

namespace {
Stepper makeStepper(float x, float y, const char* label, double min, double max, double step, int dec, const char* suffix) {
    Stepper s;
    s.rect = {x, y, 500.f, 42.f};
    s.label = label;
    s.min = min;
    s.max = max;
    s.step = step;
    s.decimals = dec;
    s.suffix = suffix;
    return s;
}
Checkbox makeCheck(float x, float y, const char* label) {
    Checkbox c;
    c.rect = {x, y, 500.f, 38.f};
    c.label = label;
    return c;
}
} // namespace

BasicSetupState::BasicSetupState(Game& g) : GameState(g) {
    const float lx = 110.f, rx = 670.f;
    fixedLength_ = makeStepper(lx, 170.f, "Sequence length", 1, 40, 1, 0, "");
    randomLength_ = makeCheck(lx, 214.f, "Random length range");
    minLength_ = makeStepper(lx, 254.f, "   Min length", 1, 40, 1, 0, "");
    maxLength_ = makeStepper(lx, 298.f, "   Max length", 1, 40, 1, 0, "");
    memTime_ = makeStepper(lx, 380.f, "Memorization time", 0.5, 30, 0.25, 2, "s");
    randomTime_ = makeCheck(lx, 424.f, "Random time range");
    minTime_ = makeStepper(lx, 464.f, "   Min time", 0.5, 30, 0.25, 2, "s");
    maxTime_ = makeStepper(lx, 508.f, "   Max time", 0.5, 30, 0.25, 2, "s");

    numbers_ = makeCheck(rx, 170.f, "Numbers  0-9");
    letters_ = makeCheck(rx, 210.f, "Letters  A-Z");
    specials_ = makeCheck(rx, 250.f, "Special characters  # % & ...");
    upper_ = makeCheck(rx, 290.f, "Uppercase letters");
    lower_ = makeCheck(rx, 330.f, "Lowercase letters");
    caseSensitive_ = makeCheck(rx, 370.f, "Case-sensitive answers");
    autoNext_ = makeCheck(rx, 450.f, "Automatically start next round");
    progressive_ = makeCheck(rx, 490.f, "Progressive difficulty");

    start_.rect = {670.f, 600.f, 500.f, 58.f};
    start_.label = "START";
    back_.rect = {110.f, 600.f, 200.f, 58.f};
    back_.label = "BACK";
    pullFromSettings();
}

void BasicSetupState::pullFromSettings() {
    auto& b = game_.save().data().basic;
    b.sanitize();
    fixedLength_.value = b.fixedLength;
    randomLength_.value = b.randomLength;
    minLength_.value = b.minLength;
    maxLength_.value = b.maxLength;
    memTime_.value = b.memorizeTime;
    randomTime_.value = b.randomTime;
    minTime_.value = b.minTime;
    maxTime_.value = b.maxTime;
    numbers_.value = b.numbers;
    letters_.value = b.letters;
    specials_.value = b.specials;
    upper_.value = b.uppercase;
    lower_.value = b.lowercase;
    caseSensitive_.value = b.caseSensitive;
    autoNext_.value = b.autoNext;
    progressive_.value = b.progressive;
    fixedLength_.enabled = !b.randomLength;
    minLength_.enabled = maxLength_.enabled = b.randomLength;
    memTime_.enabled = !b.randomTime;
    minTime_.enabled = maxTime_.enabled = b.randomTime;
    upper_.enabled = lower_.enabled = caseSensitive_.enabled = b.letters;
}

void BasicSetupState::pushToSettings() {
    auto& b = game_.save().data().basic;
    b.fixedLength = static_cast<int>(fixedLength_.value);
    b.randomLength = randomLength_.value;
    b.minLength = static_cast<int>(minLength_.value);
    b.maxLength = static_cast<int>(maxLength_.value);
    b.memorizeTime = memTime_.value;
    b.randomTime = randomTime_.value;
    b.minTime = minTime_.value;
    b.maxTime = maxTime_.value;
    b.numbers = numbers_.value;
    b.letters = letters_.value;
    b.specials = specials_.value;
    b.uppercase = upper_.value;
    b.lowercase = lower_.value;
    b.caseSensitive = caseSensitive_.value;
    b.autoNext = autoNext_.value;
    b.progressive = progressive_.value;
    b.sanitize();
}

void BasicSetupState::onExit() { game_.persist(); }
void BasicSetupState::onResume() { pullFromSettings(); }

void BasicSetupState::start() {
    pushToSettings();
    game_.persist();
    game_.audio().play(Sfx::Click);
    game_.states().push(std::make_unique<BasicPlayState>(game_));
}

void BasicSetupState::handleEvent(const SDL_Event& e) {
    if (e.type != SDL_EVENT_KEY_DOWN || e.key.repeat) return;
    if (e.key.key == SDLK_ESCAPE) game_.states().pop();
    if (e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER) start();
}

void BasicSetupState::update(double dt) {
    t_ += dt;
    auto& in = game_.input();
    bool changed = false;
    for (Stepper* s : {&fixedLength_, &minLength_, &maxLength_, &memTime_, &minTime_, &maxTime_})
        if (s->enabled && s->update(in)) changed = true;
    for (Checkbox* c : {&randomLength_, &randomTime_, &numbers_, &letters_, &specials_, &upper_, &lower_, &caseSensitive_,
                        &autoNext_, &progressive_})
        if (c->enabled && c->update(in)) changed = true;
    if (changed) {
        game_.audio().play(Sfx::Click, 0.6f);
        pushToSettings();
        pullFromSettings(); // reflect sanitising (e.g. min <= max)
    }
    if (start_.update(in, dt)) start();
    if (back_.update(in, dt)) {
        game_.audio().play(Sfx::Click);
        game_.states().pop();
    }
}

void BasicSetupState::render() {
    auto& ui = game_.ui();
    look::basicBackground(ui, t_);
    ui.text(Font::Heading, "BASIC MEMORY", 640.f, 50.f, palette::Text, Align::Center);
    ui.text(Font::Body, "A clean, classic memory test. Configure your round.", 640.f, 100.f, palette::TextDim, Align::Center);
    look::panel(ui, {90.f, 140.f, 540.f, 420.f});
    look::panel(ui, {650.f, 140.f, 540.f, 420.f});
    ui.text(Font::Small, "SEQUENCE", 118.f, 146.f, palette::TextFaint);
    ui.text(Font::Small, "TIMING", 118.f, 356.f, palette::TextFaint);
    ui.text(Font::Small, "CHARACTERS", 678.f, 146.f, palette::TextFaint);
    ui.text(Font::Small, "FLOW", 678.f, 426.f, palette::TextFaint);
    for (const Stepper* s : {&fixedLength_, &minLength_, &maxLength_, &memTime_, &minTime_, &maxTime_}) s->render(ui);
    for (const Checkbox* c : {&randomLength_, &randomTime_, &numbers_, &letters_, &specials_, &upper_, &lower_,
                              &caseSensitive_, &autoNext_, &progressive_})
        c->render(ui);
    start_.render(ui, Font::Heading);
    back_.render(ui);
}

} // namespace nm
