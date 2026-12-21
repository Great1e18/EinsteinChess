#ifndef EINSTEIN_AI_LINEAR_H
#define EINSTEIN_AI_LINEAR_H
#include "ai/evaluation/evaluator.h"
#include <array>

namespace einstein {
using LinearVector = std::array<double, 12>;
inline constexpr LinearVector handWeights{0.18, -0.42, -0.09, -0.06, 0.12, 0.23,
                                          0.65, 0.24,  -0.13, 0.08,  1.3,  0.18};
// Red minus blue, before the next roll on a playable board.
LinearVector linearFeatures(const Board &board, Color nextPlayer);

class LinearEvaluator final : public Evaluator {
  public:
    explicit LinearEvaluator(LinearVector weights = handWeights) : weights_(weights) {}

  private:
    LinearVector weights_;
    double estimate(const Board &board, Color nextPlayer) const override;
};
} // namespace einstein
#endif
