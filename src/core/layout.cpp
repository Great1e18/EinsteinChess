#include "core/layout.h"

#include <algorithm>

namespace einstein {

bool isValidLayout(const Layout &layout) {
    return std::is_permutation(layout.begin(), layout.end(), orderedLayout.begin());
}

std::optional<Board> initialBoard(const Layout &red, const Layout &blue) {
    constexpr std::array<Position, piecesPerSide> redRegion{
        {{0, 0}, {0, 1}, {0, 2}, {1, 0}, {1, 1}, {2, 0}}};
    constexpr int last = boardSize - 1;
    Board board;
    for (std::size_t i = 0; i < redRegion.size(); ++i) {
        const Position pos = redRegion[i];
        const Position opposite{last - pos.row, last - pos.col};
        // Board::place already rejects repeated and out-of-range numbers.
        if (!board.place(pos, {Color::Red, red[i]}) ||
            !board.place(opposite, {Color::Blue, blue[i]})) {
            return std::nullopt;
        }
    }
    return board;
}

} // namespace einstein
