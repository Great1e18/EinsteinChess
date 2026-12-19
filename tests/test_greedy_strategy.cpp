#include "ai/evaluation/material_distance.h"
#include "ai/search/greedy.h"
#include "ai/strategies/greedy_strategy.h"
#include "core/rules.h"

#include <stdexcept>

using namespace einstein;

void check(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}

class PreferCenterAdvance final : public Evaluator {
    double estimate(const Board &next, Color turn) const override {
        check(turn == Color::Blue, "wrong next player");
        return next.at({3, 3}) ? -0.25 : -0.5;
    }
};

class ConstantEvaluator final : public Evaluator {
  public:
    explicit ConstantEvaluator(double score) : score_(score) {}

  private:
    double estimate(const Board &, Color) const override { return score_; }
    double score_;
};

int main() {
    constexpr auto red = Color::Red;
    constexpr auto blue = Color::Blue;
    Board board;
    check(board.place({2, 2}, {red, 3}) && board.place({3, 2}, {red, 6}) &&
              board.place({0, 0}, {red, 1}) && board.place({2, 3}, {blue, 4}) &&
              board.place({4, 4}, {blue, 2}),
          "setup");

    // Slide 10: capture blue, capture red, or advance diagonally.
    MaterialDistanceEvaluator evaluator;
    auto score = [&](Position to) {
        return evaluator.evaluate(applyMove(board, red, 3, {{2, 2}, to}).value(), blue);
    };
    check(score({2, 3}) == 10.0 / 22 && score({3, 2}) == 2.0 / 22 && score({3, 3}) == 7.0 / 22,
          "slide scores");
    GreedyStrategy ai;
    auto best = ai.chooseMove({board, red, 3});
    check(best && best->to == Position{2, 3}, "red maximizes");
    best = ai.chooseMove({board, blue, 4});
    check(best && best->to == Position{2, 2}, "blue minimizes");
    check(!ai.chooseMove({board, red, std::nullopt}) && !ai.chooseMove({board, blue, 7}),
          "invalid turn");

    GreedyStrategy custom(std::make_unique<PreferCenterAdvance>());
    best = custom.chooseMove({board, red, 3});
    check(best && best->to == Position{3, 3}, "custom score");

    Board edge;
    check(edge.place({3, 3}, {red, 1}) && edge.place({0, 1}, {blue, 1}), "edge setup");
    GreedyStrategy tied(std::make_unique<ConstantEvaluator>(0.9));
    best = tied.chooseMove({edge, red, 1});
    check(best && best->to == Position{4, 4}, "immediate win beats heuristic");
    const auto finished = applyMove(edge, red, 1, *best).value();
    const auto blueWin = applyMove(edge, blue, 1, {{0, 1}, {0, 0}}).value();
    const ConstantEvaluator invalid(1.0);
    check(invalid.evaluate(finished, blue) == 1.0 && invalid.evaluate(blueWin, red) == -1.0,
          "terminal override");
    bool rejected = false;
    try {
        (void)invalid.evaluate(board, red);
    } catch (const std::logic_error &) {
        rejected = true;
    }
    check(rejected, "nonterminal score cannot tie a win");
    best = greedySearch({edge, blue, 1}, evaluator);
    check(best && best->to == Position{0, 0}, "independent search");
    check(!ai.chooseMove({finished, blue, 1}), "terminal board");
    best = tied.chooseMove({board, red, 3});
    check(best && best->to == Position{2, 3}, "stable tie break");
}
