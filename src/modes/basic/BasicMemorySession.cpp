#include "modes/basic/BasicMemorySession.h"
#include <algorithm>
#include <cmath>

namespace nm {

BasicMemorySession::BasicMemorySession(const BasicSettings& settings, const BasicRules& rules, Rng& rng)
    : settings_(settings), rules_(rules), rng_(rng) {
    settings_.sanitize();
}

void BasicMemorySession::reset() {
    sequence_.clear();
    memorizeTime_ = 0.0;
    streak_ = bestStreak_ = round_ = correct_ = 0;
}

SequenceSpec BasicMemorySession::currentSpec() const {
    SequenceSpec spec;
    spec.digits = settings_.numbers;
    spec.letters = settings_.letters;
    spec.specials = settings_.specials;
    spec.uppercase = settings_.uppercase;
    spec.lowercase = settings_.lowercase;
    spec.requireMixedCase = settings_.letters && settings_.uppercase && settings_.lowercase;
    return spec;
}

void BasicMemorySession::beginRound() {
    ++round_;
    int length = settings_.randomLength ? rng_.range(settings_.minLength, settings_.maxLength) : settings_.fixedLength;
    double time = settings_.randomTime ? rng_.real(settings_.minTime, settings_.maxTime) : settings_.memorizeTime;
    if (settings_.progressive) {
        length += streak_ / rules_.progressiveEvery;
        time *= std::pow(rules_.progressiveTimeFactor, streak_);
    }
    SequenceSpec spec = currentSpec();
    spec.length = std::clamp(length, 1, rules_.maxLength);
    memorizeTime_ = std::max(rules_.minMemorizeTime, time);
    sequence_ = SequenceGenerator::generate(spec, rng_);
}

BasicRoundResult BasicMemorySession::submit(const std::string& answer) {
    BasicRoundResult r;
    r.expected = sequence_;
    r.given = answer;
    r.correct = answersMatch(sequence_, answer, settings_.caseSensitive);
    if (r.correct) {
        ++correct_;
        ++streak_;
        if (streak_ > bestStreak_) {
            bestStreak_ = streak_;
            r.newBestStreak = true;
        }
    } else {
        streak_ = 0;
    }
    r.streak = streak_;
    return r;
}

} // namespace nm
