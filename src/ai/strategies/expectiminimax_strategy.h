#ifndef EINSTEIN_AI_EXPECTIMINIMAX_STRATEGY_H
#define EINSTEIN_AI_EXPECTIMINIMAX_STRATEGY_H

#include "ai/evaluation/evaluator.h"
#include "ai/strategy.h"

#include <memory>

namespace einstein {

class ExpectiminimaxStrategy final : public Strategy {
  public:
    explicit ExpectiminimaxStrategy(int depth);
    ExpectiminimaxStrategy(int depth, std::unique_ptr<Evaluator> evaluator);
    [[nodiscard]] std::optional<Move> chooseMove(const State &state,
                                                 const SearchLimits & = {}) override;

  private:
    int depth_;
    std::unique_ptr<Evaluator> evaluator_;
};

} // namespace einstein

#endif
