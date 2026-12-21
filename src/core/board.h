#ifndef EINSTEIN_CORE_BOARD_H
#define EINSTEIN_CORE_BOARD_H

#include "core/types.h"

#include <array>
#include <optional>

namespace einstein {

class Board {
  public:
    bool empty() const;

    // Empty cells return nullopt. Off-board coordinates throw std::out_of_range.
    std::optional<Piece> at(Position pos) const;
    std::optional<Position> find(Piece piece) const;

    // Set up a position without overwriting cells or duplicating pieces.
    // Invalid placements return false and leave the board unchanged.
    bool place(Position pos, Piece piece);

  private:
    friend Board applyLegalMove(const Board &, Move);
    friend std::optional<Board> applyMove(const Board &, Color, int, Move);

    using Row = std::array<std::optional<Piece>, boardSize>;
    std::array<Row, boardSize> cells_{};
};

} // namespace einstein

#endif
