# 对战实验

配置放在 configs，选定的结论放在 reports。原始数据保存在本地 runs，清理 build 不会删除它们。runs 不随 Git 同步，需要单独备份。

- 000_greedy_random 保留初期双策略 CSV。
- 001_initial 保留版本 646ab97 的原始文件、脚本及汇总。旧脚本依赖当时的相对路径，仅作归档。15 组各 500 对，固定参数，无每步时限。
- 构建按平台和类型隔离，推荐 build/macos-debug、build/macos-release、build/linux-debug、build/linux-release。
