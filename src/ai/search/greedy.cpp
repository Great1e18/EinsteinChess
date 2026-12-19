#include "ai/search/greedy.h"

#include "core/rules.h"

namespace einstein {

std::optional<Move> greedySearch(const State &state, const Evaluator &evaluator) {
    if (!state.dice)
        return std::nullopt;

    const bool red = state.turn == Color::Red;
    const Color nextPlayer = red ? Color::Blue : Color::Red;
    std::optional<Move> best;
    double bestScore = 0;
    for (Move move : legalMoves(state.board, state.turn, *state.dice)) {
        const Board next = applyMove(state.board, state.turn, *state.dice, move).value();
        const double score = evaluator.evaluate(next, nextPlayer);
        if (score == (red ? 1.0 : -1.0))
            return move;

        // Strict comparisons keep the first move on ties.
        if (!best || (red ? score > bestScore : score < bestScore)) {
            best = move;
            bestScore = score;
        }
    }
    return best;
}

} // namespace einstein
