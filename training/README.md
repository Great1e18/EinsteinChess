# Linear 训练

从项目根目录用 Release 构建生成数据。两个席位各自从 Material 和 Linear 的贪心、两层 EMM 四种策略中等概率抽取，允许自对弈。同一对交换席位并复用布局和骰序列。每行记录一个掷骰前的非终局，特征为红减蓝，最后两项编码行动方的到角和吃子机会。标签为最终红胜 1、蓝胜 0。原始数据只放在本地 runs。

```sh
mkdir -p training/runs/v1
build/macos-release/einstein-dataset 5000 73101 > training/runs/v1/data.csv
```
