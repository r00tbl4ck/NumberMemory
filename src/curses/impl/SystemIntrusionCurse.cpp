#include "curses/Curses.h"
#include "gfx/UIManager.h"
#include <cmath>

namespace nm {

void SystemIntrusionCurse::onRoundStart(CurseContext& ctx) {
    armed_ = ctx.rng.chance(chance_);
    fired_ = false;
    triggerAt_ = ctx.rng.real(0.2, 0.65);
}

void SystemIntrusionCurse::update(CurseContext& ctx, double dt) {
    blink_ += dt;
    if (ctx.phase != RoundPhase::Memorize || !armed_ || fired_) return;
    if (ctx.memorizeFraction >= triggerAt_) {
        fired_ = true;
        ctx.requestHack = true; // the play state decides how to pause / push the hack
    }
}

void SystemIntrusionCurse::renderOverlay(UIManager& ui, const CurseContext& ctx) const {
    if (ctx.phase != RoundPhase::Memorize) return;
    const bool on = std::fmod(blink_, 1.0) < 0.5;
    ui.text(Font::Small, "FIREWALL: UNSTABLE", 1256.f, 690.f, (on ? palette::Red : palette::RedDark), Align::Right);
}

} // namespace nm
