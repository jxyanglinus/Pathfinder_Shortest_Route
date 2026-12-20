# AGENTS.md

本文件面向在本仓库中工作的 AI 编码代理，说明如何安全地修改、构建、验证与提交代码。面向玩家的构建与操作说明见 `README.md`，完整玩法与界面规格见 `dev-details/project_description.md`（唯一现行规格），本文件不重复其内容。

## 项目概览

- Windows 平台 2D 网格寻宝游戏「探路者：最短路径」，使用 EasyX 图形库与 MinGW-w64 构建。
- 源码为 C 风格 C++11，按模块平铺在 `src/` 与 `include/`（`main` 主循环、`map` 地图与存档、`render` 渲染、`input` 输入与状态推进）。
- 关卡资源位于 `maps/`（`levels.txt` 与 `levels/levelXX.dat`），构建时由 CMake 整目录同步到 `build/maps/`。
- `build/` 为构建与运行产物目录，不纳入版本控制；运行期存档为可执行文件旁的 `build/save.txt`。

## 构建与运行

在项目根目录执行（Git Bash）：

```bash
export PATH="/d/Program Files (x86)/Dev-Cpp/MinGW64/bin:$PATH"
cmake --build build
```

- 产物为 `build/Pathfinder.exe`，构建会自动执行 `SyncMaps` 同步地图资源。
- 仅在首次配置或构建目录缺失时才需要重新执行 `cmake -S . -B build -G "MinGW Makefiles"` 并显式指定编译器与 `mingw32-make.exe`，完整命令见 `README.md`。
- 编译器为 Dev-C++ 5.11 自带 GCC 4.9.2，勿使用 C++14/17 特性。
- 源码保持 UTF-8，`CMakeLists.txt` 已加 `-fexec-charset=GBK`；EasyX 头文件中的自动链接对 GCC 无效，链接库已在 `CMakeLists.txt` 显式列出，不要删除。

## 代码约束与常见坑

- 新增源码放 `src/xxx.cpp`、头文件放 `include/xxx.h`，保持现有平铺模块结构；沿用现有配色宏、辅助函数与中文注释风格。
- 界面文本为窄字符串，中文字体需通过 `LOGFONT` 指定 `GB2312_CHARSET` 与“微软雅黑”；改动中文文案后需实机确认不乱码。
- 按键输入统一走 `GetAsyncKeyState` 轮询并仅在窗口为前台时生效，保留 `ImmDisableIME` 等输入法处理，避免中文输入法拦截。
- 主循环为固定约 60 帧高精度计时，动效与过渡按真实时间推进；暂停时需冻结相关计时，恢复时补偿起始时间戳，避免动画跳变。
- 地图与存档只从可执行文件所在目录读取（`build_exe_path`），不要依赖当前工作目录。
- 存档 `build/save.txt` 为运行期生成，不提交；地图加载与校验规则见 `project_description.md` 第 3 节，修改地图后需保证通过校验。
- 迷雾关等渲染改动注意性能：避免逐像素读回混合，沿用现有预生成贴图与 DIB 叠加方案。

## 修改与验证惯例

- 改动前先读相关代码与 `dev-details/project_description.md` 对应章节；行为、界面或数值变更后同步更新该规格文档，玩家可见的构建/操作/关卡变化再同步更新 `README.md`，两份文档分工不重复。
- 只做请求范围内的改动，不顺手重构或添加无关功能。
- 实机验证用临时 PowerShell 脚本放在仓库外（如系统 Temp 目录）启动 `build/Pathfinder.exe`，通过置顶窗口、`keybd_event`/`mouse_event` 注入输入并截图检查。
- 需要临时改写 `build/save.txt` 或 `build/maps/` 时，验证结束后必须恢复原状，不把临时状态留在仓库中。
- 涉及视觉或交互动效的改动，尽量抓取关键阶段截图确认效果后再汇报。

## 协作硬规则

- 提交前必须先向用户展示拟用提交信息并等待确认，确认后才执行提交。
- 提交信息沿用现有风格：`feat: ...`、`fix: ...`、`docs: ...`，使用简体中文简述改动。
- 回复与说明使用简体中文；汇报时说明改了什么、验证了什么，以及尚未提交的状态。
- 未经用户明确要求，不要合并分支、删除分支或推送远端。
- 不要创建与任务无关的文档或临时文件，不把临时脚本、截图、验证产物留在仓库内。
