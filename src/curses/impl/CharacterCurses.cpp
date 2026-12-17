// Letters, Special Characters, Case Sensitive and Extra Digit: curses that
// only change how sequences are generated / checked.
#include "curses/Curses.h"
#include <algorithm>

namespace nm {

void LettersCurse::modifySpec(SequenceSpec& spec) const {
    spec.letters = true;
    if (!spec.uppercase && !spec.lowercase) spec.uppercase = true;
    spec.minLetters = std::max(spec.minLetters, std::max(1, spec.length / 3));
}

void SpecialCharactersCurse::modifySpec(SequenceSpec& spec) const {
    spec.specials = true;
    spec.minSpecials = std::max(spec.minSpecials, std::max(1, spec.length / 4));
}

void CaseSensitiveCurse::modifySpec(SequenceSpec& spec) const {
    spec.letters = true;
    spec.uppercase = true;
    spec.lowercase = true;
    spec.requireMixedCase = true;
    spec.minLetters = std::max(spec.minLetters, std::max(2, spec.length / 3));
}

void ExtraDigitCurse::modifySpec(SequenceSpec& spec) const {
    spec.extraDigits += amount_;
}

} // namespace nm
