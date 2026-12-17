#include "states/BasicPlayState.h"
#include "core/Game.h"
#include "states/Common.h"
#include "states/MainMenuState.h"
#include "states/PauseState.h"
#include <cmath>

namespace nm {

BasicPlayState::BasicPlayState(Game& g)
    : GameState(g), session_(g.save().data().basic, g.config().basic, g.rng()) {
    submitBtn_.rect = {0, 0, 120.f, 54.f};
    submitBtn_.label = "ENTER";
    nextBtn_.rect = {540.f, 560.f, 200.f, 54.f};
    nextBtn_.label = "NEXT";
    pauseBtn_.rect = {1150.f, 14.f, 110.f, 38.f};
    pauseBtn_.label = "PAUSE";
}

void BasicPlayState::onEnter() {
    timer_ = &game_.timers().acquire(kTimerKey);
    timer_->stop();
    game_.audio().setAmbience(false);
    auto& st = game_.save().data().basicStats;
    ++st.gamesPlayed;
    game_.persist();
    nextRound();
}

void BasicPlayState::onExit() {
    game_.timers().release(kTimerKey); // no stale countdown survives leaving the mode
    timer_ = nullptr;
    game_.persist();
}

void BasicPlayState::onPause() {
    if (timer_) timer_->pause();
}
void BasicPlayState::onResume() {
    if (timer_) timer_->resume();
}

void BasicPlayState::restart() {
    session_.reset();
    nextRound();
}

void BasicPlayState::nextRound() {
    session_.beginRound();
    answer_.clear();
    phase_ = Phase::Memorize;
    phaseT_ = 0.0;
    lastTickSecond_ = -1;
    timer_->start(session_.memorizeTime());
}

void BasicPlayState::toAnswer() {
    timer_->stop();
    phase_ = Phase::Answer;
    phaseT_ = 0.0;
    answer_.clear();
}

void BasicPlayState::submit() {
    if (phase_ != Phase::Answer) return;
    result_ = session_.submit(answer_.text());
    auto& st = game_.save().data().basicStats;
    ++st.roundsPlayed;
    if (result_.correct) {
        ++st.correctAnswers;
        st.longestSequence = std::max(st.longestSequence, static_cast<int>(result_.expected.size()));
        game_.audio().play(Sfx::Correct);
    } else {
        game_.audio().play(Sfx::Wrong);
    }
    st.bestStreak = std::max(st.bestStreak, session_.bestStreak());
    game_.persist();
    phase_ = Phase::Result;
    phaseT_ = 0.0;
    if (session_.settings().autoNext) timer_->start(result_.correct ? 1.3 : 2.4);
    else timer_->stop();
}

void BasicPlayState::openPause() {
    game_.audio().play(Sfx::Click);
    auto& sm = game_.states();
    std::vector<PauseState::Option> opts{
        {"RESUME", [&sm] { sm.pop(); }},
        {"RESTART", [this, &sm] { sm.pop(); restart(); }},
        {"SETUP", [&sm] { sm.pop(); sm.pop(); }},
        {"MAIN MENU", [this, &sm] { sm.replaceAll(std::make_unique<MainMenuState>(game_)); }, true},
    };
    sm.push(std::make_unique<PauseState>(game_, "PAUSED", false, std::move(opts)));
}

void BasicPlayState::handleEvent(const SDL_Event& e) {
    if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
        openPause();
        return;
    }
    if (e.type == SDL_EVENT_TEXT_INPUT && phase_ == Phase::Answer) {
        for (const char* p = e.text.text; *p; ++p) {
            if (answer_.insert(*p)) game_.audio().play(Sfx::Key, 0.5f, 0.08f);
        }
        return;
    }
    if (e.type != SDL_EVENT_KEY_DOWN) return;
    switch (e.key.key) {
    case SDLK_ESCAPE:
        if (!e.key.repeat) openPause();
        break;
    case SDLK_BACKSPACE:
        if (phase_ == Phase::Answer && answer_.backspace()) game_.audio().play(Sfx::Key, 0.3f);
        break;
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
        if (e.key.repeat) break;
        if (phase_ == Phase::Answer) submit();
        else if (phase_ == Phase::Result) nextRound();
        else if (phase_ == Phase::Memorize && phaseT_ > 0.3) toAnswer(); // ready early
        break;
    default: break;
    }
}

