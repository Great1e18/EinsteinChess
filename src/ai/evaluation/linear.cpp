#include "ai/evaluation/linear.h"
#include "core/movement.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace einstein {
namespace {
int distance(Position p, Color side) {
    return side == Color::Red ? boardSize - 1 - std::min(p.row, p.col) : std::max(p.row, p.col);
}

struct Reach {
    int distance = boardSize;
    bool capture = false;
    bool forced = true;
};
using Team = std::array<Reach, piecesPerSide + 1>;

LinearVector features(const Team &team, bool onTurn) {
    int count = 0, first = boardSize, second = boardSize, sum = 0;
    for (const auto &piece : team) {
        int d = piece.distance;
        if (d == boardSize)
            continue;
        ++count;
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
        int nearest = boardSize, options = 0;
        bool capture = false, forced = true;
        forEachEligible(
            roll, [&](int n) { return team[n].distance != boardSize ? &team[n] : nullptr; },
            [&](const Reach &piece) {
                ++options;
                nearest = std::min(nearest, piece.distance);
                capture |= piece.capture;
                forced &= piece.forced;
            });
        leader += nearest == first;
        progress += boardSize - 1 - nearest;
        wins += nearest == 1;
        captures += capture;
        forcedSelf += forced;
        choice += options == 2;
    }
    constexpr double rolls = piecesPerSide;
    return {double(count),
            double(first),
            double(second),
            double(sum) / count,
            leader / rolls,
            progress / rolls,
            wins / rolls,
            captures / rolls,
            forcedSelf / rolls,
            choice / rolls,
            onTurn ? wins / rolls : 0,
            onTurn ? captures / rolls : 0};
}
} // namespace
LinearVector linearFeatures(const Board &board, Color nextPlayer) {
    Team red{}, blue{};
    for (int row = 0; row < boardSize; ++row) {
        for (int col = 0; col < boardSize; ++col) {
            Position from{row, col};
            auto piece = board.at(from);
            if (!piece)
                continue;
            auto &reach = (piece->color == Color::Red ? red : blue)[piece->number];
            reach.distance = distance(from, piece->color);
            forEachDestination(from, piece->color, [&](Position to) {
                auto target = board.at(to);
                if (!target || target->color != piece->color)
                    reach.forced = false;
                if (target && target->color != piece->color)
                    reach.capture = true;
            });
        }
    }
    auto result = features(red, nextPlayer == Color::Red);
    const auto other = features(blue, nextPlayer == Color::Blue);
    for (std::size_t i = 0; i < result.size(); ++i)
        result[i] -= other[i];
    return result;
}

double LinearEvaluator::estimate(const Board &board, Color nextPlayer) const {
    const auto x = linearFeatures(board, nextPlayer);
    double score = 0;
    for (std::size_t i = 0; i < x.size(); ++i)
        score += x[i] * weights_[i];
    // Even a saturated nonterminal estimate must rank below a proven win.
    const double bound = std::nextafter(1.0, 0.0);
    return std::clamp(std::tanh(score / 3), -bound, bound);
}
} // namespace einstein
