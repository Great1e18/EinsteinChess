#include "game/game.h"

#include "core/random.h"
#include "core/rules.h"

#include <stdexcept>

namespace einstein {

Game::Game(const Board &board, const std::mt19937 &rng)
    : state_{board, Color::Red, std::nullopt}, rng_(rng) {
    // Every playable board has a legal red move for any roll, including 1.
    if (legalMoves(board, Color::Red, 1).empty()) {
        throw std::invalid_argument("A new game requires a playable board");
    }
}

Phase Game::phase() const { return einstein::phase(state_); }

std::optional<Color> Game::winner() const { return einstein::winner(state_.board); }

RollResult Game::rollDice() {
    const Phase current = phase();
    if (current == Phase::Finished) {
        return RollResult::GameFinished;
    }
    if (current == Phase::AwaitingMove) {
        return RollResult::AlreadyRolled;
    }
    state_.dice = einstein::rollDice(rng_);
    return RollResult::Success;
}

PlayResult Game::play(Move move) {
    const Phase current = phase();
    if (current == Phase::Finished) {
        return PlayResult::GameFinished;
    }
    if (current == Phase::AwaitingRoll) {
        return PlayResult::DiceNotRolled;
    }
    auto next = applyMove(state_.board, state_.turn, *state_.dice, move);
    if (!next) {
        return PlayResult::IllegalMove;
    }

    state_.board = *next;
    state_.dice.reset();
    if (!winner()) {
        state_.turn = state_.turn == Color::Red ? Color::Blue : Color::Red;
    }
    return PlayResult::Success;
}

} // namespace einstein
