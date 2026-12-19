#ifndef EINSTEIN_CORE_RULES_H
#define EINSTEIN_CORE_RULES_H

#include "core/board.h"

#include <vector>

namespace einstein {

// An empty setup board has no winner.
std::optional<Color> winner(const Board &board);

// Both sides have pieces and neither has won.
bool isPlayable(const Board &board);

// Finished games and invalid dice produce no moves.
std::vector<Move> legalMoves(const Board &board, Color player, int dice);

// Return a new board for a legal move, or nullopt for an illegal one.
std::optional<Board> applyMove(const Board &board, Color player, int dice, Move move);

} // namespace einstein

#endif
