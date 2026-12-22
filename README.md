# EinsteinChess

用爱因斯坦棋练习 C++17 多文件开发、跨平台构建和博弈搜索。核心库已支持布阵、掷骰、走子与判胜。命令行版支持本地双人和多种 AI 对弈。

## 构建与测试

需要 C++17 编译器和 CMake 3.16 或更高版本。在项目根目录执行以下命令。macOS 如使用本地虚拟环境中的工具，先执行 `source .venv/bin/activate`。

```sh
cmake -S . -B build/macos-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/macos-debug
./build/macos-debug/einstein-cli
(cd build/macos-debug && ctest --output-on-failure)
```

Ubuntu 安装 `g++ cmake make` 后，将上述命令中的 `build/macos-debug` 换成 `build/linux-debug`。本机可从项目根目录执行 `orb -m dev` 进入 Ubuntu。两个系统共用源码，分别保留编译器配置和构建产物。

Windows 使用 Visual Studio 生成器时，执行 `cmake -S . -B build/windows` 和 `cmake --build build/windows --config Debug`，然后运行 `.\build\windows\Debug\einstein-cli.exe`。

## 开始对弈

- 输入 `n` 开始本地双人对弈。对战随机 AI 时，输入 `r` 执红先手，或 `b` 执蓝后手。
- 对战贪心 AI 时，输入 `gr` 执红或 `gb` 执蓝。AI 优先直接获胜，否则按课件的棋子数和最近到角距离评估走后局面，同分选第一步。
- 双方随机布阵，红方 R 先走。每回合自动掷骰，棋盘下方列出合法走法和吃子对象。
- 输入列表序号即可走棋，也可以输入四个坐标。例如 `3 1 4 2` 表示从第 3 列第 1 行走到第 4 列第 2 行。坐标从 1 开始。
- `h` 查看规则，`m` 暂停返回菜单，`c` 继续原回合。输入错误或暂停都不会重新掷骰。
- 获胜后自动返回菜单。输入 `q` 退出程序，当前进度仅保留在内存中。

## AI 策略

菜单输入策略名和自己的颜色，例如 `emm2 r` 执红对战两步搜索，`mc60 b` 执蓝对战蒙特卡洛。原快捷键仍可用。Arena 使用相同名称。

| 名称 | 选步方式 |
|---|---|
| random | 在全部合法走法中均匀抽取 |
| rule | 依次优先直接获胜、吃对方、走空格、吃己方，同级选第一步 |
| greedy | 向前看一步，按子力和最近到角距离打分 |
| emm2 / emm3 | Expectiminimax 看两步或三步（含当前步），每个未知骰子枚举六个点数，分别选最优应对后取平均，叶节点沿用贪心的估值器 |
| mc60 | 每个候选走法随机模拟 60 盘到终局，选胜局最多的一步。直接获胜或仅有一种走法时提前返回 |
| mcts500 | 每步最多做 500 次 UCT 树搜索迭代，按访问次数选走法 |

批量对战建议使用 Release 构建，例如 `cmake -S . -B build/macos-release -DCMAKE_BUILD_TYPE=Release` 后运行 `cmake --build build/macos-release`。

## Arena 策略对战

一次比较两种策略。用 `--list` 查看名称，替换 `--a`、`--b` 即可测试其他组合。也可以指定相同策略自对弈。

```sh
./build/macos-debug/einstein-arena --list
./build/macos-debug/einstein-arena --a greedy --b random --pairs 1000 --seed 42 --csv greedy-random.csv
```

默认 1000 对、种子 42。每对两盘，双方交换颜色，共用起始棋盘和骰子序列。每盘重新创建策略，策略种子跟随 A/B。固定工作量模式下，相同主种子与配对编号在同一构建环境下可复现，跨标准库时洗牌和掷骰结果可能不同。

可省略 `--csv`。指定时每盘写一行，文件不能已存在。`pair_id` 从 0 开始，`winner_slot` 标明 A 或 B，`plies` 是双方行动总数。`reason` 将到角、吃光和同时达成分别记为 corner、elimination、both。两方布局按各自起始区域顺序编码为六位数字。

A 的 95% 区间用每对的胜场比例（0、0.5 或 1）做正态近似。少于 30 对或样本方差为零时不报告。耗时包括可选的 CSV 写入。新增策略时在 `src/ai/factory.cpp` 注册唯一短名和构造函数即可，策略名使用字母、数字、连字符或下划线。

实验配置、结果归档和复现说明见 [experiments](experiments/README.md)。

### 每步限时

```sh
./build/macos-release/einstein-arena --a emm:material --b mc --pairs 50 --time-ms 5 --reserve-ms 1
```

双方每次调用 chooseMove 的上限相同。预留默认 5%，可指定小于时限的非负整数毫秒。EMM 只采用完整深度，MC 只采用完整轮次，来不及完成时保留合法走法。指定 depth 或 samples 时同时受该上限约束。省略时限时这两类搜索必须指定工作量或使用短名。

