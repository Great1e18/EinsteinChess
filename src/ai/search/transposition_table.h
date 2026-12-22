#ifndef EINSTEIN_AI_SEARCH_TRANSPOSITION_TABLE_H
#define EINSTEIN_AI_SEARCH_TRANSPOSITION_TABLE_H

#include "core/board.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace einstein::search_detail {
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

inline const Zobrist &zobrist() {
    static const Zobrist table;
    return table;
}

enum class Bound : std::uint8_t { None, Exact, Lower, Upper };

struct TTEntry {
    std::uint64_t key = 0;
    double value = 0.0;
    int depth = -1;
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
            entry.depth = depth;
            entry.generation = generation_;
            entry.bound = bound;
        }
    }

  private:
    std::vector<TTEntry> entries_;
    std::uint16_t generation_ = 0;
};

inline TranspositionTable &threadTable() {
    static thread_local TranspositionTable tt;
    return tt;
}

} // namespace einstein::search_detail
#endif
