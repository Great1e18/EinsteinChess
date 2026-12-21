#include "ai/evaluation/linear.h"
#include "ai/evaluation/material_distance.h"
#include "ai/evaluation/mlp.h"
#include "ai/evaluation/trained_weights.h"
#include "ai/factory.h"
#include "core/rules.h"
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

using namespace einstein;
using Clock = SearchLimits::Clock;

namespace {
State decode(const std::string &line) {
    if (line.size() != 29 || line[1] != ',' || line[3] != ',' || (line[0] != 'R' && line[0] != 'B'))
        throw std::runtime_error("Invalid position");
    State state{Board{}, line[0] == 'R' ? Color::Red : Color::Blue, line[2] - '0'};
    for (int i = 0; i < 25; ++i) {
        char c = line[i + 4];
        if (c == '.')
            continue;
        bool red = c >= 'A' && c <= 'F';
        if (!red && (c < 'a' || c > 'f'))
            throw std::runtime_error("Invalid piece");
        if (!state.board.place({i / 5, i % 5},
                               {red ? Color::Red : Color::Blue, c - (red ? 'A' : 'a') + 1}))
            throw std::runtime_error("Duplicate piece");
    }
    if (legalMoves(state.board, state.turn, *state.dice).empty())
        throw std::runtime_error("Unplayable position");
    return state;
}

void measure(const State &s, const std::string &name, int ms, bool output) {
    SearchStats stats;
    double checksum = 0;
    int count = 1;
    SearchLimits limits{std::nullopt, &stats};
    LinearEvaluator linear(name == "trained" ? trainedWeights : handWeights);
    MaterialDistanceEvaluator material;
    MlpEvaluator network;
    const Evaluator &eval = name == "mlp" ? static_cast<const Evaluator &>(network)
                            : (name == "trained" || name == "linear")
                                ? static_cast<const Evaluator &>(linear)
                                : material;
    bool micro = name == "mlp" || name == "trained" || name == "linear" || name == "material" ||
                 name == "moves";
    auto player = micro ? nullptr : strategyNamed(name, ms > 0).create(42);
    auto start = Clock::now();
    if (ms)
        limits.deadline = start + std::chrono::milliseconds(ms);
    if (micro) {
        count = 200;
        for (int i = 0; i < count; ++i)
            checksum += name == "moves" ? legalMoves(s.board, s.turn, *s.dice).size()
                                        : eval.evaluate(s.board, s.turn);
    } else {
        auto move = player->chooseMove(s, limits).value();
        checksum = 1000 * move.from.row + 100 * move.from.col + 10 * move.to.row + move.to.col;
    }
    double seconds = std::chrono::duration<double>(Clock::now() - start).count();
    if (output)
        std::cout << name << ',' << ms << ',' << seconds * 1e6 / count << ','
                  << stats.completedDepth << ',' << stats.nodes << ',' << stats.evaluations << ','
                  << (seconds ? stats.nodes / seconds : 0) << ',' << stats.rollouts << ','
                  << checksum / count << ',' << stats.cutoffs << ',' << std::setprecision(17)
                  << stats.rootScore.value_or(0) << std::setprecision(6) << ',' << stats.iterations
                  << '\n';
}
} // namespace

int main(int argc, char **argv) try {
    if (argc != 4)
        throw std::invalid_argument("Expected positions.csv strategy budget_ms");
    std::ifstream input(argv[1]);
    std::string line;
    if (!std::getline(input, line))
        throw std::runtime_error("Missing positions");
    int ms = std::stoi(argv[3]);
    if (ms < 0)
        throw std::invalid_argument("Negative budget");
    std::cout << "id,group,strategy,budget_ms,us,depth,nodes,evaluations,nps,rollouts,result,"
                 "cutoffs,score,iterations\n";
    int id = 0;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        auto split = line.find(',');
        auto s = decode(line.substr(split + 1));
        if (!id)
            measure(s, argv[2], ms, false);
        std::cout << ++id << ',' << line.substr(0, split) << ',';
        measure(s, argv[2], ms, true);
    }
    return id ? 0 : 1;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
