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

void FlyingDistractionsCurse::activate(CurseContext& ctx) {
    flyers_.clear();
    const int n = ctx.rng.range(8, 12);
    const char glyphs[] = "0123456789?#X";
    for (int i = 0; i < n; ++i) {
        Flyer f{};
        f.kind = static_cast<Kind>(ctx.rng.range(0, 4));
        f.size = ctx.rng.realf(14.f, 34.f);
        f.pos = {ctx.rng.realf(f.size, ctx.bounds.w - f.size), ctx.rng.realf(f.size, ctx.bounds.h - f.size)};
        // Deliberately different speed bands per object.
        f.minSpeed = ctx.rng.realf(90.f, 220.f);
        f.maxSpeed = f.minSpeed + ctx.rng.realf(250.f, 650.f);
        f.targetSpeed = ctx.rng.realf(f.minSpeed, f.maxSpeed);
        const float ang = ctx.rng.realf(0.f, 2.f * std::numbers::pi_v<float>);
        f.vel = Vec2{std::cos(ang), std::sin(ang)} * f.targetSpeed;
        f.phaseTimer = ctx.rng.real(0.2, 1.2);
        f.turnTimer = ctx.rng.real(0.3, 2.0);
        f.spin = ctx.rng.realf(-6.f, 6.f);
        f.angle = 0.f;
        f.glyph = glyphs[ctx.rng.range(0, static_cast<int>(sizeof(glyphs)) - 2)];
        const Color cols[] = {palette::Red, palette::RedGlow, palette::Text, palette::Cyan, palette::Amber};
        f.color = cols[ctx.rng.range(0, 4)];
        flyers_.push_back(f);
    }
}

void FlyingDistractionsCurse::update(CurseContext& ctx, double dt) {
    const float fdt = static_cast<float>(dt);
    for (auto& f : flyers_) {
        // Random acceleration / deceleration phases.
        f.phaseTimer -= dt;
        if (f.phaseTimer <= 0.0) {
            f.phaseTimer = ctx.rng.real(0.15, 1.1);
            // Bias toward extremes so speed changes are noticeable.
            f.targetSpeed = ctx.rng.chance(0.5) ? ctx.rng.realf(f.minSpeed, f.minSpeed + 80.f)
                                                : ctx.rng.realf(f.maxSpeed * 0.7f, f.maxSpeed);
        }
        // Unexpected direction changes.
        f.turnTimer -= dt;
        if (f.turnTimer <= 0.0) {
            f.turnTimer = ctx.rng.real(0.25, 1.8);
            f.vel = rotate(f.vel, ctx.rng.realf(0.6f, 2.4f) * static_cast<float>(ctx.rng.sign()));
        }
        // Approach target speed (accelerate / decelerate smoothly but quickly).
        float speed = f.vel.length();
        speed += (f.targetSpeed - speed) * std::min(1.f, fdt * 4.f);
        speed = std::clamp(speed, f.minSpeed, f.maxSpeed); // never stationary
        f.vel = f.vel.normalized() * speed;

        f.pos += f.vel * fdt;
        f.angle += f.spin * fdt;

        // Bounce off window boundaries, with a random deflection.
        bool bounced = false;
        if (f.pos.x < f.size) { f.pos.x = f.size; f.vel.x = std::abs(f.vel.x); bounced = true; }
        if (f.pos.x > ctx.bounds.w - f.size) { f.pos.x = ctx.bounds.w - f.size; f.vel.x = -std::abs(f.vel.x); bounced = true; }
        if (f.pos.y < f.size) { f.pos.y = f.size; f.vel.y = std::abs(f.vel.y); bounced = true; }
        if (f.pos.y > ctx.bounds.h - f.size) { f.pos.y = ctx.bounds.h - f.size; f.vel.y = -std::abs(f.vel.y); bounced = true; }
        if (bounced) {
            ++f.bounces;
            f.vel = rotate(f.vel, ctx.rng.realf(-0.35f, 0.35f));
            f.spin = ctx.rng.realf(-8.f, 8.f);
        }
    }
}

void FlyingDistractionsCurse::renderOverlay(UIManager& ui, const CurseContext&) const {
    for (const auto& f : flyers_) {
        const Color c = f.color.withAlpha(200);
        const float s = f.size;
        switch (f.kind) {
        case Kind::Glyph:
            ui.textCentered(Font::MonoLarge, std::string(1, f.glyph), f.pos, c, f.angle * 57.3);
            break;
        case Kind::Eye:
            ui.fillCircle(f.pos, s * 0.8f, Color{235, 235, 240, 210});
            ui.fillCircle(f.pos + f.vel.normalized() * (s * 0.3f), s * 0.35f, palette::Red);
            ui.fillCircle(f.pos + f.vel.normalized() * (s * 0.35f), s * 0.15f, palette::Black);
            break;
        case Kind::Triangle: {
            const Vec2 a = f.pos + rotate({0.f, -s}, f.angle);
            const Vec2 b = f.pos + rotate({s * 0.87f, s * 0.5f}, f.angle);
            const Vec2 d = f.pos + rotate({-s * 0.87f, s * 0.5f}, f.angle);
            ui.triangle(a, b, d, c);
            break;
        }
        case Kind::Square: {
            std::vector<Vec2> pts;
            for (int i = 0; i < 4; ++i)
                pts.push_back(f.pos + rotate({(i == 0 || i == 3) ? -s * 0.6f : s * 0.6f, i < 2 ? -s * 0.6f : s * 0.6f}, f.angle));
            ui.polygon(pts, c);
            break;
        }
        case Kind::Ring: ui.ring(f.pos, s * 0.7f, c, 3.f, 24); break;
        }
        // Motion trail.
        ui.line(f.pos, f.pos - f.vel * 0.05f, c.withAlpha(70), 2.f);
    }
}

} // namespace nm
