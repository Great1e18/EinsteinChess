#ifndef EINSTEIN_CORE_STATE_H
#define EINSTEIN_CORE_STATE_H

#include "core/board.h"

namespace einstein {

struct State {
    Board board;
    Color turn = Color::Red; // On a finished board, keep the last mover.
    std::optional<int> dice;
};

enum class Phase { AwaitingRoll, AwaitingMove, Finished };

Phase phase(const State &state);

} // namespace einstein

#endif
