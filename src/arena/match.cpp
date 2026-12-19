#include "arena/match.h"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace einstein::arena {

void Timing::add(const Timing &other) {
    total += other.total;
    longest = std::max(longest, other.longest);
    calls += other.calls;
}
GameResult playGame(Game game, Strategy &red, Strategy &blue, TimeControl time) {
    if (time.limit.count() < 0 || time.reserve.count() < 0 ||
        (time.reserve.count() && time.reserve >= time.limit))
        throw std::invalid_argument("Invalid time control");
    Timing redTime, blueTime;
    int plies = 0;
    while (!game.winner()) {
        if (game.rollDice() != RollResult::Success)
            throw std::logic_error("Expected a fresh turn");
        Strategy &player = game.state().turn == Color::Red ? red : blue;
        const bool redTurn = game.state().turn == Color::Red;
        SearchLimits limits;
        const auto start = SearchLimits::Clock::now();
        if (time.limit.count())
            limits.deadline = start + time.limit - time.reserve;
        const auto move = player.chooseMove(game.state(), limits);
        const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
            SearchLimits::Clock::now() - start);
        (redTurn ? redTime : blueTime).add({elapsed, elapsed, 1});
        if (time.limit.count() && elapsed > time.limit)
            return {redTurn ? Color::Blue : Color::Red, WinReason::Timeout, plies, redTime,
                    blueTime};
        if (!move || game.play(*move) != PlayResult::Success) {
            const std::string side = game.state().turn == Color::Red ? "red" : "blue";
            throw std::logic_error(side + " returned no legal move at ply " +
                                   std::to_string(plies + 1));
        }
        ++plies;
    }

    const Color winner = *game.winner();
    const auto &board = game.state().board;
    const int goal = winner == Color::Red ? boardSize - 1 : 0;
    const auto piece = board.at({goal, goal});
    const bool corner = piece && piece->color == winner;
    const Color loser = winner == Color::Red ? Color::Blue : Color::Red;
    for (int number = 1; number <= piecesPerSide; ++number) {
        if (board.find({loser, number}))
            return {winner, WinReason::Corner, plies, redTime, blueTime};
    }
    return {winner, corner ? WinReason::Both : WinReason::Elimination, plies, redTime, blueTime};
}

} // namespace einstein::arena
