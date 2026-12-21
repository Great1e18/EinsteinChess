# 行动方坐标表示

用 train_pieces.py 比较三种输入。按验证集交叉熵选候选。inference.json 使用 run_benchmark.py 测完整估值成本。pilot.json 使用 run_experiment.py 比较候选与旧 MLP，同用排序 Star1，每步 20 ms、预留 2 ms，固定 30 对后停止。仅作初筛。测试集与旧版使用同一划分，不能作为后续调参的独立确认集。
