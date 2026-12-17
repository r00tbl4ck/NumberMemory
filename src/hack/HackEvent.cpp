#include "hack/HackEvent.h"
#include "logic/SequenceGenerator.h"

namespace nm {

std::string HackEvent::generateCode(Rng& rng, int length) {
    // Uppercase + digits, without easily confused glyphs.
    static constexpr std::string_view kChars = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    std::string s;
    for (int i = 0; i < length; ++i) s += kChars[static_cast<size_t>(rng.range(0, static_cast<int>(kChars.size()) - 1))];
    return s;
}

bool HackEvent::submit() {
    if (answersMatch(code_, input_, false)) return true;
    ++failedAttempts_;
    input_.clear();
    return false;
}

} // namespace nm
