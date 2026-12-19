#include "core/random.h"

#include <array>
#include <stdexcept>

using namespace einstein;

void check(bool condition, const char *message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

// Replay within one standard library, without pinning its distribution algorithm.
void testDice() {
    std::mt19937 rng(42), replay(42);
    std::array<bool, piecesPerSide> seen{};
    for (int i = 0; i < 1000; ++i) {
        const int value = rollDice(rng);
        check(value >= 1 && value <= piecesPerSide, "dice out of range");
        check(value == rollDice(replay), "dice replay diverged");
        seen[value - 1] = true;
    }
    check(rng != std::mt19937(42), "rolling did not advance engine");
    for (bool appeared : seen) {
        check(appeared, "missing dice face");
    }
}

void testShuffle() {
    std::mt19937 rng(42), replay(42);
    const auto first = randomLayout(rng);
    check(isValidLayout(first) && first == randomLayout(replay), "invalid first shuffle");
    bool varied = false;
    for (int i = 0; i < 100; ++i) {
        const auto layout = randomLayout(rng);
        check(isValidLayout(layout), "invalid permutation");
        check(layout == randomLayout(replay), "shuffle replay diverged");
        if (layout != first) {
            varied = true;
        }
    }
    check(rng != std::mt19937(42), "shuffle did not advance engine");
    check(varied, "shuffle always produced the same layout");
}

int main() {
    testDice();
    testShuffle();
}
