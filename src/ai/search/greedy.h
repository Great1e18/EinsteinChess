#ifndef EINSTEIN_AI_SEARCH_GREEDY_H
#define EINSTEIN_AI_SEARCH_GREEDY_H

#include "ai/evaluation/evaluator.h"
#include "core/state.h"

namespace einstein {

[[nodiscard]] std::optional<Move> greedySearch(const State &state, const Evaluator &evaluator);

} // namespace einstein

#endif
