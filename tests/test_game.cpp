#include "game/game.h"

#include "core/random.h"
#include "core/rules.h"

#include <stdexcept>

using namespace einstein;

void check(bool ok, const char *message) {
    if (!ok) {
        throw std::runtime_error(message);
    }
}

void checkSameState(const State &a, const State &b) {
    check(a.turn == b.turn && a.dice == b.dice, "turn or dice changed");
    for (int row = 0; row < boardSize; ++row) {
        for (int col = 0; col < boardSize; ++col) {
            check(a.board.at({row, col}) == b.board.at({row, col}), "board changed");
        }
    }
}

void checkRejected(const Board &board) {
    try {
        Game game(board, std::mt19937(42));
    } catch (const std::invalid_argument &) {
        return;
    }
    throw std::runtime_error("unplayable board accepted");
}

int main() {
    checkRejected(Board{});
    Board board;
    check(board.place({2, 2}, {Color::Red, 3}), "red setup");
    checkRejected(board);
    check(board.place({1, 1}, {Color::Blue, 6}), "blue setup");
    std::mt19937 reference(42);
    Game game(board, reference);
    const State start = game.state();
    check(game.phase() == Phase::AwaitingRoll && start.turn == Color::Red && !start.dice, "start");
    const Move redMove{{2, 2}, {3, 3}};
    check(game.play(redMove) == PlayResult::DiceNotRolled, "played before rolling");
    checkSameState(start, game.state());
    check(game.rollDice() == RollResult::Success && game.phase() == Phase::AwaitingMove,
          "first roll");
    const State rolled = game.state();
    check(rolled.dice == rollDice(reference), "wrong first roll");
    check(game.rollDice() == RollResult::AlreadyRolled, "reroll accepted");
    check(game.play({{2, 2}, {1, 1}}) == PlayResult::IllegalMove, "backward move accepted");
    checkSameState(rolled, game.state());
    check(game.play(redMove) == PlayResult::Success && game.state().turn == Color::Blue &&
              game.phase() == Phase::AwaitingRoll && !game.state().dice,
          "turn switch");
    check(game.rollDice() == RollResult::Success && game.state().dice == rollDice(reference),
          "second roll");
    check(game.play({{1, 1}, {0, 0}}) == PlayResult::Success, "winning move");
    const State end = game.state();
    check(game.phase() == Phase::Finished && game.winner() == Color::Blue &&
              end.turn == Color::Blue && !end.dice,
          "terminal state");
    check(game.rollDice() == RollResult::GameFinished &&
              game.play(redMove) == PlayResult::GameFinished,
          "action after win");
    checkSameState(end, game.state());
    checkRejected(end.board);

    // Replay a complete game against a reference stream, with a rejected reroll each turn.
    auto initial = initialBoard(orderedLayout, orderedLayout);
    check(initial.has_value(), "initial setup");
    Game full(*initial, reference);
    for (int i = 0; i < 100 && !full.winner(); ++i) {
        check(full.rollDice() == RollResult::Success && full.state().dice == rollDice(reference),
              "random stream diverged");
        check(full.rollDice() == RollResult::AlreadyRolled, "reroll accepted");
        const auto &state = full.state();
        const auto moves = legalMoves(state.board, state.turn, *state.dice);
        check(!moves.empty() && full.play(moves.front()) == PlayResult::Success,
              "legal move rejected");
    }
    check(full.phase() == Phase::Finished, "game failed to finish");
}
