#include "ai/evaluation/mlp/models.h"
#include "ai/evaluation/mlp/network.h"
namespace einstein {
double HybridEvaluator::estimate(const Board &board, Color turn) const {
    static constexpr auto model = mlp::Mlp<72, 64, 32>::fromRaw({
#include "weights/hybrid.inc"
    });
    return mlp::evaluatePieces<Encoding::Hybrid>(board, turn, model);
}
} // namespace einstein
