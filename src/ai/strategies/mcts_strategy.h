#ifndef EINSTEIN_AI_MCTS_STRATEGY_H
#define EINSTEIN_AI_MCTS_STRATEGY_H
#include "ai/search/mcts.h"
#include "ai/strategy.h"
#include <memory>
#include <stdexcept>
#include <utility>

namespace einstein {
class MctsStrategy final : public Strategy {
  public:
    MctsStrategy(int iterations, std::mt19937::result_type seed,
                 std::unique_ptr<Evaluator> evaluator = nullptr)
        : iterations_(iterations), rng_(seed), evaluator_(std::move(evaluator)) {
        if (iterations <= 0)
            throw std::invalid_argument("Expected positive iteration count");
    }
    [[nodiscard]] std::optional<Move> chooseMove(const State &state,
                                                 const SearchLimits &limits = {}) override {
        return mctsSearch(state, iterations_, rng_, limits, evaluator_.get());
    }

  private:
    int iterations_;
    std::mt19937 rng_;
    std::unique_ptr<Evaluator> evaluator_;
};
} // namespace einstein
#endif
