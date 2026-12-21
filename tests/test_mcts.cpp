#include "ai/factory.h"
#include "ai/search/mcts.h"
#include "core/layout.h"
#include "core/rules.h"
#include <stdexcept>

using namespace einstein;
void check(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}
int main() {
    std::mt19937 rng(42), replay(42);
    State s{initialBoard(orderedLayout, orderedLayout).value(), Color::Red, 3};
    SearchStats stats;
    auto first = mctsSearch(s, 500, rng, {std::nullopt, &stats}).value();
    auto again = mctsSearch(s, 500, replay).value();
    check(first.from == again.from && first.to == again.to && rng == replay, "fixed seed");
    check(stats.iterations == 500 && stats.nodes > 7 && stats.nodes <= 500 && stats.rollouts > 0,
          "tree growth");
    check(applyMove(s.board, s.turn, 3, first).has_value(), "legal");
    SearchStats stopped;
    auto fallback = mctsSearch(s, 100, rng, {SearchLimits::Clock::time_point::min(), &stopped});
    check(fallback && stopped.iterations == 0 && applyMove(s.board, s.turn, 3, *fallback),
          "deadline");
    for (auto name : {"mcts:trained:iterations=200", "mcts:mlp:iterations=200"}) {
        SearchStats measured;
        auto choice = strategyNamed(name).create(42)->chooseMove(s, {std::nullopt, &measured});
        check(choice && measured.iterations == 200 && measured.evaluations > 0 &&
                  measured.rollouts == 0,
              "value backup");
    }
    s.dice.reset();
    check(!mctsSearch(s, 1, rng), "missing roll");
    Board board;
    check(board.place({3, 3}, {Color::Red, 1}) && board.place({1, 1}, {Color::Blue, 1}), "setup");
    for (auto turn : {Color::Red, Color::Blue}) {
        auto win = mctsSearch({board, turn, 6}, 1, rng).value();
        check(win.to == (turn == Color::Red ? Position{4, 4} : Position{0, 0}), "immediate win");
        check(!mctsSearch({applyMove(board, turn, 6, win).value(), turn, 6}, 1, rng), "finished");
    }
}
