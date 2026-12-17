#pragma once
#include "core/GameState.h"
#include "curses/Curse.h"
#include "gfx/Widgets.h"
#include <vector>

namespace nm {

struct GameOverSummary {
    int level = 1;
    int successes = 0;
    int bestStreak = 0;
    int hacksDefended = 0;
    int record = 0;
    bool hardcore = false;
    std::vector<CurseId> manualCurses;
    std::vector<CurseId> activeAtDeath;
};

class GameOverState final : public GameState {
public:
    GameOverState(Game& g, GameOverSummary s);
    StateId id() const override { return StateId::GameOver; }
    void onEnter() override;
    void handleEvent(const SDL_Event& e) override;
    void update(double dt) override;
    void render() override;
    const GameOverSummary& summary() const { return s_; }
    void retry();

private:
    GameOverSummary s_;
    Button retry_, select_, menu_;
    double t_ = 0.0;
};

} // namespace nm
