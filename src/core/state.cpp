#include "core/state.h"

#include "core/rules.h"

namespace einstein {

Phase phase(const State &state) {
    if (winner(state.board)) {
        return Phase::Finished;
    }
    return state.dice ? Phase::AwaitingMove : Phase::AwaitingRoll;
}

} // namespace einstein
