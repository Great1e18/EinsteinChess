#include "core/random.h"

#include <algorithm>

namespace einstein {

Layout randomLayout(std::mt19937 &rng) {
    Layout layout = orderedLayout;
    std::shuffle(layout.begin(), layout.end(), rng);
    return layout;
}

int rollDice(std::mt19937 &rng) {
    std::uniform_int_distribution<int> dice(1, piecesPerSide);
    return dice(rng);
}

} // namespace einstein
