#include "ai/strategies/random_strategy.h"

#include <array>
#include <stdexcept>

using namespace einstein;

void check(bool condition, const char *message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

int main() {
    RandomStrategy random(42);
    Strategy &ai = random;
    RandomStrategy replay(42);

    Board board;
    check(board.place({1, 1}, {Color::Red, 2}) && board.place({2, 2}, {Color::Red, 5}) &&
              board.place({1, 0}, {Color::Blue, 3}),
          "setup failed");

    check(!ai.chooseMove({board, Color::Red, std::nullopt}), "move before roll");
    check(!ai.chooseMove({board, Color::Red, 0}) && !ai.chooseMove({board, Color::Red, 7}),
          "invalid dice accepted");
    check(!ai.chooseMove({Board{}, Color::Red, 3}), "move on empty board");
    Board finished = board;
    check(finished.place({4, 4}, {Color::Red, 6}), "terminal setup failed");
    check(!ai.chooseMove({finished, Color::Blue, 3}), "move after win");

    // Red 3 is missing. Both 2 and 5 have three moves, including a friendly capture.
    const State state{board, Color::Red, 3};
    constexpr std::array<Move, 6> expected{{{{1, 1}, {1, 2}},
                                            {{1, 1}, {2, 1}},
                                            {{1, 1}, {2, 2}},
                                            {{2, 2}, {2, 3}},
                                            {{2, 2}, {3, 2}},
                                            {{2, 2}, {3, 3}}}};
    std::array<bool, expected.size()> seen{};
    for (int trial = 0; trial < 256; ++trial) {
        const auto move = ai.chooseMove(state);
        const auto other = replay.chooseMove(state);
        check(move && other && move->from == other->from && move->to == other->to,
              "same seed diverged or rejected requests consumed randomness");
        std::size_t i = 0;
        while (i < expected.size() &&
               !(expected[i].from == move->from && expected[i].to == move->to)) {
            ++i;
        }
        check(i < expected.size(), "illegal random move");
        seen[i] = true;
    }
    for (bool chosen : seen) {
        check(chosen, "random strategy missed a candidate");
    }

    const auto forced = ai.chooseMove({board, Color::Blue, 3});
    check(forced && forced->from == Position{1, 0} && forced->to == Position{0, 0},
          "forced blue move");
}
