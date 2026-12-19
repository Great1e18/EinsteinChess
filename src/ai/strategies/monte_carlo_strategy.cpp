#include "ai/strategies/monte_carlo_strategy.h"

#include "ai/search/monte_carlo.h"

#include <stdexcept>

namespace einstein {

MonteCarloStrategy::MonteCarloStrategy(int samplesPerMove, std::mt19937::result_type seed)
    : samplesPerMove_(samplesPerMove), rng_(seed) {
    if (samplesPerMove < 1)
        throw std::invalid_argument("Samples per move must be positive");
}

std::optional<Move> MonteCarloStrategy::chooseMove(const State &state, const SearchLimits &limits) {
    return monteCarloSearch(state, samplesPerMove_, rng_, limits);
}

} // namespace einstein
