#ifndef EINSTEIN_ARENA_MATCH_H
#define EINSTEIN_ARENA_MATCH_H

#include "ai/strategy.h"
#include "game/game.h"

namespace einstein::arena {

enum class WinReason { Corner, Elimination, Both, Timeout };
struct TimeControl {
    std::chrono::milliseconds limit{0};
    std::chrono::microseconds reserve{0};
};
struct Timing {
    std::chrono::nanoseconds total{0}, longest{0};
    std::uint64_t calls = 0;
    void add(const Timing &other);
};

struct GameResult {
    Color winner;
    WinReason reason;
    int plies;
    Timing red{}, blue{};
};

GameResult playGame(Game game, Strategy &red, Strategy &blue, TimeControl time = {});

} // namespace einstein::arena

#endif
