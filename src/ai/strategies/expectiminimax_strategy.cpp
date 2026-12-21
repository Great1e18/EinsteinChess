#include "ai/strategies/expectiminimax_strategy.h"

#include "ai/evaluation/material_distance.h"
#include "ai/search/expectiminimax.h"

#include <stdexcept>
#include <utility>

namespace einstein {

ExpectiminimaxStrategy::ExpectiminimaxStrategy(int depth)
    : ExpectiminimaxStrategy(depth, std::make_unique<MaterialDistanceEvaluator>()) {}

ExpectiminimaxStrategy::ExpectiminimaxStrategy(int depth, std::unique_ptr<Evaluator> evaluator,
                                               SearchMode mode)
    : depth_(depth), mode_(mode), evaluator_(std::move(evaluator)) {
    if (depth < 1 || !evaluator_)
        throw std::invalid_argument("Expected positive depth and evaluator");
}

std::optional<Move> ExpectiminimaxStrategy::chooseMove(const State &state,
                                                       const SearchLimits &limits) {
    return expectiminimaxSearch(state, *evaluator_, depth_, limits, mode_);
}

} // namespace einstein
