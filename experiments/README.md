# 实验索引

日常开发只跑固定深度回归。需要比较棋力时再按[协议](protocol.md)安排对战。当前没有一秒正式排名。

| 想回答的问题 | 入口 | 适用范围 |
|---|---|---|
| 剪枝能否保持结果、减少多少工作量 | [搜索检查](benchmarks/search/README.md) | 当前固定深度对照 |
| 模型怎么训练、预测效果如何 | [训练记录](../training/README.md) | 固定训练数据和权重 |
| 手设 Linear 的特征提取优化有效吗 | [成本报告](benchmarks/evaluation/report.md) | 旧版实现的前后对照，不能当作当前耗时 |
| 旧版手设 Linear 在一秒内更强吗 | [配对初筛](ablations/material_vs_linear/report.md) | 结论未定，不含 trained 或 Star1 |
| 强对局重训和搜索评分有用吗 | [强对局重训](ablations/strong_value/report.md) | 预测指标改善，一秒棋力证据有限 |
| 怎样组织多策略比赛 | [初筛配置](tournaments/v1/README.md) | 尚未执行，参赛名单需按研究问题更新 |

[五策略短时初筛](tournaments/v2/report.md) 比较两种搜索、两种训练估值和随机模拟，仅代表 20 ms 条件。
[坐标网络初筛](ablations/piece_inputs/report.md) 汇总预测误差、推理成本和 20 ms 换边结果。
## 保留原则

保留[固定输入](positions/README.md)、配置、关键报告与版本号。新实现只有通过同一套检查才能沿用等价性结论。模型、搜索或计时改变后，重新评测受影响的指标。旧记录仍能解释当时的取舍，不能跨版本拼成胜率或排名。

原始输出留在问题目录的 runs，不进 Git。重要数据另行备份。只把 COMPLETE 标记的对战视为完整，性能基准检查 summary.csv 和预期轮数。临时试跑不作证据。[早期材料](archive/preliminary/README.md) 仅供追溯。

## 对战入口

从项目根目录运行以下命令。默认使用 build/macos-release，可传 --arena 指定其他构建。

```sh
python3 tools/run_experiment.py experiments/ablations/material_vs_linear/equal_time.json --smoke
```

--smoke 每组只跑一对，临时改为 10 ms，结果进入系统临时目录。去掉该参数运行原配置，结果写到配置旁的 runs/名称-UTC时间。仅 COMPLETE 标记的目录表示全部完成。可用 `python3 tools/analyze_results.py 运行目录` 重建汇总。summary.csv 中比例为 0 到 1，matrix.csv 按行读取胜率。

## 性能入口

```sh
python3 tools/run_benchmark.py experiments/benchmarks/evaluation/v1.json
python3 tools/run_benchmark.py experiments/benchmarks/search/v1.json --smoke
```

使用[固定样本](positions/README.md)，每个进程先预热一次。完整配置执行三轮，交替正反顺序。--exe 可指定可执行文件。--smoke 仅一轮，限时项缩到 2 ms，输出进入系统临时目录。完整运行保存在配置旁 runs 下。summary.csv 按组汇总各局面各轮次的中位数和第 95 百分位数，原始 CSV 以轮次和执行顺序编号。完整深度为零也可能表示只有一步可走。详细指标见[估值](benchmarks/evaluation/README.md)和[搜索](benchmarks/search/README.md)。

## 中断与续跑

对战每完成一对就刷新 CSV，终端显示当前组合的进度和预计剩余秒数。确认原进程退出后，在原命令后加 `--resume 运行目录`。脚本核对配置、平台、程序摘要和连续配对编号，备份首次截断的 CSV 后丢弃未完成的一对。原始元数据保留，续跑记录追加到 resumes.jsonl。仅在确认重新构建未改变棋规、策略或计时方式时使用 `--allow-rebuild`。日志分段统计，最终以全量 summary.csv 为准。独立性能基准不使用此断点机制。
