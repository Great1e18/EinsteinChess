#ifndef EINSTEIN_AI_EVALUATOR_H
#define EINSTEIN_AI_EVALUATOR_H

#include "core/board.h"

namespace einstein {

class Evaluator {
  public:
    virtual ~Evaluator() = default;

    // Red's perspective before nextPlayer rolls. Only terminal wins score +/-1.
    [[nodiscard]] double evaluate(const Board &board, Color nextPlayer) const;

  private:
    // Implementations score nonterminal positions strictly inside (-1, 1).
    virtual double estimate(const Board &board, Color nextPlayer) const = 0;
};

} // namespace einstein

#endif
