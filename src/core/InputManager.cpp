#include "core/InputManager.h"

namespace nm {

void InputManager::beginFrame() {
    leftPressed_ = leftReleased_ = false;
    wheel_ = 0.f;
    pressed_.clear();
}

void InputManager::handleEvent(const SDL_Event& e) {
    switch (e.type) {
    case SDL_EVENT_MOUSE_MOTION: mouse_ = {e.motion.x, e.motion.y}; break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        mouse_ = {e.button.x, e.button.y};
        if (e.button.button == SDL_BUTTON_LEFT) {
            leftDown_ = true;
            leftPressed_ = true;
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        mouse_ = {e.button.x, e.button.y};
        if (e.button.button == SDL_BUTTON_LEFT) {
            leftDown_ = false;
            leftReleased_ = true;
        }
        break;
    case SDL_EVENT_MOUSE_WHEEL: wheel_ += e.wheel.y; break;
    case SDL_EVENT_KEY_DOWN:
        if (!e.key.repeat) pressed_.insert(e.key.key);
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST: leftDown_ = false; break;
    default: break;
    }
}

} // namespace nm
