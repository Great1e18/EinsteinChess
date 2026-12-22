# 强对局重训与搜索评分

macOS Release，最终提交权重位于 `src/ai/evaluation/mlp/weights/hybrid.inc`。

## 数据与标签

主力网络仍为 72 维行动方视角输入、64→32 两层隐藏层的 ReLU 网络。训练数据由 `ordered:hybrid` 自我对弈产生：深度 4 局面来自多个种子与 8 个并行分片，另有部分深度 5 局面和带 `search_win` 的深度 4 局面。合并后共 29,630 对配对、约 50 万个不同局面；按配对号固定划分 80% 训练、10% 验证、10% 测试。

`search_win` 取上一手搜索根节点的回推值，换算成下一行动方胜率，不增加搜索次数。训练标签为 `(1-λ)·最终胜负 + λ·search_win`，首局面或搜索没有评分时退回最终胜负。

## 预测指标

合并数据的固定测试集（100,422 行）上：

| 训练标签 | 交叉熵 | Brier |
|---|---:|---:|
| λ=0（仅最终胜负） | 0.61823 | 0.21648 |
| λ=0.75 | 0.61701 | 0.21618 |
| **λ=1（最终采用）** | **0.61635** | **0.21593** |

带搜索评分的独立测试集（31,660 行）上，旧 hybrid 权重为 0.63065 / 0.22205，同数据仅用最终胜负训练为 0.62433 / 0.21893，λ=1 为 0.61913 / 0.21700。训练标签的改善有限，且部分收益来自更贴近强对局局面的分布；不能把全部差异归因于搜索评分。

## 对战检查

每步上限 1000 ms、预留 50 ms，20 对换边，种子 99001：

| 策略 A | 策略 B | 结果 | 超时 | 平均用时 A/B |
|---|---|---|---:|---:|
| 旧 hybrid | ordered:mlp | 19–21（47.5%） | 0 | 730 / 710 ms |
| 强对局结果监督 hybrid | ordered:mlp | 19–21（47.5%） | 0 | 734 / 718 ms |
| 最终 λ=1 hybrid | ordered:mlp | 22–18（55.0%） | 0 | 695 / 697 ms |

样本少于 30 对，不报配对区间。200 ms、30 对的 λ=1 对旧 hybrid 为 30–30，所有配对均各胜一盘（配对样本方差为零，不报区间）；固定深度 4、300 对的 λ=1 对 ordered:mlp 为 52.67%（配对近似 95% 区间 49.4%–56.0%）。同一组 20 对种子与对手下，最终 λ=1 胜率由 47.5% 升到 55.0%，但样本较小且不足 30 对，尚不能视为稳定棋力提升。补充的固定深度 5、30 对中，hybrid（旧权重）对 material 为 78.33%（47–13），主要优势来自搜索与坐标网络本身。

## 复现

```sh
build/macos-release/einstein-dataset 1200 93001 --pieces --search-values \
  --strategies ordered:hybrid:depth=4 > training/runs/strong/data.csv
python3 training/train_pieces.py training/runs/strong/data.csv training/runs/strong \
  --encodings hybrid --search-lambda 1
orb -m dev bash -lc 'g++ -std=c++17 -O2 dist/bot.cpp -ljsoncpp -o dist/bot && python3 tests/test_botzone.py ./dist/bot'
```

完整数据生成使用多个种子与分片，原始 CSV 与本地权重留在 `training/runs/`，不提交 Git。macOS 11/11 项 CTest、`tests/test_piece_models.py`（含预测一致性与搜索评分方向）、`tests/test_pruning.py`（含全部价值模型）通过；Ubuntu Botzone 单文件编译与协议测试通过。
