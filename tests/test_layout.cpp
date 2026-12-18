#include "core/random.h"

#include <algorithm>
#include <stdexcept>

using namespace einstein;

void check(bool condition, const char *message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

int main() {
    const Layout blue{6, 5, 4, 3, 2, 1};
    const auto board = initialBoard(orderedLayout, blue);
    check(board.has_value(), "valid setup rejected");
    // Positive numbers denote red, negative numbers denote blue.
    constexpr int expected[5][5] = {
        {1, 2, 3, 0, 0}, {4, 5, 0, 0, 0}, {6, 0, 0, 0, -1}, {0, 0, 0, -2, -3}, {0, 0, -4, -5, -6}};
    for (int r = 0; r < boardSize; ++r) {
        for (int c = 0; c < boardSize; ++c) {
            const auto piece = board->at({r, c});
            int actual = 0;
            if (piece) {
                actual = piece->color == Color::Red ? piece->number : -piece->number;
            }
            check(actual == expected[r][c], "incorrect starting square");
        }
    }

    Layout layout = orderedLayout;
    int count = 0;
    do {
        check(isValidLayout(layout) && initialBoard(layout, layout), "valid permutation rejected");
        ++count;
    } while (std::next_permutation(layout.begin(), layout.end()));
    check(count == 720, "missing permutations");

    for (int invalid : {0, 1, 7}) {
        Layout bad = orderedLayout;
        bad.back() = invalid;
        check(!isValidLayout(bad) && !initialBoard(bad, blue) && !initialBoard(blue, bad),
              "invalid layout accepted");
    }

    // Compare two engines locally: standard libraries may shuffle differently.
    std::mt19937 first(42), second(42);
    for (int i = 0; i < 100; ++i) {
        const auto shuffled = randomLayout(first);
        check(isValidLayout(shuffled) && shuffled == randomLayout(second), "shuffle failed");
        const int dice = rollDice(first);
        check(dice >= 1 && dice <= 6 && dice == rollDice(second), "dice failed");
    }
    check(first != std::mt19937(42), "random engine did not advance");
}
