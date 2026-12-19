#include "core/rules.h"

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

namespace {

void appendMoves(std::vector<Move> &moves, Position from, Color player) {
    const int step = player == Color::Red ? 1 : -1;
    for (Position delta : {Position{0, step}, Position{step, 0}, Position{step, step}}) {
        Position to{from.row + delta.row, from.col + delta.col};
        if (isInside(to)) {
            moves.push_back({from, to});
        }
    }
}

} // namespace

std::vector<Move> legalMoves(const Board &board, Color player, int dice) {
    std::vector<Move> moves;
    if (dice < 1 || dice > piecesPerSide || winner(board)) {
        return moves;
    }
    if (auto exact = board.find({player, dice})) {
        appendMoves(moves, *exact, player);
        return moves;
    }
    // Only the nearest surviving number on each side is eligible.
    for (int step : {-1, 1}) {
        for (int n = dice + step; n >= 1 && n <= piecesPerSide; n += step) {
            if (auto pos = board.find({player, n})) {
                appendMoves(moves, *pos, player);
                break;
            }
        }
    }
    return moves;
}

std::optional<Board> applyMove(const Board &board, Color player, int dice, Move move) {
    for (const Move &legal : legalMoves(board, player, dice)) {
        if (legal.from == move.from && legal.to == move.to) {
            Board next = board;
            next.cells_[move.to.row][move.to.col] = board.at(move.from);
            next.cells_[move.from.row][move.from.col].reset();
            return next;
        }
    }
    return std::nullopt;
}

} // namespace einstein
