#include "states/SchizoPlayState.h"
#include "core/Game.h"
#include "curses/CurseRegistry.h"
#include "states/Common.h"
#include "states/GameOverState.h"
#include "states/HackState.h"
#include "states/MainMenuState.h"
#include "states/PauseState.h"
#include "states/RewardSelectionState.h"
#include <cmath>
#include <cstdio>

namespace nm {

namespace {
constexpr float kCenterX = 515.f; // gameplay column (right side holds the curse panel)
}

SchizoPlayState::SchizoPlayState(Game& g, std::vector<CurseId> manualCurses, bool hardcore)
    : GameState(g), session_(g.config(), g.rng(), g.time()), manualCurses_(std::move(manualCurses)),
      hardcoreStart_(hardcore) {
    auto& ctx = session_.context();
    ctx.inputBoxHome = {kCenterX - 230.f, 420.f, 460.f, 80.f};
    ctx.inputBox = ctx.inputBoxHome;
    submitBtn_.label = "ENTER";
    submitBtn_.danger = true;
    pauseBtn_.rect = {1150.f, 14.f, 110.f, 38.f};
    pauseBtn_.label = "PAUSE";
}

void SchizoPlayState::onEnter() {
    timer_ = &game_.timers().acquire(kTimerKey);
    timer_->stop();
    session_.startRun(manualCurses_, hardcoreStart_);
    auto& st = game_.save().data().schizoStats;
    ++st.runs;
    if (session_.hardcore()) ++st.hardcoreRuns;
    game_.persist();
    game_.audio().setAmbience(true, 1.f);
    startRound();
}

void SchizoPlayState::onExit() {
    finalizeRun();
    session_.endRun(); // every curse gets its cleanup
    game_.timers().release(kTimerKey);
    timer_ = nullptr;
    game_.audio().setAmbience(false);
}

void SchizoPlayState::onPause() {
    if (timer_) timer_->pause();
}

void SchizoPlayState::onResume() {
    if (timer_) timer_->resume();
    hackActive_ = false;
}

void SchizoPlayState::finalizeRun() {
    if (finalized_) return;
    finalized_ = true;
    auto& st = game_.save().data().schizoStats;
    st.highestLevel = std::max(st.highestLevel, session_.level());
    if (session_.hardcore()) st.hardcoreHighestLevel = std::max(st.hardcoreHighestLevel, session_.level());
    st.bestStreak = std::max(st.bestStreak, session_.bestStreak());
    game_.persist();
}

void SchizoPlayState::setPhase(RoundPhase p) {
    phase_ = p;
    phaseT_ = 0.0;
    auto& ctx = session_.context();
    ctx.phase = p;
    session_.curses().onPhaseChanged(ctx, p);
}

void SchizoPlayState::startRound() {
    session_.beginRound();
    auto& st = game_.save().data().schizoStats;
    st.highestLevel = std::max(st.highestLevel, session_.level());
    if (session_.hardcore()) st.hardcoreHighestLevel = std::max(st.hardcoreHighestLevel, session_.level());
    lastTickSecond_ = -1;
    setPhase(RoundPhase::Intro);
    timer_->start(session_.level() == 1 ? 1.4 : 0.9);
}

void SchizoPlayState::addBanner(std::string title, std::string sub, Color c, double life) {
    banners_.push_back({std::move(title), std::move(sub), c, life, life});
}

void SchizoPlayState::applyDamageFx() {
    damageFx_ = 1.0;
    game_.audio().play(Sfx::HealthLoss);
    auto& st = game_.save().data().schizoStats;
    ++st.healthLost;
}

void SchizoPlayState::submit() {
    if (phase_ != RoundPhase::Answer) return;
    result_ = session_.submit(session_.answer().text());
    auto& st = game_.save().data().schizoStats;
    double feedback = 1.5;
    if (result_.correct) {
        ++st.totalSuccessfulLevels;
        st.highestLevel = std::max(st.highestLevel, session_.level());
        if (session_.hardcore()) st.hardcoreHighestLevel = std::max(st.hardcoreHighestLevel, session_.level());
        st.bestStreak = std::max(st.bestStreak, session_.bestStreak());
        game_.audio().play(Sfx::Correct);
        game_.audio().play(Sfx::LevelUp, 0.5f);
        if (result_.lengthIncreased)
            addBanner("SEQUENCE GROWS", "Base length is now " + std::to_string(session_.baseLength()), palette::Amber, 2.5);
        for (CurseId id : result_.expiredCurses)
            addBanner("CURSE LIFTED", std::string(curseInfo(id).name), palette::Green, 2.2);
        if (result_.unlockedCurse) {
            const auto& info = curseInfo(*result_.unlockedCurse);
            addBanner(result_.unlockedPermanent ? "PERMANENT CURSE" : "NEW CURSE", std::string(info.name) + "  -  " + std::string(info.description),
                      palette::Red, 3.2);
            game_.audio().play(Sfx::CurseUnlock);
            game_.postFx().glitch = 1.f;
            feedback += 1.4;
        }
    } else {
        game_.audio().play(Sfx::Wrong);
        applyDamageFx();
        feedback = result_.gameOver ? 2.0 : 2.4;
    }
    game_.persist();
    setPhase(RoundPhase::Feedback);
    timer_->start(feedback);
}

void SchizoPlayState::triggerHack() {
    if (phase_ != RoundPhase::Memorize || hackActive_) return;
    // Pause immediately and remember the exact remaining time.
    timer_->pause();
    remainingAtHack_ = timer_->remaining();
    hackActive_ = true;
    const int len = session_.progression().hackCodeLength(session_.level());
    auto code = HackEvent::generateCode(game_.rng(), len);
    const double limit = session_.progression().hackTimeLimit(len);
    game_.states().push(std::make_unique<HackState>(game_, *this, std::move(code), limit));
}

void SchizoPlayState::onHackFinished(bool success) {
    auto& sm = game_.states();
    const HackResolution r = session_.resolveHack(success);
    auto& st = game_.save().data().schizoStats;
    if (success) {
        ++st.hacksDefended;
        ++st.rewardsEarned;
        char buf[96];
        std::snprintf(buf, sizeof buf, "Future memorization -%.1fs   //   reward earned (locked)", session_.hackTimePenalty());
        addBanner("INTRUSION REPELLED", buf, palette::Cyan, 2.6);
    } else {
        ++st.hacksFailed;
        applyDamageFx();
        addBanner("SYSTEM BREACHED", "-1 HEALTH", palette::Red, 2.4);
    }
    game_.persist();
    sm.pop(); // remove the hack screen -> onResume restores the exact remaining time
    if (r.gameOver) {
        goGameOver();
    } else if (r.rewardEarned && session_.rewards().selectionAvailable()) {
        sm.push(std::make_unique<RewardSelectionState>(game_, session_.rewards()));
    }
}

void SchizoPlayState::goGameOver() {
    finalizeRun();
    GameOverSummary s;
    s.level = session_.level();
    s.successes = session_.successes();
    s.bestStreak = session_.bestStreak();
    s.hacksDefended = session_.hackDefenses();
    s.hardcore = session_.hardcore();
    s.manualCurses = manualCurses_;
    s.record = session_.hardcore() ? game_.save().data().schizoStats.hardcoreHighestLevel
                                   : game_.save().data().schizoStats.highestLevel;
    for (const auto& a : session_.curses().active()) s.activeAtDeath.push_back(a.curse->id());
    game_.states().replaceTop(std::make_unique<GameOverState>(game_, s));
}

void SchizoPlayState::openPause() {
    if (hackActive_) return;
    game_.audio().play(Sfx::Click);
    auto& sm = game_.states();
    std::vector<PauseState::Option> opts{
        {"RESUME", [&sm] { sm.pop(); }},
        {"RESTART RUN", [this, &sm] {
             sm.pop();
             sm.replaceTop(std::make_unique<SchizoPlayState>(game_, manualCurses_, hardcoreStart_));
         }},
        {"CURSE SELECT", [&sm] { sm.pop(); sm.pop(); }},
        {"ABANDON TO MENU", [this, &sm] { sm.replaceAll(std::make_unique<MainMenuState>(game_)); }, true},
    };
    sm.push(std::make_unique<PauseState>(game_, "SIGNAL SUSPENDED", true, std::move(opts)));
}

void SchizoPlayState::handleEvent(const SDL_Event& e) {
    if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
        openPause();
        return;
    }
    if (e.type == SDL_EVENT_TEXT_INPUT && phase_ == RoundPhase::Answer) {
        for (const char* p = e.text.text; *p; ++p) {
            const size_t before = session_.answer().size();
            session_.typeChar(*p);
            if (session_.answer().size() != before) game_.audio().play(Sfx::Key, 0.5f, 0.15f);
        }
        return;
    }
    if (e.type != SDL_EVENT_KEY_DOWN) return;
    switch (e.key.key) {
    case SDLK_ESCAPE:
        if (!e.key.repeat) openPause();
        break;
    case SDLK_BACKSPACE:
        if (phase_ == RoundPhase::Answer) {
            const size_t before = session_.answer().size();
            session_.typeBackspace();
            if (session_.answer().size() == before && session_.curses().blocksBackspace()) game_.audio().play(Sfx::Glitch, 0.4f);
        }
        break;
    case SDLK_RETURN:
    case SDLK_KP_ENTER:
        if (!e.key.repeat && phase_ == RoundPhase::Answer) submit();
        break;
    default: break;
    }
}

