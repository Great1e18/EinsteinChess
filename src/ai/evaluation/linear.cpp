#include "ai/evaluation/linear.h"
#include "core/rules.h"
#include <algorithm>
#include <cmath>

namespace einstein {
namespace {
int distance(Position p, Color side) {
    return side == Color::Red ? boardSize - 1 - std::min(p.row, p.col) : std::max(p.row, p.col);
}

double strength(const Board &board, Color side, bool onTurn) {
    int count = 0, first = boardSize, second = boardSize, sum = 0;
    for (int n = 1; n <= piecesPerSide; ++n) {
        auto pos = board.find({side, n});
        if (!pos)
            continue;
        ++count;
        int d = distance(*pos, side);
        sum += d;
        if (d < first) {
            second = first;
            first = d;
        } else
            second = std::min(second, d);
    }
    // Each die contributes once, even when several moves achieve the same goal.
    int leader = 0, progress = 0, wins = 0, captures = 0, forcedSelf = 0, choice = 0;
    for (int roll = 1; roll <= piecesPerSide; ++roll) {
        auto moves = legalMoves(board, side, roll);
        int nearest = boardSize;
        bool capture = false, forced = true;
        for (auto move : moves) {
            nearest = std::min(nearest, distance(move.from, side));
            auto target = board.at(move.to);
            if (!target || target->color != side)
                forced = false;
            if (target && target->color != side)
                capture = true;
        }
        leader += nearest == first;
        progress += boardSize - 1 - nearest;
        wins += nearest == 1;
        captures += capture;
        forcedSelf += forced;
        choice += !(moves.front().from == moves.back().from);
    }
    // Hand-set weights. wins counts corner threats only.
    return 0.18 * count - 0.42 * first - 0.09 * second - 0.06 * sum / count +
           (0.12 * leader + 0.23 * progress + 0.65 * wins + 0.24 * captures - 0.13 * forcedSelf +
            0.08 * choice + (onTurn ? 1.3 * wins + 0.18 * captures : 0)) /
               piecesPerSide;
}
} // namespace
double LinearEvaluator::estimate(const Board &board, Color nextPlayer) const {
    return std::tanh((strength(board, Color::Red, nextPlayer == Color::Red) -
                      strength(board, Color::Blue, nextPlayer == Color::Blue)) /
                     3);
}
} // namespace einstein
