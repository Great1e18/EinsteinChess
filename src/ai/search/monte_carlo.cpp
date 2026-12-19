#include "ai/search/monte_carlo.h"

#include "core/random.h"
#include "core/rules.h"

#include <stdexcept>

namespace einstein {
namespace {

Color rollout(Board board, Color turn, std::mt19937 &rng) {
    while (true) {
        const int dice = rollDice(rng);
        const auto moves = legalMoves(board, turn, dice);
        std::uniform_int_distribution<std::size_t> index(0, moves.size() - 1);
        board = applyMove(board, turn, dice, moves[index(rng)]).value();
        if (auto result = winner(board))
            return *result;
        turn = turn == Color::Red ? Color::Blue : Color::Red;
    }
}

} // namespace

std::optional<Move> monteCarloSearch(const State &state, int samplesPerMove, std::mt19937 &rng) {
    if (samplesPerMove < 1)
        throw std::invalid_argument("Samples per move must be positive");
    if (!state.dice)
        return std::nullopt;
    const auto moves = legalMoves(state.board, state.turn, *state.dice);
    if (moves.empty())
        return std::nullopt;
    if (moves.size() == 1)
        return moves.front();

    const Color opponent = state.turn == Color::Red ? Color::Blue : Color::Red;
    int bestWins = -1;
    Move best = moves.front();
    for (auto move : moves) {
        const auto next = applyMove(state.board, state.turn, *state.dice, move).value();
        if (winner(next))
            return move;
        int wins = 0;
        for (int i = 0; i < samplesPerMove; ++i) {
            wins += rollout(next, opponent, rng) == state.turn;
        }
        if (wins > bestWins) {
            bestWins = wins;
            best = move;
        }
    }
    return best;
}

} // namespace einstein
