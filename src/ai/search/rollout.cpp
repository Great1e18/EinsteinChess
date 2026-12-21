#include "ai/search/rollout.h"
#include "core/random.h"
#include "core/rules.h"
namespace einstein {
std::optional<Color> randomRollout(Board board, Color turn, std::mt19937 &rng,
                                   const SearchLimits &limits, std::optional<int> firstRoll) {
    while (true) {
        if (limits.expired())
            return std::nullopt;
        const int dice = firstRoll ? *firstRoll : rollDice(rng);
        firstRoll.reset();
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

} // namespace einstein
