#include "logic/SequenceGenerator.h"
#include <algorithm>
#include <cctype>

namespace nm {

namespace charset {
bool isDigit(char c) { return Digits.find(c) != std::string_view::npos; }
bool isLetter(char c) { return Upper.find(c) != std::string_view::npos || Lower.find(c) != std::string_view::npos; }
bool isSpecial(char c) { return Specials.find(c) != std::string_view::npos; }
} // namespace charset

namespace {
char pickFrom(std::string_view set, Rng& rng) {
    return set[static_cast<size_t>(rng.range(0, static_cast<int>(set.size()) - 1))];
}
} // namespace

std::string SequenceGenerator::generate(const SequenceSpec& specIn, Rng& rng) {
    SequenceSpec spec = specIn;
    spec.length = std::max(1, spec.length);
    if (!spec.digits && !spec.letters && !spec.specials) spec.digits = true;
    if (spec.letters && !spec.uppercase && !spec.lowercase) spec.uppercase = true;

    std::string letterSet;
    if (spec.letters) {
        if (spec.uppercase) letterSet += charset::Upper;
        if (spec.lowercase) letterSet += charset::Lower;
    }

    std::string out;
    out.reserve(static_cast<size_t>(spec.length));

    // 1. Guaranteed characters so enabled categories are actually present.
    if (spec.letters) {
        int want = std::max(spec.minLetters, 1);
        if (spec.requireMixedCase && spec.uppercase && spec.lowercase && want >= 1) {
            out += pickFrom(charset::Upper, rng);
            if (static_cast<int>(out.size()) < spec.length) out += pickFrom(charset::Lower, rng);
            want -= 2;
        }
        for (int i = 0; i < want && static_cast<int>(out.size()) < spec.length; ++i) out += pickFrom(letterSet, rng);
    }
    if (spec.specials) {
        int want = std::max(spec.minSpecials, 1);
        for (int i = 0; i < want && static_cast<int>(out.size()) < spec.length; ++i)
            out += pickFrom(charset::Specials, rng);
    }
    if (spec.digits && static_cast<int>(out.size()) < spec.length && (spec.letters || spec.specials))
        out += pickFrom(charset::Digits, rng);

    // 2. Fill the rest from the combined pool.
    std::string pool;
    if (spec.digits) pool += charset::Digits;
    pool += letterSet;
    if (spec.specials) pool += charset::Specials;
    while (static_cast<int>(out.size()) < spec.length) out += pickFrom(pool, rng);
    for (int i = 0; i < spec.extraDigits; ++i) out += pickFrom(charset::Digits, rng);

    rng.shuffle(out.begin(), out.end());
    return out;
}

bool answersMatch(const std::string& expected, const std::string& given, bool caseSensitive) {
    if (expected.size() != given.size()) return false;
    for (size_t i = 0; i < expected.size(); ++i) {
        char a = expected[i], b = given[i];
        if (!caseSensitive) {
            a = static_cast<char>(std::tolower(static_cast<unsigned char>(a)));
            b = static_cast<char>(std::tolower(static_cast<unsigned char>(b)));
        }
        if (a != b) return false;
    }
    return true;
}

} // namespace nm
