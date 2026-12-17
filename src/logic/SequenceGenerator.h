#pragma once
#include "core/Random.h"
#include <string>
#include <string_view>

namespace nm {

struct SequenceSpec {
    int length = 4;
    bool digits = true;
    bool letters = false;
    bool specials = false;
    bool uppercase = true;
    bool lowercase = false;
    int minLetters = 0;  // guaranteed letters (when letters are enabled)
    int minSpecials = 0; // guaranteed specials (when specials are enabled)
    bool requireMixedCase = false; // at least one upper and one lower letter
    int extraDigits = 0; // additional digits appended on top of length (Extra Digit curse)
};

namespace charset {
inline constexpr std::string_view Digits = "0123456789";
inline constexpr std::string_view Upper = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
inline constexpr std::string_view Lower = "abcdefghijklmnopqrstuvwxyz";
inline constexpr std::string_view Specials = "!@#$%&*?+=<>/^~";
bool isDigit(char c);
bool isLetter(char c);
bool isSpecial(char c);
} // namespace charset

class SequenceGenerator {
public:
    static std::string generate(const SequenceSpec& spec, Rng& rng);
};

// Answer comparison shared by both modes.
bool answersMatch(const std::string& expected, const std::string& given, bool caseSensitive);

} // namespace nm