Arena 在策略返回时检查实际墙钟时间，超过上限判负（timeout），无法抢占卡死的策略。CSV 追加时限（毫秒，0 表示不限）、预留（微秒）、双方调用次数、总耗时和最大耗时（纳秒），包含超时调用。plies 只计成功走子。限时结果受系统负载影响，固定种子也不能保证逐盘相同。

## Botzone 单文件验证

运行 `python3 tools/bundle_botzone.py` 生成 `dist/bot.cpp`。脚本只合并指定的实现和项目头文件。入口按 [EinStein 交互说明](https://wiki.botzone.org.cn/index.php?title=EinStein) 使用 JsonCpp，普通 CMake 构建无需该库。Ubuntu 已有 libjsoncpp-dev 时可执行

```sh
g++ -std=c++17 -O2 dist/bot.cpp -ljsoncpp -o dist/bot
python3 tests/test_botzone.py ./dist/bot
```

提交入口使用固定布局编码 0、hybrid 价值网络、Star1 剪枝与走法排序的迭代加深 EMM，进程进入 main 后的搜索截止时间设为 950 毫秒（本地一秒预算预留 50 毫秒，包含读入与解析用时）。修改 apps/botzone/main.cpp 和脚本中的 SOURCES 后重新生成。

课程原始资料仅保存在本地 `references/`，不随仓库分发。

策略短名继续可用。CLI 和 Arena 也接受 `greedy:material`、`emm:material:depth=3`、`mc:samples=60`。估值器可选 material 或 linear。后者使用 12 个手设权重，综合棋子数、距离、骰点对应的选子和吃子机会、到角威胁及先行优势。例如 `greedy:linear` 和 `emm:linear:depth=3`。

JsonCpp 仅用于可选的 Botzone 适配模块。Ubuntu 安装 libjsoncpp-dev 后运行 `cmake -S . -B build/linux-release -DCMAKE_BUILD_TYPE=Release -DEINSTEIN_BOTZONE=ON`，再构建并运行 CTest。协议层返回布阵请求或 State，输出单行 JSON，入口负责选择策略并刷新标准输出。

在 Ubuntu 上运行 `python3 tools/measure_botzone.py build/linux-release/einstein-botzone`，对固定的 100 个局面各启动一次进程，测量从创建进程到读回输出并退出的墙钟时间。使用简短历史，只作本地诊断，不代表平台计时。脚本不保存原始输出。

## 估值与搜索

[训练步骤和首次结果](training/README.md)。保留手设的 `linear`，用 `trained` 选择训练权重。例如 `./build/macos-release/einstein-arena --a emm:trained:depth=2 --b emm:linear:depth=2 --pairs 5`。普通构建不需要 NumPy。

搜索对照保留完整枚举的 `emm:linear:depth=3`。改用 `star1:linear:depth=3` 启用机会节点上下界剪枝。限时 Arena 可省略深度。两者都按等价骰点的实际个数加权。

`ordered:linear:depth=3` 在 Star1 上增加走法排序。优先检查到角和吃子，再考虑迭代加深上一层的根走法和斜走。同分按原始走法下标选择。可将 linear 替换为 material 或 trained。用 `python3 tests/test_pruning.py build/macos-release/einstein-benchmark` 对照固定三层和四层的评分及走法。


## UCT-MCTS

CLI 输入 `mcts500 b` 执蓝，或用 `mcts:iterations=2000 r` 指定整步的迭代上限。Flat MC 的 samples 按每个候选分别计数，两者数值不能直接比较。Arena 限时模式支持 `--a mcts --b mc --time-ms 20 --pairs 1` 快速试跑，指定 iterations 时先到的限制生效。

每步新建树。未访问走法随机无放回展开，之后最大化本方胜率加 √(2 ln N / n)，骰点独立均匀采样。首次走到一条边后随机走到终局，完整结果按各层行动方回传。根节点优先直接取胜，否则选访问最多的走法，同次数比较胜局。上限 32768 个决策节点，达到后继续利用已有子树，在未建分支做随机模拟。此版本不使用估值器。

价值版 MCTS 用掷骰前估值代替随机模拟，将红方评分 v 转为 (1+v)/2 再按行动方回传。可用 `mcts:trained:iterations=500`，限时 Arena 可直接用 `mcts:mlp`。原版 `mcts` 仍随机模拟。估值器 mlp 同样适用于 greedy、emm、star1 和 ordered，推理无需 Python。

## 棋子网络

棋子网络使用行动方视角。估值器 `coords`、`full`、`hybrid` 分别输入 36、60、72 维，支持 greedy、emm、ordered、star1 和 mcts。例如 `ordered:hybrid:depth=3`。构建后从项目根目录运行 `python3 tests/test_piece_models.py build/macos-release` 可用 NumPy 核对推理输出。

`hybrid` 当前权重使用强对局自对弈及上一手搜索回推值重新训练，仍为 72→64→32→1。训练数据生成、搜索评分列及标签混合方式见[训练记录](training/README.md)。Botzone 提交入口使用 `ordered:hybrid` 迭代加深，详见[强对局重训记录](experiments/ablations/strong_value/report.md)。
