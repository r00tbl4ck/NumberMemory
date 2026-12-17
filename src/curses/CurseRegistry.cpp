#include "curses/CurseRegistry.h"
#include "core/Config.h"
#include "curses/Curses.h"

namespace nm {

const std::array<CurseInfo, kCurseCount>& allCurses() {
    static const std::array<CurseInfo, kCurseCount> infos{{
        {CurseId::Letters, "letters", "Letters", "Letters infiltrate the sequence."},
        {CurseId::SpecialCharacters, "special_characters", "Special Characters", "Symbols like # % & creep in."},
        {CurseId::CaseSensitive, "case_sensitive", "Case Sensitive", "Mixed-case letters; case must match."},
        {CurseId::ReverseInput, "reverse_input", "Reverse Input", "Type the sequence backwards."},
        {CurseId::ExtraDigit, "extra_digit", "Extra Digit", "Additional digits lengthen every sequence."},
        {CurseId::UpsideDown, "upside_down", "Upside Down", "The sequence is rotated or inverted."},
        {CurseId::MemoryLeak, "memory_leak", "Memory Leak", "Typed characters vanish or get erased."},
        {CurseId::PhantomEcho, "phantom_echo", "Phantom Echo", "A ghost of the previous sequence lingers."},
        {CurseId::CorruptedInput, "corrupted_input", "Corrupted Input", "Number keys are swapped. Read the map."},
        {CurseId::Blindfolded, "blindfolded", "Blindfolded Typing", "Input is hidden and backspace is disabled."},
        {CurseId::PhantomCursors, "phantom_cursors", "Phantom Cursors", "Fake cursors haunt the interface."},
        {CurseId::ShatteredScreen, "shattered_screen", "Shattered Screen", "Cracks, distortion and glitch bursts."},
        {CurseId::FlyingDistractions, "flying_distractions", "Flying Distractions", "Erratic objects fly across the window."},
        {CurseId::UnstableInterface, "unstable_interface", "Unstable Interface", "The answer box flees across the screen."},
        {CurseId::SystemIntrusion, "system_intrusion", "System Intrusion", "Hackers breach the system mid-round."},
    }};
    return infos;
}

const CurseInfo& curseInfo(CurseId id) { return allCurses()[static_cast<size_t>(id)]; }

std::optional<CurseId> curseFromKey(std::string_view key) {
    for (const auto& c : allCurses())
        if (c.key == key) return c.id;
    return std::nullopt;
}

std::unique_ptr<Curse> createCurse(CurseId id, const GameConfig& config) {
    switch (id) {
    case CurseId::Letters: return std::make_unique<LettersCurse>();
    case CurseId::SpecialCharacters: return std::make_unique<SpecialCharactersCurse>();
    case CurseId::CaseSensitive: return std::make_unique<CaseSensitiveCurse>();
    case CurseId::ReverseInput: return std::make_unique<ReverseInputCurse>();
    case CurseId::ExtraDigit: return std::make_unique<ExtraDigitCurse>(config.schizo.extraDigitAmount);
    case CurseId::UpsideDown: return std::make_unique<UpsideDownCurse>();
    case CurseId::MemoryLeak: return std::make_unique<MemoryLeakCurse>();
    case CurseId::PhantomEcho: return std::make_unique<PhantomEchoCurse>();
    case CurseId::CorruptedInput: return std::make_unique<CorruptedInputCurse>();
    case CurseId::Blindfolded: return std::make_unique<BlindfoldedCurse>();
    case CurseId::PhantomCursors: return std::make_unique<PhantomCursorsCurse>();
    case CurseId::ShatteredScreen: return std::make_unique<ShatteredScreenCurse>();
    case CurseId::FlyingDistractions: return std::make_unique<FlyingDistractionsCurse>();
    case CurseId::UnstableInterface: return std::make_unique<UnstableInterfaceCurse>();
    case CurseId::SystemIntrusion: return std::make_unique<SystemIntrusionCurse>(config.hack.triggerChance);
    case CurseId::Count: break;
    }
    return nullptr;
}

} // namespace nm
