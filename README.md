# EinsteinChess

用爱因斯坦棋练习 C++17 多文件开发、跨平台构建和博弈搜索。核心库已支持布阵、掷骰、走子与判胜。命令行入口目前打印 `EinsteinChess CLI` 后退出。

## 构建与测试

需要 C++17 编译器和 CMake 3.16 或更高版本。在项目根目录执行以下命令。macOS 如使用本地虚拟环境中的工具，先执行 `source .venv/bin/activate`。

```sh
cmake -S . -B build/macos -DCMAKE_BUILD_TYPE=Debug
cmake --build build/macos
./build/macos/einstein-cli
(cd build/macos && ctest --output-on-failure)
```

Ubuntu 安装 `g++ cmake make` 后，将上述命令中的 `build/macos` 换成 `build/linux`。本机可从项目根目录执行 `orb -m dev` 进入 Ubuntu。两个系统共用源码，分别保留编译器配置和构建产物。

Windows 使用 Visual Studio 生成器时，执行 `cmake -S . -B build/windows` 和 `cmake --build build/windows --config Debug`，然后运行 `.\build\windows\Debug\einstein-cli.exe`。

## 开发方向

下一步实现回合管理和命令行对弈，再让图形界面、Botzone 和 AI 评测程序共享棋规与搜索代码。后续探索单文件打包和价值网络。

课程原始资料仅保存在本地 `references/`，不随仓库分发。