void SchizoPlayState::update(double dt) {
    t_ += dt;
    phaseT_ += dt;
    auto& ctx = session_.context();
    auto& in = game_.input();

    // 1. Curses run first; they can only write to the context.
    ctx.resetFrameOutputs();
    ctx.mouse = in.mouse();
    ctx.memorizeFraction = phase_ == RoundPhase::Memorize ? 1.0 - timer_->fractionRemaining() : 0.0;
    session_.curses().update(ctx, dt);
    session_.answer().setMasked(session_.curses().masksInput());
    session_.answer().setBackspaceAllowed(!session_.curses().blocksBackspace());

    // 2. Post-processing derived from curses, damage and general instability.
    auto& fx = game_.postFx();
    const float chaos = std::min(1.f, 0.15f + session_.curses().count() * 0.06f + session_.level() * 0.004f);
    fx.rgbSplit = std::max(fx.rgbSplit, 1.f + chaos * 2.f + ctx.distortion * 6.f);
    fx.glitch = std::max(fx.glitch, ctx.distortion + (game_.rng().chance(0.01 * chaos) ? 0.5f : 0.f));
    fx.shake = std::max(fx.shake, ctx.screenShake);
    if (damageFx_ > 0.0) {
        damageFx_ = std::max(0.0, damageFx_ - dt * 1.5);
        fx.redFlash = static_cast<float>(damageFx_) * 0.8f;
        fx.shake = std::max(fx.shake, static_cast<float>(damageFx_) * 14.f);
        fx.glitch = std::max(fx.glitch, static_cast<float>(damageFx_));
    }
    for (auto& b : banners_) b.life -= dt;
    std::erase_if(banners_, [](const Banner& b) { return b.life <= 0.0; });

    if (pauseBtn_.update(in, dt)) {
        openPause();
        return;
    }

    // 3. Hack requests are handled here, never inside a curse.
    if (ctx.requestHack) {
        ctx.requestHack = false;
        if (phase_ == RoundPhase::Memorize) {
            triggerHack();
            return;
        }
    }

    // 4. Phase logic driven by the single deadline-based countdown.
    switch (phase_) {
    case RoundPhase::Intro:
        if (timer_->consumeExpiry()) {
            setPhase(RoundPhase::Memorize);
            timer_->start(session_.memorizeTime());
        }
        break;
    case RoundPhase::Memorize: {
        const int sec = static_cast<int>(std::ceil(timer_->remaining()));
        if (sec != lastTickSecond_ && sec <= 3 && sec > 0) game_.audio().play(sec == 1 ? Sfx::TickFinal : Sfx::Tick, 0.45f);
        lastTickSecond_ = sec;
        if (timer_->consumeExpiry()) {
            timer_->stop();
            session_.answer().clear();
            boxFocused_ = true;
            setPhase(RoundPhase::Answer);
        }
        break;
    }
    case RoundPhase::Answer: {
        const SDL_FRect& b = ctx.inputBox;
        submitBtn_.rect = {b.x + b.w - 112.f, b.y + 12.f, 100.f, b.h - 24.f};
        if (in.mousePressed()) boxFocused_ = pointInRect(in.mouse(), b) || boxFocused_;
        if (submitBtn_.update(in, dt)) submit();
        break;
    }
    case RoundPhase::Feedback:
        if (timer_->consumeExpiry()) {
            if (session_.gameOver()) goGameOver();
            else startRound();
        }
        break;
    }
}

