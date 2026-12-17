#include "curses/Curses.h"
#include <cmath>

namespace nm {

void UpsideDownCurse::onRoundStart(CurseContext& ctx) {
    const int r = ctx.rng.range(0, 2);
    mode_ = r == 0 ? Mode::Rotate180 : (r == 1 ? Mode::FlipVertical : Mode::Mirror);
}

void UpsideDownCurse::update(CurseContext& ctx, double dt) {
    t_ += dt;
    auto& s = ctx.sequenceStyle;
    switch (mode_) {
    case Mode::Rotate180: s.angle += 180.0; break;
    case Mode::FlipVertical: s.flip = static_cast<SDL_FlipMode>(s.flip ^ SDL_FLIP_VERTICAL); break;
    case Mode::Mirror: s.flip = static_cast<SDL_FlipMode>(s.flip ^ SDL_FLIP_HORIZONTAL); break;
    }
    s.angle += std::sin(t_ * 2.3) * 4.0; // slow nauseating wobble
}

} // namespace nm
