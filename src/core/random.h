#ifndef EINSTEIN_CORE_RANDOM_H
#define EINSTEIN_CORE_RANDOM_H

#include "core/layout.h"

#include <random>

namespace einstein {

Layout randomLayout(std::mt19937 &rng);
int rollDice(std::mt19937 &rng);

} // namespace einstein

#endif
