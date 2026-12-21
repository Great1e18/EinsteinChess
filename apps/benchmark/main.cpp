#include "ai/factory.h"
#include "core/layout.h"
#include <chrono>
#include <iostream>
#include <string>

using namespace einstein;

int main(int argc, char **argv) {
    const std::string evaluator = argc > 1 ? argv[1] : "material";
    Board sparse;
    sparse.place({1, 1}, {Color::Red, 1});
    sparse.place({0, 2}, {Color::Red, 6});
    sparse.place({3, 3}, {Color::Blue, 1});
    sparse.place({4, 2}, {Color::Blue, 6});
    const auto opening = initialBoard(orderedLayout, orderedLayout).value();
    using Clock = SearchLimits::Clock;
    std::cout
        << "position,strategy,budget_ms,elapsed_ms,depth,nodes,evaluations,nps,rollouts,from,to\n";
    for (bool late : {false, true}) {
        State state{late ? sparse : opening, Color::Red, 3};
        for (auto name : {"emm:" + evaluator + ":depth=4", "emm:" + evaluator, std::string("mc")}) {
            for (int ms : {0, 5, 20, 100}) {
                if ((ms == 0) != (name.find("depth=") != std::string::npos))
                    continue;
                auto player = strategyNamed(name, ms > 0).create(42);
                SearchStats stats;
                SearchLimits limits{std::nullopt, &stats};
                auto start = Clock::now();
                if (ms)
                    limits.deadline = start + std::chrono::milliseconds(ms);
                auto move = player->chooseMove(state, limits).value();
                double seconds = std::chrono::duration<double>(Clock::now() - start).count();
                std::cout << (late ? "sparse" : "opening") << ',' << name << ',' << ms << ','
                          << seconds * 1000 << ',' << stats.completedDepth << ',' << stats.nodes
                          << ',' << stats.evaluations << ','
                          << (seconds ? stats.nodes / seconds : 0) << ',' << stats.rollouts << ','
                          << move.from.row << move.from.col << ',' << move.to.row << move.to.col
                          << '\n';
            }
        }
    }
}
