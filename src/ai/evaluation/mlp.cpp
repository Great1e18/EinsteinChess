#include "ai/evaluation/mlp.h"
#include "ai/evaluation/linear.h"
#include "ai/evaluation/mlp_weights.h"
#include <algorithm>
#include <cmath>
namespace einstein {
namespace {
template <std::size_t In, std::size_t Out>
std::array<double, Out> dense(const std::array<double, In> &x, const double (&weights)[In * Out],
                              const double (&bias)[Out]) {
    std::array<double, Out> y{};
    std::copy_n(bias, Out, y.begin());
    for (std::size_t i = 0; i < In; ++i)
        for (std::size_t j = 0; j < Out; ++j)
            y[j] += x[i] * weights[i * Out + j];
    return y;
}
template <std::size_t N> struct Model {
    double w1[N * 64], b1[64], w2[64 * 32], b2[32], w3[32], b3[1];
};
constexpr Model<36> coords{
#include "weights/coords.inc"
};
constexpr Model<60> full{
#include "weights/full.inc"
};
constexpr Model<72> hybrid{
#include "weights/hybrid.inc"
};
template <std::size_t N> double forward(const PieceInput &input, const Model<N> &model) {
    std::array<double, N> x;
    std::copy_n(input.begin(), N, x.begin());
    auto a = dense(x, model.w1, model.b1);
    for (auto &v : a)
        v = std::max(0., v);
    auto b = dense(a, model.w2, model.b2);
    for (auto &v : b)
        v = std::max(0., v);
    return dense(b, model.w3, model.b3)[0];
}
double forward(const LinearVector &x) {
    using namespace mlp;
    auto first = dense(x, w1, b1);
    for (double &v : first)
        v = std::max(v, 0.);
    auto second = dense(first, w2, b2);
    for (double &v : second)
        v = std::max(v, 0.);
    return dense(second, w3, b3)[0];
}
} // namespace
double MlpEvaluator::estimate(const Board &board, Color nextPlayer) const {
    auto x = linearFeatures(board, nextPlayer);
    const double red = forward(x);
    for (double &v : x)
        v = -v;
    // logit = (f(x) - f(-x))/2, value = 2*sigmoid(logit)-1.
    const double bound = std::nextafter(1., 0.);
    return std::clamp(std::tanh((red - forward(x)) / 4), -bound, bound);
}
double PieceEvaluator::estimate(const Board &board, Color turn) const {
    const auto input = encodePieces(board, turn, encoding_);
    const double logit = encoding_ == Encoding::Coordinates ? forward(input, coords)
                         : encoding_ == Encoding::Full      ? forward(input, full)
                                                            : forward(input, hybrid);
    const double bound = std::nextafter(1., 0.);
    return std::clamp(std::tanh(logit * (turn == Color::Red ? .5 : -.5)), -bound, bound);
}
} // namespace einstein
