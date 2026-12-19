#include "core/board.h"

namespace einstein {

bool Board::empty() const {
    for (const auto &row : cells_) {
        for (const auto &cell : row) {
            if (cell) {
                return false;
            }
        }
    }
    return true;
}

std::optional<Piece> Board::at(Position pos) const { return cells_.at(pos.row).at(pos.col); }

std::optional<Position> Board::find(Piece piece) const {
    for (int row = 0; row < boardSize; ++row) {
        for (int col = 0; col < boardSize; ++col) {
            if (cells_[row][col] == piece) {
                return Position{row, col};
            }
        }
    }
    return std::nullopt;
}

bool Board::place(Position pos, Piece piece) {
    if (!isInside(pos) || piece.number < 1 || piece.number > piecesPerSide ||
        (piece.color != Color::Red && piece.color != Color::Blue)) {
        return false;
    }
    auto &cell = cells_[pos.row][pos.col];
    if (cell || find(piece)) {
        return false;
    }
    cell = piece;
    return true;
}

} // namespace einstein
