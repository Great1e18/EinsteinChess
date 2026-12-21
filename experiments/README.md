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
