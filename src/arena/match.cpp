#include "arena/match.h"

#include <stdexcept>
#include <string>

namespace einstein::arena {

GameResult playGame(Game game, Strategy &red, Strategy &blue) {
    int plies = 0;
    while (!game.winner()) {
        if (game.rollDice() != RollResult::Success)
            throw std::logic_error("Expected a fresh turn");
        Strategy &player = game.state().turn == Color::Red ? red : blue;
        const auto move = player.chooseMove(game.state());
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
            return {winner, WinReason::Corner, plies};
    }
    return {winner, corner ? WinReason::Both : WinReason::Elimination, plies};
}

} // namespace einstein::arena
