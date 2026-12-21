#ifndef EINSTEIN_AI_MCTS_H
#define EINSTEIN_AI_MCTS_H
#include "ai/evaluation/evaluator.h"
#include "ai/search_limits.h"
#include "core/state.h"
#include <random>

namespace einstein {
// One iteration follows a tree path and backs up one leaf value.
[[nodiscard]] std::optional<Move> mctsSearch(const State &state, int iterations, std::mt19937 &rng,
                                             const SearchLimits &limits = {},
                                             const Evaluator *evaluator = nullptr);
} // namespace einstein
#endif
