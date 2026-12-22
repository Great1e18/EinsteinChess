#ifndef EINSTEIN_AI_MLP_NETWORK_H
#define EINSTEIN_AI_MLP_NETWORK_H
#include "ai/features/pieces.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace einstein::mlp {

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

template <std::size_t In, std::size_t H1, std::size_t H2> struct RawWeights {
    double w1[In * H1], b1[H1], w2[H1 * H2], b2[H2], w3[H2], b3[1];
};

template <std::size_t In, std::size_t H1, std::size_t H2> struct Mlp {
    float w1[In * H1];
    float b1[H1];
    float w2[H1 * H2];
    float b2[H2];
    float w3[H2];
    float b3[1];

    template <std::size_t N> static constexpr void copyTo(const double (&src)[N], float (&dst)[N]) {
        for (std::size_t i = 0; i < N; ++i)
            dst[i] = static_cast<float>(src[i]);
    }

    static constexpr Mlp fromRaw(const RawWeights<In, H1, H2> &raw) {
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

inline double toValue(double logit) {
    const double bound = std::nextafter(1.0, 0.0);
    return std::clamp(std::tanh(logit * 0.5), -bound, bound);
}

template <Encoding E>
double evaluatePieces(const Board &board, Color turn,
                      const Mlp<static_cast<std::size_t>(E), 64, 32> &model) {
    const auto input = encodePieces(board, turn, E);
    std::array<float, static_cast<std::size_t>(E)> x;
    std::copy_n(input.begin(), x.size(), x.begin());
    const double logit = forward(x, model);
    return toValue(turn == Color::Red ? logit : -logit);
}
} // namespace einstein::mlp
#endif