void SchizoPlayState::renderHud() {
    auto& ui = game_.ui();
    ui.fillRect({0, 0, kLogicalWidth, 64.f}, Color{8, 4, 6, 235});
    ui.fillRect({0, 64.f, kLogicalWidth, 1.f}, palette::RedDark);
    look::glitchTitle(ui, game_.rng(), "SCHIZOMEM", {92.f, 32.f}, t_, 0.6f, Font::BodyBold);
    ui.text(Font::BodyBold, "LEVEL " + std::to_string(session_.level()), 190.f, 20.f, palette::Text);
    look::hearts(ui, {335.f, 33.f}, session_.health(), session_.maxHealth(), t_);
    const float hx = 335.f + session_.maxHealth() * 34.f + 10.f;
    if (session_.hardcore()) ui.text(Font::Small, "HARDCORE", hx, 23.f, palette::Red);
    ui.text(Font::Body, "STREAK " + std::to_string(session_.streak()), 560.f, 20.f, palette::Text);
    char buf[64];
    std::snprintf(buf, sizeof buf, "MEM %.2fs", session_.memorizeTime());
    ui.text(Font::Body, buf, 700.f, 20.f, palette::TextDim);
    std::snprintf(buf, sizeof buf, "FIREWALL %d  (-%.1fs)", session_.hackDefenses(), session_.hackTimePenalty());
    ui.text(Font::Small, buf, 860.f, 23.f, session_.hackDefenses() ? palette::Cyan : palette::TextFaint);
    pauseBtn_.render(ui, Font::Small);
}

