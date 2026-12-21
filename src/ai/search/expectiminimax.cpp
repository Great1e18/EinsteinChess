#include "ai/search/expectiminimax.h"

#include "core/movement.h"
#include "core/rules.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>

namespace einstein {
namespace {

struct Decision {
    Move move;
    double score;
};

struct Window {
    double alpha = -1, beta = 1;
};
// Widen instead of pruning a near tie after floating-point summation.
constexpr double margin = 1e-12;

struct NodeScan {
    std::array<std::optional<Position>, piecesPerSide + 1> own{};
    std::array<bool, piecesPerSide + 1> oppAlive{};
    int oppCount = 0;
    int oppLow = piecesPerSide;
    int oppHigh = 1;
};

NodeScan scanBoard(const Board &board, Color turn) {
    NodeScan scan;
    for (int row = 0; row < boardSize; ++row) {
        for (int col = 0; col < boardSize; ++col) {
            const auto piece = board.at({row, col});
            if (!piece)
                continue;
            if (piece->color == turn) {
                scan.own[piece->number] = Position{row, col};
            } else {
                scan.oppAlive[piece->number] = true;
                ++scan.oppCount;
                scan.oppLow = std::min(scan.oppLow, piece->number);
                scan.oppHigh = std::max(scan.oppHigh, piece->number);
            }
        }
    }
    return scan;
}

MoveList fastLegalMoves(const NodeScan &scan, Color turn, int dice) {
    MoveList list;
    forEachEligible(
        dice, [&](int n) -> const Position * { return scan.own[n] ? &*scan.own[n] : nullptr; },
        [&](Position from) {
            forEachDestination(from, turn,
                               [&](Position to) { list.moves[list.count++] = {from, to}; });
        });
    return list;
}

// Check clock periodically rather than on every move; always check on the first node.
struct TimeGuard {
    const SearchLimits &limits;
    std::uint64_t ticks = 0;

