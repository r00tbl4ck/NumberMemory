#include "core/StateMachine.h"

namespace nm {

StateMachine::~StateMachine() { clear(); }

void StateMachine::push(std::unique_ptr<GameState> s) { pending_.push_back({Op::Push, std::move(s)}); }
void StateMachine::pop() { pending_.push_back({Op::Pop, nullptr}); }
void StateMachine::replaceAll(std::unique_ptr<GameState> s) { pending_.push_back({Op::ReplaceAll, std::move(s)}); }
void StateMachine::replaceTop(std::unique_ptr<GameState> s) { pending_.push_back({Op::ReplaceTop, std::move(s)}); }

void StateMachine::doPush(std::unique_ptr<GameState> s, bool pauseBelow) {
    if (pauseBelow && !stack_.empty()) stack_.back()->onPause();
    stack_.push_back(std::move(s));
    stack_.back()->onEnter();
}

void StateMachine::doPop(bool resumeBelow) {
    if (stack_.empty()) return;
    stack_.back()->onExit();
    stack_.pop_back();
    if (resumeBelow && !stack_.empty()) stack_.back()->onResume();
}

bool StateMachine::applyPending() {
    if (pending_.empty()) return false;
    // Transitions may enqueue further transitions from onEnter/onExit.
    for (int guard = 0; guard < 16 && !pending_.empty(); ++guard) {
        auto ops = std::move(pending_);
        pending_.clear();
        for (auto& p : ops) {
            switch (p.op) {
            case Op::Push: doPush(std::move(p.state), true); break;
            case Op::Pop: doPop(true); break;
            case Op::ReplaceAll:
                while (!stack_.empty()) doPop(false);
                doPush(std::move(p.state), false);
                break;
            case Op::ReplaceTop:
                doPop(false);
                doPush(std::move(p.state), false); // the state below is already paused
                break;
            }
        }
    }
    return true;
}

void StateMachine::clear() {
    pending_.clear();
    while (!stack_.empty()) doPop(false);
}

void StateMachine::handleEvent(const SDL_Event& e) {
    if (auto* t = top()) t->handleEvent(e);
}

void StateMachine::update(double dt) {
    if (auto* t = top()) t->update(dt);
}

void StateMachine::render() {
    if (stack_.empty()) return;
    size_t first = stack_.size() - 1;
    while (first > 0 && stack_[first]->isOverlay()) --first;
    for (size_t i = first; i < stack_.size(); ++i) stack_[i]->render();
}

} // namespace nm