void SchizoPlayState::renderCursePanel() {
    auto& ui = game_.ui();
    const auto& active = session_.curses().active();
    const float rowH = 27.f;
    const SDL_FRect panel{1030.f, 80.f, 236.f, 40.f + rowH * std::max<size_t>(1, active.size())};
    look::panel(ui, panel, true);
    ui.text(Font::Small, "ACTIVE CURSES  " + std::to_string(active.size()), panel.x + 12.f, panel.y + 9.f, palette::Red);
    float y = panel.y + 36.f;
    if (active.empty()) ui.text(Font::Small, "none... yet", panel.x + 12.f, y, palette::TextFaint);
    for (const auto& a : active) {
        const auto& info = curseInfo(a.curse->id());
        ui.text(Font::Small, std::string(info.name), panel.x + 12.f, y, palette::Text);
        std::string tag = a.source == CurseSource::Manual ? "MANUAL" : (a.permanent ? "PERM" : std::to_string(a.remainingLevels) + " LV");
        ui.text(Font::Small, tag, panel.x + panel.w - 10.f, y, a.permanent ? palette::Red : palette::TextDim, Align::Right);
        y += rowH;
    }
    if (session_.rewards().pending() > 0) {
        ui.text(Font::Small, "REWARDS BANKED " + std::to_string(session_.rewards().pending()), panel.x + 12.f, y + 8.f, palette::Cyan);
    }
}

