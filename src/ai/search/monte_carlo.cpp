#include "ai/search/monte_carlo.h"

#include "ai/search/rollout.h"
#include "core/rules.h"

#include <algorithm>
#include <stdexcept>
#include <vector>

namespace einstein {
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
                auto result = randomRollout(children[i], opponent, rng, limits);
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
            wins += randomRollout(next, opponent, rng, limits) == state.turn;
        }
        if (wins > bestWins) {
            bestWins = wins;
            best = move;
        }
    }
    return best;
}

} // namespace einstein
