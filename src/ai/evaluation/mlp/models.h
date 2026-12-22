#ifndef EINSTEIN_AI_MLP_MODELS_H
#define EINSTEIN_AI_MLP_MODELS_H
#include "ai/evaluation/evaluator.h"
namespace einstein {
class MlpEvaluator final : public Evaluator {
    double estimate(const Board &board, Color turn) const override;
};
class CoordinatesEvaluator final : public Evaluator {
    double estimate(const Board &board, Color turn) const override;
};
class FullEvaluator final : public Evaluator {
    double estimate(const Board &board, Color turn) const override;
};
class HybridEvaluator final : public Evaluator {
    double estimate(const Board &board, Color turn) const override;
};
} // namespace einstein
#endif
