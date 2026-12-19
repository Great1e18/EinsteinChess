#include "ai/strategies/random_strategy.h"

#include "core/rules.h"

#include <cstddef>

namespace einstein {

RandomStrategy::RandomStrategy(std::mt19937::result_type seed) : rng_(seed) {}

std::optional<Move> RandomStrategy::chooseMove(const State &state, const SearchLimits &) {
    if (!state.dice) {
        return std::nullopt;
    }

    const auto moves = legalMoves(state.board, state.turn, *state.dice);
    if (moves.empty()) {
        return std::nullopt;
    }

    // Each legal move has equal probability, even when pieces have different mobility.
    std::uniform_int_distribution<std::size_t> index(0, moves.size() - 1);
    return moves[index(rng_)];
}

} // namespace einstein
