#pragma once
#include "core/GameState.h"
#include "curses/Curse.h"
#include "gfx/Widgets.h"
#include <array>
#include <vector>

namespace nm {

// Manual curse selection + hardcore toggle before a SchizoMem run.
class SchizoSetupState final : public GameState {
public:
    explicit SchizoSetupState(Game& g);
    StateId id() const override { return StateId::SchizoSetup; }
    void onEnter() override;
    void onResume() override;
    void onExit() override;
    void handleEvent(const SDL_Event& e) override;
    void update(double dt) override;
    void render() override;

    std::vector<CurseId> selectedCurses() const;
    void setSelected(CurseId id, bool on) { checks_[static_cast<size_t>(id)].value = on; store(); }
    void setHardcore(bool on) { hardcore_.value = on; store(); }
    void start();

private:
    void load();
    void store();

    std::array<Checkbox, kCurseCount> checks_{};
    Checkbox hardcore_;
    Button start_, back_, all_, none_;
    int hovered_ = -1;
    double t_ = 0.0;
};

} // namespace nm
