#include "curses/Curses.h"
#include "gfx/UIManager.h"
#include <cmath>
#include <numbers>

namespace nm {

void ShatteredScreenCurse::addImpact(CurseContext& ctx, Vec2 at, int arms) {
    impacts_.push_back(at);
    const float twoPi = 2.f * std::numbers::pi_v<float>;
    std::vector<Vec2> ends;
    for (int i = 0; i < arms; ++i) {
        float ang = twoPi * static_cast<float>(i) / arms + ctx.rng.realf(-0.25f, 0.25f);
        Crack c;
        c.width = ctx.rng.realf(1.f, 2.4f);
        Vec2 p = at;
        c.points.push_back(p);
        const int segs = ctx.rng.range(4, 9);
        for (int s = 0; s < segs; ++s) {
            ang += ctx.rng.realf(-0.35f, 0.35f);
            const float len = ctx.rng.realf(25.f, 90.f);
            p = p + Vec2{std::cos(ang) * len, std::sin(ang) * len};
            c.points.push_back(p);
            // Occasional branch.
            if (ctx.rng.chance(0.25)) {
                Crack br;
                br.width = c.width * 0.6f;
                Vec2 q = p;
                br.points.push_back(q);
                float bang = ang + ctx.rng.realf(-1.1f, 1.1f);
                for (int k = 0; k < 3; ++k) {
                    q = q + Vec2{std::cos(bang) * ctx.rng.realf(15.f, 50.f), std::sin(bang) * ctx.rng.realf(15.f, 50.f)};
                    br.points.push_back(q);
                    bang += ctx.rng.realf(-0.4f, 0.4f);
                }
                cracks_.push_back(std::move(br));
            }
        }
        ends.push_back(c.points[std::min<size_t>(2, c.points.size() - 1)]);
        cracks_.push_back(std::move(c));
    }
    // Faint shards between adjacent crack arms near the impact.
    for (size_t i = 0; i < ends.size(); ++i) {
        if (!ctx.rng.chance(0.5)) continue;
        shards_.push_back({at, ends[i], ends[(i + 1) % ends.size()], static_cast<Uint8>(ctx.rng.range(10, 28))});
    }
}

void ShatteredScreenCurse::activate(CurseContext& ctx) {
    impacts_.clear();
    cracks_.clear();
    shards_.clear();
    const int n = ctx.rng.range(1, 2);
    for (int i = 0; i < n; ++i)
        addImpact(ctx, {ctx.rng.realf(150.f, ctx.bounds.w - 150.f), ctx.rng.realf(100.f, ctx.bounds.h - 100.f)},
                  ctx.rng.range(6, 10));
    nextBurst_ = ctx.rng.real(1.5, 4.0);
}

void ShatteredScreenCurse::onDamage(CurseContext& ctx) {
    addImpact(ctx, {ctx.rng.realf(100.f, ctx.bounds.w - 100.f), ctx.rng.realf(80.f, ctx.bounds.h - 80.f)},
              ctx.rng.range(7, 12));
    burst_ = 0.5;
}

void ShatteredScreenCurse::update(CurseContext& ctx, double dt) {
    if (burst_ > 0.0) {
        burst_ -= dt;
        ctx.distortion = std::max(ctx.distortion, 0.55f);
        ctx.screenShake = std::max(ctx.screenShake, 5.f);
        if (ctx.rng.chance(0.5)) {
            bands_.clear();
            const int n = ctx.rng.range(2, 6);
            for (int i = 0; i < n; ++i)
                bands_.push_back({0.f, ctx.rng.realf(0.f, ctx.bounds.h), ctx.bounds.w, ctx.rng.realf(2.f, 18.f)});
        }
    } else {
        bands_.clear();
        ctx.distortion = std::max(ctx.distortion, 0.08f); // permanent subtle chromatic split
        nextBurst_ -= dt;
        if (nextBurst_ <= 0.0) {
            burst_ = ctx.rng.real(0.12, 0.4);
            nextBurst_ = ctx.rng.real(1.8, 5.0);
        }
    }
}

void ShatteredScreenCurse::renderOverlay(UIManager& ui, const CurseContext&) const {
    for (const auto& s : shards_) ui.triangle(s.a, s.b, s.c, Color{220, 230, 255, s.alpha});
    for (const auto& c : cracks_) {
        for (size_t i = 1; i < c.points.size(); ++i) {
            ui.line(c.points[i - 1] + Vec2{1.f, 1.f}, c.points[i] + Vec2{1.f, 1.f}, Color{0, 0, 0, 160}, c.width + 1.f);
            ui.line(c.points[i - 1], c.points[i], Color{210, 220, 235, 150}, c.width);
        }
    }
    for (const auto& p : impacts_) {
        ui.fillCircle(p, 6.f, Color{230, 235, 255, 90});
        ui.ring(p, 11.f, Color{200, 210, 230, 70}, 1.5f, 18);
    }
    for (const auto& b : bands_) {
        ui.fillRect(b, Color{255, 30, 50, 50});
        ui.fillRect({b.x, b.y + b.h * 0.5f, b.w, 1.f}, Color{80, 255, 255, 90});
    }
}

} // namespace nm
