#include "core/TimeSource.h"
#include <SDL3/SDL.h>

namespace nm {

PerformanceTimeSource::PerformanceTimeSource()
    : start_(SDL_GetPerformanceCounter()), frequency_(SDL_GetPerformanceFrequency()) {}

double PerformanceTimeSource::now() const {
    const std::uint64_t elapsed = SDL_GetPerformanceCounter() - start_;
    // Split into whole seconds + remainder to keep full precision for long sessions.
    const std::uint64_t whole = elapsed / frequency_;
    const std::uint64_t rem = elapsed % frequency_;
    return static_cast<double>(whole) + static_cast<double>(rem) / static_cast<double>(frequency_);
}

} // namespace nm
