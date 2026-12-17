#include "states/Common.h"
#include <cmath>
#include <cstdio>

namespace nm::look {

void basicBackground(UIManager& ui, double t) {
    ui.gradientRect({0, 0, kLogicalWidth, kLogicalHeight}, Color{20, 20, 25, 255}, Color{10, 10, 13, 255});
    // Subtle drifting grid.
    const float off = static_cast<float>(std::fmod(t * 6.0, 40.0));
    for (float x = -40.f + off; x < kLogicalWidth; x += 40.f) ui.fillRect({x, 0, 1, kLogicalHeight}, Color{255, 255, 255, 7});
    for (float y = -40.f + off; y < kLogicalHeight; y += 40.f) ui.fillRect({0, y, kLogicalWidth, 1}, Color{255, 255, 255, 7});
    ui.vignette(0.6f);
}

void schizoBackground(UIManager& ui, Rng& rng, double t, float intensity) {
    ui.gradientRect({0, 0, kLogicalWidth, kLogicalHeight}, Color{12, 6, 8, 255}, Color{3, 3, 4, 255});
    // Pulsing red haze at the bottom.
    const float pulse = 0.5f + 0.5f * static_cast<float>(std::sin(t * 1.3));
    ui.gradientRect({0, 420, kLogicalWidth, 300}, Color{80, 0, 10, 0}, Color{90, 0, 12, static_cast<Uint8>(40 + 40 * pulse * intensity)});
    ui.noise(rng, static_cast<int>(500 + 900 * intensity), Color{255, 255, 255, 22});
    ui.noise(rng, static_cast<int>(120 * intensity), Color{255, 40, 60, 40});
    // Rolling interference bar.
    const float barY = static_cast<float>(std::fmod(t * 90.0, kLogicalHeight + 200.0)) - 100.f;
    ui.gradientRect({0, barY, kLogicalWidth, 80}, Color{255, 255, 255, 0}, Color{255, 255, 255, 10});
    ui.scanlines(0.18f);
    ui.vignette(0.95f);
}

void menuBackground(UIManager& ui, Rng& rng, double t) {
    ui.gradientRect({0, 0, kLogicalWidth, kLogicalHeight}, Color{16, 12, 14, 255}, Color{4, 4, 6, 255});
    // Falling faint digits.
    for (int i = 0; i < 26; ++i) {
        const float x = 30.f + i * 48.f;
        const float speed = 20.f + (i * 37 % 50);
        const float y = static_cast<float>(std::fmod(t * speed + i * 97.0, kLogicalHeight + 60.0)) - 30.f;
        char d[2] = {static_cast<char>('0' + (i * 7 + static_cast<int>(t * 0.7 + i)) % 10), 0};
        ui.textCentered(Font::Mono, d, {x, y}, Color{255, 40, 60, static_cast<Uint8>(18 + (i % 4) * 8)});
    }
    ui.noise(rng, 400, Color{255, 255, 255, 16});
    ui.scanlines(0.12f);
    ui.vignette(0.9f);
}

void glitchTitle(UIManager& ui, Rng& rng, const std::string& text, Vec2 c, double t, float g, Font font) {
    const bool spike = rng.chance(0.04 * g);
    const float o = (spike ? rng.realf(4.f, 12.f) : 2.f + static_cast<float>(std::sin(t * 3.0)) * 1.5f) * g;
    ui.textCentered(font, text, {c.x - o, c.y}, Color{255, 20, 50, 160});
    ui.textCentered(font, text, {c.x + o, c.y + (spike ? 2.f : 0.f)}, Color{40, 220, 255, 110});
    ui.textCentered(font, text, c, palette::Text);
    if (spike) {
        const float y = c.y + rng.realf(-30.f, 30.f);
        ui.fillRect({c.x - 300.f, y, 600.f, rng.realf(2.f, 6.f)}, Color{255, 255, 255, 60});
    }
}

void panel(UIManager& ui, const SDL_FRect& r, bool danger) {
    ui.fillRect(r, Color{16, 16, 20, 225});
    ui.rect(r, danger ? palette::RedDark : palette::Line);
    ui.fillRect({r.x, r.y, r.w, 2.f}, danger ? palette::Red : palette::PanelHi);
}

void hearts(UIManager& ui, Vec2 pos, int health, int maxHealth, double t) {
    for (int i = 0; i < maxHealth; ++i) {
        const bool full = i < health;
        const float beat = full ? 1.f + 0.08f * static_cast<float>(std::max(0.0, std::sin(t * 6.0 - i))) : 1.f;
        const Vec2 c{pos.x + i * 34.f, pos.y};
        const float s = 9.f * beat;
        const Color col = full ? palette::Red : Color{60, 30, 34, 255};
        ui.fillCircle({c.x - s * 0.5f, c.y - s * 0.3f}, s * 0.58f, col, 16);
        ui.fillCircle({c.x + s * 0.5f, c.y - s * 0.3f}, s * 0.58f, col, 16);
        ui.triangle({c.x - s * 1.05f, c.y - s * 0.1f}, {c.x + s * 1.05f, c.y - s * 0.1f}, {c.x, c.y + s * 1.1f}, col);
    }
}

void progressBar(UIManager& ui, const SDL_FRect& r, float f, Color fill) {
    ui.fillRect(r, Color{30, 30, 36, 255});
    ui.fillRect({r.x, r.y, r.w * std::clamp(f, 0.f, 1.f), r.h}, fill);
}

std::string formatSeconds(double s, int decimals) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.*fs", decimals, s);
    return buf;
}

} // namespace nm::look

