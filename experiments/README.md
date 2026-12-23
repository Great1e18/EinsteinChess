# 实验索引

默认 Bot 使用 `ordered:hybrid`。一秒对战仅有小样本初筛，尚未确认重训提升棋力。先读[最终模型报告](ablations/strong_value/report.md)和[实验协议](protocol.md)。

| 目录 | 用途 | 已有证据 |
|---|---|---|
| positions | 冻结输入，供回归测试和计时共用 | [v1 的 100 个局面](positions/README.md)，版本号指样本集 |
| benchmarks | 在相同局面测成本与搜索结果 | [估值耗时](benchmarks/evaluation/report.md)、[搜索一致性与节点数](benchmarks/search/README.md)，不能推断胜率 |
| ablations | 一次研究一个变化 | [手设估值](ablations/material_vs_linear/report.md)、[网络输入](ablations/piece_inputs/report.md)、[Hybrid 重训](ablations/strong_value/report.md) |
| tournaments | 多策略循环赛 | [五策略 200 盘](tournaments/five_at_20ms/report.md)，每步 20 ms，未包含 Hybrid |

[训练流程](../training/README.md)记录模型生成方式。报告只适用于当时的代码、权重和时限。修改搜索后应重新跑等时对战，不能跨版本合并战绩。提交配置和关键结论，原始 CSV 放在配置旁的 runs 下，重要数据另行备份。[早期实验](archive/preliminary/README.md)仅供追溯。

## 对战入口

从项目根目录运行以下命令。脚本默认使用 build/macos-release。按根目录 README 构建后，对战传 `--arena build/release/einstein-arena`，性能测试传 `--exe build/release/einstein-benchmark`。

```sh
python3 tools/run_experiment.py experiments/ablations/material_vs_linear/equal_time.json --arena build/release/einstein-arena --smoke
```

--smoke 每组只跑一对，临时改为 10 ms，结果进入系统临时目录。去掉该参数运行原配置，结果写到配置旁的 runs/名称-UTC时间。仅 COMPLETE 标记的目录表示全部完成。可用 `python3 tools/analyze_results.py 运行目录` 重建汇总。summary.csv 中比例为 0 到 1，matrix.csv 按行读取胜率。

## 性能入口

```sh
python3 tools/run_benchmark.py experiments/benchmarks/evaluation/material_linear.json --exe build/release/einstein-benchmark
python3 tools/run_benchmark.py experiments/benchmarks/search/depth_and_time.json --exe build/release/einstein-benchmark --smoke
```

使用[固定样本](positions/README.md)，每个进程先预热一次。完整配置执行三轮，交替正反顺序。--exe 可指定可执行文件。--smoke 仅一轮，限时项缩到 2 ms，输出进入系统临时目录。完整运行保存在配置旁 runs 下。summary.csv 按组汇总各局面各轮次的中位数和第 95 百分位数，原始 CSV 以轮次和执行顺序编号。完整深度为零也可能表示只有一步可走。详细指标见[估值](benchmarks/evaluation/README.md)和[搜索](benchmarks/search/README.md)。

## 中断与续跑

对战每完成一对就刷新 CSV，终端显示当前组合的进度和预计剩余秒数。确认原进程退出后，在原命令后加 `--resume 运行目录`。脚本核对配置、平台、程序摘要和连续配对编号，备份首次截断的 CSV 后丢弃未完成的一对。原始元数据保留，续跑记录追加到 resumes.jsonl。仅在确认重新构建未改变棋规、策略或计时方式时使用 `--allow-rebuild`。日志分段统计，最终以全量 summary.csv 为准。独立性能基准不使用此断点机制。
