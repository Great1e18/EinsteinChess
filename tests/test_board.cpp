#include "core/board.h"

#include <iostream>
#include <stdexcept>

using namespace einstein;

static_assert(isInside({0, 0}) && isInside({4, 4}));
static_assert(!isInside({-1, 0}) && !isInside({0, -1}));
static_assert(!isInside({5, 0}) && !isInside({0, 5}));

int main() {
    Board board;
    const Piece red{Color::Red, 3};
    const Piece blue{Color::Blue, 3};
    const Position pos{1, 3};

    if (board.at(pos) || board.find(red) || !board.place(pos, red) || !board.place({4, 4}, blue)) {
        std::cerr << "Empty board or initial placement failed\n";
        return 1;
    }
    if (board.place(pos, {Color::Red, 1}) || board.place({0, 0}, red) ||
        board.place({0, 0}, {Color::Red, 0}) || board.place({0, 0}, {Color::Blue, 7}) ||
        board.place({-1, 0}, {Color::Red, 2})) {
        std::cerr << "Invalid placement accepted\n";
        return 1;
    }
    if (!(board.at(pos) == red) || board.at({3, 1}) || board.at({0, 0}) ||
        !(board.find(red) == pos) || !(board.find(blue) == Position{4, 4})) {
        std::cerr << "Board lookup or state preservation failed\n";
        return 1;
    }
    try {
        board.at({0, 5});
    } catch (const std::out_of_range &) {
        return 0;
    }
    std::cerr << "Off-board lookup did not throw\n";
    return 1;
}
