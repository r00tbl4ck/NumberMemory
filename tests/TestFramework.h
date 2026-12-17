#pragma once
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace nmtest {

struct TestCase {
    const char* name;
    std::function<void()> fn;
};

std::vector<TestCase>& registry();
void reportFailure(const char* file, int line, const std::string& msg);
int currentChecks();

struct Registrar {
    Registrar(const char* name, std::function<void()> fn) { registry().push_back({name, std::move(fn)}); }
};

void countCheck();

} // namespace nmtest

#define NM_CAT2(a, b) a##b
#define NM_CAT(a, b) NM_CAT2(a, b)
#define TEST(name)                                                                       \
    static void name();                                                                  \
    static ::nmtest::Registrar NM_CAT(reg_, name)(#name, &name);                         \
    static void name()

#define CHECK(cond)                                                                      \
    do {                                                                                 \
        ::nmtest::countCheck();                                                          \
        if (!(cond)) ::nmtest::reportFailure(__FILE__, __LINE__, "CHECK(" #cond ")");     \
    } while (0)

#define CHECK_NEAR(a, b, eps)                                                            \
    do {                                                                                 \
        ::nmtest::countCheck();                                                          \
        const double va_ = (a), vb_ = (b);                                               \
        if (std::abs(va_ - vb_) > (eps))                                                 \
            ::nmtest::reportFailure(__FILE__, __LINE__,                                  \
                                    "CHECK_NEAR(" #a ", " #b "): " + std::to_string(va_) + \
                                        " vs " + std::to_string(vb_));                   \
    } while (0)

#define REQUIRE(cond)                                                                    \
    do {                                                                                 \
        ::nmtest::countCheck();                                                          \
        if (!(cond)) {                                                                   \
            ::nmtest::reportFailure(__FILE__, __LINE__, "REQUIRE(" #cond ")");          \
            return;                                                                      \
        }                                                                                \
    } while (0)
