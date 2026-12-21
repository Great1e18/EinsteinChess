#include "ai/features/pieces.h"
#include "ai/evaluation/linear.h"
#include "core/movement.h"
#include <algorithm>
namespace einstein {
PieceInput encodePieces(const Board &board, Color turn, Encoding encoding) {
    PieceInput out{};
    const int stride = encoding == Encoding::Coordinates ? 3 : 5;
    for (int r = 0; r < boardSize; ++r)
        for (int c = 0; c < boardSize; ++c) {
            auto p = board.at({r, c});
            if (!p)
                continue;
            const bool own = p->color == turn;
            const int i = ((own ? 0 : piecesPerSide) + p->number - 1) * stride;
            double row = turn == Color::Red ? r : 4 - r, col = turn == Color::Red ? c : 4 - c;
            out[i] = 1;
            out[i + 1] = row / 4;
            out[i + 2] = col / 4;
            if (stride == 5)
                out[i + 4] = (own ? 4 - std::min(row, col) : std::max(row, col)) / 4;
        }
    if (stride == 5) {
        for (int base : {0, 30}) {
            for (int die = 1; die <= piecesPerSide; ++die)
                forEachEligible(
                    die,
                    [&](int n) -> double * {
                        int i = base + 5 * (n - 1);
                        return out[i] ? &out[i + 3] : nullptr;
                    },
                    [](double &prob) { prob += 1; });
            for (int i = 0; i < piecesPerSide; ++i)
                out[base + 5 * i + 3] /= piecesPerSide;
        }
    }
    if (encoding == Encoding::Hybrid) {
        auto global = linearFeatures(board, turn);
        for (std::size_t i = 0; i < global.size(); ++i)
            out[60 + i] = turn == Color::Red ? global[i] : -global[i];
    }
    return out;
}
} // namespace einstein
