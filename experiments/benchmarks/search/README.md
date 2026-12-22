# 搜索工作量

depth_and_time.json 比较固定三层与一秒搜索。无预留，超出预算仅作计时诊断，不计比赛输赢。正式全套约需 15 分钟，视提前结束情况而定。result 为起终点行列组成的四位数，左侧补零。nodes 为决策调用数，含未完成层，depth 只计完整层。MC 看 rollouts，深度和节点字段不适用。

## 日常剪枝检查

项目根目录执行 `python3 tests/test_pruning.py build/macos-release/einstein-benchmark`。七种估值器在 v1 的 100 个局面分别固定三层和四层比较根评分、走法和节点数，无需计时对战。置换表只复用剩余深度相同的评分。更深的搜索值也不能替代深度为零的静态估值。

另在 1e0f67a 的 macOS Release 上执行 `build/macos-release/einstein-benchmark experiments/positions/v1.csv ordered:trained:depth=4 0`，分别替换前缀为 emm、star1、ordered。100 个局面的根评分和走法逐一相同。

| 搜索 | 决策节点总数 | 估值次数 | 提前结束的机会节点 |
|---|---:|---:|---:|
| emm | 432615 | 1337311 | 0 |
| star1 | 363476 | 1075082 | 8645 |
| ordered | 324045 | 945023 | 12371 |

cutoffs 仅计跳过至少一个剩余骰点的机会节点。score 是红方视角的完整根评分，未完成任何层时用 0 占位。固定深度没有上一层提示，此处只衡量静态排序。节点数不能替代耗时或胜率。旧版一秒基准 20261221T090702002716Z 中断，未用于结论。

## UCT 快速检查

运行 `build/macos-release/einstein-benchmark experiments/positions/v1.csv mcts500 0`。iterations 统计完成根回传的次数，rollouts 只统计随机模拟至终局的次数，树内直接终局不增加 rollouts。nodes 为创建的决策节点数，不能与 EMM 的调用次数直接比较。直接获胜或走法唯一时跳过搜索。历史 depth_and_time.json 保持不变。
