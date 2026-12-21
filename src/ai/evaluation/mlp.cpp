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
} // namespace einstein
