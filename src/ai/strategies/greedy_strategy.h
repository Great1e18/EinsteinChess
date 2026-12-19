#ifndef EINSTEIN_AI_GREEDY_STRATEGY_H
#define EINSTEIN_AI_GREEDY_STRATEGY_H

#include "ai/evaluation/evaluator.h"
#include "ai/strategy.h"

#include <memory>

namespace einstein {

class GreedyStrategy final : public Strategy {
  public:
    GreedyStrategy();
    explicit GreedyStrategy(std::unique_ptr<Evaluator> evaluator);
    [[nodiscard]] std::optional<Move> chooseMove(const State &state,
                                                 const SearchLimits & = {}) override;

  private:
    std::unique_ptr<Evaluator> evaluator_;
};

} // namespace einstein

#endif
