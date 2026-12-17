#include "curses/CurseManager.h"
#include "core/Config.h"
#include "curses/CurseRegistry.h"
#include <SDL3/SDL_log.h>
#include <algorithm>

namespace nm {

bool CurseManager::activate(CurseId id, CurseSource source, int durationLevels, bool permanent, CurseContext& ctx) {
    if (id == CurseId::Count || isActive(id)) return false;
    auto curse = createCurse(id, config_);
    if (!curse) return false;
    curse->activate(ctx);
    ActiveCurse ac;
    ac.curse = std::move(curse);
    ac.source = source;
    ac.permanent = permanent;
    ac.remainingLevels = durationLevels;
    active_.push_back(std::move(ac));
    // A curse unlocked mid-run should immediately know the current phase.
    active_.back().curse->onPhaseChanged(ctx, ctx.phase);
    return true;
}

bool CurseManager::deactivate(CurseId id, CurseContext& ctx) {
    auto it = std::find_if(active_.begin(), active_.end(), [id](const ActiveCurse& a) { return a.curse->id() == id; });
    if (it == active_.end()) return false;
    it->curse->deactivate(ctx);
    active_.erase(it);
    return true;
}

void CurseManager::clear(CurseContext& ctx) {
    for (auto& a : active_) a.curse->deactivate(ctx);
    active_.clear();
}

std::vector<CurseId> CurseManager::advanceLevel(CurseContext& ctx) {
    std::vector<CurseId> expired;
    for (auto& a : active_) {
        if (a.permanent || a.source == CurseSource::Manual) continue;
        if (--a.remainingLevels <= 0) expired.push_back(a.curse->id());
    }
    for (CurseId id : expired) deactivate(id, ctx);
    return expired;
}

bool CurseManager::isActive(CurseId id) const {
    return std::any_of(active_.begin(), active_.end(), [id](const ActiveCurse& a) { return a.curse->id() == id; });
}

Curse* CurseManager::get(CurseId id) {
    for (auto& a : active_)
        if (a.curse->id() == id) return a.curse.get();
    return nullptr;
}

void CurseManager::modifySpec(SequenceSpec& spec) const {
    for (const auto& a : active_) a.curse->modifySpec(spec);
}
void CurseManager::onRoundStart(CurseContext& ctx) {
    for (auto& a : active_) a.curse->onRoundStart(ctx);
}
void CurseManager::onPhaseChanged(CurseContext& ctx, RoundPhase phase) {
    for (auto& a : active_) a.curse->onPhaseChanged(ctx, phase);
}
void CurseManager::update(CurseContext& ctx, double dt) {
    for (auto& a : active_) {
        try {
            a.curse->update(ctx, dt);
        } catch (const std::exception& e) {
            // A misbehaving curse must never take the game loop (or the timer) down.
            SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "curse update failed: %s", e.what());
        }
    }
}
void CurseManager::onDamage(CurseContext& ctx) {
    for (auto& a : active_) a.curse->onDamage(ctx);
}
void CurseManager::renderUnderlay(UIManager& ui, const CurseContext& ctx) const {
    for (const auto& a : active_) a.curse->renderUnderlay(ui, ctx);
}
void CurseManager::renderOverlay(UIManager& ui, const CurseContext& ctx) const {
    for (const auto& a : active_) a.curse->renderOverlay(ui, ctx);
}
char CurseManager::transformInput(char c) const {
    for (const auto& a : active_) c = a.curse->transformInput(c);
    return c;
}
bool CurseManager::masksInput() const {
    return std::any_of(active_.begin(), active_.end(), [](const ActiveCurse& a) { return a.curse->masksInput(); });
}
bool CurseManager::blocksBackspace() const {
    return std::any_of(active_.begin(), active_.end(), [](const ActiveCurse& a) { return a.curse->blocksBackspace(); });
}
bool CurseManager::reversesAnswer() const {
    return std::any_of(active_.begin(), active_.end(), [](const ActiveCurse& a) { return a.curse->reversesAnswer(); });
}
bool CurseManager::caseSensitive() const {
    return std::any_of(active_.begin(), active_.end(), [](const ActiveCurse& a) { return a.curse->caseSensitive(); });
}

} // namespace nm