    bool expired() {
        if (!limits.deadline)
            return false;
        if ((ticks++ & 63U) != 0)
            return false;
        return limits.expired();
    }
};

// At most two eligible pieces and three directions each.
struct Candidate {
    std::size_t index;
    int priority;
};
using Order = std::array<Candidate, maxLegalMoves>;

Order moveOrder(const Board &board, Color turn, const MoveList &moves, const Move *hint) {
    Order order{};
    const int goal = turn == Color::Red ? boardSize - 1 : 0;
    for (std::size_t i = 0; i < moves.size(); ++i) {
        const Move m = moves[i];
        const auto target = board.at(m.to);
        const bool capture = target && target->color != turn;
        const bool corner = m.to == Position{goal, goal};
        const bool preferred = hint && hint->from == m.from && hint->to == m.to;
        const bool diagonal = m.from.row != m.to.row && m.from.col != m.to.col;
        // Keep all possible immediate wins in their original relative order.
        const int priority = corner || capture ? 3 : preferred ? 2 : diagonal ? 1 : 0;
        std::size_t j = i;
        while (j > 0 && order[j - 1].priority < priority) {
            order[j] = order[j - 1];
            --j;
        }
        order[j] = {i, priority};
    }
    return order;
}

// Decision node with known dice. All values are from Red's perspective.
std::optional<Decision> decide(const Board &board, Color turn, int dice, int depth,
                               const Evaluator &evaluator, const SearchLimits &limits,
                               TimeGuard &guard, SearchMode mode, Window window,
                               const Move *hint = nullptr) {
    if (guard.expired())
        return std::nullopt;
    if (limits.stats)
        ++limits.stats->nodes;
    const bool red = turn == Color::Red;
    const Color opponent = red ? Color::Blue : Color::Red;
    const Position goal = red ? Position{boardSize - 1, boardSize - 1} : Position{0, 0};
    const NodeScan scan = scanBoard(board, turn);
    const MoveList moves = fastLegalMoves(scan, turn, dice);
    const bool reorder = mode == SearchMode::OrderedStar1 && depth > 1 && moves.size() > 1;
    Order order{};
    if (reorder)
        order = moveOrder(board, turn, moves, hint);

    std::optional<Decision> best;
    std::size_t bestIndex = 0;
    for (std::size_t i = 0; i < moves.size(); ++i) {
        const auto index = reorder ? order[i].index : i;
        const auto move = moves[index];
        const auto target = board.at(move.to);
        const bool capturedOpp = target && target->color == opponent;
        if (move.to == goal || (capturedOpp && scan.oppCount == 1))
            return Decision{move, red ? 1.0 : -1.0};

        const Board next = applyLegalMove(board, move);
        double score = 0;
        if (depth == 1) {
            if (limits.stats)
                ++limits.stats->evaluations;
            score = evaluator.evaluate(next, opponent);
        } else {
            // Copy opponent's surviving mask and clear the captured piece if any.
            auto alive = scan.oppAlive;
            int low = scan.oppLow;
            int high = scan.oppHigh;
            if (capturedOpp) {
                const int num = target->number;
                alive[num] = false;
                if (num == low) {
                    while (low <= high && !alive[low])
                        ++low;
                }
                if (num == high) {
                    while (high >= low && !alive[high])
                        --high;
                }
            }
            // Group consecutive rolls with identical choices. Each group has
            // probability multiplicity / 6, including the two endpoints.
            int roll = 1;
            while (roll <= piecesPerSide) {
                int end = roll;
                while (end < piecesPerSide) {
                    int left = std::clamp(end, low, high), right = std::clamp(end + 1, low, high);
                    if (left != right && (alive[left] || alive[right]))
                        break;
                    ++end;
                }
                const int weight = end - roll + 1, remaining = piecesPerSide - end;
                Window childWindow;
                if (mode != SearchMode::Full) {
                    // Even if all remaining rolls score +1 (-1), the current
                    // group must exceed alpha (stay below beta) to matter.
                    childWindow.alpha =
                        std::max(-1., (piecesPerSide * window.alpha - score - remaining) / weight -
                                          2 * piecesPerSide * margin);
                    childWindow.beta =
                        std::min(1., (piecesPerSide * window.beta - score + remaining) / weight +
                                         2 * piecesPerSide * margin);
                }
                auto child = decide(next, opponent, roll, depth - 1, evaluator, limits, guard, mode,
                                    childWindow);
                if (!child)
                    return std::nullopt;
                for (; roll <= end; ++roll)
                    score += child->score;
                if (mode != SearchMode::Full) {
                    const double upper = (score + remaining) / piecesPerSide;
                    const double lower = (score - remaining) / piecesPerSide;
                    if (upper < window.alpha - margin || lower > window.beta + margin) {
                        if (limits.stats && remaining)
                            ++limits.stats->cutoffs;
                        score =
                            upper < window.alpha - margin ? score + remaining : score - remaining;
                        break;
                    }
                }
            }
            score /= piecesPerSide;
        }
        if (!best || (score == best->score && index < bestIndex) ||
            (red ? score > best->score : score < best->score)) {
            bestIndex = index;
            best = Decision{move, score};
        }
        if (mode != SearchMode::Full) {
            if (red)
                window.alpha = std::max(window.alpha, best->score);
            else
                window.beta = std::min(window.beta, best->score);
            if (window.alpha > window.beta + margin)
                break;
        }
    }
    return best;
}

} // namespace

std::optional<Move> expectiminimaxSearch(const State &state, const Evaluator &evaluator, int depth,
                                         const SearchLimits &limits, SearchMode mode) {
    if (depth < 1)
        throw std::invalid_argument("Depth must be positive");
    if (!state.dice)
        return std::nullopt;
    const auto moves = legalMoves(state.board, state.turn, *state.dice);
    if (moves.empty())
        return std::nullopt;
    if (moves.size() == 1)
        return moves.front();
    Move best = moves.front();
    TimeGuard guard{limits};
    // A partial layer cannot fairly compare the root moves.
    int layer = limits.deadline ? 1 : depth;
    while (true) {
        const auto result = decide(state.board, state.turn, *state.dice, layer, evaluator, limits,
                                   guard, mode, {}, limits.deadline && layer > 1 ? &best : nullptr);
        if (!result || limits.expired())
            break;
        best = result->move;
        if (limits.stats) {
            limits.stats->completedDepth = layer;
            limits.stats->rootScore = result->score;
        }
        if (layer == depth || result->score == 1 || result->score == -1)
            break;
        ++layer;
    }
    return best;
}

} // namespace einstein
