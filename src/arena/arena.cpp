#include "arena/arena.h"

#include "core/random.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace einstein::arena {

void Statistics::record(GameResult aRed, GameResult aBlue) {
    const bool first = aRed.winner == Color::Red;
    const bool second = aBlue.winner == Color::Blue;
    winsAsRed += first;
    winsAsBlue += second;
    aTime.add(aRed.red);
    aTime.add(aBlue.blue);
    bTime.add(aRed.blue);
    bTime.add(aBlue.red);
    if (!pairs())
        minPlies = aRed.plies;
    ++pairScores[first + second];
    auto recordGame = [&](const GameResult &game, bool aWon) {
        totalPlies += game.plies;
        if (game.plies < minPlies)
            minPlies = game.plies;
        maxPlies = std::max(maxPlies, game.plies);
        switch (game.reason) {
        case WinReason::Timeout:
            if (!aWon)
                ++aTimeouts;
            else
                ++bTimeouts;
            break;
        case WinReason::Corner:
            ++corner;
            break;
        case WinReason::Elimination:
            ++elimination;
            break;
        case WinReason::Both:
            ++both;
            break;
        }
    };
    recordGame(aRed, first);
    recordGame(aBlue, second);
}

std::uint64_t Statistics::pairs() const { return pairScores[0] + pairScores[1] + pairScores[2]; }

double Statistics::winRate() const {
    if (!pairs())
        throw std::logic_error("No games played");
    return (winsAsRed + winsAsBlue) / (2.0 * pairs());
}

std::optional<double> Statistics::standardError() const {
    const double n = pairs();
    if (n < 2)
        return std::nullopt;
    const double mean = winRate();
    double sum = 0;
    for (std::size_t i = 0; i < pairScores.size(); ++i) {
        const double diff = 0.5 * i - mean;
        sum += pairScores[i] * diff * diff;
    }
    return std::sqrt(sum / (n * (n - 1)));
}

Statistics runMatchup(const StrategySpec &a, const StrategySpec &b, Config config,
                      const PairSink &sink) {
    if (config.firstPair >= config.pairs)
        throw std::invalid_argument("Expected at least one pair");
    Statistics stats;
    for (std::uint32_t id = config.firstPair; id < config.pairs; ++id) {
        std::seed_seq sequence{config.seed, id};
        std::array<std::uint32_t, 4> seeds{};
        sequence.generate(seeds.begin(), seeds.end());
        const auto layoutSeed = seeds[0], diceSeed = seeds[1];
        const auto seedA = seeds[2], seedB = seeds[3];
        std::mt19937 layouts(layoutSeed);
        const auto red = randomLayout(layouts);
        const auto blue = randomLayout(layouts);
        const auto board = initialBoard(red, blue).value();

        auto play = [&](bool swap) {
            try {
                auto first = a.create(seedA);
                auto second = b.create(seedB);
                if (!first || !second)
                    throw std::logic_error("Null strategy");
                Game game(board, std::mt19937(diceSeed));
                return swap ? playGame(game, *second, *first, config.time)
                            : playGame(game, *first, *second, config.time);
            } catch (const std::exception &error) {
                throw std::runtime_error(
                    a.name + " vs " + b.name + ", seed " + std::to_string(config.seed) + ", pair " +
                    std::to_string(id) + (swap ? ", A blue: " : ", A red: ") + error.what());
            }
        };
        const auto first = play(false);
        const auto second = play(true);
        stats.record(first, second);
        if (sink)
            sink({id, red, blue, diceSeed, seedA, seedB, first, second});
    }
    return stats;
}

} // namespace einstein::arena
