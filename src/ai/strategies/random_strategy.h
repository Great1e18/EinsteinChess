#ifndef EINSTEIN_AI_RANDOM_STRATEGY_H
#define EINSTEIN_AI_RANDOM_STRATEGY_H

#include "ai/strategy.h"

#include <random>

namespace einstein {

class RandomStrategy final : public Strategy {
  public:
    explicit RandomStrategy(std::mt19937::result_type seed);

    [[nodiscard]] std::optional<Move> chooseMove(const State &state,
                                                 const SearchLimits & = {}) override;

  private:
    std::mt19937 rng_;
};

} // namespace einstein

#endif
