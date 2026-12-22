#include "ai/evaluation/linear.h"
#include "ai/evaluation/material_distance.h"
#include "ai/evaluation/mlp/models.h"
#include "ai/evaluation/trained_weights.h"
#include "ai/factory.h"
#include "ai/features/pieces.h"
#include "ai/search/expectiminimax.h"
#include "ai/search/greedy.h"
#include "ai/search/monte_carlo.h"
#include "core/rules.h"
#include <cmath>

#include <stdexcept>

using namespace einstein;

void check(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}

// Blue 1 moves only on roll 1; blue 2 moves on rolls 2..6.
// For red's right move, blue 1 can force -0.9, otherwise red scores 0.6.
// Its mean 0.35 beats the downward move's guaranteed 0.3.
class ChanceTest final : public Evaluator {
    double estimate(const Board &board, Color turn) const override {
        check(turn == Color::Red, "expected two plies");
        if (board.at({0, 1}))
            return board.at({3, 2}) ? -0.9 : 0.6;
        if (board.at({1, 0}))
            return 0.3;
        return 0.0;
    }
};

int main() {
    constexpr auto red = Color::Red, blue = Color::Blue;
    check(!SearchLimits{}.expired(), "unlimited budget");
    check(SearchLimits{SearchLimits::Clock::time_point::min()}.expired(), "expired budget");
    Board pieces;
    check(pieces.place({0, 0}, {red, 1}) && pieces.place({2, 3}, {red, 3}) &&
              pieces.place({1, 0}, {red, 6}) && pieces.place({4, 4}, {blue, 2}),
          "piece setup");
    auto x = encodePieces(pieces, red, Encoding::Hybrid);
    check(x[0] == 1 && x[5] == 0 && x[3] == 2. / 6 && x[13] == 4. / 6 && x[28] == .5 &&
              x[14] == .5 && x[38] == 1,
          "selection and distance");
    auto y = encodePieces(pieces, blue, Encoding::Coordinates);
    check(y[3] == 1 && y[4] == 0 && y[5] == 0 && y[25] == .5 && y[26] == .25, "blue rotation");
    LinearEvaluator linear;
    Board threats;
    check(threats.place({3, 3}, {red, 1}) && threats.place({1, 1}, {blue, 6}), "threats setup");
    check(linear.evaluate(threats, red) > 0 &&
              linear.evaluate(threats, red) == -linear.evaluate(threats, blue),
          "symmetric corner threats");
    check(std::abs(LinearEvaluator(trainedWeights).evaluate(threats, red) -
                   std::tanh(trainedWeights[10] / 3)) < 1e-12,
          "exported active threat");
    MlpEvaluator mlp;
    check(std::abs(mlp.evaluate(threats, red) - 0.75583156) < 1e-6 &&
              mlp.evaluate(threats, red) == -mlp.evaluate(threats, blue),
          "NumPy corner prediction");
    LinearVector onlyThreat{};
    onlyThreat[10] = 3;
    check(LinearEvaluator(onlyThreat).evaluate(threats, red) == std::tanh(1.0),
          "active corner threat");
    check(LinearEvaluator(LinearVector{}).evaluate(threats, red) == 0, "zero weights");
    for (auto name :
         {"greedy:linear", "emm:linear:depth=2", "greedy:trained", "emm:trained:depth=2"})
        check(strategyNamed(name).create(42)->chooseMove({threats, red, 1})->to == Position{4, 4},
              "linear win");
    Board board;
    check(board.place({0, 0}, {red, 1}) && board.place({3, 3}, {blue, 1}) &&
              board.place({4, 4}, {blue, 2}),
          "setup");
    const State state{board, red, 1};
    const SearchLimits expired{SearchLimits::Clock::time_point::min()};
    const SearchLimits ample{SearchLimits::Clock::time_point::max()};
    std::mt19937 rng(42);
    check(monteCarloSearch(state, 60, rng, expired)->to == legalMoves(board, red, 1).front().to,
          "MC fallback");
    check(monteCarloSearch(state, 2, rng, ample).has_value(), "MC rounds");
    MaterialDistanceEvaluator eval;
    SearchStats stats;
    SearchLimits measured{std::nullopt, &stats};
    check(expectiminimaxSearch(state, eval, 1, measured).has_value() && stats.nodes == 1 &&
              stats.evaluations == 3 && stats.completedDepth == 1,
          "decision counters");
    check(monteCarloSearch(state, 2, rng, measured).has_value() && stats.rollouts == 6,
          "rollout counter");
    check(expectiminimaxSearch(state, eval, 3, expired)->to == legalMoves(board, red, 1).front().to,
          "fallback");
    check(expectiminimaxSearch(state, eval, 2, ample)->to ==
              expectiminimaxSearch(state, eval, 2)->to,
          "completed layer");
    stats = {};
    for (auto mode : {SearchMode::Star1, SearchMode::OrderedStar1}) {
        check(expectiminimaxSearch(state, eval, 3, ample, mode)->to ==
                  expectiminimaxSearch(state, eval, 3)->to,
              "iterative choice");
        check(expectiminimaxSearch(state, eval, 3, expired, mode)->to ==
                  legalMoves(board, red, 1).front().to,
              "timed fallback");
    }
    const auto best = expectiminimaxSearch(state, ChanceTest{}, 2, measured);
    check(stats.nodes == 7, "three moves with two distinct replies each");
    check(best && best->to == Position{0, 1}, "six-roll expectation");
    MaterialDistanceEvaluator evaluator;
    for (Color side : {red, blue}) {
        const State s{board, side, 1};
        const auto greedy = greedySearch(s, evaluator);
        const auto one = expectiminimaxSearch(s, evaluator, 1);
        check(one && greedy && one->to == greedy->to, "depth one differs from greedy");
    }

    for (const auto *name :
         {"greedy:material", "emm:material:depth=1", "mc:samples=3", "mcts:iterations=20"}) {
        check(strategyNamed(name).create(42)->chooseMove(state).has_value(), "configured strategy");
    }
    for (const auto *name :
         {"greedy:bad", "mc:samples=0", "mc:depth=1", "emm:material:depth=2x", "emm:material", "mc",
          "mcts", "mcts:iterations=0", "mcts:samples=10"}) {
        try {
            (void)strategyNamed(name);
        } catch (const std::invalid_argument &) {
            continue;
        }
        throw std::runtime_error("invalid strategy accepted");
    }
    Board race;
    check(race.place({3, 3}, {red, 1}) && race.place({1, 1}, {blue, 1}), "race setup");
    for (const auto &spec : strategies()) {
        if (spec.name == "random")
            continue;
        auto ai = spec.create(7);
        check(!ai->chooseMove({race, red, std::nullopt}) && !ai->chooseMove({race, red, 7}),
              "invalid roll");
        for (Color side : {red, blue}) {
            auto move = ai->chooseMove({race, side, 1});
            check(move && move->to == (side == red ? Position{4, 4} : Position{0, 0}),
                  "win before opponent");
            auto next = applyMove(race, side, 1, *move).value();
            check(!ai->chooseMove({next, red, 1}), "terminal position");
        }
    }
    Board capture;
    check(capture.place({1, 1}, {red, 1}) && capture.place({1, 2}, {red, 2}) &&
              capture.place({2, 2}, {blue, 1}) && capture.place({4, 4}, {blue, 2}),
          "capture setup");
    auto rule = strategyNamed("rule").create(1);
    check(rule->chooseMove({capture, red, 1}).value().to == Position{2, 2}, "prefer enemy");
    auto mc = strategyNamed("mc60").create(42);
    auto replay = strategyNamed("mc60").create(42);
    const auto a = mc->chooseMove(state);
    const auto b = replay->chooseMove(state);
    check(a && b && a->to == b->to && applyMove(board, red, 1, *a), "reproducible rollout");
}
