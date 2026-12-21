#ifndef EINSTEIN_AI_FACTORY_H
#define EINSTEIN_AI_FACTORY_H

#include "ai/evaluation/evaluator.h"
#include "ai/strategy.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace einstein {

struct StrategySpec {
    std::string name;
    std::function<std::unique_ptr<Strategy>(std::uint32_t)> create;
};

const std::vector<StrategySpec> &strategies();
std::unique_ptr<Evaluator> makeEvaluator(const std::string &name);
StrategySpec strategyNamed(const std::string &name, bool timed = false);

} // namespace einstein

#endif
