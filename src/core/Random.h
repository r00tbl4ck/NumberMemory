#pragma once
#include <cstdint>
#include <algorithm>
#include <random>
#include <vector>

namespace nm {

// Small wrapper around a 64-bit Mersenne Twister. Each subsystem that needs
// randomness receives a reference to an Rng so it can be seeded in tests.
class Rng {
public:
    explicit Rng(std::uint64_t seed = std::random_device{}()) : engine_(seed) {}

    void seed(std::uint64_t s) { engine_.seed(s); }

    int range(int lo, int hi) { // inclusive
        if (hi < lo) std::swap(lo, hi);
        return std::uniform_int_distribution<int>(lo, hi)(engine_);
    }
    double real(double lo, double hi) {
        if (hi < lo) std::swap(lo, hi);
        if (hi == lo) return lo;
        return std::uniform_real_distribution<double>(lo, hi)(engine_);
    }
    float realf(float lo, float hi) { return static_cast<float>(real(lo, hi)); }
    bool chance(double p) { return real(0.0, 1.0) < p; }
    int sign() { return chance(0.5) ? 1 : -1; }

    template <typename T>
    const T& pick(const std::vector<T>& v) { return v[static_cast<size_t>(range(0, static_cast<int>(v.size()) - 1))]; }

    template <typename It>
    void shuffle(It first, It last) { std::shuffle(first, last, engine_); }

    std::mt19937_64& engine() { return engine_; }

private:
    std::mt19937_64 engine_;
};

} // namespace nm
