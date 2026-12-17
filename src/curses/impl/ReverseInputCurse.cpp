#include "curses/Curses.h"
#include "gfx/UIManager.h"

namespace nm {

void ReverseInputCurse::renderOverlay(UIManager& ui, const CurseContext& ctx) const {
    if (ctx.phase != RoundPhase::Answer) return;
    const SDL_FRect& b = ctx.inputBox;
    ui.text(Font::Small, "<< ENTER IT BACKWARDS <<", b.x + b.w * 0.5f, b.y + b.h + 8.f, palette::Amber, Align::Center);
}

} // namespace nm
