#include "cli.h"

#include "core/random.h"
#include "core/rules.h"
#include "game/game.h"

#include <algorithm>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace einstein {
namespace {

const char *side(Color color) { return color == Color::Red ? "红方" : "蓝方"; }

std::string label(Piece piece) {
    return (piece.color == Color::Red ? "R" : "B") + std::to_string(piece.number);
}

void printBoard(std::ostream &out, const Board &board) {
    out << "\n     1   2   3   4   5   x\n"
           "   +---+---+---+---+---+\n";
    for (int row = 0; row < boardSize; ++row) {
        out << ' ' << row + 1 << " |";
        for (int col = 0; col < boardSize; ++col) {
            auto piece = board.at({row, col});
            out << ' ' << (piece ? label(*piece) : ". ") << '|';
        }
        out << "\n   +---+---+---+---+---+\n";
    }
    out << " y\n";
}

void help(std::ostream &out) {
    out << "\n双方随机布阵，红方 R 先走。每回合自动掷骰，按点数选同号棋子。\n"
           "同号棋子已出局时，可选编号较小和较大的两侧各自最近的存活棋子。\n"
           "红方走右、下或右下，蓝方 B 走左、上或左上，每次一格。\n"
           "落点有棋子就吃掉，包括己方棋子。到达对角或吃光对方即获胜。\n"
           "输入走法序号，或输入四个数 x1 y1 x2 y2（先列后行，从 1 开始）。\n"
           "例如 3 1 4 2 表示从 (3,1) 走到 (4,2)。\n"
           "m 返回菜单并保留局面和点数，q 退出程序。退出后不保留对局。\n";
}

void printMoves(std::ostream &out, const State &state, const std::vector<Move> &moves) {
    out << side(state.turn) << "行动  |  骰子 " << *state.dice << "  |  可选走法\n";
    for (std::size_t i = 0; i < moves.size(); ++i) {
        const auto [from, to] = moves[i];
        out << "  " << i + 1 << ". " << label(*state.board.at(from)) << "  (" << from.col + 1 << ','
            << from.row + 1 << ") -> (" << to.col + 1 << ',' << to.row + 1 << ')';
        if (auto target = state.board.at(to)) {
            out << (target->color == state.turn ? "  吃己方 " : "  吃对方 ") << label(*target);
        }
        out << '\n';
    }
}

std::optional<Move> parseMove(const std::string &line, const std::vector<Move> &moves,
                              std::ostream &out) {
    std::istringstream input(line);
    std::vector<int> numbers;
    for (std::string token; input >> token;) {
        if (token.size() != 1 || token[0] < '0' || token[0] > '9' || numbers.size() == 4) {
            out << "格式错误，请输入一个序号或四个空格分隔的坐标。\n";
            return std::nullopt;
        }
        numbers.push_back(token[0] - '0');
    }
    if (numbers.size() == 1) {
        const auto index = static_cast<std::size_t>(numbers.front());
        if (index == 0 || index > moves.size()) {
            out << "序号超出范围，请选择 1 到 " << moves.size() << "。\n";
            return std::nullopt;
        }
        return moves[index - 1];
    }
    if (numbers.size() != 4) {
        out << "请输入一个序号或四个坐标。\n";
        return std::nullopt;
    }
    // Local input is one-based (column, row). Core positions are zero-based (row, column).
    Move move{{numbers[1] - 1, numbers[0] - 1}, {numbers[3] - 1, numbers[2] - 1}};
    if (!isInside(move.from) || !isInside(move.to)) {
        out << "坐标范围为 1 到 5。\n";
        return std::nullopt;
    }
    return move;
}

void explainIllegal(std::ostream &out, const State &state, Move move,
                    const std::vector<Move> &moves) {
    auto piece = state.board.at(move.from);
    if (!piece) {
        out << "起点没有棋子。\n";
    } else if (piece->color != state.turn) {
        out << "起点是对方棋子。\n";
    } else if (std::none_of(moves.begin(), moves.end(),
                            [move](Move m) { return m.from == move.from; })) {
        out << "本回合不能选择这枚棋子。\n";
    } else {
        out << "移动方向或距离不合法，请参考上面的走法。\n";
    }
}

bool readLine(std::istream &in, std::ostream &out, std::string &line) {
    out << "> " << std::flush;
    if (!std::getline(in, line)) {
        return false;
    }
    const auto first = line.find_first_not_of(" \t\r");
    line = first == std::string::npos
               ? ""
               : line.substr(first, line.find_last_not_of(" \t\r") - first + 1);
    return true;
}

// Return false when the user quits or the input stream ends.
bool playGame(Game &game, std::istream &in, std::ostream &out) {
    while (!game.winner()) {
        if (game.phase() == Phase::AwaitingRoll && game.rollDice() != RollResult::Success) {
            throw std::logic_error("Cannot roll at the start of a turn");
        }
        const auto &state = game.state();
        const auto moves = legalMoves(state.board, state.turn, *state.dice);
        printBoard(out, state.board);
        printMoves(out, state, moves);
        out << "输入序号或坐标  |  h 帮助  m 菜单  q 退出\n";
        std::string line;
        while (true) {
            if (!readLine(in, out, line) || line == "q")
                return false;
            if (line == "m")
                return true;
            if (line == "h") {
                help(out);
                printMoves(out, state, moves);
                continue;
            }
            const auto move = parseMove(line, moves, out);
            if (!move)
                continue;
            if (game.play(*move) == PlayResult::Success)
                break;
            explainIllegal(out, state, *move, moves);
        }
    }
    printBoard(out, game.state().board);
    out << side(*game.winner()) << "获胜！\n";
    return true;
}

} // namespace

void runCli(std::istream &input, std::ostream &output, std::mt19937 &rng) {
    output << "EinsteinChess  |  爱因斯坦棋 · 本地双人\n";
    std::optional<Game> game;
    std::string line;
    while (true) {
        output << "\nn 新局  c 继续  h 规则  q 退出\n";
        if (!readLine(input, output, line) || line == "q")
            return;
        if (line == "h") {
            help(output);
            continue;
        }
        if (line == "n") {
            if (game) {
                output << "放弃当前对局并开始新局？输入 y 确认，其他输入取消。\n";
                if (!readLine(input, output, line))
                    return;
                if (line != "y")
                    continue;
            }
            const auto red = randomLayout(rng);
            const auto blue = randomLayout(rng);
            game.emplace(initialBoard(red, blue).value(), std::mt19937(rng()));
            output << "双方随机布阵。红方 R 先走，蓝方 B 后走。\n";
        } else if (line == "c") {
            if (!game) {
                output << "没有可继续的对局。\n";
                continue;
            }
        } else {
            output << "请输入 n、c、h 或 q。\n";
            continue;
        }
        if (!playGame(*game, input, output))
            return;
        if (game->winner())
            game.reset();
    }
}

} // namespace einstein
