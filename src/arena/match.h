#ifndef EINSTEIN_ARENA_MATCH_H
#define EINSTEIN_ARENA_MATCH_H

#include "ai/strategy.h"
#include "game/game.h"

namespace einstein::arena {

enum class WinReason { Corner, Elimination, Both };

struct GameResult {
    Color winner;
    WinReason reason;
    int plies;
};

GameResult playGame(Game game, Strategy &red, Strategy &blue);

} // namespace einstein::arena

#endif
