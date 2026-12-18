#ifndef EINSTEIN_GAME_GAME_H
#define EINSTEIN_GAME_GAME_H

#include "core/state.h"

#include <random>

namespace einstein {

enum class RollResult { Success, AlreadyRolled, GameFinished };
enum class PlayResult { Success, DiceNotRolled, IllegalMove, GameFinished };

class Game {
  public:
    // Start red's turn with an independent copy of the engine.
    // Throws std::invalid_argument for empty or finished boards.
    Game(const Board &board, const std::mt19937 &rng);

    const State &state() const { return state_; }
    Phase phase() const;
    std::optional<Color> winner() const;

    [[nodiscard]] RollResult rollDice();
    [[nodiscard]] PlayResult play(Move move);

  private:
    State state_;
    std::mt19937 rng_;
};

} // namespace einstein

#endif
