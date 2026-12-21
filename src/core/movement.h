#ifndef EINSTEIN_CORE_MOVEMENT_H
#define EINSTEIN_CORE_MOVEMENT_H
#include "core/types.h"
#include <initializer_list>
namespace einstein {
// Callers provide a valid die and a lookup for surviving numbers.
template <class Lookup, class Visit> void forEachEligible(int dice, Lookup lookup, Visit visit) {
    if (auto piece = lookup(dice)) {
        visit(*piece);
        return;
    }
    for (int step : {-1, 1}) {
        for (int n = dice + step; n >= 1 && n <= piecesPerSide; n += step) {
            if (auto piece = lookup(n)) {
                visit(*piece);
                break;
            }
        }
    }
}

template <class Visit> void forEachDestination(Position from, Color player, Visit visit) {
    const int step = player == Color::Red ? 1 : -1;
    for (Position delta : {Position{0, step}, Position{step, 0}, Position{step, step}}) {
        Position to{from.row + delta.row, from.col + delta.col};
        if (isInside(to))
            visit(to);
    }
}
} // namespace einstein
#endif
