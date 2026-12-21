# 对战实验

配置放在 configs，选定的结论放在 reports。原始数据保存在本地 runs，清理 build 不会删除它们。runs 不随 Git 同步，需要单独备份。

- 000_greedy_random 保留初期双策略 CSV。
- 001_initial 保留版本 646ab97 的原始文件、脚本及汇总。旧脚本依赖当时的相对路径，仅作归档。15 组各 500 对，固定参数，无每步时限。
- 构建按平台和类型隔离，推荐 build/macos-debug、build/macos-release、build/linux-debug、build/linux-release。

构建 Release 后，在项目根目录运行 `python3 tools/run_experiment.py experiments/configs/001_initial.json`。可用 `--arena PATH` 指定其他平台的可执行文件。请先重新构建，元数据记录工作区版本与二进制摘要，两者不会自动同步。

每次创建带 UTC 时间戳的独立目录。对新格式目录运行 `python3 tools/analyze_results.py 目录` 可重新生成 summary.csv 和 matrix.csv。比例为 0 到 1，置信区间基于配对结果。原始 CSV 按配置顺序编号。

运行 `build/macos-release/einstein-benchmark material` 输出两个固定局面的 CSV。0 毫秒表示固定四层。EMM 节点按已知骰子的决策调用计数，包含未完成层的工作量，深度只计完整层。NPS 为每秒决策节点数。MC 只统计到达终局的模拟次数。坐标为零起始行列。
