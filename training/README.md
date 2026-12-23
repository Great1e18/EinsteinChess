# 估值模型训练

比赛采用在 309d8ab 基础上自对弈微调的 [Hybrid](../src/ai/evaluation/mlp/hybrid.cpp)。四个网络共用 [前向计算](../src/ai/evaluation/mlp/network.h)，训练脚本导出的六组数组按层交替存放权重和偏置。正式参数在 [mlp/weights](../src/ai/evaluation/mlp/weights/)，编译时转成 float。单文件只打包 hybrid.inc。

## Linear

训练版 Linear 使用 [trained 权重](../src/ai/evaluation/trained_weights.h)，首次接入版本 acd4dd6。linear 仍指手设权重。搜索可分别选择 emm、star1、ordered，训练生成器保持原有策略池。剪枝和排序本身不要求重新训练。改变特征顺序、定义或标签时需重建数据并重新训练。保留发布权重、特征定义、种子及测试指标，试训文件放本地 runs。

从项目根目录用 Release 构建生成数据。两个席位各自从 Material 和 Linear 的贪心、两层 EMM 四种策略中等概率抽取，允许自对弈。同一对交换席位并复用布局和骰序列。每行记录一个掷骰前的非终局，特征为红减蓝，最后两项编码行动方的到角和吃子机会。标签为最终红胜 1、蓝胜 0。原始数据只放在本地 runs。

```sh
mkdir -p training/runs/v1
build/macos-release/einstein-dataset 5000 73101 > training/runs/v1/data.csv
```

在虚拟环境中运行以下命令。训练使用 NumPy，不影响 C++ 构建。

```sh
python3 -m pip install -r training/requirements.txt
python3 training/train.py training/runs/v1/data.csv training/runs/v1/weights.txt
```

用种子 73102 按配对划分 80% 训练、10% 验证、10% 测试。每个局面等权，长对局贡献更多样本。以红胜概率 (1 + tanh(x·w / 3)) / 2 做无截距逻辑回归，用牛顿法最小化平均交叉熵加 λ‖w‖²/2。验证集选 λ，测试集只用于最终比较。手设权重副本仅用于报告对照。预测对象为生成策略混合下的结果，无法据此判断真实对战强弱。

## 导出与使用

将训练命令的输出文件改成 `src/ai/evaluation/trained_weights.h` 即可导出编译期常量，再用 clang-format -i 格式化该头文件。重新构建后使用 greedy:trained、emm:trained:depth=2 或限时 emm:trained。linear 保留手设权重。权重直接编入程序，无需运行时文件或 Python。特征点积改变了浮点运算顺序，旧版本中近似平局的选择可能变化。跨标准库复现请保留原始 CSV。

## 首次训练

在 macOS Release 用 56ee9ac 生成 5000 对对局，两次生成 CSV 一致。NumPy 2.5.5。训练、验证、测试分别为 160547、19931、20088 行。按验证交叉熵从 1e-5、1e-4、1e-3、1e-2 中选择 1e-4。测试交叉熵由手设的 0.65219 降至 0.62579，Brier 分数从 0.23078 降至 0.21891。重复训练导出的头文件一致。这些指标只衡量相同策略混合下的预测质量，未验证一秒棋力。

## 小型 MLP

运行 `python3 training/train_mlp.py training/runs/v1/data.csv src/ai/evaluation/mlp/weights/features.inc` 后重新构建。复用 Linear 的特征、配对划分与标签。12→32→16→1，隐藏层 ReLU，Adam 批量 1024，学习率 0.002。将 x 和 −x 的输出做差再除以二作为红胜 logit，保证交换颜色时评分取反，输出偏置随之抵消。30 轮中验证损失最低的是第 28 轮。相同测试集交叉熵 0.61746，Brier 0.21598，尚需独立棋力评测。

## 行动方坐标网络

```sh
mkdir -p training/runs/pieces
build/macos-release/einstein-dataset 5000 73101 --pieces > training/runs/pieces/data.csv
python3 training/train_pieces.py training/runs/pieces/data.csv training/runs/pieces
```

CSV 前五列是配对编号、换边、红胜、行动方和原始棋盘，后面为 72 维特征。蓝方行动时旋转 180°，己方在前，每方按编号升序。死亡棋子全零。coords 仅用存活、行、列。full 增加可选骰点比例和到本方目标的距离。hybrid 再拼接行动方视角的 12 个全局特征。坐标与距离均除以 4。

三者复用旧版配对划分和 Adam 参数。每个批次随机交换行列，独立反转双方编号，不改变标签。只对训练集增强。隐藏层为 64、32，预测下一行动方获胜概率。按最低验证交叉熵选轮次。导出的三个 inc 文件按层交替存储行优先权重和偏置，发布时复制到 src/ai/evaluation/mlp/weights 后重新构建。

## 强对局与搜索评分

`einstein-dataset` 可指定策略池、固定深度或每步时限；`--pieces` 配合 `--search-values` 会记录搜索根节点的回推值，作为 `search_win` 列（下一行动方胜率）。该值来自上一手走子的搜索，不额外花费搜索时间；每盘首局面或仅有一个合法走法时为空（`nan`）。

```sh
mkdir -p training/runs/strong
build/macos-release/einstein-dataset 1200 93001 --pieces --search-values \
  --strategies ordered:hybrid:depth=4 > training/runs/strong/data.csv
python3 training/train_pieces.py training/runs/strong/data.csv training/runs/strong \
  --encodings hybrid --search-lambda 1
```

`--search-lambda` 控制标签 `(1-λ)·最终胜负 + λ·搜索胜率`；搜索值为空时退回最终胜负。省略时为 0，保持旧流程。`--encodings` 可选 coords、full 或 hybrid。确定性同策略自我对弈时换边两盘相同，仍保留两行配对记录；同一配对只进入一个集合，不同配对仍可能出现相同局面。

以上示例仅生成一个批次。已发布 Hybrid 来自多个分片，数据构成、测试指标和复现限制见[强对局重训记录](../experiments/ablations/strong_value/report.md)。

## 检查收敛

`train_pieces.py` 在输出目录为每个模型生成同名 CSV，记录每轮更新后的学习率、训练及验证交叉熵。训练损失在未增强的原始训练集上重算，和验证损失使用相同的标签混合规则。最终导出验证损失最低的权重。默认仍用种子 73104、固定学习率 0.002，运行 30 轮。

- `--seed` 控制初始化、洗牌和增强，配对划分始终用 73102。
- `--decay-every 20` 从第 21、41 轮起分别减半学习率。默认 0 表示不衰减。
- `--patience 12` 在连续 12 轮验证损失未改善时停止。默认 0 表示不早停。
- 调参时传 `--validation-only` 跳过测试指标。各次训练使用不同的输出目录，以免覆盖权重和曲线。

运行 `python3 tests/test_training.py` 检查早停、最佳权重恢复和学习率变化。
