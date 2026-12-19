#ifndef EINSTEIN_AI_STRATEGY_H
#define EINSTEIN_AI_STRATEGY_H

#include "core/state.h"

#include <optional>

namespace einstein {

class Strategy {
  public:
    virtual ~Strategy() = default;

    // Choose a legal move for the current roll, or nullopt if none is available.
    [[nodiscard]] virtual std::optional<Move> chooseMove(const State &state) = 0;
};

} // namespace einstein

#endif
