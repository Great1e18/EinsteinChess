#ifndef EINSTEIN_AI_SEARCH_MONTE_CARLO_H
#define EINSTEIN_AI_SEARCH_MONTE_CARLO_H

#include "ai/search_limits.h"
#include "core/state.h"

#include <random>

namespace einstein {

[[nodiscard]] std::optional<Move> monteCarloSearch(const State &state, int samplesPerMove,
                                                   std::mt19937 &rng,
                                                   const SearchLimits &limits = {});

} // namespace einstein

#endif
