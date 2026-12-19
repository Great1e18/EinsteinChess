#include "core/rules.h"

#include <stdexcept>

using namespace einstein;

void check(bool condition, const char *message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

int main() {
    constexpr auto red = Color::Red;
    constexpr auto blue = Color::Blue;
    Board board;
    check(!isPlayable(board), "empty setup cannot start");
    check(!winner(board), "empty board");
    check(board.place({0, 0}, {red, 1}) && board.place({1, 1}, {red, 3}) &&
              board.place({1, 2}, {red, 6}) && board.place({2, 2}, {blue, 3}),
          "setup");

    check(isPlayable(board), "live position rejected");
    check(legalMoves(board, red, 3).size() == 3, "exact number");
    check(legalMoves(board, red, 4).size() == 6, "two candidates");
    check(!applyMove(board, red, 4, {{0, 0}, {1, 0}}), "skip more distant number");
    check(applyMove(board, red, 4, {{1, 2}, {2, 3}}).has_value(), "upper candidate");
    check(!applyMove(board, red, 3, {{1, 1}, {0, 0}}), "backward move");
    check(!applyMove(board, red, 3, {{1, 1}, {5, 5}}), "off board");
    check(!applyMove(board, red, 3, {{2, 2}, {1, 1}}), "wrong player");
    check(legalMoves(board, red, 0).empty() && legalMoves(board, blue, 7).empty(), "invalid dice");

    auto own = applyMove(board, red, 4, {{1, 1}, {1, 2}});
    check(own && !own->find({red, 6}) && !own->at({1, 1}) && own->at({1, 2}) == Piece{red, 3} &&
              !winner(*own),
          "capture friendly piece");
    auto win = applyMove(board, red, 3, {{1, 1}, {2, 2}});
    check(win && winner(*win) == red && legalMoves(*win, blue, 3).empty(), "last capture");
    check(board.at({1, 1}) == Piece{red, 3} && board.at({1, 2}) == Piece{red, 6} &&
              board.at({2, 2}) == Piece{blue, 3},
          "independent branches");

    Board edge;
    check(edge.place({4, 3}, {red, 2}) && edge.place({1, 0}, {blue, 5}), "edge setup");
    check(legalMoves(edge, red, 6).size() == 1 && legalMoves(edge, blue, 1).size() == 1,
          "edge moves");
    auto redWin = applyMove(edge, red, 6, {{4, 3}, {4, 4}});
    auto blueWin = applyMove(edge, blue, 1, {{1, 0}, {0, 0}});
    check(redWin && winner(*redWin) == red && blueWin && winner(*blueWin) == blue, "goal corners");
    check(!isPlayable(*win) && !isPlayable(*blueWin), "terminal position accepted");
    check(legalMoves(*blueWin, red, 2).empty(), "no moves after corner win");
}
