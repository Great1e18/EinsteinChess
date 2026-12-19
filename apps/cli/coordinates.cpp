#include "coordinates.h"

namespace einstein::cli {

std::optional<Position> fromXY(int x, int y) {
    if (x < 1 || x > boardSize || y < 1 || y > boardSize) {
        return std::nullopt;
    }
    return Position{y - 1, x - 1};
}

std::string formatPosition(Position pos) {
    return "(" + std::to_string(pos.col + 1) + "," + std::to_string(pos.row + 1) + ")";
}

} // namespace einstein::cli
