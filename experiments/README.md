# 实验索引

先读 [统一协议](protocol.md)。每个研究问题独占一个目录，在其中保存 README.md、配置和完成后的 report.md。原始数据放在同目录的 runs 下，Git 忽略，重要数据需单独备份。报告记录运行目录、提交号、问题、控制变量、结果和局限。

- positions 存放跨版本复用的固定局面。
- benchmarks 测量估值与搜索开销。
- ablations 比较单项改动。
- tournaments 进行统一时限下的多策略评测。
- [早期实验](archive/preliminary/README.md) 只保留历史证据。

单元测试在 tests，临时试跑使用系统临时目录。当前尚无一秒正式排名。

## 对战入口

从项目根目录运行以下命令。默认使用 build/macos-release，可传 --arena 指定其他构建。

```sh
python3 tools/run_experiment.py experiments/ablations/material_vs_linear/equal_time.json --smoke
```

--smoke 每组只跑一对，临时改为 10 ms，结果进入系统临时目录。去掉该参数运行原配置，结果写到配置旁的 runs/名称-UTC时间。仅 COMPLETE 标记的目录表示全部完成。可用 `python3 tools/analyze_results.py 运行目录` 重建汇总。summary.csv 中比例为 0 到 1，matrix.csv 按行读取胜率。

- [估值消融](ablations/material_vs_linear/README.md)
- [一秒初筛](tournaments/v1/README.md)

## 性能入口

```sh
python3 tools/run_benchmark.py experiments/benchmarks/evaluation/v1.json
python3 tools/run_benchmark.py experiments/benchmarks/search/v1.json --smoke
```

使用[固定样本](positions/README.md)，每个进程先预热一次。完整配置执行三轮，交替正反顺序。--exe 可指定可执行文件。--smoke 仅一轮，限时项缩到 2 ms，输出进入系统临时目录。完整运行保存在配置旁 runs 下。summary.csv 按组汇总各局面各轮次的中位数和第 95 百分位数，原始 CSV 以轮次和执行顺序编号。完整深度为零也可能表示只有一步可走。详细指标见[估值](benchmarks/evaluation/README.md)和[搜索](benchmarks/search/README.md)。
