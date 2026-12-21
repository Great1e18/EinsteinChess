#include "core/random.h"
#include "core/rules.h"
#include <iostream>
#include <set>
#include <string>

using namespace einstein;

std::string encode(const Board &board) {
    std::string cells;
    for (int row = 0; row < boardSize; ++row)
        for (int col = 0; col < boardSize; ++col) {
            auto p = board.at({row, col});
            cells +=
                p ? static_cast<char>((p->color == Color::Red ? 'A' : 'a') + p->number - 1) : '.';
        }
    return cells;
}

int main() {
    std::mt19937 rng(8563);
    std::set<std::string> seen;
    std::cout << "group,turn,dice,cells\n";
    for (std::string group : {"opening", "middle", "sparse", "threat", "choice"}) {
        for (int i = 0; i < 20; ++i) {
            bool found = false;
            for (int attempt = 0; attempt < 10000 && !found; ++attempt) {
                const auto red = randomLayout(rng);
                Board board = initialBoard(red, randomLayout(rng)).value();
                Color turn = Color::Red;
                for (int ply = 0; !winner(board); ++ply) {
                    int dice = rollDice(rng);
                    auto moves = legalMoves(board, turn, dice);
                    auto cells = encode(board);
                    int count = 0;
                    for (char c : cells)
                        count += c != '.';
                    bool threat = false;
                    for (auto move : moves)
                        threat |= winner(applyMove(board, turn, dice, move).value()).has_value();
                    bool choice = !(moves.front().from == moves.back().from);
                    bool match = (group == "opening" && ply < 2) ||
                                 (group == "middle" && ply >= 6 && count >= 6 && !threat) ||
                                 (group == "sparse" && count <= 4 && !threat) ||
                                 (group == "threat" && threat) ||
                                 (group == "choice" && choice && !threat);
                    if (match && moves.size() > 1 && (turn == Color::Red) == (i % 2 == 0) &&
                        seen.insert(cells).second) {
                        std::cout << group << ',' << (turn == Color::Red ? 'R' : 'B') << ',' << dice
                                  << ',' << cells << '\n';
                        found = true;
                        break;
                    }
                    board = applyMove(board, turn, dice, moves[rng() % moves.size()]).value();
                    turn = turn == Color::Red ? Color::Blue : Color::Red;
                }
            }
            if (!found)
                return 1;
        }
    }
}