void SchizoPlayState::render() {
    auto& ui = game_.ui();
    auto& ctx = session_.context();
    const float intensity = std::min(1.f, 0.35f + session_.curses().count() * 0.07f);
    look::schizoBackground(ui, game_.rng(), t_, intensity);
    session_.curses().renderUnderlay(ui, ctx);

    switch (phase_) {
    case RoundPhase::Intro: {
        const float a = std::min(1.f, static_cast<float>(phaseT_ * 4.0));
        look::glitchTitle(ui, game_.rng(), "LEVEL " + std::to_string(session_.level()), {kCenterX, 280.f}, t_, 1.5f);
        ui.text(Font::Body, std::to_string(session_.sequence().size()) + " characters incoming", kCenterX, 360.f,
                palette::TextDim.withAlphaF(a), Align::Center);
        break;
    }
    case RoundPhase::Memorize: {
        const auto& seq = session_.sequence();
        const auto& style = ctx.sequenceStyle;
        const Font f = look::fitMono(ui, seq, 900.f);
        Vec2 c{kCenterX, 300.f};
        if (game_.rng().chance(0.05)) c.x += game_.rng().realf(-6.f, 6.f);
        ui.text(Font::Small, "MEMORIZE", kCenterX, 190.f, palette::Red, Align::Center);
        ui.textCentered(f, seq, {c.x + 3.f, c.y}, palette::Red.withAlpha(90), style.angle, style.flip);
        ui.textCentered(f, seq, c, palette::Text, style.angle, style.flip);
        const float frac = static_cast<float>(timer_->fractionRemaining());
        look::progressBar(ui, {kCenterX - 300.f, 420.f, 600.f, 6.f}, frac, frac < 0.3f ? palette::Red : palette::Text);
        ui.text(Font::Heading, look::formatSeconds(timer_->remaining()), kCenterX, 440.f, frac < 0.3f ? palette::Red : palette::Text,
                Align::Center);
        break;
    }
    case RoundPhase::Answer:
    case RoundPhase::Feedback: {
        const SDL_FRect& b = ctx.inputBox;
        if (phase_ == RoundPhase::Answer) {
            ui.text(Font::Heading, "INPUT SEQUENCE", kCenterX, 170.f, palette::Text, Align::Center);
            ui.text(Font::Small, std::to_string(session_.expectedAnswer().size()) + " characters" +
                                     (session_.caseSensitive() ? "  //  case-sensitive" : ""),
                    kCenterX, 222.f, palette::TextDim, Align::Center);
        } else {
            const bool ok = result_.correct;
            ui.textCentered(Font::Title, ok ? "CORRECT" : (session_.gameOver() ? "TERMINATED" : "WRONG"), {kCenterX, 150.f},
                            ok ? palette::Green : palette::Red);
            look::comparison(ui, result_.expected, result_.given, kCenterX, 240.f, true);
            if (session_.curses().reversesAnswer())
                ui.text(Font::Small, "(expected answer is reversed)", kCenterX, 212.f, palette::Amber, Align::Center);
        }
        look::answerBox(ui, b, session_.answer().displayText(), t_, boxFocused_ && phase_ == RoundPhase::Answer, true);
        if (phase_ == RoundPhase::Answer) submitBtn_.render(ui, Font::Small);
        break;
    }
    }

    session_.curses().renderOverlay(ui, ctx);
    renderHud();
    renderCursePanel();

    // Banners (newest at top).
    float by = 560.f;
    for (auto it = banners_.rbegin(); it != banners_.rend(); ++it) {
        const float a = static_cast<float>(std::min(1.0, it->life / 0.4) * std::min(1.0, (it->maxLife - it->life) / 0.15 + 0.2));
        const SDL_FRect r{kCenterX - 330.f, by, 660.f, 62.f};
        ui.fillRect(r, Color{10, 4, 6, static_cast<Uint8>(220 * a)});
        ui.rect(r, it->color.withAlphaF(a), 2.f);
        ui.text(Font::BodyBold, it->title, kCenterX, by + 6.f, it->color.withAlphaF(a), Align::Center);
        ui.text(Font::Small, it->subtitle, kCenterX, by + 36.f, palette::Text.withAlphaF(a), Align::Center);
        by -= 70.f;
    }
}

} // namespace nm
