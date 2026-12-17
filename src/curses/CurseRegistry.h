#pragma once
#include "curses/Curse.h"
#include <array>
#include <memory>
#include <optional>
#include <string_view>

namespace nm {

struct CurseInfo {
    CurseId id;
    std::string_view key;   // stable id used in save files
    std::string_view name;
    std::string_view description;
};

const std::array<CurseInfo, kCurseCount>& allCurses();
const CurseInfo& curseInfo(CurseId id);
std::optional<CurseId> curseFromKey(std::string_view key);
std::unique_ptr<Curse> createCurse(CurseId id, const GameConfig& config);

} // namespace nm
