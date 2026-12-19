#include "ai/search/expectiminimax.h"

#include "core/rules.h"

#include <stdexcept>

namespace einstein {
namespace {

struct Decision {
    Move move;
    double score;
};

// Decision node with known dice. All values are from Red's perspective.
std::optional<Decision> decide(const Board &board, Color turn, int dice, int depth,
                               const Evaluator &evaluator) {
    const bool red = turn == Color::Red;
    const Color opponent = red ? Color::Blue : Color::Red;
    std::optional<Decision> best;
    for (auto move : legalMoves(board, turn, dice)) {
        const Board next = applyMove(board, turn, dice, move).value();
        if (winner(next))
            return Decision{move, red ? 1.0 : -1.0};

        double score = 0;
        if (depth == 1) {
            score = evaluator.evaluate(next, opponent);
        } else {
            // Chance node: the opponent chooses only after seeing their roll.
            for (int roll = 1; roll <= piecesPerSide; ++roll) {
                score += decide(next, opponent, roll, depth - 1, evaluator).value().score;
            }
            score /= piecesPerSide;
        }
        if (!best || (red ? score > best->score : score < best->score)) {
            best = Decision{move, score};
        }
    }
    return best;
}

} // namespace

std::optional<Move> expectiminimaxSearch(const State &state, const Evaluator &evaluator,
                                         int depth) {
    if (depth < 1)
        throw std::invalid_argument("Depth must be positive");
    if (!state.dice)
        return std::nullopt;
    const auto decision = decide(state.board, state.turn, *state.dice, depth, evaluator);
    if (!decision)
        return std::nullopt;
    return decision->move;
}

} // namespace einstein
