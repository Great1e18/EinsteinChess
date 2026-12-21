#include "cli.h"
#include "coordinates.h"

#include <sstream>
#include <stdexcept>
#include <string>

namespace {
std::string run(const std::string &commands) {
    std::mt19937 rng(42);
    std::istringstream input(commands);
    std::ostringstream output;
    einstein::runCli(input, output, rng);
    return output.str();
}

void check(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

std::string turn(const std::string &text, std::size_t start) {
    const auto board = text.find("     1   2   3   4   5", start);
    const auto end = text.find("输入序号或坐标", board);
    check(board != std::string::npos && end != std::string::npos, "missing turn");
    return text.substr(board, end - board);
}
} // namespace

int main() {
    using namespace einstein;
    check(cli::fromXY(3, 1) == Position{0, 2}, "expected column before row");
    check(cli::formatPosition({1, 3}) == "(4,2)", "wrong display coordinates");
    check(cli::fromXY(1, 5) == Position{4, 0} && cli::formatPosition({0, 4}) == "(5,1)",
          "edge coordinates");
    check(!cli::fromXY(0, 1) && !cli::fromXY(1, 0) && !cli::fromXY(6, 1) && !cli::fromXY(1, 6),
          "off-board input");

    const auto paused = run("c\nh\nn\n9\n1 2 3\n3 3 3 4\n1 2 3 6\n1 2 3 4x\nm\nn\nno\nc\nq\n");
    for (const auto *message : {"没有可继续", "每回合自动掷骰", "序号超出范围", "四个坐标",
                                "起点没有棋子", "坐标范围", "格式错误", "放弃当前对局"}) {
        check(paused.find(message) != std::string::npos, "missing input feedback");
    }
    check(turn(paused, 0) == turn(paused, paused.find("放弃当前对局")), "resume changed turn");
    check(run("n\nm\nn\ny\n").find("双方随机布阵", run("n\nm\n").size()) != std::string::npos,
          "confirmed restart failed");

    const auto red = run("r\n1\nq\n");
    check(red.find("红方行动") < red.find("蓝方 AI") &&
              red.find("红方行动", red.find("蓝方 AI")) != std::string::npos,
          "AI did not reply");
    const auto blue = run("b\nq\n");
    check(blue.find("红方 AI") < blue.find("蓝方行动") &&
              blue.find("蓝方行动") != std::string::npos,
          "AI did not open");
    const auto resumed = run("r\n1\nm\nc\n1\nq\n");
    const auto direct = run("r\n1\n1\nq\n");
    const auto lastAI = resumed.rfind("蓝方 AI");
    check(lastAI != std::string::npos && lastAI != resumed.find("蓝方 AI") &&
              resumed.substr(lastAI) == direct.substr(direct.rfind("蓝方 AI")),
          "AI changed after resume");
    const auto switched = run("n\nm\nb\ny\nm\nn\ny\n1\nq\n");
    check(switched.find("红方 AI") != std::string::npos &&
              switched.find("蓝方行动", switched.rfind("双方随机布阵")) != std::string::npos,
          "switch between human and AI modes");

    // Read the first advertised move each turn and replay the same game by coordinates.
    std::string commands = "n\n";
    for (int i = 0; i < 100; ++i)
        commands += "1\n";
    for (const char mode : {'r', 'b'}) {
        check(run(mode + commands.substr(1)).find("获胜！") != std::string::npos,
              "unfinished AI game");
    }
    for (const std::string mode : {"gr", "gb"}) {
        const auto game = run(mode + commands.substr(1));
        check(game.find(mode == "gr" ? "蓝方 AI" : "红方 AI") != std::string::npos &&
                  game.find("获胜！") != std::string::npos,
              "unfinished greedy game");
    }
    for (const std::string name : {"rule", "emm2", "emm3", "mc60", "mcts500"}) {
        const auto game = run(name + " b\nq\n");
        check(game.find("红方 AI") < game.find("蓝方行动") &&
                  game.find("蓝方行动") != std::string::npos,
              "named opponent did not open");
    }
    const auto transcript = run(commands);
    const auto win = transcript.find("获胜！");
    check(win != std::string::npos, "game never finished");
    std::string replay = "n\n";
    std::size_t pos = 0;
    while ((pos = transcript.find("  1. ", pos)) != std::string::npos) {
        for (int i = 0; i < 2; ++i) {
            pos = transcript.find('(', pos);
            check(pos != std::string::npos, "missing coordinates");
            replay += transcript.at(pos + 1);
            replay += ' ';
            replay += transcript.at(pos + 3);
            replay += i == 0 ? ' ' : '\n';
            ++pos;
        }
    }
    const auto result = run(replay + "c\nn\nq\n");
    check(result.substr(0, win) == transcript.substr(0, win) && result.find("获胜！") == win,
          "coordinate and index games differ");
    check(result.find("没有可继续", win) != std::string::npos &&
              result.find("红方行动", win) != std::string::npos,
          "post-game menu failed");
}
