#include "ai/strategies/expectiminimax_strategy.h"
#if __has_include("jsoncpp/json.h")
#include "jsoncpp/json.h"
#else
#include <jsoncpp/json/json.h>
#endif

#include <chrono>
#include <iostream>
#include <string>

using namespace einstein;

int main() {
    // Submission profile. Keep platform settings out of the search and Arena.
    constexpr int depth = 3;
    constexpr auto budget = std::chrono::milliseconds(900);
    const SearchLimits limits{SearchLimits::Clock::now() + budget};
    Json::Value input, output;
    Json::Reader reader;
    std::string line;
    if (!std::getline(std::cin, line) || !reader.parse(line, input))
        return 1;
    const auto &request = input["requests"][input["responses"].size()];
    auto &response = output["response"];
    if (request["phase"].asString() == "layout") {
        response["code"] = 0;
    } else if (request["phase"].asString() == "move") {
        State state;
        state.turn = request["color"].asInt() == 0 ? Color::Red : Color::Blue;
        state.dice = request["dice"].asInt();
        for (int row = 0; row < boardSize; ++row) {
            for (int col = 0; col < boardSize; ++col) {
                int n = request["board"][row][col].asInt();
                if (n < -piecesPerSide || n > piecesPerSide)
                    return 1;
                if (n && !state.board.place({row, col},
                                            {n > 0 ? Color::Red : Color::Blue, n > 0 ? n : -n}))
                    return 1;
            }
        }
        ExpectiminimaxStrategy strategy(depth);
        const auto move = strategy.chooseMove(state, limits);
        if (!move)
            return 1;
        response["x0"] = move->from.row;
        response["y0"] = move->from.col;
        response["x1"] = move->to.row;
        response["y1"] = move->to.col;
    } else {
        return 1;
    }
    std::cout << Json::FastWriter().write(output);
}
