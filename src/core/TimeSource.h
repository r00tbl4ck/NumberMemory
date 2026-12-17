#pragma once
#include <cstdint>

namespace nm {

// Abstract monotonic clock in seconds. The game uses the SDL performance
// counter; tests use a manual clock so timer behaviour is deterministic.
class TimeSource {
public:
    virtual ~TimeSource() = default;
    virtual double now() const = 0;
};

class PerformanceTimeSource final : public TimeSource {
public:
    PerformanceTimeSource();
    double now() const override;

private:
    std::uint64_t start_;
    std::uint64_t frequency_;
};

class ManualTimeSource final : public TimeSource {
public:
    double now() const override { return t_; }
    void advance(double seconds) { t_ += seconds; }
    void set(double t) { t_ = t; }

private:
    double t_ = 1000.0;
};

} // namespace nm
