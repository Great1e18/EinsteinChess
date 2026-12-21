#include "ai/evaluation/linear.h"
#include "ai/factory.h"
#include "ai/features/pieces.h"
#include "core/random.h"
#include "game/game.h"
#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace einstein;

namespace {

const char *usage = "Usage: einstein-dataset PAIRS SEED [--pieces] "
                    "[--strategies NAME[,NAME...]] [--time-ms N]";

void record(Game game, Strategy &red, Strategy &blue, int pair, int swap, bool pieces, int timeMs) {
    std::vector<State> samples;
    while (!game.winner()) {
        const State &s = game.state();
        samples.push_back(s);
        if (game.rollDice() != RollResult::Success)
            throw std::logic_error("Unexpected roll failure");
        auto &player = s.turn == Color::Red ? red : blue;
        SearchLimits limits;
        if (timeMs > 0)
            limits.deadline = SearchLimits::Clock::now() + std::chrono::milliseconds(timeMs);
        auto move = player.chooseMove(s, limits);
        if (!move || game.play(*move) != PlayResult::Success)
            throw std::logic_error("Invalid training move");
    }
    for (const auto &state : samples) {
        std::cout << pair << ',' << swap << ',' << (*game.winner() == Color::Red);
        if (pieces) {
            std::cout << ',' << (state.turn == Color::Red ? 'R' : 'B') << ',';
            for (int r = 0; r < 5; ++r)
                for (int c = 0; c < 5; ++c) {
                    auto p = state.board.at({r, c});
                    std::cout << (p ? char((p->color == Color::Red ? 'A' : 'a') + p->number - 1)
                                    : '.');
                }
            for (double value : encodePieces(state.board, state.turn, Encoding::Hybrid))
                std::cout << ',' << value;
        } else
            for (double value : linearFeatures(state.board, state.turn))
                std::cout << ',' << value;
        std::cout << '\n';
    }
}

std::vector<std::string> splitNames(const std::string &text) {
    std::vector<std::string> names;
    std::stringstream stream(text);
    std::string name;
    while (std::getline(stream, name, ','))
        if (!name.empty())
            names.push_back(name);
    if (names.empty())
        throw std::invalid_argument("Expected at least one strategy");
    return names;
}

} // namespace

int main(int argc, char **argv) try {
    if (argc < 3)
        throw std::invalid_argument(usage);
    const int pairs = std::stoi(argv[1]), seed = std::stoi(argv[2]);
    if (pairs <= 0 || seed < 0)
        throw std::invalid_argument("Invalid pairs or seed");
    bool pieces = false;
    int timeMs = 0;
    std::vector<std::string> names;
    for (int i = 3; i < argc; ++i) {
        const std::string option = argv[i];
        if (option == "--pieces") {
            pieces = true;
        } else if (option == "--strategies" || option == "--time-ms") {
            if (++i == argc)
                throw std::invalid_argument(usage);
            if (option == "--strategies")
                names = splitNames(argv[i]);
            else {
                timeMs = std::stoi(argv[i]);
                if (timeMs < 1)
                    throw std::invalid_argument("Expected positive time limit");
            }
        } else {
            throw std::invalid_argument(usage);
        }
    }

    std::vector<StrategySpec> pool;
    if (names.empty()) {
        pool = {strategyNamed("greedy:material"), strategyNamed("greedy:linear"),
                strategyNamed("emm:material:depth=2"), strategyNamed("emm:linear:depth=2")};
    } else {
        for (const auto &name : names)
            pool.push_back(strategyNamed(name, timeMs > 0));
    }

    std::cout << std::setprecision(17);
    if (pieces) {
        std::cout << "pair,swap,red_win,turn,cells";
        for (int i = 0; i < 72; ++i)
            std::cout << ",x" << i;
        std::cout << '\n';
    } else
        std::cout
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
            record(Game(board, std::mt19937(diceSeed)), *first, *second, id, swap, pieces, timeMs);
        }
    }
    return std::cout ? 0 : 1;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
