#ifndef EINSTEIN_AI_MCTS_H
#define EINSTEIN_AI_MCTS_H
#include "ai/search_limits.h"
#include "core/state.h"
#include <random>

namespace einstein {
// One iteration follows a tree path and backs up one terminal outcome.
[[nodiscard]] std::optional<Move> mctsSearch(const State &state, int iterations, std::mt19937 &rng,
                                             const SearchLimits &limits = {});
} // namespace einstein
#endif
