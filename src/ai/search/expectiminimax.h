#ifndef EINSTEIN_AI_SEARCH_EXPECTIMINIMAX_H
#define EINSTEIN_AI_SEARCH_EXPECTIMINIMAX_H

#include "ai/evaluation/evaluator.h"
#include "ai/search_limits.h"
#include "core/state.h"

namespace einstein {

// Depth counts moves, including the root move. Rolling does not consume depth.
[[nodiscard]] std::optional<Move> expectiminimaxSearch(const State &state,
                                                       const Evaluator &evaluator, int depth,
                                                       const SearchLimits &limits = {});

} // namespace einstein

#endif
