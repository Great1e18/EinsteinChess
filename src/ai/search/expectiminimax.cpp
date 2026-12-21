#include "ai/search/expectiminimax.h"

#include "core/rules.h"

#include <algorithm>
#include <array>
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

// At most two eligible pieces and three directions each.
struct Candidate {
    std::size_t index;
    int priority;
};
using Order = std::array<Candidate, 6>;

Order moveOrder(const Board &board, Color turn, const std::vector<Move> &moves, const Move *hint) {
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
                               SearchMode mode, Window window, const Move *hint = nullptr) {
    if (limits.stats)
        ++limits.stats->nodes;
    const bool red = turn == Color::Red;
    const Color opponent = red ? Color::Blue : Color::Red;
    std::optional<Decision> best;
    const auto moves = legalMoves(board, turn, dice);
    const bool reorder = mode == SearchMode::OrderedStar1 && depth > 1 && moves.size() > 1;
    Order order{};
    if (reorder)
        order = moveOrder(board, turn, moves, hint);
    std::size_t bestIndex = 0;
    for (std::size_t i = 0; i < moves.size(); ++i) {
        const auto index = reorder ? order[i].index : i;
        const auto move = moves[index];
        if (limits.expired())
            return std::nullopt;
        const Board next = applyMove(board, turn, dice, move).value();
        if (winner(next))
            return Decision{move, red ? 1.0 : -1.0};

        double score = 0;
        if (depth == 1) {
            if (limits.stats)
                ++limits.stats->evaluations;
            score = evaluator.evaluate(next, opponent);
        } else {
            // Chance node: the opponent chooses only after seeing their roll.
            std::array<bool, piecesPerSide + 1> alive{};
            int low = piecesPerSide, high = 1;
            for (int row = 0; row < boardSize; ++row)
                for (int col = 0; col < boardSize; ++col) {
                    auto piece = next.at({row, col});
                    if (piece && piece->color == opponent) {
                        alive[piece->number] = true;
                        low = std::min(low, piece->number);
                        high = std::max(high, piece->number);
                    }
                }
            // Consecutive missing numbers share the same two neighbours.
            // Outside the surviving range they also match the nearest endpoint.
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
                auto child =
                    decide(next, opponent, roll, depth - 1, evaluator, limits, mode, childWindow);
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
    // A partial layer cannot fairly compare the root moves.
    int layer = limits.deadline ? 1 : depth;
    while (true) {
        const auto result = decide(state.board, state.turn, *state.dice, layer, evaluator, limits,
                                   mode, {}, limits.deadline && layer > 1 ? &best : nullptr);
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
