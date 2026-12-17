#pragma once
#include "core/GameState.h"
#include "core/TimerManager.h"
#include "hack/HackEvent.h"
#include <string>
#include <vector>

namespace nm {

class SchizoPlayState;

// Fake system intrusion. While this state is on top the SchizoMem countdown
// is paused (exact remaining time stored); it is resumed when this pops.
class HackState final : public GameState {
public:
    static constexpr const char* kTimerKey = "hack.override";

    HackState(Game& g, SchizoPlayState& owner, std::string code, double timeLimit);
    StateId id() const override { return StateId::HackEvent; }
    void onEnter() override;
    void onExit() override;
    void handleEvent(const SDL_Event& e) override;
    void update(double dt) override;
    void render() override;

    const HackEvent& event() const { return event_; }
    const Countdown* timer() const { return timer_; }
    bool resolved() const { return resolved_; }
    void submit();

private:
    void resolve(bool success);

    SchizoPlayState& owner_;
    HackEvent event_;
    Countdown* timer_ = nullptr;
    bool resolved_ = false;
    bool success_ = false;
    double outroT_ = 0.0;
    double t_ = 0.0;
    double alarmT_ = 0.0;
    double errorFlash_ = 0.0;
    std::vector<std::string> log_;
    double logT_ = 0.0;
};

} // namespace nm
