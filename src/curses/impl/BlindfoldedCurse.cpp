#include "curses/Curses.h"
#include "gfx/UIManager.h"

namespace nm {

void BlindfoldedCurse::renderOverlay(UIManager& ui, const CurseContext& ctx) const {
    if (ctx.phase != RoundPhase::Answer) return;
    const SDL_FRect& b = ctx.inputBox;
    ui.text(Font::Small, "BLINDFOLDED  //  NO BACKSPACE", b.x + b.w * 0.5f, b.y - 24.f, palette::RedGlow, Align::Center);
}

} // namespace nm
