#pragma once
#include "core/Types.h"
#include <SDL3/SDL.h>
#include <unordered_set>

namespace nm {

// Per-frame snapshot of mouse and keyboard state. Events arrive already
// converted to logical (1280x720) coordinates.
class InputManager {
public:
    void beginFrame();
    void handleEvent(const SDL_Event& e);

    Vec2 mouse() const { return mouse_; }
    bool mouseDown() const { return leftDown_; }
    bool mousePressed() const { return leftPressed_; }   // went down this frame
    bool mouseReleased() const { return leftReleased_; } // went up this frame
    float wheel() const { return wheel_; }
    bool keyPressed(SDL_Keycode key) const { return pressed_.count(key) != 0; }

    // Lets tests / scripted input move the cursor directly.
    void setMouse(Vec2 p) { mouse_ = p; }

private:
    Vec2 mouse_{};
    bool leftDown_ = false;
    bool leftPressed_ = false;
    bool leftReleased_ = false;
    float wheel_ = 0.f;
    std::unordered_set<SDL_Keycode> pressed_;
};

} // namespace nm
