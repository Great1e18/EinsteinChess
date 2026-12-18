#ifndef EINSTEIN_CORE_TYPES_H
#define EINSTEIN_CORE_TYPES_H

namespace einstein {

inline constexpr int boardSize = 5;
inline constexpr int piecesPerSide = 6;

enum class Color { Red, Blue };

// Zero-based, starting at the top left.
struct Position {
    int row;
    int col;
};

constexpr bool operator==(Position a, Position b) { return a.row == b.row && a.col == b.col; }

constexpr bool isInside(Position pos) {
    return pos.row >= 0 && pos.row < boardSize && pos.col >= 0 && pos.col < boardSize;
}

struct Piece {
    Color color;
    int number;
};

constexpr bool operator==(Piece a, Piece b) { return a.color == b.color && a.number == b.number; }

struct Move {
    Position from;
    Position to;
};

} // namespace einstein

#endif
