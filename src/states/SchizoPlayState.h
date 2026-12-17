#pragma once
#include "core/GameState.h"
#include "core/TimerManager.h"
#include "gfx/Widgets.h"
#include "modes/schizo/SchizoSession.h"
#include <string>
#include <vector>

namespace nm {

// SchizoMem gameplay. Owns exactly one countdown ("schizo.round") that is
// reused for every phase; curses never touch it. The hack event and pause
// menu are pushed on top, which pauses this state's countdown via onPause.
class SchizoPlayState final : public GameState {
public:
    static constexpr const char* kTimerKey = "schizo.round";

    SchizoPlayState(Game& g, std::vector<CurseId> manualCurses, bool hardcore);
    StateId id() const override { return StateId::SchizoPlay; }
    void onEnter() override;
    void onExit() override;
    void onPause() override;
    void onResume() override;
    void handleEvent(const SDL_Event& e) override;
    void update(double dt) override;
    void render() override;

    // Called by HackState when the hack is resolved.
    void onHackFinished(bool success);

    // Accessors for the HUD, hack screen and automated tests.
    RoundPhase phase() const { return phase_; }
    SchizoSession& session() { return session_; }
    const Countdown* timer() const { return timer_; }
    double remainingAtHackStart() const { return remainingAtHack_; }
    const SchizoRoundResult& lastResult() const { return result_; }
    bool hackInProgress() const { return hackActive_; }
    void submit();
    void triggerHack(); // used by System Intrusion (and tests)

private:
    struct Banner {
        std::string title;
        std::string subtitle;
        Color color;
        double life;
        double maxLife;
    };
    void startRound();
    void setPhase(RoundPhase p);
    void openPause();
    void finalizeRun();
    void goGameOver();
    void addBanner(std::string title, std::string sub, Color c, double life = 2.0);
    void applyDamageFx();
    void renderHud();
    void renderCursePanel();

    SchizoSession session_;
    std::vector<CurseId> manualCurses_;
    bool hardcoreStart_;
    Countdown* timer_ = nullptr;
    RoundPhase phase_ = RoundPhase::Intro;
    SchizoRoundResult result_;
    std::vector<Banner> banners_;
    Button submitBtn_, pauseBtn_;
    double t_ = 0.0;
    double phaseT_ = 0.0;
    double damageFx_ = 0.0;
    double remainingAtHack_ = 0.0;
    bool hackActive_ = false;
    bool finalized_ = false;
    bool boxFocused_ = true;
    int lastTickSecond_ = -1;
};

} // namespace nm
