#ifndef EINSTEIN_AI_LINEAR_H
#define EINSTEIN_AI_LINEAR_H
#include "ai/evaluation/evaluator.h"
namespace einstein {
class LinearEvaluator final : public Evaluator {
    double estimate(const Board &board, Color nextPlayer) const override;
};
} // namespace einstein
#endif
