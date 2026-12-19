#ifndef EINSTEIN_AI_MONTE_CARLO_STRATEGY_H
#define EINSTEIN_AI_MONTE_CARLO_STRATEGY_H

#include "ai/strategy.h"

#include <random>

namespace einstein {

class MonteCarloStrategy final : public Strategy {
  public:
    MonteCarloStrategy(int samplesPerMove, std::mt19937::result_type seed);
    [[nodiscard]] std::optional<Move> chooseMove(const State &state,
                                                 const SearchLimits & = {}) override;

  private:
    int samplesPerMove_;
    std::mt19937 rng_;
};

} // namespace einstein

#endif
