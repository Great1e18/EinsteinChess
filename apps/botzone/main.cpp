#include "ai/evaluation/mlp.h"
#include "ai/features/pieces.h"
#include "ai/search/expectiminimax.h"
#include "botzone/protocol.h"
#include <chrono>
#include <iostream>
#include <limits>

using namespace einstein;

int main() {
    constexpr auto limit = std::chrono::milliseconds(1000);
    constexpr auto reserve = std::chrono::milliseconds(50);
    const SearchLimits limits{SearchLimits::Clock::now() + limit - reserve};
    std::string line;
    if (!std::getline(std::cin, line))
        return 1;
    auto request = botzone::parseRequest(line);
    if (!request)
        return 1;
    if (auto state = std::get_if<State>(&*request)) {
        PieceEvaluator evaluator(Encoding::Hybrid);
        auto move = expectiminimaxSearch(*state, evaluator, std::numeric_limits<int>::max(),
                                         limits, SearchMode::OrderedStar1);
        if (!move)
            return 1;
        std::cout << botzone::moveResponse(*move);
    } else {
        std::cout << botzone::layoutResponse(0);
    }
    std::cout.flush();
    return std::cout ? 0 : 1;
}
