# Linear 训练

当前模型为 [trained 权重](../src/ai/evaluation/trained_weights.h)，首次接入版本 acd4dd6。linear 仍指手设权重。搜索可分别选择 emm、star1、ordered，训练生成器保持原有策略池。剪枝和排序本身不要求重新训练。改变特征顺序、定义或标签时需重建数据并重新训练。保留发布权重、特征定义、种子及测试指标，试训文件放本地 runs。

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
