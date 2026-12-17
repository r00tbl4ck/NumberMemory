#include "states/HackState.h"
#include "core/Game.h"
#include "states/Common.h"
#include "states/SchizoPlayState.h"
#include <cctype>
#include <cmath>
#include <cstdio>

namespace nm {

HackState::HackState(Game& g, SchizoPlayState& owner, std::string code, double timeLimit)
    : GameState(g), owner_(owner), event_(std::move(code), timeLimit) {}

void HackState::onEnter() {
    timer_ = &game_.timers().acquire(kTimerKey);
    timer_->start(event_.timeLimit());
    game_.audio().play(Sfx::HackAlarm);
    game_.audio().play(Sfx::Glitch);
}

void HackState::onExit() {
    game_.timers().release(kTimerKey);
    timer_ = nullptr;
}

void HackState::resolve(bool success) {
    if (resolved_) return;
    resolved_ = true;
    success_ = success;
    outroT_ = 0.9;
    game_.audio().play(success ? Sfx::HackSuccess : Sfx::GameOver, success ? 1.f : 0.6f);
}

void HackState::submit() {
    if (resolved_) return;
    if (event_.submit()) {
        resolve(true);
    } else {
        errorFlash_ = 0.4;
        game_.audio().play(Sfx::Wrong, 0.7f);
    }
}

void HackState::handleEvent(const SDL_Event& e) {
    if (resolved_) return;
    if (e.type == SDL_EVENT_TEXT_INPUT) {
        for (const char* p = e.text.text; *p; ++p) {
            const char c = static_cast<char>(std::toupper(static_cast<unsigned char>(*p)));
            if (std::isalnum(static_cast<unsigned char>(c)) && event_.input().size() < event_.code().size() + 4) {
                event_.input().push_back(c);
                game_.audio().play(Sfx::Key, 0.5f, 0.2f);
            }
        }
        return;
    }
    if (e.type != SDL_EVENT_KEY_DOWN) return;
    if (e.key.key == SDLK_BACKSPACE && !event_.input().empty()) event_.input().pop_back();
    if ((e.key.key == SDLK_RETURN || e.key.key == SDLK_KP_ENTER) && !e.key.repeat) submit();
}

void HackState::update(double dt) {
    t_ += dt;
    auto& fx = game_.postFx();
    if (resolved_) {
        outroT_ -= dt;
        fx.glitch = success_ ? 0.2f : 0.9f;
        if (outroT_ <= 0.0) owner_.onHackFinished(success_); // owner pops us and resumes its timer
        return;
    }
    if (errorFlash_ > 0.0) errorFlash_ -= dt;
    alarmT_ -= dt;
    if (alarmT_ <= 0.0) {
        alarmT_ = 1.1;
        game_.audio().play(Sfx::HackAlarm, 0.6f);
    }
    logT_ -= dt;
    if (logT_ <= 0.0) {
        logT_ = 0.07;
        char buf[64];
        std::snprintf(buf, sizeof buf, "0x%08X  %s  %04X", static_cast<unsigned>(game_.rng().range(0, 0x7fffffff)),
                      game_.rng().chance(0.3) ? "INJECT" : (game_.rng().chance(0.5) ? "READ  " : "WRITE "),
                      static_cast<unsigned>(game_.rng().range(0, 0xffff)));
        log_.emplace_back(buf);
        if (log_.size() > 22) log_.erase(log_.begin());
    }
    const float urgency = 1.f - static_cast<float>(timer_->fractionRemaining());
    fx.rgbSplit = 2.f + urgency * 6.f;
    fx.glitch = 0.15f + urgency * 0.4f + static_cast<float>(errorFlash_);
    fx.shake = errorFlash_ > 0.0 ? 6.f : urgency * 2.f;
    if (timer_->consumeExpiry()) resolve(false);
}

void HackState::render() {
    auto& ui = game_.ui();
    auto& rng = game_.rng();
    ui.fillRect({0, 0, kLogicalWidth, kLogicalHeight}, Color{10, 0, 2, 255});
    const float pulse = 0.5f + 0.5f * static_cast<float>(std::sin(t_ * 8.0));
    ui.gradientRect({0, 0, kLogicalWidth, kLogicalHeight}, Color{90, 0, 10, static_cast<Uint8>(60 + 50 * pulse)}, Color{0, 0, 0, 0});
    ui.noise(rng, 900, Color{255, 40, 60, 40});
    // Scrolling fake memory log.
    for (size_t i = 0; i < log_.size(); ++i)
        ui.text(Font::Small, log_[i], 30.f, 90.f + static_cast<float>(i) * 25.f, Color{255, 60, 70, static_cast<Uint8>(40 + i * 6)});

    look::glitchTitle(ui, rng, resolved_ ? (success_ ? "ACCESS RESTORED" : "SYSTEM BREACHED") : "SYSTEM INTRUSION",
                      {640.f, 110.f}, t_, 2.f);
    ui.text(Font::Body, "Enter the override code before the firewall collapses.", 640.f, 170.f, palette::Text, Align::Center);

    // Code cells.
    const auto& code = event_.code();
    const auto& in = event_.input();
    const float cw = 64.f, gap = 10.f;
    const float total = code.size() * cw + (code.size() - 1) * gap;
    const float x0 = 640.f - total * 0.5f;
    ui.text(Font::Small, "OVERRIDE CODE", 640.f, 232.f, palette::RedGlow, Align::Center);
    for (size_t i = 0; i < code.size(); ++i) {
        const SDL_FRect cell{x0 + i * (cw + gap), 260.f, cw, 80.f};
        ui.fillRect(cell, Color{30, 0, 6, 255});
        ui.rect(cell, palette::Red, 2.f);
        Vec2 c{cell.x + cw * 0.5f, cell.y + 40.f};
        if (rng.chance(0.03)) c.x += rng.realf(-5.f, 5.f);
        ui.textCentered(Font::MonoLarge, std::string(1, code[i]), c, palette::Text);
    }
    ui.text(Font::Small, "YOUR INPUT", 640.f, 362.f, palette::TextDim, Align::Center);
    const size_t n = std::max(code.size(), in.size());
    const float total2 = n * cw + (n - 1) * gap;
    const float x1 = 640.f - total2 * 0.5f;
    for (size_t i = 0; i < n; ++i) {
        const SDL_FRect cell{x1 + i * (cw + gap), 390.f, cw, 80.f};
        const bool has = i < in.size();
        const bool match = has && i < code.size() && in[i] == code[i];
        ui.fillRect(cell, Color{12, 4, 6, 255});
        ui.rect(cell, errorFlash_ > 0.0 ? palette::RedGlow : (has ? (match ? palette::Green : palette::Amber) : palette::Line), 2.f);
        if (has) ui.textCentered(Font::MonoLarge, std::string(1, in[i]), {cell.x + cw * 0.5f, cell.y + 40.f}, match ? palette::Green : palette::Amber);
        else if (i == in.size() && std::fmod(t_, 0.8) < 0.45) ui.fillRect({cell.x + 16.f, cell.y + 62.f, cw - 32.f, 4.f}, palette::Text);
    }

    // Firewall timer.
    const float frac = timer_ ? static_cast<float>(timer_->fractionRemaining()) : 0.f;
    look::progressBar(ui, {340.f, 510.f, 600.f, 14.f}, frac, frac < 0.3f ? palette::RedGlow : palette::Red);
    ui.text(Font::Heading, look::formatSeconds(timer_ ? timer_->remaining() : 0.0), 640.f, 532.f, palette::Text, Align::Center);
    if (event_.failedAttempts() > 0)
        ui.text(Font::Small, "REJECTED x" + std::to_string(event_.failedAttempts()), 960.f, 512.f, palette::RedGlow);

    // Hack status: the paused memorization timer.
    if (const Countdown* rt = owner_.timer()) {
        char buf[96];
        std::snprintf(buf, sizeof buf, "MEMORIZATION PAUSED  //  %.2fs PRESERVED", rt->remaining());
        ui.text(Font::Small, buf, 640.f, 600.f, palette::Cyan, Align::Center);
    }
    ui.text(Font::Small, "Success: -0.2s memorization on future rounds, reward earned.   Failure: -1 health.", 640.f, 640.f,
            palette::TextDim, Align::Center);
    ui.scanlines(0.25f);
    ui.vignette(1.f);
}

} // namespace nm