void BasicPlayState::update(double dt) {
    t_ += dt;
    phaseT_ += dt;
    auto& in = game_.input();
    if (pauseBtn_.update(in, dt)) {
        openPause();
        return;
    }
    switch (phase_) {
    case Phase::Memorize: {
        const int sec = static_cast<int>(std::ceil(timer_->remaining()));
        if (sec != lastTickSecond_ && sec <= 3 && sec > 0) game_.audio().play(Sfx::Tick, 0.5f);
        lastTickSecond_ = sec;
        if (timer_->consumeExpiry()) toAnswer();
        break;
    }
    case Phase::Answer: {
        const SDL_FRect box{340.f, 380.f, 600.f, 84.f};
        submitBtn_.rect = {box.x + box.w - 132.f, box.y + 15.f, 120.f, 54.f};
        if (submitBtn_.update(in, dt)) submit();
        break;
    }
    case Phase::Result:
        if (timer_->consumeExpiry()) nextRound();
        else if (!session_.settings().autoNext && nextBtn_.update(in, dt)) nextRound();
        break;
    }
}

void BasicPlayState::render() {
    auto& ui = game_.ui();
    look::basicBackground(ui, t_);
    // Top bar.
    ui.fillRect({0, 0, kLogicalWidth, 64.f}, Color{12, 12, 15, 230});
    ui.fillRect({0, 64.f, kLogicalWidth, 1.f}, palette::Line);
    ui.text(Font::BodyBold, "BASIC MEMORY", 24.f, 20.f, palette::Text);
    ui.text(Font::Body, "ROUND " + std::to_string(session_.round()), 260.f, 20.f, palette::TextDim);
    ui.text(Font::Body, "STREAK " + std::to_string(session_.streak()), 420.f, 20.f, palette::Text);
    ui.text(Font::Body, "BEST " + std::to_string(std::max(session_.bestStreak(), game_.save().data().basicStats.bestStreak)), 580.f, 20.f,
            palette::TextDim);
    ui.text(Font::Body, "LENGTH " + std::to_string(session_.currentLength()), 740.f, 20.f, palette::TextDim);
    pauseBtn_.render(ui, Font::Small);

    switch (phase_) {
    case Phase::Memorize: {
        const auto& seq = session_.sequence();
        const float appear = std::min(1.f, static_cast<float>(phaseT_ * 5.0));
        const Font f = look::fitMono(ui, seq, 1150.f);
        ui.text(Font::Small, "MEMORIZE", 640.f, 220.f, palette::TextDim, Align::Center);
        ui.textCentered(f, seq, {640.f, 330.f}, palette::Text.withAlphaF(appear), 0.0, SDL_FLIP_NONE, 0.9f + 0.1f * appear);
        const float frac = static_cast<float>(timer_->fractionRemaining());
        look::progressBar(ui, {340.f, 450.f, 600.f, 6.f}, frac, frac < 0.25f ? palette::Amber : palette::Text);
        ui.text(Font::BodyBold, look::formatSeconds(timer_->remaining()), 640.f, 470.f, palette::Text, Align::Center);
        ui.text(Font::Small, "Press ENTER when ready", 640.f, 620.f, palette::TextFaint, Align::Center);
        break;
    }
    case Phase::Answer: {
        const SDL_FRect box{340.f, 380.f, 600.f, 84.f};
        ui.text(Font::Heading, "WHAT WAS THE SEQUENCE?", 640.f, 250.f, palette::Text, Align::Center);
        std::string hint = std::to_string(session_.currentLength()) + " characters";
        if (session_.settings().caseSensitive && session_.settings().letters) hint += "  -  case-sensitive";
        ui.text(Font::Small, hint, 640.f, 310.f, palette::TextDim, Align::Center);
        look::answerBox(ui, box, answer_.displayText(), t_, true, false);
        submitBtn_.render(ui);
        break;
    }
    case Phase::Result: {
        const bool ok = result_.correct;
        const float pop = 1.f + 0.15f * std::max(0.f, 1.f - static_cast<float>(phaseT_ * 4.0));
        ui.textCentered(Font::Title, ok ? "CORRECT" : "WRONG", {640.f, 210.f}, ok ? palette::Green : palette::Red, 0.0,
                        SDL_FLIP_NONE, pop);
        if (ok && result_.newBestStreak) ui.text(Font::BodyBold, "NEW BEST STREAK", 640.f, 270.f, palette::Amber, Align::Center);
        look::comparison(ui, result_.expected, result_.given, 640.f, 330.f);
        if (session_.settings().autoNext)
            look::progressBar(ui, {540.f, 580.f, 200.f, 3.f}, static_cast<float>(timer_->fractionRemaining()), palette::TextDim);
        else
            nextBtn_.render(ui);
        break;
    }
    }
}

} // namespace nm
