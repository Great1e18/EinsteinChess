#include "ai/strategies/greedy_strategy.h"

#include "ai/evaluation/material_distance.h"
#include "ai/search/greedy.h"

#include <stdexcept>
#include <utility>

namespace einstein {

GreedyStrategy::GreedyStrategy() : GreedyStrategy(std::make_unique<MaterialDistanceEvaluator>()) {}

GreedyStrategy::GreedyStrategy(std::unique_ptr<Evaluator> evaluator)
    : evaluator_(std::move(evaluator)) {
    if (!evaluator_) {
        throw std::invalid_argument("Greedy strategy needs an evaluator");
    }
}

std::optional<Move> GreedyStrategy::chooseMove(const State &state, const SearchLimits &) {
    return greedySearch(state, *evaluator_);
}

} // namespace einstein
