#include "core/rules.h"
#include "core/movement.h"

namespace einstein {

std::optional<Color> winner(const Board &board) {
    bool red = false;
    bool blue = false;
    for (int row = 0; row < boardSize; ++row) {
        for (int col = 0; col < boardSize; ++col) {
            const auto piece = board.at({row, col});
            if (!piece) {
                continue;
            }
            if (piece->color == Color::Red) {
                if (row == boardSize - 1 && col == boardSize - 1) {
                    return Color::Red;
                }
                red = true;
            } else {
                if (row == 0 && col == 0) {
                    return Color::Blue;
                }
                blue = true;
            }
        }
    }
    if (red == blue) {
        return std::nullopt;
    }
    return red ? Color::Red : Color::Blue;
}

bool isPlayable(const Board &board) { return !board.empty() && !winner(board); }

std::vector<Move> legalMoves(const Board &board, Color player, int dice) {
    std::vector<Move> moves;
    if (dice < 1 || dice > piecesPerSide || winner(board)) {
        return moves;
    }
    forEachEligible(
        dice, [&](int n) { return board.find({player, n}); },
        [&](Position from) {
            forEachDestination(from, player, [&](Position to) { moves.push_back({from, to}); });
        });
    return moves;
}

Board applyLegalMove(const Board &board, Move move) {
    Board next = board;
    next.cells_[move.to.row][move.to.col] = board.cells_[move.from.row][move.from.col];
    next.cells_[move.from.row][move.from.col].reset();
    return next;
}

std::optional<Board> applyMove(const Board &board, Color player, int dice, Move move) {
    for (const Move &legal : legalMoves(board, player, dice)) {
        if (legal.from == move.from && legal.to == move.to) {
            return applyLegalMove(board, move);
        }
    }
    return std::nullopt;
}

} // namespace einstein
