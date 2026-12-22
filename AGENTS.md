# AGENTS.md

本文件面向在本仓库中工作的 AI 编码代理，说明如何安全地修改、构建、验证与提交代码。面向玩家的构建与操作说明见 `README.md`，完整玩法与界面规格见 `dev-details/project_description.md`（唯一现行规格），本文件不重复其内容。

## 项目概览

- Windows 平台 2D 网格寻宝游戏「探路者：最短路径」，使用 raylib 5.5 与 w64devkit 工具链构建。
- 源码为 C 风格 C++11，按模块平铺在 `src/` 与 `include/`（`main` 主循环、`map` 地图与存档、`render` 渲染、`input` 输入与状态推进、`platform` Win32 平台集成与 GDI 字形烘焙、`timebase` raylib 时间基准）。
- 关卡资源位于 `maps/`（`levels.txt` 与 `levels/levelXX.dat`），构建时由 CMake 整目录同步到 `build/maps/`。
- `build/` 为构建与运行产物目录，不纳入版本控制；运行期存档为可执行文件旁的 `build/save.txt`。

## 构建与运行

在项目根目录执行（Git Bash）：

```bash
export PATH="/d/Program Files/raylib-w64devkit/bin:$PATH"
cmake --build build
```

- 产物为 `build/Pathfinder.exe`，构建会自动执行 `SyncMaps` 同步地图资源。
- 仅在首次配置或构建目录缺失时才需要重新执行 `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release` 并显式指定 w64devkit 的 `gcc/g++` 与 `-DRAYLIB_DIR="D:/Program Files/raylib-w64devkit"`，完整命令见 `README.md`。
- 编译器为 w64devkit 的 GCC，工程保持 `CMAKE_CXX_STANDARD 11`；勿使用 C++14/17 特性。
- 源码与运行期字符串均保持 UTF-8，不再使用 `-fexec-charset=GBK`；raylib 文本接口按 UTF-8 处理中文。raylib 静态库与系统链接库（`opengl32 gdi32 winmm shell32 user32 imm32`）已在 `CMakeLists.txt` 显式列出，不要删除。
- raylib 工具目录默认 `D:/Program Files/raylib-w64devkit`（`RAYLIB_DIR` 缓存变量），不在仓库内；迁移机器时通过参数覆盖。

## 代码约束与常见坑

