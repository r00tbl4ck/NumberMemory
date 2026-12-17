#pragma once
#include <SDL3/SDL.h>

namespace nm {

class Game;

enum class StateId {
    MainMenu,
    Settings,
    Statistics,
    BasicSetup,
    BasicPlay,
    SchizoSetup,
    SchizoPlay,
    HackEvent,
    RewardSelection,
    Pause,
    GameOver
};

// Base class of every screen. Only the top state of the stack receives
// events and updates; states below are paused (onPause/onResume) which is how
// overlays such as the hack event or the pause menu freeze gameplay timers.
class GameState {
public:
    explicit GameState(Game& game) : game_(game) {}
    virtual ~GameState() = default;
    GameState(const GameState&) = delete;
    GameState& operator=(const GameState&) = delete;

    virtual StateId id() const = 0;
    virtual void onEnter() {}
    virtual void onExit() {}
    virtual void onPause() {}
    virtual void onResume() {}
    virtual void handleEvent(const SDL_Event&) {}
    virtual void update(double dt) = 0;
    virtual void render() = 0;
    // Overlays let the state below render underneath them.
    virtual bool isOverlay() const { return false; }

protected:
    Game& game_;
};

} // namespace nm
