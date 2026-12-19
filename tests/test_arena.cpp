#include "arena/arena.h"
#include "core/rules.h"

#include <cmath>
#include <stdexcept>
#include <thread>

using namespace einstein;
using namespace einstein::arena;

void check(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}

class FirstMove final : public Strategy {
    std::optional<Move> chooseMove(const State &state, const SearchLimits &) override {
        return legalMoves(state.board, state.turn, *state.dice).front();
    }
};

class Invalid final : public Strategy {
    std::optional<Move> chooseMove(const State &, const SearchLimits &) override {
        return std::nullopt;
    }
};

class Slow final : public Strategy {
    std::optional<Move> chooseMove(const State &, const SearchLimits &limits) override {
        check(limits.deadline.has_value(), "missing deadline");
        std::this_thread::sleep_for(std::chrono::milliseconds(3));
        return std::nullopt;
    }
};
int main() {
    Statistics s;
    const GameResult r{Color::Red, WinReason::Corner, 5};
    const GameResult b{Color::Blue, WinReason::Elimination, 8};
    s.record(r, b);
    check(s.winRate() == 1 && !s.standardError(), "A wins twice");
    s.record(b, r);
    s.record(r, r);
    check(s.winRate() == 0.5 && std::abs(s.standardError().value() - std::sqrt(1.0 / 12)) < 1e-10,
          "paired error");
    check(s.minPlies == 5 && s.maxPlies == 8 && s.totalPlies == 36 && s.corner == 4 &&
              s.elimination == 2,
          "statistics");

    Board board;
    check(board.place({4, 3}, {Color::Red, 1}) && board.place({4, 4}, {Color::Blue, 1}), "setup");
    FirstMove player;
    Slow slow;
    const auto timeout =
        playGame(Game(board, std::mt19937(1)), slow, player, {std::chrono::milliseconds(1)});
    check(timeout.winner == Color::Blue && timeout.reason == WinReason::Timeout &&
              timeout.plies == 0,
          "timeout before move");
    Statistics timed;
    timed.record(timeout, timeout);
    timed.record(r, b);
    check(timed.aTimeouts == 1 && timed.bTimeouts == 1 && timed.minPlies == 0 &&
              timed.aTime.calls == 1 && timed.bTime.calls == 1,
          "timeout attribution");
    const auto end = playGame(Game(board, std::mt19937(1)), player, player);
    check(end.reason == WinReason::Both && end.plies == 1, "simultaneous win");

    const StrategySpec extra{"first", [](std::uint32_t) { return std::make_unique<FirstMove>(); }};
    for (const auto &spec : strategies()) {
        const auto stats = runMatchup(extra, spec, {10, 42});
        check(stats.pairs() == 10 && stats.corner + stats.elimination + stats.both == 20,
              "third strategy");
    }
    const auto greedy = strategyNamed("greedy");
    const auto mirror = runMatchup(greedy, greedy, {32, 42}, [](const PairResult &p) {
        check(p.aRed.winner == p.aBlue.winner && p.aRed.plies == p.aBlue.plies, "pair mismatch");
    });
    check(mirror.pairScores[1] == 32, "self play must split");
    const StrategySpec broken{"broken", [](std::uint32_t) { return std::make_unique<Invalid>(); }};
    try {
        runMatchup(broken, greedy, {1, 42});
    } catch (const std::runtime_error &e) {
        check(std::string(e.what()).find("seed 42, pair 0") != std::string::npos,
              "missing context");
        return 0;
    }
    throw std::runtime_error("illegal move not rejected");
}
