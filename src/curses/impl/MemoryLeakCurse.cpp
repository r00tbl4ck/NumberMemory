#include "curses/Curses.h"
#include "gfx/UIManager.h"
#include <vector>

namespace nm {

void MemoryLeakCurse::onPhaseChanged(CurseContext& ctx, RoundPhase phase) {
    if (phase == RoundPhase::Answer) nextLeakIn_ = ctx.rng.real(1.4, 3.0);
}

void MemoryLeakCurse::update(CurseContext& ctx, double dt) {
    if (flash_ > 0.0) flash_ -= dt;
    if (ctx.phase != RoundPhase::Answer || !ctx.answer) return;
    nextLeakIn_ -= dt;
    if (nextLeakIn_ > 0.0) return;
    nextLeakIn_ = ctx.rng.real(1.2, 3.2);
    AnswerField& a = *ctx.answer;
    if (a.empty()) return;
    // Prefer corrupting a still-visible character; erase when all are hidden.
    std::vector<size_t> visible;
    for (size_t i = 0; i < a.size(); ++i)
        if (!a.isHidden(i)) visible.push_back(i);
    if (visible.empty() || ctx.rng.chance(0.4)) {
        a.eraseAt(static_cast<size_t>(ctx.rng.range(0, static_cast<int>(a.size()) - 1)));
        lastWasErase_ = true;
    } else {
        a.hideAt(ctx.rng.pick(visible));
        lastWasErase_ = false;
    }
    ++leaks_;
    flash_ = 0.6;
    ctx.distortion = std::max(ctx.distortion, 0.25f);
}

void MemoryLeakCurse::deactivate(CurseContext& ctx) {
    if (ctx.answer) ctx.answer->clearHidden();
}

void MemoryLeakCurse::renderOverlay(UIManager& ui, const CurseContext& ctx) const {
    if (ctx.phase != RoundPhase::Answer || flash_ <= 0.0) return;
    const SDL_FRect& b = ctx.inputBox;
    const float a = static_cast<float>(flash_ / 0.6);
    ui.text(Font::Small, lastWasErase_ ? "MEMORY LEAK: BYTE LOST" : "MEMORY LEAK: BYTE CORRUPTED", b.x + b.w + 10.f,
            b.y + b.h * 0.5f - 9.f, palette::Red.withAlphaF(a));
    // Dripping pixels from the input box.
    for (int i = 0; i < 6; ++i) {
        const float x = b.x + 20.f + i * (b.w - 40.f) / 5.f;
        const float len = (1.f - a) * 60.f + 6.f * (i % 3);
        ui.fillRect({x, b.y + b.h, 2.f, len}, palette::Red.withAlphaF(a * 0.8f));
    }
}

} // namespace nm
