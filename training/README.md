# Linear 训练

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
