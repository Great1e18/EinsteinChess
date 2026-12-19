#include "ai/factory.h"

#include "ai/strategies/expectiminimax_strategy.h"
#include "ai/strategies/greedy_strategy.h"
#include "ai/strategies/monte_carlo_strategy.h"
#include "ai/strategies/random_strategy.h"
#include "ai/strategies/rule_strategy.h"

#include <stdexcept>

namespace einstein {

const std::vector<StrategySpec> &strategies() {
    static const std::vector<StrategySpec> registry{
        {"random", [](std::uint32_t seed) { return std::make_unique<RandomStrategy>(seed); }},
        {"greedy", [](std::uint32_t) { return std::make_unique<GreedyStrategy>(); }},
        {"rule", [](std::uint32_t) { return std::make_unique<RuleStrategy>(); }},
        {"emm2", [](std::uint32_t) { return std::make_unique<ExpectiminimaxStrategy>(2); }},
        {"emm3", [](std::uint32_t) { return std::make_unique<ExpectiminimaxStrategy>(3); }},
        {"mc60", [](std::uint32_t seed) { return std::make_unique<MonteCarloStrategy>(60, seed); }},
    };
    return registry;
}

const StrategySpec &strategyNamed(const std::string &name) {
    for (const auto &spec : strategies()) {
        if (spec.name == name)
            return spec;
    }
    throw std::invalid_argument("Unknown strategy: " + name);
}

} // namespace einstein
