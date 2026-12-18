# EinsteinChess

用爱因斯坦棋练习 C++17 多文件开发、跨平台构建和博弈搜索。目前只有命令行入口，运行后打印 `EinsteinChess CLI` 并退出。

## 构建与运行

需要支持 C++17 的编译器和 CMake 3.16 或更高版本。如果在本机使用项目内已安装的工具，先执行 `source .venv/bin/activate`（macOS）。

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
./build/einstein-cli
```

Windows 使用 Visual Studio 生成器时，构建后运行 `.\build\Debug\einstein-cli.exe`。

## 开发方向

先实现棋规、测试和命令行对弈，再让图形界面、Botzone 和 AI 评测程序共享棋规与搜索代码。后续探索单文件打包和价值网络。

课程原始资料仅保存在本地 `references/`，不随仓库分发。
