#include "curses/Curses.h"
#include "gfx/UIManager.h"
#include <cmath>

namespace nm {

namespace {
void drawCursor(UIManager& ui, Vec2 p, float alpha) {
    // Classic arrow pointer, drawn as geometry (outline then fill).
    const std::vector<Vec2> shape = {{0, 0}, {0, 17}, {4.5f, 13}, {8, 21}, {10.5f, 20}, {7, 12.5f}, {12.5f, 12.5f}};
    std::vector<Vec2> outline, fill;
    for (auto v : shape) {
        outline.push_back({p.x + v.x * 1.18f - 1.2f, p.y + v.y * 1.12f - 1.5f});
        fill.push_back({p.x + v.x, p.y + v.y});
    }
    ui.polygon(outline, Color{0, 0, 0, static_cast<Uint8>(230 * alpha)});
    ui.polygon(fill, Color{255, 255, 255, static_cast<Uint8>(255 * alpha)});
}
} // namespace

void PhantomCursorsCurse::activate(CurseContext& ctx) {
    ghosts_.clear();
    const int n = ctx.rng.range(4, 6);
    for (int i = 0; i < n; ++i) {
        Ghost g;
        g.pos = {ctx.rng.realf(50.f, ctx.bounds.w - 50.f), ctx.rng.realf(50.f, ctx.bounds.h - 50.f)};
        g.target = {ctx.rng.realf(0.f, ctx.bounds.w), ctx.rng.realf(0.f, ctx.bounds.h)};
        g.mimic = i < 2; // two ghosts shadow the real mouse
        g.mimicOffset = {ctx.rng.realf(-260.f, 260.f), ctx.rng.realf(-180.f, 180.f)};
        ghosts_.push_back(g);
    }
    lastMouse_ = ctx.mouse;
}

void PhantomCursorsCurse::update(CurseContext& ctx, double dt) {
    const float fdt = static_cast<float>(dt);
    const Vec2 mouseDelta = ctx.mouse - lastMouse_;
    lastMouse_ = ctx.mouse;
    for (auto& g : ghosts_) {
        if (g.clickFx > 0.0) g.clickFx -= dt;
        if (g.mimic) {
            // Move like the player's hand, but mirrored on one axis.
            g.pos.x += -mouseDelta.x * 0.9f;
            g.pos.y += mouseDelta.y * 0.9f;
            g.pos += (ctx.mouse + g.mimicOffset - g.pos) * std::min(1.f, fdt * 0.6f);
        } else {
            g.retarget -= dt;
            if (g.retarget <= 0.0 || (g.target - g.pos).length() < 12.f) {
                g.target = {ctx.rng.realf(20.f, ctx.bounds.w - 20.f), ctx.rng.realf(20.f, ctx.bounds.h - 20.f)};
                g.retarget = ctx.rng.real(0.4, 1.6);
                if (ctx.rng.chance(0.3)) g.clickFx = 0.35; // fake click ripple
            }
            const Vec2 desired = (g.target - g.pos).normalized() * ctx.rng.realf(250.f, 900.f);
            g.vel += (desired - g.vel) * std::min(1.f, fdt * 5.f);
            g.pos += g.vel * fdt;
        }
        g.pos.x = std::clamp(g.pos.x, 0.f, ctx.bounds.w - 4.f);
        g.pos.y = std::clamp(g.pos.y, 0.f, ctx.bounds.h - 4.f);
    }
}

void PhantomCursorsCurse::renderOverlay(UIManager& ui, const CurseContext&) const {
    for (const auto& g : ghosts_) {
        if (g.clickFx > 0.0) {
            const float t = static_cast<float>(1.0 - g.clickFx / 0.35);
            ui.ring(g.pos, 6.f + t * 22.f, Color{255, 255, 255, static_cast<Uint8>((1.f - t) * 160)}, 2.f, 24);
        }
        drawCursor(ui, g.pos, 0.95f);
    }
}

} // namespace nm
