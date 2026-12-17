#include "curses/Curses.h"
#include "gfx/UIManager.h"
#include <cmath>

namespace nm {

void PhantomEchoCurse::onRoundStart(CurseContext& ctx) {
    if (!ctx.previousSequence.empty()) {
        echo_ = ctx.previousSequence;
    } else {
        // No previous sequence yet: haunt with a plausible decoy.
        SequenceSpec spec;
        spec.length = std::max(3, static_cast<int>(ctx.sequence.size()));
        echo_ = SequenceGenerator::generate(spec, ctx.rng);
    }
    drift_ = {ctx.rng.realf(-40.f, 40.f), ctx.rng.realf(50.f, 80.f) * static_cast<float>(ctx.rng.sign())};
}

void PhantomEchoCurse::update(CurseContext&, double dt) { t_ += dt; }

void PhantomEchoCurse::renderUnderlay(UIManager& ui, const CurseContext& ctx) const {
    if (echo_.empty()) return;
    const float pulse = 0.5f + 0.5f * static_cast<float>(std::sin(t_ * 3.1));
    if (ctx.phase == RoundPhase::Memorize || ctx.phase == RoundPhase::Intro) {
        const Vec2 c{640.f + drift_.x + static_cast<float>(std::sin(t_ * 1.7)) * 12.f,
                     300.f + drift_.y + static_cast<float>(std::cos(t_ * 1.3)) * 6.f};
        ui.textCentered(Font::MonoHuge, echo_, c, palette::Text.withAlphaF(0.07f + 0.08f * pulse));
        ui.textCentered(Font::MonoHuge, echo_, {c.x + 3.f, c.y}, palette::Red.withAlphaF(0.05f * pulse));
    } else if (ctx.phase == RoundPhase::Answer) {
        const SDL_FRect& b = ctx.inputBox;
        ui.textCentered(Font::MonoLarge, echo_,
                        {b.x + b.w * 0.5f + static_cast<float>(std::sin(t_ * 2.0)) * 20.f, b.y - 50.f},
                        palette::Text.withAlphaF(0.06f + 0.07f * pulse));
    }
}

} // namespace nm
