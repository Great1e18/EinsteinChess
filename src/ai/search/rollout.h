#ifndef EINSTEIN_AI_ROLLOUT_H
#define EINSTEIN_AI_ROLLOUT_H
#include "ai/search_limits.h"
#include "core/board.h"
#include <random>
namespace einstein {
// Optionally reuse a sampled first roll. An interrupted simulation has no winner.
std::optional<Color> randomRollout(Board board, Color turn, std::mt19937 &rng,
                                   const SearchLimits &limits,
                                   std::optional<int> firstRoll = std::nullopt);
} // namespace einstein
#endif
