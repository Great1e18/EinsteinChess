#ifndef EINSTEIN_AI_RULE_STRATEGY_H
#define EINSTEIN_AI_RULE_STRATEGY_H

#include "ai/strategy.h"

namespace einstein {

class RuleStrategy final : public Strategy {
  public:
    [[nodiscard]] std::optional<Move> chooseMove(const State &state,
                                                 const SearchLimits & = {}) override;
};

} // namespace einstein

#endif
