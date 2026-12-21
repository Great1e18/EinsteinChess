#include "ai/evaluation/linear.h"
#include "ai/factory.h"
#include "core/random.h"
#include "game/game.h"
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>

using namespace einstein;

namespace {
void record(Game game, Strategy &red, Strategy &blue, int pair, int swap) {
    std::vector<LinearVector> samples;
    while (!game.winner()) {
        const State &s = game.state();
        samples.push_back(linearFeatures(s.board, s.turn));
        if (game.rollDice() != RollResult::Success)
            throw std::logic_error("Unexpected roll failure");
        auto &player = s.turn == Color::Red ? red : blue;
        auto move = player.chooseMove(s);
        if (!move || game.play(*move) != PlayResult::Success)
            throw std::logic_error("Invalid training move");
    }
    for (const auto &x : samples) {
        std::cout << pair << ',' << swap << ',' << (*game.winner() == Color::Red);
        for (double value : x)
            std::cout << ',' << value;
        std::cout << '\n';
    }
}
} // namespace

int main(int argc, char **argv) try {
    if (argc != 3)
        throw std::invalid_argument("Usage: einstein-dataset PAIRS SEED");
    const int pairs = std::stoi(argv[1]), seed = std::stoi(argv[2]);
    if (pairs <= 0 || seed < 0)
        throw std::invalid_argument("Invalid pairs or seed");
    const std::array<StrategySpec, 4> pool{
        strategyNamed("greedy:material"), strategyNamed("greedy:linear"),
        strategyNamed("emm:material:depth=2"), strategyNamed("emm:linear:depth=2")};
    std::cout << std::setprecision(17)
              << "pair,swap,red_win,count,first,second,mean,leader,progress,corner,capture,forced,"
                 "choice,active_corner,active_capture\n";
    for (int id = 0; id < pairs; ++id) {
        std::seed_seq sequence{seed, id};
        std::mt19937 rng(sequence);
        const auto red = randomLayout(rng);
        const auto board = initialBoard(red, randomLayout(rng)).value();
        const auto diceSeed = rng();
        const auto &a = pool[rng() % pool.size()];
        const auto &b = pool[rng() % pool.size()];
        const auto seedA = rng(), seedB = rng();
        for (int swap : {0, 1}) {
            auto first = a.create(seedA), second = b.create(seedB);
            if (swap)
                std::swap(first, second);
            record(Game(board, std::mt19937(diceSeed)), *first, *second, id, swap);
        }
    }
    return std::cout ? 0 : 1;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
