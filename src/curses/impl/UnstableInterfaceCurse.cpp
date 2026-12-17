#include "curses/Curses.h"
#include "gfx/UIManager.h"
#include <cmath>
#include <numbers>

namespace nm {

namespace {
Vec2 rotate(Vec2 v, float a) {
    const float c = std::cos(a), s = std::sin(a);
    return {v.x * c - v.y * s, v.x * s + v.y * c};
}
} // namespace

void UnstableInterfaceCurse::activate(CurseContext& ctx) {
    hoverPause_ = std::make_unique<Countdown>(ctx.time);
    mouseWasInside_ = false;
    moving_ = ctx.phase == RoundPhase::Answer;
    kick(ctx, 1.f);
}

void UnstableInterfaceCurse::deactivate(CurseContext& ctx) {
    ctx.inputBox = ctx.inputBoxHome;
    hoverPause_.reset();
    moving_ = false;
}

void UnstableInterfaceCurse::kick(CurseContext& ctx, float strength) {
    const float ang = ctx.rng.realf(0.f, 2.f * std::numbers::pi_v<float>);
    const float speed = baseSpeed_ * speedMul_ * ctx.rng.realf(0.7f, 1.4f) * strength;
    vel_ = Vec2{std::cos(ang), std::sin(ang)} * speed;
}

void UnstableInterfaceCurse::onPhaseChanged(CurseContext& ctx, RoundPhase phase) {
    moving_ = phase == RoundPhase::Answer;
    if (phase == RoundPhase::Answer) {
        ctx.inputBox = ctx.inputBoxHome;
        mouseWasInside_ = pointInRect(ctx.mouse, ctx.inputBox);
        if (hoverPause_) hoverPause_->stop();
        kick(ctx, 1.f);
    } else if (phase == RoundPhase::Memorize || phase == RoundPhase::Intro) {
        ctx.inputBox = ctx.inputBoxHome;
    }
}

void UnstableInterfaceCurse::update(CurseContext& ctx, double dt) {
    if (shatterFx_ > 0.0) {
        shatterFx_ -= dt;
        ctx.distortion = std::max(ctx.distortion, 0.6f * static_cast<float>(shatterFx_ / 1.2));
        ctx.screenShake = std::max(ctx.screenShake, 8.f * static_cast<float>(shatterFx_ / 1.2));
    }
    if (!moving_ || !hoverPause_) return;

    // Mouse entry -> freeze for exactly one second (deadline-based). Staying
    // inside does not extend it; only a fresh entry re-triggers the pause.
    const bool inside = pointInRect(ctx.mouse, ctx.inputBox);
    if (inside && !mouseWasInside_) hoverPause_->start(1.0);
    mouseWasInside_ = inside;
    if (hoverPause_->isRunning()) {
        if (!hoverPause_->consumeExpiry()) return; // still frozen
        kick(ctx, 1.2f);                           // resume with a jolt
    }

    const float fdt = static_cast<float>(dt);
    turnTimer_ -= dt;
    if (turnTimer_ <= 0.0) {
        turnTimer_ = ctx.rng.real(0.2, 1.1) / aggression_;
        const float speed = std::clamp(vel_.length() * ctx.rng.realf(0.6f, 1.5f), baseSpeed_ * speedMul_ * 0.4f,
                                       baseSpeed_ * speedMul_ * 2.2f);
        vel_ = rotate(vel_.normalized(), ctx.rng.realf(-2.2f, 2.2f)) * speed;
    }
    nextBurst_ -= dt;
    if (nextBurst_ <= 0.0) {
        nextBurst_ = ctx.rng.real(0.8, 2.6) / aggression_;
        burstTimer_ = ctx.rng.real(0.15, 0.4);
    }
    float mul = 1.f;
    if (burstTimer_ > 0.0) {
        burstTimer_ -= dt;
        mul = 2.6f; // sudden acceleration
    }
    if (vel_.length() < baseSpeed_ * 0.3f) kick(ctx, 1.f);

    SDL_FRect& b = ctx.inputBox;
    b.x += vel_.x * fdt * mul;
    b.y += vel_.y * fdt * mul;
    const SDL_FRect& r = ctx.bounds;
    if (b.x < r.x) { b.x = r.x; vel_.x = std::abs(vel_.x); }
    if (b.x + b.w > r.x + r.w) { b.x = r.x + r.w - b.w; vel_.x = -std::abs(vel_.x); }
    if (b.y < r.y + 60.f) { b.y = r.y + 60.f; vel_.y = std::abs(vel_.y); } // keep clear of the top HUD bar
    if (b.y + b.h > r.y + r.h) { b.y = r.y + r.h - b.h; vel_.y = -std::abs(vel_.y); }
}

void UnstableInterfaceCurse::onDamage(CurseContext& ctx) {
    ++damage_;
    speedMul_ = std::min(3.5f, speedMul_ + 0.35f);
    aggression_ = std::min(4.f, aggression_ + 0.5f);
    shatterFx_ = 1.2;
    // Cracks radiating from a random impact point inside the box.
    const Vec2 hit{ctx.rng.realf(0.2f, 0.8f), ctx.rng.realf(0.2f, 0.8f)};
    const int arms = 5 + damage_ * 2;
    for (int i = 0; i < arms; ++i) {
        const float ang = ctx.rng.realf(0.f, 2.f * std::numbers::pi_v<float>);
        const float len = ctx.rng.realf(0.15f, 0.7f);
        cracks_.emplace_back(hit, hit + Vec2{std::cos(ang) * len, std::sin(ang) * len * 2.5f});
    }
    if (hoverPause_) hoverPause_->stop();
    kick(ctx, 1.6f);
}

void UnstableInterfaceCurse::renderOverlay(UIManager& ui, const CurseContext& ctx) const {
    if (ctx.phase != RoundPhase::Answer && ctx.phase != RoundPhase::Feedback) return;
    const SDL_FRect& b = ctx.inputBox;
    // Damage: shattered glass over the box.
    for (const auto& [a, e] : cracks_) {
        Vec2 p0{b.x + std::clamp(a.x, 0.f, 1.f) * b.w, b.y + std::clamp(a.y, 0.f, 1.f) * b.h};
        Vec2 p1{b.x + std::clamp(e.x, 0.f, 1.f) * b.w, b.y + std::clamp(e.y, 0.f, 1.f) * b.h};
        ui.line(p0, p1, Color{230, 240, 255, 170}, 1.5f);
    }
    if (damage_ > 0) {
        // Chromatic ghost outlines that grow with damage.
        const float off = 2.f + damage_ * 1.5f;
        ui.rect({b.x - off, b.y + off * 0.5f, b.w, b.h}, Color{255, 30, 60, 110}, 2.f);
        ui.rect({b.x + off, b.y - off * 0.5f, b.w, b.h}, Color{40, 240, 255, 90}, 2.f);
    }
    if (hoverPause_ && hoverPause_->isRunning()) {
        const float frac = static_cast<float>(hoverPause_->fractionRemaining());
        ui.fillRect({b.x, b.y - 6.f, b.w * frac, 3.f}, palette::Cyan);
        ui.text(Font::Small, "LOCKED", b.x, b.y - 26.f, palette::Cyan);
    }
}

} // namespace nm
