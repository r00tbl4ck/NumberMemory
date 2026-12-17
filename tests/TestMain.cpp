#include "TestFramework.h"
#include <chrono>
#include <cstring>

namespace nmtest {
namespace {
int g_failures = 0;
int g_checks = 0;
bool g_currentFailed = false;
} // namespace

std::vector<TestCase>& registry() {
    static std::vector<TestCase> r;
    return r;
}
void countCheck() { ++g_checks; }
int currentChecks() { return g_checks; }
void reportFailure(const char* file, int line, const std::string& msg) {
    ++g_failures;
    g_currentFailed = true;
    std::printf("    FAIL %s:%d  %s\n", file, line, msg.c_str());
}

} // namespace nmtest

int main(int argc, char** argv) {
    using namespace nmtest;
    const char* filter = argc > 1 ? argv[1] : nullptr;
    int run = 0, failedTests = 0;
    for (auto& t : registry()) {
        if (filter && !std::strstr(t.name, filter)) continue;
        g_currentFailed = false;
        const auto start = std::chrono::steady_clock::now();
        std::printf("[ RUN  ] %s\n", t.name);
        std::fflush(stdout);
        try {
            t.fn();
        } catch (const std::exception& e) {
            reportFailure(__FILE__, __LINE__, std::string("exception: ") + e.what());
        }
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
        std::printf("[ %s ] %s (%lld ms)\n", g_currentFailed ? "FAIL" : " OK ", t.name, static_cast<long long>(ms));
        ++run;
        if (g_currentFailed) ++failedTests;
    }
    std::printf("\n%d tests, %d checks, %d failed tests, %d failed checks\n", run, g_checks, failedTests, g_failures);
    return failedTests == 0 ? 0 : 1;
}
