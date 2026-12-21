#ifndef EINSTEIN_AI_FEATURES_PIECES_H
#define EINSTEIN_AI_FEATURES_PIECES_H
#include "core/board.h"
namespace einstein {
enum class Encoding { Coordinates = 36, Full = 60, Hybrid = 72 };
// Only the first encoding-size values are used. Own pieces first, then opponent.
using PieceInput = std::array<double, 72>;
PieceInput encodePieces(const Board &board, Color turn, Encoding encoding);
} // namespace einstein
#endif
