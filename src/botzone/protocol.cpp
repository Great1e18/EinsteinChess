#include "botzone/protocol.h"
#include "core/rules.h"
#if __has_include("jsoncpp/json.h")
#include "jsoncpp/json.h"
#else
#include <jsoncpp/json/json.h>
#endif
#include <stdexcept>

namespace einstein::botzone {
std::optional<Request> parseRequest(const std::string &line) {
    Json::Reader reader;
    Json::Value input;
    if (!reader.parse(line, input, false) || !input.isObject())
        return std::nullopt;
    const auto &requests = input["requests"];
    const auto &responses = input["responses"];
    if (!requests.isArray() || !responses.isArray() || requests.size() != responses.size() + 1)
        return std::nullopt;
    const auto &request = requests[responses.size()];
    if (!request.isObject() || !request["phase"].isString() || !request["color"].isInt())
        return std::nullopt;
    int color = request["color"].asInt();
    if (color != 0 && color != 1)
        return std::nullopt;
    Color turn = color == 0 ? Color::Red : Color::Blue;
    if (request["phase"].asString() == "layout")
        return LayoutRequest{turn};
    if (request["phase"].asString() != "move" || !request["dice"].isInt())
        return std::nullopt;
    State state{Board{}, turn, request["dice"].asInt()};
    const auto &cells = request["board"];
    if (!cells.isArray() || cells.size() != boardSize)
        return std::nullopt;
    for (int row = 0; row < boardSize; ++row) {
        if (!cells[row].isArray() || cells[row].size() != boardSize)
            return std::nullopt;
        for (int col = 0; col < boardSize; ++col) {
            if (!cells[row][col].isInt())
                return std::nullopt;
            int n = cells[row][col].asInt();
            if (n < -piecesPerSide || n > piecesPerSide)
                return std::nullopt;
            if (n &&
                !state.board.place({row, col}, {n > 0 ? Color::Red : Color::Blue, n > 0 ? n : -n}))
                return std::nullopt;
        }
    }
    if (legalMoves(state.board, state.turn, *state.dice).empty())
        return std::nullopt;
    return state;
}

std::string layoutResponse(int code) {
    if (code < 0 || code >= 720)
        throw std::invalid_argument("Invalid layout code");
    Json::Value output;
    output["response"]["code"] = code;
    return Json::FastWriter().write(output);
}

std::string moveResponse(Move move) {
    Json::Value output;
    auto &response = output["response"];
    response["x0"] = move.from.row;
    response["y0"] = move.from.col;
    response["x1"] = move.to.row;
    response["y1"] = move.to.col;
    return Json::FastWriter().write(output);
}
} // namespace einstein::botzone
