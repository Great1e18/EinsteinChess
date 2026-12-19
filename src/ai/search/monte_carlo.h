#ifndef EINSTEIN_AI_SEARCH_MONTE_CARLO_H
#define EINSTEIN_AI_SEARCH_MONTE_CARLO_H

#include "core/state.h"

#include <random>

namespace einstein {

[[nodiscard]] std::optional<Move> monteCarloSearch(const State &state, int samplesPerMove,
                                                   std::mt19937 &rng);

} // namespace einstein

#endif
