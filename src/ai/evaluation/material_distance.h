#ifndef EINSTEIN_AI_MATERIAL_DISTANCE_H
#define EINSTEIN_AI_MATERIAL_DISTANCE_H

#include "ai/evaluation/evaluator.h"

namespace einstein {

class MaterialDistanceEvaluator final : public Evaluator {
  private:
    double estimate(const Board &board, Color nextPlayer) const override;
};

} // namespace einstein

#endif
