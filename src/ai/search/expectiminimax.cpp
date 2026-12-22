#include "ai/search/expectiminimax.h"

#include "core/movement.h"
#include "core/rules.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace einstein {
namespace {

struct Decision {
    Move move;
    double score;
    bool exact;
};

struct Window {
    double alpha = -1, beta = 1;
};
// Widen instead of pruning a near tie after floating-point summation.
constexpr double margin = 1e-12;

// Deterministic Zobrist keys for the 5x5 board (2 colors x 6 numbers) + side to move.
struct Zobrist {
    std::array<std::array<std::array<std::uint64_t, piecesPerSide + 1>, 2>, boardSize * boardSize>
        piece{};
    std::uint64_t side = 0;

    static std::uint64_t splitmix64(std::uint64_t &state) {
        std::uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }

    Zobrist() {
        std::uint64_t seed = 0x517cc1b727220a95ULL;
        for (auto &cell : piece)
            for (auto &color : cell)
                for (int n = 1; n <= piecesPerSide; ++n)
                    color[n] = splitmix64(seed);
        side = splitmix64(seed);
    }

    std::uint64_t key(Position pos, Piece p) const {
        const int idx = pos.row * boardSize + pos.col;
        return piece[idx][p.color == Color::Red ? 0 : 1][p.number];
    }

    std::uint64_t hashBoard(const Board &board, Color turn) const {
        std::uint64_t h = turn == Color::Blue ? side : 0;
        for (int r = 0; r < boardSize; ++r)
            for (int c = 0; c < boardSize; ++c)
                if (const auto p = board.at({r, c}))
                    h ^= key({r, c}, *p);
        return h;
    }
};

const Zobrist &zobrist() {
    static const Zobrist table;
    return table;
}

enum class Bound : std::uint8_t { None, Exact, Lower, Upper };

struct TTEntry {
    std::uint64_t key = 0;
    double value = 0.0;
    int16_t depth = -1;
    std::uint16_t generation = 0;
    Bound bound = Bound::None;
};

class TranspositionTable {
  public:
    static constexpr std::size_t size = std::size_t{1} << 19; // 524,288 entries (~12 MB).
    static constexpr std::size_t mask = size - 1;

    TranspositionTable() : entries_(size) {}

    void nextGeneration() {
        if (++generation_ == 0) {
            std::fill(entries_.begin(), entries_.end(), TTEntry{});
            generation_ = 1;
        }
    }

    const TTEntry *probe(std::uint64_t key, int depth) const {
        const TTEntry &entry = entries_[key & mask];
        if (entry.bound != Bound::None && entry.generation == generation_ && entry.key == key &&
            entry.depth == depth)
            return &entry;
        return nullptr;
    }

    void store(std::uint64_t key, int depth, double value, Bound bound) {
        TTEntry &entry = entries_[key & mask];
        if (entry.generation != generation_ || depth > entry.depth ||
            (depth == entry.depth && bound == Bound::Exact)) {
            entry.key = key;
            entry.value = value;
            entry.depth = static_cast<int16_t>(depth);
            entry.generation = generation_;
            entry.bound = bound;
        }
    }

