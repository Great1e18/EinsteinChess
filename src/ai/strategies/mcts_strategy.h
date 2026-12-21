#ifndef EINSTEIN_AI_MCTS_STRATEGY_H
#define EINSTEIN_AI_MCTS_STRATEGY_H
#include "ai/search/mcts.h"
#include "ai/strategy.h"
#include <stdexcept>

namespace einstein {
class MctsStrategy final : public Strategy {
  public:
    MctsStrategy(int iterations, std::mt19937::result_type seed)
        : iterations_(iterations), rng_(seed) {
        if (iterations <= 0)
            throw std::invalid_argument("Expected positive iteration count");
    }
    [[nodiscard]] std::optional<Move> chooseMove(const State &state,
                                                 const SearchLimits &limits = {}) override {
        return mctsSearch(state, iterations_, rng_, limits);
    }

  private:
    int iterations_;
    std::mt19937 rng_;
};
} // namespace einstein
#endif
