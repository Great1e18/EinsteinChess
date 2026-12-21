#ifndef EINSTEIN_AI_MLP_H
#define EINSTEIN_AI_MLP_H
#include "ai/evaluation/evaluator.h"
#include "ai/features/pieces.h"
namespace einstein {
class MlpEvaluator final : public Evaluator {
    double estimate(const Board &board, Color nextPlayer) const override;
};
class PieceEvaluator final : public Evaluator {
  public:
    explicit PieceEvaluator(Encoding encoding) : encoding_(encoding) {}

  private:
    Encoding encoding_;
    double estimate(const Board &board, Color nextPlayer) const override;
};
} // namespace einstein
#endif
