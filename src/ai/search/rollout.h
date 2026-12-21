#ifndef EINSTEIN_AI_ROLLOUT_H
#define EINSTEIN_AI_ROLLOUT_H
#include "ai/search_limits.h"
#include "core/board.h"
#include <random>
namespace einstein {
// Starts before rolling. An interrupted simulation has no winner.
std::optional<Color> randomRollout(Board board, Color turn, std::mt19937 &rng,
                                   const SearchLimits &limits);
} // namespace einstein
#endif
