#pragma once
#include "core/TimeSource.h"
#include <map>
#include <memory>
#include <string>

namespace nm {

// Deadline-based countdown. It never accumulates ticks: remaining time is
// always computed as (deadline - now) from a high resolution clock, so it
// cannot "freeze" because some other system skipped an update. Pausing stores
// the exact remaining time and resuming creates a fresh deadline from it.
class Countdown {
public:
    enum class State { Idle, Running, Paused, Finished };

    explicit Countdown(const TimeSource& time) : time_(&time) {}

    void start(double durationSeconds);
    void pause();
    void resume();
    void stop();

    double remaining() const;
    double elapsed() const { return duration_ - remaining(); }
    double duration() const { return duration_; }
    // 1.0 at start, 0.0 at expiry.
    double fractionRemaining() const;

    State state() const { return state_; }
    bool isRunning() const { return state_ == State::Running; }
    bool isPaused() const { return state_ == State::Paused; }
    bool isActive() const { return state_ == State::Running || state_ == State::Paused; }

    // True when running and the deadline has passed.
    bool expired() const;
    // Returns true exactly once when the countdown expires, then moves it to
    // Finished. This replaces callbacks, so duplicates are impossible.
    bool consumeExpiry();

private:
    const TimeSource* time_;
    State state_ = State::Idle;
    double duration_ = 0.0;
    double deadline_ = 0.0;
    double pausedRemaining_ = 0.0;
};

// Registry of named countdowns. A key always maps to exactly one countdown, so
// asking for the same key twice can never create a duplicate timer. States
// release their keys when they exit, which guarantees cleanup when the
// player leaves a mode.
class TimerManager {
public:
    explicit TimerManager(const TimeSource& time) : time_(time) {}

    Countdown& acquire(const std::string& key);
    bool has(const std::string& key) const { return timers_.count(key) != 0; }
    void release(const std::string& key);
    void releaseAll();
    size_t count() const { return timers_.size(); }
    size_t activeCount() const;

    const TimeSource& time() const { return time_; }

private:
    const TimeSource& time_;
    std::map<std::string, std::unique_ptr<Countdown>> timers_;
};

} // namespace nm
