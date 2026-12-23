# EinsteinChess

一个用 C++17 实现的爱因斯坦棋项目，可以在终端与同伴或 AI 下棋，也可以批量比较策略、训练局面估值器，或生成 Botzone 单文件。

棋盘为 5×5，双方各有六枚编号棋子。掷骰后优先移动同号棋子。若它已出局，可选编号两侧最近的存活棋子。红方向右下角前进，蓝方向左上角前进，每次横、竖或斜走一格。落点上的棋子会被吃掉，包括己方棋子。到达目标角或吃光对手即胜。

## 本地开局

需要 CMake 3.16 或更高版本和支持 C++17 的编译器。模型参数已随源码提供，本地对弈无需 Python 或训练数据。以下命令从仓库根目录运行。

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --config Release
(cd build/release && ctest -C Release --output-on-failure)
./build/release/einstein-cli
```

使用 Windows 的 Visual Studio 生成器时，构建后运行 `build\release\Release\einstein-cli.exe`。不同系统请使用各自的构建目录。

| 菜单输入 | 开始的对局 |
|---|---|
| `n` | 本地双人 |
| `r` 或 `b` | 对随机 AI，自己执红先手或执蓝后手 |
| `ordered:hybrid:depth=4 r` | 执红，对使用比赛模型的四层搜索 |
| `mcts500 b` | 执蓝，对每步最多迭代 500 次的 UCT 搜索 |

输入走法序号，或输入四个数字表示起点和终点，先列后行，从 1 开始。比如 `3 1 4 2` 从第 3 列第 1 行走到第 4 列第 2 行。`h` 查看帮助，`m` 暂停，`c` 继续，`q` 退出。退出后不保存对局。

## AI 如何选棋

[策略工厂](src/ai/factory.cpp)把搜索算法与估值器组合起来。例如 `ordered:hybrid:depth=4` 用三个字段分别指定带走法排序的搜索、Hybrid 网络和最大搜索深度。深度按走子次数计，掷骰不占一层。

| 搜索方式 | 示例 | 含义 |
|---|---|---|
| 单步贪心 | `greedy:linear` | 比较走一步后的局面 |
| Expectiminimax | `emm:material:depth=3` | 对未知骰点按概率求平均，双方各选自己的最佳应对 |
| Star1 | `star1:trained:depth=3` | 根据评分上下界跳过不影响选择的分支 |
| 排序 Star1 | `ordered:hybrid:depth=4` | 优先检查有希望的走法，使用置换表复用评分 |
| 蒙特卡洛 | `mc:samples=60` | 每个走法各随机模拟 60 盘 |
| UCT-MCTS | `mcts:hybrid:iterations=500` | 把迭代分配给不同分支，省略估值器时随机模拟到终局 |

估值器包括 `material`、手设和训练版线性模型 `linear`、`trained`，以及四种神经网络 `mlp`、`coords`、`full`、`hybrid`。比赛使用 [Hybrid](src/ai/evaluation/mlp/hybrid.cpp)，将棋子特征和全局特征组合成 72 维输入，经 64、32 两层隐藏层输出局面评分。

## 策略对战

Arena 每对交换一次颜色，共用布局和骰子序列。下面第一条对战命令适合快速检查，第二条使用每步一秒的比赛预算。

```sh
./build/release/einstein-arena --list
./build/release/einstein-arena --a greedy --b random --pairs 10 --seed 42
./build/release/einstein-arena --a ordered:hybrid --b ordered:mlp --pairs 1 --time-ms 1000 --reserve-ms 50
```

限时搜索逐层加深，超时判负。加 `--csv games.csv` 可保存逐盘记录，文件名需未被占用。固定深度适合检查搜索结果，比较棋力时请统一时间预算。实验配置和结果见[实验索引](experiments/README.md)。

## Botzone 单文件

```sh
python3 tools/bundle_botzone.py
```

提交生成的 `dist/bot.cpp` 即可，参数已内嵌。程序使用固定布阵编码 0，从进入主函数起计时，950 ms 截止，留出 50 ms 余量。它与本地 `ordered:hybrid` 共用搜索实现和权重。CLI 的四层示例不会复现限时搜索的每一步。

在安装了 `libjsoncpp-dev` 的 Ubuntu 上验证单文件：

```sh
g++ -std=c++17 -O2 dist/bot.cpp -ljsoncpp -o dist/bot
python3 tests/test_botzone.py ./dist/bot
```

如需直接构建多文件的协议入口，配置 CMake 时加 `-DEINSTEIN_BOTZONE=ON`。协议测试还需要 Python 3。

## 阅读源码

- [棋规](src/core/)负责棋盘、布阵、合法走法与判胜。[对局](src/game/)处理掷骰和回合切换。
- [估值](src/ai/evaluation/)对局面打分，[搜索](src/ai/search/)决定如何比较候选走法。[程序入口](apps/)负责交互、批量对战和数据生成。
- [训练说明](training/README.md)介绍数据和权重导出。[最终模型记录](experiments/ablations/strong_value/report.md)说明训练方法、测试结果与复现限制。
