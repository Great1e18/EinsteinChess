#ifndef EINSTEIN_AI_SEARCH_LIMITS_H
#define EINSTEIN_AI_SEARCH_LIMITS_H

#include <chrono>
#include <optional>

namespace einstein {
struct SearchLimits {
    using Clock = std::chrono::steady_clock;
    std::optional<Clock::time_point> deadline;

    bool expired() const { return deadline && Clock::now() >= *deadline; }
};
} // namespace einstein
#endif
