#ifndef EINSTEIN_CORE_LAYOUT_H
#define EINSTEIN_CORE_LAYOUT_H

#include "core/board.h"

#include <array>
#include <optional>

namespace einstein {

// Piece numbers in Botzone region order, starting at the player's home corner.
using Layout = std::array<int, piecesPerSide>;
inline constexpr Layout orderedLayout{1, 2, 3, 4, 5, 6};

bool isValidLayout(const Layout &layout);
std::optional<Board> initialBoard(const Layout &red, const Layout &blue);

} // namespace einstein

#endif
