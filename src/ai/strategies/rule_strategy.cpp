#include "ai/strategies/rule_strategy.h"

#include "core/rules.h"

namespace einstein {

std::optional<Move> RuleStrategy::chooseMove(const State &state, const SearchLimits &) {
    if (!state.dice)
        return std::nullopt;
    std::optional<Move> best;
    int priority = -1;
    for (auto move : legalMoves(state.board, state.turn, *state.dice)) {
        const auto next = applyMove(state.board, state.turn, *state.dice, move).value();
        if (winner(next))
            return move;
        const auto target = state.board.at(move.to);
        // Enemy capture > empty square > friendly capture. Keep first on ties.
        const int rank = !target ? 1 : (target->color == state.turn ? 0 : 2);
        if (rank > priority) {
            priority = rank;
            best = move;
        }
    }
    return best;
}

} // namespace einstein
