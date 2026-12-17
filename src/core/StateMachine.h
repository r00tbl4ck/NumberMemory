#pragma once
#include "core/GameState.h"
#include <memory>
#include <vector>

namespace nm {

// Stack based state machine with deferred transitions. Changes requested
// during event handling or update are applied between frames so a state is
// never destroyed while one of its own methods is still executing.
class StateMachine {
public:
    ~StateMachine();

    void push(std::unique_ptr<GameState> s);
    void pop();
    void replaceAll(std::unique_ptr<GameState> s); // clears the stack then pushes
    void replaceTop(std::unique_ptr<GameState> s);

    // Applies pending transitions; returns true if anything changed.
    bool applyPending();
    void clear();

    GameState* top() const { return stack_.empty() ? nullptr : stack_.back().get(); }
    size_t size() const { return stack_.size(); }
    bool empty() const { return stack_.empty(); }
    bool hasPending() const { return !pending_.empty(); }
    GameState* at(size_t i) const { return stack_[i].get(); }

    void handleEvent(const SDL_Event& e);
    void update(double dt);
    void render();

private:
    enum class Op { Push, Pop, ReplaceAll, ReplaceTop };
    struct Pending {
        Op op;
        std::unique_ptr<GameState> state;
    };
    void doPush(std::unique_ptr<GameState> s, bool pauseBelow);
    void doPop(bool resumeBelow);

    std::vector<std::unique_ptr<GameState>> stack_;
    std::vector<Pending> pending_;
};

} // namespace nm
