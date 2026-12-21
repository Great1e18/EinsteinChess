#ifndef EINSTEIN_CORE_RULES_H
#define EINSTEIN_CORE_RULES_H

#include "core/board.h"

#include <array>
#include <cstddef>
#include <vector>

namespace einstein {

inline constexpr std::size_t maxLegalMoves = 6;

// Fixed-capacity move buffer for allocation-free search hot paths.
struct MoveList {
    std::array<Move, maxLegalMoves> moves{};
    std::size_t count = 0;

    std::size_t size() const { return count; }
    bool empty() const { return count == 0; }
    Move operator[](std::size_t index) const { return moves[index]; }
    Move front() const { return moves[0]; }
    const Move *begin() const { return moves.data(); }
    const Move *end() const { return moves.data() + count; }
};

// An empty setup board has no winner.
std::optional<Color> winner(const Board &board);

// Both sides have pieces and neither has won.
bool isPlayable(const Board &board);

// Finished games and invalid dice produce no moves.
std::vector<Move> legalMoves(const Board &board, Color player, int dice);

// Return a new board for a legal move, or nullopt for an illegal one.
std::optional<Board> applyMove(const Board &board, Color player, int dice, Move move);

// Apply a move already verified as legal without re-enumerating legal moves.
Board applyLegalMove(const Board &board, Move move);

} // namespace einstein

#endif
