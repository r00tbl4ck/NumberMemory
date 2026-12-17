#include "core/TimerManager.h"
#include <algorithm>

namespace nm {

void Countdown::start(double durationSeconds) {
    duration_ = std::max(0.0, durationSeconds);
    deadline_ = time_->now() + duration_;
    pausedRemaining_ = 0.0;
    state_ = State::Running;
}

void Countdown::pause() {
    if (state_ != State::Running) return;
    pausedRemaining_ = std::max(0.0, deadline_ - time_->now());
    state_ = State::Paused;
}

void Countdown::resume() {
    if (state_ != State::Paused) return;
    deadline_ = time_->now() + pausedRemaining_;
    state_ = State::Running;
}

void Countdown::stop() {
    state_ = State::Idle;
    pausedRemaining_ = 0.0;
}

double Countdown::remaining() const {
    switch (state_) {
    case State::Running: return std::max(0.0, deadline_ - time_->now());
    case State::Paused: return pausedRemaining_;
    default: return 0.0;
    }
}

double Countdown::fractionRemaining() const {
    if (duration_ <= 0.0) return 0.0;
    return std::clamp(remaining() / duration_, 0.0, 1.0);
}

bool Countdown::expired() const {
    return state_ == State::Running && time_->now() >= deadline_;
}

bool Countdown::consumeExpiry() {
    if (!expired()) return false;
    state_ = State::Finished;
    return true;
}

Countdown& TimerManager::acquire(const std::string& key) {
    auto it = timers_.find(key);
    if (it == timers_.end()) it = timers_.emplace(key, std::make_unique<Countdown>(time_)).first;
    return *it->second;
}

void TimerManager::release(const std::string& key) { timers_.erase(key); }

void TimerManager::releaseAll() { timers_.clear(); }

size_t TimerManager::activeCount() const {
    return static_cast<size_t>(std::count_if(timers_.begin(), timers_.end(),
                                             [](const auto& kv) { return kv.second->isActive(); }));
}

} // namespace nm
