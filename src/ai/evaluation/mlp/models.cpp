#include "ai/evaluation/mlp/models.h"
#include "ai/evaluation/linear.h"
#include "ai/evaluation/mlp/network.h"
namespace einstein {
double MlpEvaluator::estimate(const Board &board, Color nextPlayer) const {
    const auto raw = linearFeatures(board, nextPlayer);
    std::array<float, 12> x;
    for (std::size_t i = 0; i < raw.size(); ++i)
        x[i] = static_cast<float>(raw[i]);
    static constexpr auto model = mlp::Mlp<12, 32, 16>::fromRaw({
#include "weights/features.inc"
    });
    const double red = forward(x, model);
    for (float &v : x)
        v = -v;
    // logit = (f(x) - f(-x)) / 2, value = 2 * sigmoid(logit) - 1.
    return mlp::toValue((red - forward(x, model)) * 0.5);
}

double CoordinatesEvaluator::estimate(const Board &board, Color turn) const {
    static constexpr auto model = mlp::Mlp<36, 64, 32>::fromRaw({
#include "weights/coords.inc"
    });
    return mlp::evaluatePieces<Encoding::Coordinates>(board, turn, model);
}
double FullEvaluator::estimate(const Board &board, Color turn) const {
    static constexpr auto model = mlp::Mlp<60, 64, 32>::fromRaw({
#include "weights/full.inc"
    });
    return mlp::evaluatePieces<Encoding::Full>(board, turn, model);
}
} // namespace einstein
