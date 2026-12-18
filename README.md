# 探路者：最短路径

Windows 平台基于 EasyX 的 2D 网格寻宝游戏。玩家从起点出发，用 WASD 或方向键在 16×16 的网格地图上逐格移动，绕过墙体、收集金币，抵达终点后结算步数。

本仓库当前为第一版，包含地图渲染、玩家移动、碰撞、金币收集（地图金币带立体旋转动画）、步数统计、到达终点的结算框，以及地图缺失与格式错误的提示。

## 环境依赖

- Windows 系统
- EasyX 图形库：需要支持 MinGW 的版本，且位数要与编译器一致
- MinGW-w64 编译器：本项目在 Dev-C++ 5.11 自带的 GCC 4.9.2（64 位）上验证通过
- CMake 3.26 及以上，并已加入环境变量
- Git（可选，用于版本控制）

## 构建

默认安装路径为 `D:\Program Files (x86)\Dev-Cpp`。若你的路径不同，请替换下面两条命令中的编译器与 make 路径。

在项目根目录打开 PowerShell，依次执行：

```powershell
# 让 CMake 能调用 MinGW 的运行时
$env:PATH = "D:\Program Files (x86)\Dev-Cpp\MinGW64\bin;" + $env:PATH

# 配置：必须显式指定 MinGW Makefiles 生成器与编译器路径
cmake -S . -B build -G "MinGW Makefiles" `
  -DCMAKE_CXX_COMPILER="D:/Program Files (x86)/Dev-Cpp/MinGW64/bin/g++.exe" `
  -DCMAKE_MAKE_PROGRAM="D:/Program Files (x86)/Dev-Cpp/MinGW64/bin/mingw32-make.exe"

# 构建
cmake --build build
```

构建完成后，可执行文件为 `build\Pathfinder.exe`。

几点说明：

- 生成器必须是 `MinGW Makefiles`，CMake 默认不会选用 Dev-C++ 自带的 MinGW。
- `mingw32-make.exe` 通常不在 PATH 中，因此必须用 `CMAKE_MAKE_PROGRAM` 显式指定。
- 路径同时包含空格和括号，务必保留引号，并把反斜杠写成正斜杠。
- 每次构建都会把 `maps` 目录复制到可执行文件旁边，修改地图后重新构建即可生效。

## 运行

直接双击 `build\Pathfinder.exe`，或在命令行中运行该文件。

地图从可执行文件所在目录的 `maps\map.dat` 读取，因此不要把 exe 单独拷贝到别处运行，否则会提示“地图文件缺失”。

## 操作说明

| 操作 | 按键 |
| --- | --- |
| 向上移动一格 | `W` / `↑` |
| 向左移动一格 | `A` / `←` |
| 向下移动一格 | `S` / `↓` |
| 向右移动一格 | `D` / `→` |
| 结算框切换选项 | `←` `↑` `A` `W` 选中“结束游戏”，`→` `↓` `D` `S` 选中“重新开始” |
| 结算框确认 | `Enter` |
| 结算框鼠标操作 | 悬停按钮即选中；左键在按钮上按下并在同一按钮上抬起时触发 |
| 退出游戏 | 关闭窗口 |

走到终点后会弹出结算框，显示本次步数与金币收集情况（已收集 / 总金币），可选择“结束游戏”或“重新开始”。选“重新开始”会回到起点、清零步数并恢复所有金币，地图不重新读取。

撞墙不会移动，也不计入步数。走到金币格会自动收集该金币，右侧面板显示“已收集 / 总金币”的数量。

## 地图

地图文件位于 `maps/map.dat`，为 16 行、每行 16 个字符的文本：

| 字符 | 含义 |
| --- | --- |
| `0` | 空地 |
| `1` | 墙体 |
| `S` | 起点，有且仅有一个 |
| `E` | 终点，有且仅有一个 |
| `C` | 金币，可分散放置多个 |

读取时会自动去除 UTF-8 BOM、空行、行首行尾空白以及行内空格与制表符，所以 `0101…` 与 `0 1 0 1…` 两种写法都可正常加载。

出现以下情况时游戏会提示“地图文件格式错误”并等待回车退出：格式化后不是 16×16、缺少或多于一个 `S`/`E`、出现上述五个字符以外的字符、从 `S` 出发无法到达 `E`、或存在无法到达的金币。

## 目录结构

```text
Pathfinder_Shortest_Route/
├── CMakeLists.txt        构建配置
├── dev-details/          项目文档
│   └── project_description.md 完整规格说明
├── include/              头文件
├── src/                  源代码
├── maps/                 地图资源，构建时复制到 build/maps
└── build/                构建输出（不纳入版本控制）
```

## 文档

完整的功能规格、校验规则与开发约束见 [project_description.md](dev-details/project_description.md)。
