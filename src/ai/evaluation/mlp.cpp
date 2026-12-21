#include "ai/evaluation/mlp.h"
#include "ai/evaluation/linear.h"
#include "ai/evaluation/mlp_weights.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace einstein {
namespace {

template <std::size_t In, std::size_t Out>
void dense(const std::array<float, In> &x, const float (&weights)[In * Out],
           const float (&bias)[Out], std::array<float, Out> &y) {
    std::copy_n(bias, Out, y.begin());
    for (std::size_t i = 0; i < In; ++i) {
        const float xi = x[i];
        if (xi == 0.0f)
            continue;
        const float *row = weights + i * Out;
        for (std::size_t j = 0; j < Out; ++j)
            y[j] += xi * row[j];
    }
}

template <std::size_t In, std::size_t H1, std::size_t H2> struct Mlp {
    float w1[In * H1];
    float b1[H1];
    float w2[H1 * H2];
    float b2[H2];
    float w3[H2];
    float b3[1];

    template <std::size_t N> static void copyTo(const double (&src)[N], float (&dst)[N]) {
        for (std::size_t i = 0; i < N; ++i)
            dst[i] = static_cast<float>(src[i]);
    }

    template <class Raw> static Mlp fromRaw(const Raw &raw) {
        Mlp m{};
        copyTo(raw.w1, m.w1);
        copyTo(raw.b1, m.b1);
        copyTo(raw.w2, m.w2);
        copyTo(raw.b2, m.b2);
        copyTo(raw.w3, m.w3);
        copyTo(raw.b3, m.b3);
        return m;
    }
};

template <std::size_t In, std::size_t H1, std::size_t H2>
double forward(const std::array<float, In> &x, const Mlp<In, H1, H2> &model) {
    std::array<float, H1> a;
    dense(x, model.w1, model.b1, a);
    for (float &v : a)
        v = std::max(0.0f, v);
    std::array<float, H2> b;
    dense(a, model.w2, model.b2, b);
    for (float &v : b)
        v = std::max(0.0f, v);
    std::array<float, 1> out;
    dense(b, model.w3, model.b3, out);
    return static_cast<double>(out[0]);
}

template <std::size_t N> struct RawPieceWeights {
    double w1[N * 64], b1[64], w2[64 * 32], b2[32], w3[32], b3[1];
};

constexpr RawPieceWeights<36> rawCoords{
#include "weights/coords.inc"
};
constexpr RawPieceWeights<60> rawFull{
#include "weights/full.inc"
};
constexpr RawPieceWeights<72> rawHybrid{
#include "weights/hybrid.inc"
};

const Mlp<12, 32, 16> &featureModel() {
    static const Mlp<12, 32, 16> model = [] {
        Mlp<12, 32, 16> m{};
        Mlp<12, 32, 16>::copyTo(mlp::w1, m.w1);
        Mlp<12, 32, 16>::copyTo(mlp::b1, m.b1);
        Mlp<12, 32, 16>::copyTo(mlp::w2, m.w2);
        Mlp<12, 32, 16>::copyTo(mlp::b2, m.b2);
        Mlp<12, 32, 16>::copyTo(mlp::w3, m.w3);
        Mlp<12, 32, 16>::copyTo(mlp::b3, m.b3);
        return m;
    }();
    return model;
}

template <std::size_t N> const Mlp<N, 64, 32> &pieceModel(const RawPieceWeights<N> &raw) {
    static const auto model = Mlp<N, 64, 32>::fromRaw(raw);
    return model;
}

template <std::size_t N> double forwardPiece(const PieceInput &input, const Mlp<N, 64, 32> &model) {
    std::array<float, N> x;
    for (std::size_t i = 0; i < N; ++i)
        x[i] = static_cast<float>(input[i]);
    return forward(x, model);
}

double toValue(double logit) {
    const double bound = std::nextafter(1.0, 0.0);
    return std::clamp(std::tanh(logit * 0.5), -bound, bound);
}

} // namespace

double MlpEvaluator::estimate(const Board &board, Color nextPlayer) const {
    const auto raw = linearFeatures(board, nextPlayer);
    std::array<float, 12> x;
    for (std::size_t i = 0; i < raw.size(); ++i)
        x[i] = static_cast<float>(raw[i]);
    const auto &model = featureModel();
    const double red = forward(x, model);
    for (float &v : x)
        v = -v;
    // logit = (f(x) - f(-x)) / 2, value = 2 * sigmoid(logit) - 1.
    return toValue((red - forward(x, model)) * 0.5);
}

double PieceEvaluator::estimate(const Board &board, Color turn) const {
    const auto input = encodePieces(board, turn, encoding_);
    const double logit = encoding_ == Encoding::Coordinates
                             ? forwardPiece(input, pieceModel(rawCoords))
                         : encoding_ == Encoding::Full ? forwardPiece(input, pieceModel(rawFull))
                                                       : forwardPiece(input, pieceModel(rawHybrid));
    return toValue(turn == Color::Red ? logit : -logit);
}

} // namespace einstein
