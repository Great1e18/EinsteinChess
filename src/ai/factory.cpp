#include "ai/factory.h"
#include "ai/evaluation/linear.h"
#include "ai/evaluation/material_distance.h"
#include "ai/evaluation/mlp.h"
#include "ai/evaluation/trained_weights.h"
#include "ai/strategies/expectiminimax_strategy.h"
#include "ai/strategies/greedy_strategy.h"
#include "ai/strategies/mcts_strategy.h"
#include "ai/strategies/monte_carlo_strategy.h"
#include "ai/strategies/random_strategy.h"
#include "ai/strategies/rule_strategy.h"

#include <charconv>
#include <limits>
#include <stdexcept>

namespace einstein {
namespace {
int positive(const std::string &option, const std::string &prefix) {
    if (option.rfind(prefix, 0) != 0)
        throw std::invalid_argument("Expected " + prefix + "N");
    int n;
    const auto end = option.data() + option.size();
    const auto parsed = std::from_chars(option.data() + prefix.size(), end, n);
    if (parsed.ec != std::errc{} || parsed.ptr != end || n <= 0)
        throw std::invalid_argument("Invalid " + option);
    return n;
}

using EvaluationFactory = std::unique_ptr<Evaluator> (*)();
EvaluationFactory evaluatorNamed(const std::string &name) {
    if (name == "coords")
        return []() -> std::unique_ptr<Evaluator> {
            return std::make_unique<PieceEvaluator>(Encoding::Coordinates);
        };
    if (name == "full")
        return []() -> std::unique_ptr<Evaluator> {
            return std::make_unique<PieceEvaluator>(Encoding::Full);
        };
    if (name == "hybrid")
        return []() -> std::unique_ptr<Evaluator> {
            return std::make_unique<PieceEvaluator>(Encoding::Hybrid);
        };
    if (name == "mlp")
        return []() -> std::unique_ptr<Evaluator> { return std::make_unique<MlpEvaluator>(); };
    if (name == "trained")
        return []() -> std::unique_ptr<Evaluator> {
            return std::make_unique<LinearEvaluator>(trainedWeights);
        };
    if (name == "linear")
        return []() -> std::unique_ptr<Evaluator> { return std::make_unique<LinearEvaluator>(); };
    if (name == "material")
        return []() -> std::unique_ptr<Evaluator> {
            return std::make_unique<MaterialDistanceEvaluator>();
        };
    throw std::invalid_argument("Unknown evaluator: " + name);
}
} // namespace

std::unique_ptr<Evaluator> makeEvaluator(const std::string &name) { return evaluatorNamed(name)(); }
StrategySpec strategyNamed(const std::string &name, bool timed) {
    std::string text = name;
    if (name == "greedy")
        text = "greedy:material";
    if (name == "emm2" || name == "emm3")
        text = "emm:material:depth=" + name.substr(3);
    if (name == "mcts500")
        text = "mcts:iterations=500";
    if (name == "mc60")
        text = "mc:samples=60";

    SearchMode mode = SearchMode::Full;
    if (text.rfind("ordered:", 0) == 0) {
        mode = SearchMode::OrderedStar1;
        text = "emm:" + text.substr(8);
    }
    if (text.rfind("star1:", 0) == 0) {
        mode = SearchMode::Star1;
        text = "emm:" + text.substr(6);
    }
    if (timed && text == "mcts")
        text = "mcts:iterations=" + std::to_string(std::numeric_limits<int>::max());
    if (timed && text == "mc")
        text = "mc:samples=" + std::to_string(std::numeric_limits<int>::max());
    if (timed && text.rfind("emm:", 0) == 0 && text.find(':', 4) == std::string::npos)
        text += ":depth=" + std::to_string(std::numeric_limits<int>::max());
    if (text == "random")
        return {name, [](std::uint32_t seed) { return std::make_unique<RandomStrategy>(seed); }};
    if (text == "rule")
        return {name, [](std::uint32_t) { return std::make_unique<RuleStrategy>(); }};
    if (text.rfind("mcts:", 0) == 0) {
        const auto split = text.find(':', 5);
        auto option = text.substr(5);
        EvaluationFactory make = nullptr;
        if (split != std::string::npos) {
            make = evaluatorNamed(text.substr(5, split - 5));
            option = text.substr(split + 1);
        } else if (timed && option.find('=') == std::string::npos) {
            make = evaluatorNamed(option);
            option = "iterations=" + std::to_string(std::numeric_limits<int>::max());
        }
        const int iterations = positive(option, "iterations=");
        return {name, [iterations, make](std::uint32_t seed) {
                    return std::make_unique<MctsStrategy>(iterations, seed,
                                                          make ? make() : nullptr);
                }};
    }
    if (text.rfind("mc:", 0) == 0) {
        const int samples = positive(text.substr(3), "samples=");
        return {name, [samples](std::uint32_t seed) {
                    return std::make_unique<MonteCarloStrategy>(samples, seed);
                }};
    }
    if (text.rfind("greedy:", 0) == 0) {
        const auto make = evaluatorNamed(text.substr(7));
        return {name, [make](std::uint32_t) { return std::make_unique<GreedyStrategy>(make()); }};
    }
    if (text.rfind("emm:", 0) == 0) {
        const auto split = text.find(':', 4);
        if (split == std::string::npos)
            throw std::invalid_argument("Missing depth");
        const auto make = evaluatorNamed(text.substr(4, split - 4));
        const int depth = positive(text.substr(split + 1), "depth=");
        return {name, [make, depth, mode](std::uint32_t) {
                    return std::make_unique<ExpectiminimaxStrategy>(depth, make(), mode);
                }};
    }
    throw std::invalid_argument("Unknown strategy: " + name);
}

const std::vector<StrategySpec> &strategies() {
    static const std::vector<StrategySpec> presets{strategyNamed("random"), strategyNamed("greedy"),
                                                   strategyNamed("rule"),   strategyNamed("emm2"),
                                                   strategyNamed("emm3"),   strategyNamed("mc60"),
                                                   strategyNamed("mcts500")};
    return presets;
}
} // namespace einstein