  private:
    std::vector<TTEntry> entries_;
    std::uint16_t generation_ = 0;
};

TranspositionTable &threadTable() {
    static thread_local TranspositionTable tt;
    return tt;
}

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
struct SearchContext {
    const Evaluator &evaluator;
    const SearchLimits &limits;
    TranspositionTable &tt;
    const Zobrist &z;
    SearchMode mode;
    std::uint64_t ticks = 0;
    bool hitHorizon = false;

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
                               std::uint64_t hash, SearchContext &ctx, Window window,
                               const Move *hint = nullptr) {
    if (ctx.expired())
        return std::nullopt;
    if (ctx.limits.stats)
        ++ctx.limits.stats->nodes;
    const bool red = turn == Color::Red;
    const Color opponent = red ? Color::Blue : Color::Red;
    const Position goal = red ? Position{boardSize - 1, boardSize - 1} : Position{0, 0};
    const NodeScan scan = scanBoard(board, turn);
    const MoveList moves = fastLegalMoves(scan, turn, dice);
    const bool reorder = ctx.mode == SearchMode::OrderedStar1 && depth > 1 && moves.size() > 1;
    Order order{};
    if (reorder)
        order = moveOrder(board, turn, moves, hint);

    const bool useTT = ctx.mode != SearchMode::Full;
    std::optional<Decision> best;
    std::size_t bestIndex = 0;
    bool pruned = false;

    for (std::size_t i = 0; i < moves.size(); ++i) {
        const auto index = reorder ? order[i].index : i;
        const auto move = moves[index];
        const auto moved = *board.at(move.from);
        const auto target = board.at(move.to);
        const bool capturedOpp = target && target->color == opponent;
        if (move.to == goal || (capturedOpp && scan.oppCount == 1))
            return Decision{move, red ? 1.0 : -1.0, true};

        const Board next = applyLegalMove(board, move);
        std::uint64_t nextHash =
            hash ^ ctx.z.key(move.from, moved) ^ ctx.z.key(move.to, moved) ^ ctx.z.side;
        if (target)
            nextHash ^= ctx.z.key(move.to, *target);

        double score = 0;
        bool scoreExact = true;

        if (depth == 1) {
            ctx.hitHorizon = true;
            if (useTT) {
                const auto *entry = ctx.tt.probe(nextHash, 0);
                if (entry && entry->bound == Bound::Exact) {
                    score = entry->value;
                } else {
                    if (ctx.limits.stats)
                        ++ctx.limits.stats->evaluations;
                    score = ctx.evaluator.evaluate(next, opponent);
                    ctx.tt.store(nextHash, 0, score, Bound::Exact);
                }
            } else {
                if (ctx.limits.stats)
                    ++ctx.limits.stats->evaluations;
                score = ctx.evaluator.evaluate(next, opponent);
            }
        } else {
            const int chanceDepth = depth - 1;
            bool cached = false;
            if (useTT) {
                if (const auto *entry = ctx.tt.probe(nextHash, chanceDepth)) {
                    if (entry->bound == Bound::Exact) {
                        score = entry->value;
                        cached = true;
                    } else if (entry->bound == Bound::Lower &&
                               entry->value > window.beta + margin) {
                        score = entry->value;
                        scoreExact = false;
                        cached = true;
                    } else if (entry->bound == Bound::Upper &&
                               entry->value < window.alpha - margin) {
                        score = entry->value;
                        scoreExact = false;
                        cached = true;
                    }
                }
            }

            if (!cached) {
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
                bool chanceExact = true;
                bool chanceCutoff = false;
                Bound chanceBound = Bound::Exact;
                // Group consecutive rolls with identical choices. Each group has
                // probability multiplicity / 6, including the two endpoints.
                int roll = 1;
                while (roll <= piecesPerSide) {
                    int end = roll;
                    while (end < piecesPerSide) {
                        int left = std::clamp(end, low, high),
                            right = std::clamp(end + 1, low, high);
                        if (left != right && (alive[left] || alive[right]))
                            break;
                        ++end;
                    }
                    const int weight = end - roll + 1, remaining = piecesPerSide - end;
                    Window childWindow;
                    if (ctx.mode != SearchMode::Full) {
                        // Even if all remaining rolls score +1 (-1), the current
                        // group must exceed alpha (stay below beta) to matter.
                        childWindow.alpha = std::max(
                            -1., (piecesPerSide * window.alpha - score - remaining) / weight -
                                     2 * piecesPerSide * margin);
                        childWindow.beta = std::min(
                            1., (piecesPerSide * window.beta - score + remaining) / weight +
                                    2 * piecesPerSide * margin);
                    }
                    auto child =
                        decide(next, opponent, roll, chanceDepth, nextHash, ctx, childWindow);
                    if (!child)
                        return std::nullopt;
                    chanceExact = chanceExact && child->exact;
                    for (; roll <= end; ++roll)
                        score += child->score;
                    if (ctx.mode != SearchMode::Full) {
                        const double upper = (score + remaining) / piecesPerSide;
                        const double lower = (score - remaining) / piecesPerSide;
                        if (upper < window.alpha - margin || lower > window.beta + margin) {
                            if (ctx.limits.stats && remaining)
                                ++ctx.limits.stats->cutoffs;
                            chanceCutoff = true;
                            if (upper < window.alpha - margin) {
                                score = score + remaining;
                                chanceBound = Bound::Upper;
                            } else {
                                score = score - remaining;
                                chanceBound = Bound::Lower;
                            }
                            break;
                        }
                    }
                }
                score /= piecesPerSide;
                scoreExact = !chanceCutoff && chanceExact;
                if (useTT) {
                    if (chanceCutoff)
                        ctx.tt.store(nextHash, chanceDepth, score, chanceBound);
                    else if (chanceExact)
                        ctx.tt.store(nextHash, chanceDepth, score, Bound::Exact);
                }
            }
        }
        if (!best || (score == best->score && index < bestIndex) ||
            (red ? score > best->score : score < best->score)) {
            bestIndex = index;
            best = Decision{move, score, scoreExact};
        }
        if (ctx.mode != SearchMode::Full) {
            if (red)
                window.alpha = std::max(window.alpha, best->score);
            else
                window.beta = std::min(window.beta, best->score);
            if (window.alpha > window.beta + margin) {
                pruned = true;
                break;
            }
        }
    }
    if (best && pruned)
        best->exact = false;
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
    auto &tt = threadTable();
    if (mode != SearchMode::Full)
        tt.nextGeneration();
    const auto &z = zobrist();
    const std::uint64_t rootHash = z.hashBoard(state.board, state.turn);
    SearchContext ctx{evaluator, limits, tt, z, mode};
    // A partial layer cannot fairly compare the root moves.
    int layer = limits.deadline ? 1 : depth;
    while (true) {
        ctx.hitHorizon = false;
        const auto result = decide(state.board, state.turn, *state.dice, layer, rootHash, ctx, {},
                                   limits.deadline && layer > 1 ? &best : nullptr);
        if (!result || limits.expired())
            break;
        best = result->move;
        if (limits.stats) {
            limits.stats->completedDepth = layer;
            limits.stats->rootScore = result->score;
        }
        if (layer == depth || !ctx.hitHorizon || result->score == 1 || result->score == -1)
            break;
        ++layer;
    }
    return best;
}

} // namespace einstein
