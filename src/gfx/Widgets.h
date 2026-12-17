#pragma once
#include "core/InputManager.h"
#include "gfx/UIManager.h"
#include <string>

namespace nm {

// Retained-mode widgets: update() consumes input and returns whether the
// widget was activated; render() only draws.
struct Button {
    SDL_FRect rect{};
    std::string label;
    bool enabled = true;
    bool danger = false;   // red accent
    bool focused = false;  // keyboard focus
    bool hovered = false;
    bool justHovered = false;
    float anim = 0.f;

    bool update(const InputManager& in, double dt);
    void render(UIManager& ui, Font font = Font::BodyBold) const;

private:
    bool pressedInside_ = false;
};

struct Checkbox {
    SDL_FRect rect{};
    std::string label;
    std::string description;
    bool value = false;
    bool enabled = true;
    bool hovered = false;
    bool danger = false;

    bool update(const InputManager& in); // returns true when toggled
    void render(UIManager& ui) const;
};

struct Stepper {
    SDL_FRect rect{};
    std::string label;
    double value = 0.0;
    double min = 0.0;
    double max = 10.0;
    double step = 1.0;
    int decimals = 0;
    std::string suffix;
    bool enabled = true;

    bool update(const InputManager& in); // returns true when value changed
    void render(UIManager& ui) const;
    SDL_FRect minusRect() const { return {rect.x + rect.w - 150.f, rect.y + 4.f, 34.f, rect.h - 8.f}; }
    SDL_FRect plusRect() const { return {rect.x + rect.w - 38.f, rect.y + 4.f, 34.f, rect.h - 8.f}; }
};

struct Slider {
    SDL_FRect rect{};
    std::string label;
    float value = 0.5f;
    bool dragging = false;

    bool update(const InputManager& in);
    void render(UIManager& ui) const;
    SDL_FRect track() const { return {rect.x + 240.f, rect.y + rect.h * 0.5f - 3.f, rect.w - 320.f, 6.f}; }
};

} // namespace nm