- 新增源码放 `src/xxx.cpp`、头文件放 `include/xxx.h`，保持现有平铺模块结构；沿用现有配色宏、辅助函数与中文注释风格。
- 不要在同时包含 `<raylib.h>` 的编译单元里包含 `<windows.h>`（`Rectangle`、`CloseWindow`、`ShowCursor` 等会冲突）。DPI 感知、IME 禁用、前台判断、无边框全屏切换及 GDI 字形烘焙统一封装在 `src/platform.cpp`，通过 `include/platform.h` 调用；`platform_now_ms` 由 `src/timebase.cpp` 基于 raylib `GetTime()` 提供；`map.cpp` 使用 raylib `GetApplicationDirectory`、`LoadFileData`/`SaveFileText` 等文件接口，不再引入 `<windows.h>`；窗口图标在 `main.cpp` 中用 `LoadImage` + `SetWindowIcon` 设置（`resources/app_icon.png` 构建时复制到可执行文件旁）。
- 中文字体沿用像素风方案：在 `platform.cpp` 中用 GDI 非抗锯齿“微软雅黑”按需烘焙白色字形位图，写入 raylib 字体图集纹理，再由 `render.cpp` 着色绘制；改动中文文案后需实机确认不乱码与排版正确。
- 输入统一通过 raylib 状态轮询（`IsKeyPressed`、`IsKeyDown`、`GetMousePosition`、`IsMouseButtonPressed/Released`、`GetMouseWheelMove`）转换为 `UiMouseEvent` 与交互，按键边沿直接使用 raylib 帧边沿接口并仅在窗口为前台时生效；保留 `platform_disable_ime` 等输入法处理，避免中文输入法拦截。raylib 默认 Esc 会退出，需保持 `SetExitKey(KEY_NULL)`。
- 主循环由 raylib `SetTargetFPS(60)` 与 `EndDrawing` 统一控制约 60 帧节拍；`platform_now_ms` 基于 raylib `GetTime()`，动效与过渡按真实时间推进；暂停时需冻结相关计时，恢复时补偿起始时间戳，避免动画跳变。`winmm` 仍链接给 raylib 内部计时接口使用，平台层不再直接依赖 QPC/Sleep 等待。
- 窗口为可自由缩放/最大化（最小客户区 640×360），但游戏逻辑坐标、相机与全部界面始终固定在 1280×720 逻辑视口；`render_frame` 先把画面画到固定 `RenderTexture2D` 逻辑画布，再用呈现 `Camera2D`（`target` 为逻辑视口中心、`offset` 为窗口中心、`zoom` 取等比缩放系数）绘制到实际窗口，窗口比例不一致处补纯黑，禁止通过扩大渲染范围暴露更多地图。玩法世界空间另有独立 `Camera2D`（`game_world_camera`：`target` 为取整后的镜头中心、`offset=(640,360)`、`zoom=1`），地图/角色/传送门世界层在 `BeginMode2D/EndMode2D` 中直接按世界坐标绘制，HUD/迷雾/圆环背包/弹窗保持在逻辑屏幕空间。新增绘制必须使用逻辑坐标，不要按实际窗口尺寸重排布局。`render_init` 负责预创建离屏画布、静态贴图图集与角色精灵，避免在逻辑画布绘制期间嵌套 `BeginTextureMode`；退出时调用 `render_shutdown` 释放资源。全屏快捷键 `F11`/`Alt+Enter` 通过 `platform_toggle_fullscreen` 用已验证的 Win32 无边框全屏实现（不要使用 raylib `ToggleFullscreen`），并保持 `poll_key_edge` 在 Alt 按下时抑制 `Enter` 确认。鼠标位置必须通过 `screen_to_logical`（基于呈现 `Camera2D` 与 `GetScreenToWorld2D`）换算为逻辑坐标；玩法选点再用 `logical_screen_to_world`（基于玩法 `Camera2D` 与 `GetScreenToWorld2D`）换算为世界坐标。
- 地图与存档只从可执行文件所在目录读取（`GetApplicationDirectory` 拼接路径），不要依赖当前工作目录。
- 存档 `build/save.txt` 为运行期生成，不提交；地图加载与校验规则见 `project_description.md` 第 3 节，修改地图后需保证通过校验。
- 渲染性能：避免逐像素读回混合；启动时地砖与墙体烘焙为单张 `Texture2D` 图集，开屏背景转为缓存 `Texture2D`，角色正面/背面/侧面及眨眼/耳朵/尾巴变体预烘焙为精灵纹理（传送过场仍走逐像素裁剪）；迷雾优先由 GLSL 片元着色器按 4×4 像素块、Bayer 抖动与三级量化直接合成（保留 CPU 路径作为着色器失败兜底），黑白去色过渡使用全屏 `RenderTexture2D` 与 GLSL 片元着色器按 4px 块合成。

## 修改与验证惯例

- 改动前先读相关代码与 `dev-details/project_description.md` 对应章节；行为、界面或数值变更后同步更新该规格文档，玩家可见的构建/操作/关卡变化再同步更新 `README.md`，两份文档分工不重复。
- 只做请求范围内的改动，不顺手重构或添加无关功能。
- 实机验证用临时 PowerShell 脚本放在仓库外（如系统 Temp 目录）启动 `build/Pathfinder.exe`，通过置顶窗口、`keybd_event`/`mouse_event` 注入输入并截图检查；raylib 按扫描码识别按键，注入 `PageUp`/`PageDown`/方向键等需带上 `MapVirtualKey` 扫描码与扩展键标志，并预留首帧资源初始化时间后再注入。
- 需要临时改写 `build/save.txt` 或 `build/maps/` 时，验证结束后必须恢复原状，不把临时状态留在仓库中。
- 涉及视觉或交互动效的改动，尽量抓取关键阶段截图确认效果后再汇报。

## 协作硬规则

- 提交前必须先向用户展示拟用提交信息并等待确认，确认后才执行提交。
- 提交信息沿用现有风格：`feat: ...`、`fix: ...`、`docs: ...`，使用简体中文简述改动。
- 回复与说明使用简体中文；汇报时说明改了什么、验证了什么，以及尚未提交的状态。
- 未经用户明确要求，不要合并分支、删除分支或推送远端。
- 不要创建与任务无关的文档或临时文件，不把临时脚本、截图、验证产物留在仓库内。
