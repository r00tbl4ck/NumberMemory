#pragma once
#include "core/Random.h"
#include <string>

namespace nm {

// Logic of a single System Intrusion: the override code, typed input and the
// attempt count. Timing is handled by the HackState through TimerManager.
class HackEvent {
public:
    HackEvent(std::string code, double timeLimit) : code_(std::move(code)), timeLimit_(timeLimit) {}

    static std::string generateCode(Rng& rng, int length);

    const std::string& code() const { return code_; }
    double timeLimit() const { return timeLimit_; }
    std::string& input() { return input_; }
    const std::string& input() const { return input_; }
    int failedAttempts() const { return failedAttempts_; }

    // Checks the typed input (case-insensitive). Wrong input is cleared.
    bool submit();

private:
    std::string code_;
    double timeLimit_;
    std::string input_;
    int failedAttempts_ = 0;
};

} // namespace nm
