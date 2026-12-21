#ifndef EINSTEIN_ARENA_ARENA_H
#define EINSTEIN_ARENA_ARENA_H

#include "ai/factory.h"
#include "arena/match.h"
#include "core/layout.h"

#include <array>
#include <optional>

namespace einstein::arena {

struct Config {
    std::uint32_t pairs = 1000;
    std::uint32_t seed = 42;
    TimeControl time{};
    std::uint32_t firstPair = 0;
};

struct PairResult {
    std::uint32_t id;
    Layout red, blue;
    std::uint32_t diceSeed, seedA, seedB;
    GameResult aRed, aBlue;
};

struct Statistics {
    std::array<std::uint64_t, 3> pairScores{}; // Counts of 0, 1 and 2 wins by A
    std::uint64_t winsAsRed = 0, winsAsBlue = 0;
    std::uint64_t corner = 0, elimination = 0, both = 0;
    std::uint64_t totalPlies = 0;
    Timing aTime{}, bTime{};
    std::uint64_t aTimeouts = 0, bTimeouts = 0;
    int minPlies = 0, maxPlies = 0;

    void record(GameResult aRed, GameResult aBlue);
    std::uint64_t pairs() const;
    double winRate() const;
    std::optional<double> standardError() const;
};

using PairSink = std::function<void(const PairResult &)>;
Statistics runMatchup(const StrategySpec &a, const StrategySpec &b, Config config,
                      const PairSink &sink = {});

} // namespace einstein::arena

#endif
