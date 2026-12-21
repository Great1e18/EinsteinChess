#include "ai/strategies/expectiminimax_strategy.h"
#include "botzone/protocol.h"
#include <chrono>
#include <iostream>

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
        ExpectiminimaxStrategy strategy(3);
        auto move = strategy.chooseMove(*state, limits);
        if (!move)
            return 1;
        std::cout << botzone::moveResponse(*move);
    } else {
        std::cout << botzone::layoutResponse(0);
    }
    std::cout.flush();
    return std::cout ? 0 : 1;
}
