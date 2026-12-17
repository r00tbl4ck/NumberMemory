#include "gfx/Widgets.h"
#include <cmath>
#include <cstdio>

namespace nm {

bool Button::update(const InputManager& in, double dt) {
    const bool was = hovered;
    hovered = enabled && pointInRect(in.mouse(), rect);
    justHovered = hovered && !was;
    const float target = (hovered || focused) ? 1.f : 0.f;
    anim += (target - anim) * std::min(1.f, static_cast<float>(dt) * 14.f);
    if (!enabled) {
        pressedInside_ = false;
        return false;
    }
    if (in.mousePressed() && hovered) pressedInside_ = true;
    if (in.mouseReleased()) {
        const bool clicked = pressedInside_ && hovered;
        pressedInside_ = false;
        return clicked;
    }
    return false;
}

void Button::render(UIManager& ui, Font font) const {
    const Color accent = danger ? palette::Red : palette::Text;
    const Color bg = enabled ? Color{static_cast<Uint8>(22 + 18 * anim), static_cast<Uint8>(22 + 6 * anim),
                                     static_cast<Uint8>(28 + 8 * anim), 235}
                             : Color{20, 20, 24, 200};
    SDL_FRect r = rect;
    r.x += anim * 4.f;
    if (anim > 0.05f) ui.glow(r, (danger ? palette::Red : palette::RedGlow).withAlphaF(anim), 10.f * anim);
    ui.fillRect(r, bg);
    ui.rect(r, enabled ? (anim > 0.5f ? palette::Red : palette::Line) : palette::Panel, anim > 0.5f ? 2.f : 1.f);
    ui.fillRect({r.x, r.y, 3.f + 3.f * anim, r.h}, anim > 0.05f ? palette::Red : palette::Line);
    const Vec2 sz = ui.measure(font, label);
    ui.text(font, label, r.x + r.w * 0.5f, r.y + (r.h - sz.y) * 0.5f,
            enabled ? (danger ? accent : palette::Text) : palette::TextFaint, Align::Center);
}

bool Checkbox::update(const InputManager& in) {
    hovered = enabled && pointInRect(in.mouse(), rect);
    if (hovered && in.mouseReleased()) {
        value = !value;
        return true;
    }
    return false;
}

void Checkbox::render(UIManager& ui) const {
    if (hovered) ui.fillRect(rect, Color{40, 20, 24, 160});
    const float s = 22.f;
    const SDL_FRect box{rect.x + 8.f, rect.y + (rect.h - s) * 0.5f, s, s};
    const Color on = danger ? palette::Red : palette::Green;
    ui.fillRect(box, palette::Black);
    ui.rect(box, value ? on : (hovered ? palette::TextDim : palette::Line), 2.f);
    if (value) ui.fillRect({box.x + 5.f, box.y + 5.f, s - 10.f, s - 10.f}, on);
    const Vec2 sz = ui.measure(Font::Body, label);
    ui.text(Font::Body, label, box.x + s + 12.f, rect.y + (rect.h - sz.y) * 0.5f,
            enabled ? palette::Text : palette::TextFaint);
}

bool Stepper::update(const InputManager& in) {
    if (!enabled || !in.mouseReleased()) return false;
    const double old = value;
    if (pointInRect(in.mouse(), minusRect())) value = std::max(min, value - step);
    if (pointInRect(in.mouse(), plusRect())) value = std::min(max, value + step);
    value = std::round(value / step) * step;
    return value != old;
}

void Stepper::render(UIManager& ui) const {
    const Color tc = enabled ? palette::Text : palette::TextFaint;
    const Vec2 sz = ui.measure(Font::Body, label);
    ui.text(Font::Body, label, rect.x + 8.f, rect.y + (rect.h - sz.y) * 0.5f, tc);
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.*f%s", decimals, value, suffix.c_str());
    const SDL_FRect m = minusRect(), p = plusRect();
    for (const SDL_FRect& r : {m, p}) {
        ui.fillRect(r, palette::Panel);
        ui.rect(r, enabled ? palette::Line : palette::Panel);
    }
    ui.textCentered(Font::BodyBold, "-", {m.x + m.w * 0.5f, m.y + m.h * 0.5f}, tc);
    ui.textCentered(Font::BodyBold, "+", {p.x + p.w * 0.5f, p.y + p.h * 0.5f}, tc);
    ui.textCentered(Font::BodyBold, buf, {(m.x + m.w + p.x) * 0.5f, m.y + m.h * 0.5f}, enabled ? palette::Text : palette::TextFaint);
}

bool Slider::update(const InputManager& in) {
    const SDL_FRect t = track();
    const SDL_FRect hit{t.x - 10.f, rect.y, t.w + 20.f, rect.h};
    if (in.mousePressed() && pointInRect(in.mouse(), hit)) dragging = true;
    if (!in.mouseDown()) dragging = false;
    if (dragging) {
        const float v = std::clamp((in.mouse().x - t.x) / t.w, 0.f, 1.f);
        if (v != value) {
            value = v;
            return true;
        }
    }
    return false;
}

void Slider::render(UIManager& ui) const {
    const Vec2 sz = ui.measure(Font::Body, label);
    ui.text(Font::Body, label, rect.x + 8.f, rect.y + (rect.h - sz.y) * 0.5f, palette::Text);
    const SDL_FRect t = track();
    ui.fillRect(t, palette::Panel);
    ui.fillRect({t.x, t.y, t.w * value, t.h}, palette::Red);
    ui.fillCircle({t.x + t.w * value, t.y + t.h * 0.5f}, dragging ? 11.f : 9.f, palette::Text);
    char buf[16];
    std::snprintf(buf, sizeof buf, "%d%%", static_cast<int>(std::lround(value * 100)));
    ui.text(Font::BodyBold, buf, rect.x + rect.w, rect.y + (rect.h - sz.y) * 0.5f, palette::TextDim, Align::Right);
}

} // namespace nm
