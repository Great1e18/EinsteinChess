#include "ai/evaluation/material_distance.h"

#include <algorithm>

namespace einstein {

double MaterialDistanceEvaluator::estimate(const Board &board, Color /*nextPlayer*/) const {
    int material = 0;
    int redDistance = boardSize;
    int blueDistance = boardSize;
    for (int row = 0; row < boardSize; ++row) {
        for (int col = 0; col < boardSize; ++col) {
            const auto piece = board.at({row, col});
            if (!piece)
                continue;
            if (piece->color == Color::Red) {
                ++material;
                const int distance = std::max(boardSize - 1 - row, boardSize - 1 - col);
                redDistance = std::min(redDistance, distance);
            } else {
                --material;
                blueDistance = std::min(blueDistance, std::max(row, col));
            }
        }
    }
    // Nonterminal material difference <= 5 and distance difference <= 3 in magnitude.
    constexpr int maxScore = 3 * (piecesPerSide - 1) + 2 * (boardSize - 2);
    const int rawScore = 3 * material + 2 * (blueDistance - redDistance);
    return static_cast<double>(rawScore) / (maxScore + 1);
}

} // namespace einstein
