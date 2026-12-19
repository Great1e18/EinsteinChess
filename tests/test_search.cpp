#include "ai/factory.h"
#include "core/rules.h"

#include <stdexcept>

using namespace einstein;

void check(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}

int main() {
    constexpr auto red = Color::Red, blue = Color::Blue;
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
}
