#pragma once
#include "core/GameState.h"
#include "core/TimerManager.h"
#include "gfx/Widgets.h"
#include "logic/AnswerField.h"
#include "modes/basic/BasicMemorySession.h"

namespace nm {

class BasicPlayState final : public GameState {
public:
    enum class Phase { Memorize, Answer, Result };
    static constexpr const char* kTimerKey = "basic.round";

    explicit BasicPlayState(Game& g);
    StateId id() const override { return StateId::BasicPlay; }
    void onEnter() override;
    void onExit() override;
    void onPause() override;
    void onResume() override;
    void handleEvent(const SDL_Event& e) override;
    void update(double dt) override;
    void render() override;

    // Accessors used by the UI and the automated tests.
    Phase phase() const { return phase_; }
    const BasicMemorySession& session() const { return session_; }
    const Countdown* timer() const { return timer_; }
    const AnswerField& answer() const { return answer_; }
    const BasicRoundResult& lastResult() const { return result_; }
    void restart();
    void submit();
    void nextRound();

private:
    void openPause();
    void toAnswer();

    BasicMemorySession session_;
    AnswerField answer_;
    Countdown* timer_ = nullptr;
    Phase phase_ = Phase::Memorize;
    BasicRoundResult result_;
    Button submitBtn_, nextBtn_, pauseBtn_;
    int lastTickSecond_ = -1;
    double t_ = 0.0;
    double phaseT_ = 0.0;
};

} // namespace nm
