#ifndef EINSTEIN_AI_SEARCH_LIMITS_H
#define EINSTEIN_AI_SEARCH_LIMITS_H

#include <chrono>
#include <cstdint>
#include <optional>

namespace einstein {
struct SearchStats {
    std::uint64_t nodes = 0, evaluations = 0, rollouts = 0, iterations = 0, cutoffs = 0;
    std::optional<double> rootScore;
    int completedDepth = 0;
};
struct SearchLimits {
    using Clock = std::chrono::steady_clock;
    std::optional<Clock::time_point> deadline;
    SearchStats *stats = nullptr; // Optional caller-owned counters for one decision.

    bool expired() const { return deadline && Clock::now() >= *deadline; }
};
} // namespace einstein
#endif
