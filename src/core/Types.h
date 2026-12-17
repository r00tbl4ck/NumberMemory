#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace nm {

struct Vec2 {
    float x = 0.f;
    float y = 0.f;
    Vec2 operator+(Vec2 o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(Vec2 o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(float s) const { return {x * s, y * s}; }
    Vec2& operator+=(Vec2 o) { x += o.x; y += o.y; return *this; }
    float length() const { return std::sqrt(x * x + y * y); }
    Vec2 normalized() const { float l = length(); return l > 1e-6f ? Vec2{x / l, y / l} : Vec2{1.f, 0.f}; }
};

struct Color {
    std::uint8_t r = 255, g = 255, b = 255, a = 255;
    constexpr Color withAlpha(std::uint8_t na) const { return {r, g, b, na}; }
    constexpr Color withAlphaF(float f) const {
        return {r, g, b, static_cast<std::uint8_t>(std::clamp(f, 0.f, 1.f) * a)};
    }
    SDL_Color sdl() const { return {r, g, b, a}; }
    SDL_FColor fcolor() const { return {r / 255.f, g / 255.f, b / 255.f, a / 255.f}; }
};

inline bool pointInRect(Vec2 p, const SDL_FRect& r) {
    return p.x >= r.x && p.x < r.x + r.w && p.y >= r.y && p.y < r.y + r.h;
}

inline float lerp(float a, float b, float t) { return a + (b - a) * t; }

// Logical resolution of the game. Everything is laid out in this space and
// scaled to the window with letterboxing.
inline constexpr int kLogicalWidth = 1280;
inline constexpr int kLogicalHeight = 720;

namespace palette {
inline constexpr Color Black{6, 6, 8, 255};
inline constexpr Color Charcoal{18, 18, 22, 255};
inline constexpr Color Panel{26, 26, 32, 255};
inline constexpr Color PanelHi{38, 38, 46, 255};
inline constexpr Color Line{60, 60, 72, 255};
inline constexpr Color Text{232, 232, 238, 255};
inline constexpr Color TextDim{150, 150, 162, 255};
inline constexpr Color TextFaint{90, 90, 102, 255};
inline constexpr Color Red{226, 36, 52, 255};
inline constexpr Color RedDark{120, 12, 22, 255};
inline constexpr Color RedGlow{255, 70, 80, 255};
inline constexpr Color Green{64, 214, 132, 255};
inline constexpr Color Cyan{70, 220, 235, 255};
inline constexpr Color Amber{240, 170, 50, 255};
inline constexpr Color White{255, 255, 255, 255};
} // namespace palette

} // namespace nm
