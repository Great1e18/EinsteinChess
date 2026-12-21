#ifndef EINSTEIN_AI_MLP_H
#define EINSTEIN_AI_MLP_H
#include "ai/evaluation/evaluator.h"
namespace einstein {
class MlpEvaluator final : public Evaluator {
    double estimate(const Board &board, Color nextPlayer) const override;
};
} // namespace einstein
#endif
