#include "ai/search/monte_carlo.h"

#include "core/random.h"
#include "core/rules.h"

#include <algorithm>
#include <stdexcept>
#include <vector>

namespace einstein {
namespace {

std::optional<Color> rollout(Board board, Color turn, std::mt19937 &rng,
                             const SearchLimits &limits) {
    while (true) {
        if (limits.expired())
            return std::nullopt;
        const int dice = rollDice(rng);
        const auto moves = legalMoves(board, turn, dice);
        std::uniform_int_distribution<std::size_t> index(0, moves.size() - 1);
        board = applyMove(board, turn, dice, moves[index(rng)]).value();
        if (auto result = winner(board)) {
            if (limits.stats)
                ++limits.stats->rollouts;
            return *result;
        }
        turn = turn == Color::Red ? Color::Blue : Color::Red;
    }
}

} // namespace

std::optional<Move> monteCarloSearch(const State &state, int samplesPerMove, std::mt19937 &rng,
                                     const SearchLimits &limits) {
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
    if (limits.deadline) {
        std::vector<Board> children;
        for (auto move : moves) {
            children.push_back(applyMove(state.board, state.turn, *state.dice, move).value());
            if (winner(children.back()))
                return move;
        }
        std::vector<int> wins(moves.size());
        Move best = moves.front();
        // Only publish a result after every candidate has had an equal number of trials.
        for (int round = 0; round < samplesPerMove; ++round) {
            for (std::size_t i = 0; i < moves.size(); ++i) {
                auto result = rollout(children[i], opponent, rng, limits);
                if (!result || limits.expired())
                    return best;
                wins[i] += *result == state.turn;
            }
            best = moves[std::max_element(wins.begin(), wins.end()) - wins.begin()];
        }
        return best;
    }
    // Preserve the random stream of fixed-sample experiments.
    int bestWins = -1;
    Move best = moves.front();
    for (auto move : moves) {
        const auto next = applyMove(state.board, state.turn, *state.dice, move).value();
        if (winner(next))
            return move;
        int wins = 0;
        for (int i = 0; i < samplesPerMove; ++i) {
            wins += rollout(next, opponent, rng, limits) == state.turn;
        }
        if (wins > bestWins) {
            bestWins = wins;
            best = move;
        }
    }
    return best;
}

} // namespace einstein
