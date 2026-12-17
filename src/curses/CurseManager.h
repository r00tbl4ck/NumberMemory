#pragma once
#include "curses/Curse.h"
#include <memory>
#include <vector>

namespace nm {

struct GameConfig;

enum class CurseSource { Manual, Random };

struct ActiveCurse {
    std::unique_ptr<Curse> curse;
    CurseSource source = CurseSource::Random;
    bool permanent = false;
    int remainingLevels = 0; // ignored when permanent or manual
};

// Owns active curses, enforces "no duplicates", handles expiry and fans out
// every hook to all active curses.
class CurseManager {
public:
    explicit CurseManager(const GameConfig& config) : config_(config) {}

    bool activate(CurseId id, CurseSource source, int durationLevels, bool permanent, CurseContext& ctx);
    bool deactivate(CurseId id, CurseContext& ctx);
    void clear(CurseContext& ctx);

    // Called after each successful level. Returns curses that expired.
    std::vector<CurseId> advanceLevel(CurseContext& ctx);

    bool isActive(CurseId id) const;
    const std::vector<ActiveCurse>& active() const { return active_; }
    size_t count() const { return active_.size(); }
    Curse* get(CurseId id);

    // Aggregated hooks.
    void modifySpec(SequenceSpec& spec) const;
    void onRoundStart(CurseContext& ctx);
    void onPhaseChanged(CurseContext& ctx, RoundPhase phase);
    void update(CurseContext& ctx, double dt);
    void onDamage(CurseContext& ctx);
    void renderUnderlay(UIManager& ui, const CurseContext& ctx) const;
    void renderOverlay(UIManager& ui, const CurseContext& ctx) const;

    char transformInput(char c) const;
    bool masksInput() const;
    bool blocksBackspace() const;
    bool reversesAnswer() const;
    bool caseSensitive() const;

private:
    const GameConfig& config_;
    std::vector<ActiveCurse> active_;
};

} // namespace nm
