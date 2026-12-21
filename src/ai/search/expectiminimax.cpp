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
                               const Evaluator &evaluator, const SearchLimits &limits) {
    if (limits.stats)
        ++limits.stats->nodes;
    const bool red = turn == Color::Red;
    const Color opponent = red ? Color::Blue : Color::Red;
    std::optional<Decision> best;
    for (auto move : legalMoves(board, turn, dice)) {
        if (limits.expired())
            return std::nullopt;
        const Board next = applyMove(board, turn, dice, move).value();
        if (winner(next))
            return Decision{move, red ? 1.0 : -1.0};

        double score = 0;
        if (depth == 1) {
            if (limits.stats)
                ++limits.stats->evaluations;
            score = evaluator.evaluate(next, opponent);
        } else {
            // Chance node: the opponent chooses only after seeing their roll.
            for (int roll = 1; roll <= piecesPerSide; ++roll) {
                auto child = decide(next, opponent, roll, depth - 1, evaluator, limits);
                if (!child)
                    return std::nullopt;
                score += child->score;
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

std::optional<Move> expectiminimaxSearch(const State &state, const Evaluator &evaluator, int depth,
                                         const SearchLimits &limits) {
    if (depth < 1)
        throw std::invalid_argument("Depth must be positive");
    if (!state.dice)
        return std::nullopt;
    const auto moves = legalMoves(state.board, state.turn, *state.dice);
    if (moves.empty())
        return std::nullopt;
    if (moves.size() == 1)
        return moves.front();
    Move best = moves.front();
    // A partial layer cannot fairly compare the root moves.
    int layer = limits.deadline ? 1 : depth;
    while (true) {
        const auto result = decide(state.board, state.turn, *state.dice, layer, evaluator, limits);
        if (!result || limits.expired())
            break;
        best = result->move;
        if (limits.stats)
            limits.stats->completedDepth = layer;
        if (layer == depth || result->score == 1 || result->score == -1)
            break;
        ++layer;
    }
    return best;
}

} // namespace einstein