namespace nm::look {

Font fitMono(UIManager& ui, const std::string& s, float maxWidth) {
    for (Font f : {Font::MonoHuge, Font::MonoLarge, Font::Mono}) {
        if (ui.measure(f, s).x <= maxWidth) return f;
    }
    return Font::Mono;
}

void comparison(UIManager& ui, const std::string& expected, const std::string& given, float cx, float y, bool compact) {
    const std::string longest = expected.size() >= given.size() ? expected : given;
    Font f = fitMono(ui, longest + "  ", compact ? 760.f : 1000.f);
    if (compact && f == Font::MonoHuge) f = Font::MonoLarge;
    const float cw = ui.measure(f, "0").x;
    const float lh = ui.measure(f, "0").y;
    auto row = [&](const std::string& label, const std::string& s, float yy, bool colorize) {
        const float x0 = cx - cw * static_cast<float>(longest.size()) * 0.5f;
        ui.text(Font::Small, label, x0 - 14.f, yy + lh * 0.5f - 10.f, palette::TextDim, Align::Right);
        for (size_t i = 0; i < s.size(); ++i) {
            Color c = palette::Text;
            if (colorize) c = (i < expected.size() && expected[i] == s[i]) ? palette::Green : palette::Red;
            ui.text(f, std::string(1, s[i]), x0 + cw * static_cast<float>(i), yy, c);
        }
        if (s.empty()) ui.text(Font::Body, "(empty)", x0, yy + lh * 0.3f, palette::TextFaint);
    };
    row("ANSWER", expected, y, false);
    row("YOU", given, y + lh + 8.f, true);
}

void answerBox(UIManager& ui, const SDL_FRect& r, const std::string& display, double t, bool focused, bool danger) {
    const Color accent = danger ? palette::Red : palette::Text;
    ui.glow(r, accent.withAlphaF(focused ? 0.9f : 0.4f), focused ? 12.f : 6.f);
    ui.fillRect(r, Color{8, 8, 10, 245});
    ui.rect(r, accent.withAlphaF(focused ? 1.f : 0.5f), 2.f);
    const Font f = ui.measure(Font::MonoLarge, display).x <= r.w - 60.f ? Font::MonoLarge : Font::Mono;
    const Vec2 sz = ui.measure(f, display.empty() ? "0" : display);
    const float x = r.x + 18.f;
    const float y = r.y + (r.h - sz.y) * 0.5f;
    if (!display.empty()) ui.text(f, display, x, y, palette::Text);
    const bool caretOn = std::fmod(t, 1.0) < 0.55;
    if (caretOn) ui.fillRect({x + (display.empty() ? 0.f : sz.x) + 3.f, r.y + 16.f, 3.f, r.h - 32.f}, accent);
}

} // namespace nm::look
