# AGENTS.md

本文件面向在本仓库中工作的 AI 编码代理，说明如何安全地修改、构建、验证与提交代码。面向玩家的构建与操作说明见 `README.md`，完整玩法与界面规格见 `dev-details/project_description.md`（唯一现行规格），本文件不重复其内容。

## 项目概览

- Windows 平台 2D 网格寻宝游戏「探路者：最短路径」，使用 raylib 5.5 与 w64devkit 工具链构建。
- 源码为 C 风格 C++11，按模块平铺在 `src/` 与 `include/`（`main` 主循环、`map` 地图与存档、`render` 渲染、`input` 输入与状态推进、`audio` 音效与音乐模块、`platform` Win32 平台集成、`timebase` raylib 时间基准）。
- 关卡资源位于 `maps/`（`levels.txt` 与 `levels/levelXX.dat`），字体资源位于 `resources/fonts/`（Fusion Pixel 12px `zh_hans` 与授权文件），音频资源位于 `resources/audio/`（`sfx/` 音效与 `bgm/` 氛围音乐，由 `tools/audio_gen.py` 离线生成），构建时由 CMake 分别同步到 `build/maps/`、`build/fonts/` 与 `build/audio/`。
- `build/` 为构建与运行产物目录，不纳入版本控制；运行期存档与音频偏好为可执行文件旁的 `build/save.txt` 与 `build/settings.txt`。

## 构建与运行

在项目根目录执行（Git Bash）：

```bash
export PATH="/d/Program Files/raylib-w64devkit/bin:$PATH"
cmake --build build
```

- 产物为 `build/Pathfinder.exe`，构建会自动执行 `SyncMaps`、`SyncFonts`、`SyncAudio` 同步地图、字体与音频资源，并复制 `app_icon.png`。
- 仅在首次配置或构建目录缺失时才需要重新执行 `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release` 并显式指定 w64devkit 的 `gcc/g++` 与 `-DRAYLIB_DIR="D:/Program Files/raylib-w64devkit"`，完整命令见 `README.md`。
- 编译器为 w64devkit 的 GCC，工程保持 `CMAKE_CXX_STANDARD 11`；勿使用 C++14/17 特性。
- 源码与运行期字符串均保持 UTF-8，不再使用 `-fexec-charset=GBK`；raylib 文本接口按 UTF-8 处理中文。raylib 静态库与系统链接库（`opengl32 gdi32 winmm shell32 user32 imm32`）已在 `CMakeLists.txt` 显式列出，不要删除。
- raylib 工具目录默认 `D:/Program Files/raylib-w64devkit`（`RAYLIB_DIR` 缓存变量），不在仓库内；迁移机器时通过参数覆盖。

## 代码约束与常见坑

- 新增源码放 `src/xxx.cpp`、头文件放 `include/xxx.h`，保持现有平铺模块结构；沿用现有配色宏、辅助函数与中文注释风格。
- 不要在同时包含 `<raylib.h>` 的编译单元里包含 `<windows.h>`（`Rectangle`、`CloseWindow`、`ShowCursor` 等会冲突）。DPI 感知、IME 禁用、前台判断与无边框全屏切换封装在 `src/platform.cpp`，通过 `include/platform.h` 调用（`main.cpp` 在 `InitWindow` 后调用 `platform_start_fullscreen` 默认全屏启动并 `PollInputEvents` 同步尺寸，`F11`/`Alt+Enter` 仍用 `platform_toggle_fullscreen` 往返切换与还原）；`platform_now_ms` 由 `src/timebase.cpp` 基于 raylib `GetTime()` 提供；`map.cpp` 使用 raylib `GetApplicationDirectory`、`LoadFileData`/`SaveFileText` 等文件接口，不再引入 `<windows.h>`；窗口图标在 `main.cpp` 中用 `LoadImage` + `SetWindowIcon` 设置（`resources/app_icon.png` 构建时复制到可执行文件旁）。
- 中文字体使用随项目分发的 Fusion Pixel 12px proportional `zh_hans`（OFL 1.1，`resources/fonts/`），`render.cpp` 通过 raylib `LoadFontData` 按当前渲染比例的设备像素字号（`round(逻辑字号 × 缩放系数)`）按需生成字形图集，并将字形灰度按阈值二值化为硬边像素后再 `GenImageFontAtlas` 打包，用 `DrawTextEx` 绘制，并用 `GetGlyphIndex` 读取字形 `advanceX` 累加测量宽度，不再使用 GDI 字形烘焙或抗锯齿柔边。界面与关卡名字符集集中在 `include/font_charset.h`；新增包含新中文字符的文案或关卡名时需同步补充该字符集并确认字体文件包含该字符，否则会显示缺字，并在改动文案后实机确认排版。`wrap_text` 按完整 UTF-8 码点断行。
- 音频统一封装在 `include/audio.h` / `src/audio.cpp`：`audio_init` 在 `InitWindow` 后初始化 raylib 音频设备并读取 `settings.txt`，`audio_update` 每帧推进音乐流/淡入淡出/避让与连收金币补播，退出时 `audio_shutdown` 释放；音效只由 `input.cpp` 的状态变更事件触发，禁止在渲染循环中播放；设备不可用或资源缺失时静默降级。资源全部为单声道 44100 Hz 16-bit PCM WAV，位于 `resources/audio/`，重新生成用 `python tools/audio_gen.py`（标准库、固定随机种子，构建与运行不依赖 Python）；音量 5 档与静音偏好保存在可执行文件旁 `settings.txt`，不改动 `save.txt`。局内菜单包含“音量”（5 段条，左右调整/点击设档）与“静音”行，全局快捷键 `M`/`-`/`=` 在各界面与失败动画/结算期间均生效，并显示顶部提示条。
- 绘制原语显式接收 `Color` 与线宽参数，不再维护全局填充/描边/文字颜色状态；`ui_font(height, weight)` 仅管理字号与字重，粗体通过按设备像素缩放的双绘偏移模拟。粗线圆使用 `DrawRing`，椭圆粗线与椭圆弧按起止弧度采样绘制。
- 输入统一通过 raylib 状态轮询（`IsKeyPressed`、`IsKeyDown`、`GetMousePosition`、`IsMouseButtonPressed/Released`、`GetMouseWheelMove`）转换为 `UiMouseEvent` 与交互，按键边沿直接使用 raylib 帧边沿接口并仅在窗口为前台时生效；保留 `platform_disable_ime` 等输入法处理，避免中文输入法拦截。raylib 默认 Esc 会退出，需保持 `SetExitKey(KEY_NULL)`。
- 主循环由 raylib `SetTargetFPS(60)` 与 `EndDrawing` 统一控制约 60 帧节拍；`platform_now_ms` 基于 raylib `GetTime()`，动效与过渡按真实时间推进；暂停时需冻结相关计时，恢复时补偿起始时间戳，避免动画跳变。`winmm` 仍链接给 raylib 内部计时接口使用，平台层不再直接依赖 QPC/Sleep 等待。
- 窗口为可自由缩放/最大化（最小客户区 640×360），但游戏逻辑坐标、相机与全部界面始终按 1280×720 逻辑视口布局，并**按实际窗口设备像素原生分辨率渲染**：`gfx_ensure_frame_rt` 按 `min(窗口宽/1280, 窗口高/720)` 计算缩放比并创建对应设备像素尺寸的 `RenderTexture2D` 视口画布；`render_frame` 在 `gfx_viewport_camera()`（`target=(0,0)`、`offset=(0,0)`、`zoom=缩放比`）下把 UI/文字/矢量图形直接绘制到设备像素，文字字形按设备像素字号生成并吸附到设备像素网格，像素贴图保持最近邻采样；最后把视口纹理 1:1 居中呈现到窗口，比例不一致处补纯黑，禁止通过扩大逻辑渲染范围暴露更多地图。玩法世界空间另有独立逻辑 `Camera2D`（`game_world_camera`：`target` 为取整后的镜头中心、`offset=(640,360)`、`zoom=1`），世界层绘制时用 `gfx_world_draw_camera()` 叠加视口缩放；raylib `BeginMode2D` 不支持嵌套，世界层 `EndMode2D()` 后必须重新 `BeginMode2D(gfx_viewport_camera())` 才能继续绘制 HUD/弹窗等逻辑屏幕空间内容。新增绘制必须使用逻辑坐标，不要按实际窗口尺寸重排布局。`render_init` 负责预创建离屏视口画布、开屏背景缓存与静态地砖/墙体图集（角色精灵在首次绘制时懒加载预烘焙），退出时调用 `render_shutdown` 释放资源。启动时调用 `platform_start_fullscreen()` 默认以 Win32 无边框全屏进入游戏，全屏快捷键 `F11`/`Alt+Enter` 调用 `platform_toggle_fullscreen()` 在全屏与窗口模式间切换（raylib `ToggleBorderlessWindowed()` 在本机全屏后不会同步更新 GL 帧缓冲/视口，会导致画面停留在左上角；不要使用 `ToggleFullscreen`），并保持 `poll_key_edge` 在 Alt 按下时抑制 `Enter` 确认。鼠标位置必须通过 `screen_to_logical`（基于与窗口等比缩放一致的呈现 `Camera2D` 与 `GetScreenToWorld2D`）换算为逻辑坐标；玩法选点再用 `logical_screen_to_world`（基于玩法 `Camera2D` 与 `GetScreenToWorld2D`）换算为世界坐标。
- 地图与存档只从可执行文件所在目录读取（`GetApplicationDirectory` 拼接路径），不要依赖当前工作目录。
- 关卡清单 `maps/levels.txt` 固定六列：`编号|地图文件|关卡名|类型（normal/fog）|步数上限|目标步数`，两级步数均为必填正整数且目标不超过上限；存档 `build/save.txt` 为 `编号 最佳步数 最佳金币数 最佳星级` 四列，读取时兼容旧版三列记录并按 1 星处理，失败不写入存档。
- 步数超限与荆棘陷阱都会经 `input.cpp` 的 `over_step_limit`/`start_level_failed` 触发 `PHASE_FAILING`（藤蔓吞噬动画，`FAIL_ANIM_MS=1500`；期间锁定全部游玩输入，仅允许 `R`/`Enter`/`Space`/鼠标左键跳过或重开，全局音量快捷键仍生效）与 `PHASE_FAILED`（失败结算框，命中检测由 `render.h` 的 `fail_dialog_hit_button` 提供）；藤蔓动画在 `render.cpp` 的 `draw_fail_vines` 中按 4px 像素块程序化绘制并用 `platform_now_ms` 驱动，不依赖暂停补偿。星级规则集中在 `game.h` 的 `level_stars_for`：通关 1 星、金币全收 +1 星、金币全收且步数 ≤ 目标步数再 +1 星。
- 存档 `build/save.txt` 为运行期生成，不提交；地图加载与校验规则见 `project_description.md` 第 3 节，修改地图后需保证通过校验。
- 渲染性能：避免逐像素读回混合；启动时地砖与墙体烘焙为单张 `Texture2D` 图集，开屏背景转为缓存 `Texture2D`，角色正面/背面/侧面及眨眼/耳朵/尾巴变体在首次绘制时懒加载预烘焙为精灵纹理（传送过场仍走逐像素裁剪）；迷雾优先由 GLSL 片元着色器按逻辑 4×4 像素块（经 `viewScale` 换算原生像素）、Bayer 抖动与三级量化直接合成（保留 CPU 路径作为着色器失败兜底），黑白去色过渡使用与视口同尺寸的原生分辨率 `RenderTexture2D` 与 GLSL 片元着色器按 4px 逻辑块合成。

## 修改与验证惯例

- 改动前先读相关代码与 `dev-details/project_description.md` 对应章节；行为、界面或数值变更后同步更新该规格文档，玩家可见的构建/操作/关卡变化再同步更新 `README.md`，两份文档分工不重复。
- 只做请求范围内的改动，不顺手重构或添加无关功能。
- 实机验证用临时 PowerShell 脚本放在仓库外（如系统 Temp 目录）启动 `build/Pathfinder.exe`，通过置顶窗口、`keybd_event`/`mouse_event` 注入输入并截图检查；raylib 按扫描码识别按键，注入 `PageUp`/`PageDown`/方向键等需带上 `MapVirtualKey` 扫描码与扩展键标志，并预留首帧资源初始化时间后再注入。
- 需要临时改写 `build/save.txt`、`build/settings.txt` 或 `build/maps/` 时，验证结束后必须恢复原状，不把临时状态留在仓库中。
- 涉及视觉或交互动效的改动，尽量抓取关键阶段截图确认效果后再汇报。

## 协作硬规则

- 提交前必须先向用户展示拟用提交信息并等待确认，确认后才执行提交。
- 提交信息沿用现有风格：`feat: ...`、`fix: ...`、`docs: ...`，使用简体中文简述改动。
- 回复与说明使用简体中文；汇报时说明改了什么、验证了什么，以及尚未提交的状态。
- 未经用户明确要求，不要合并分支、删除分支或推送远端。
- 不要创建与任务无关的文档或临时文件，不把临时脚本、截图、验证产物留在仓库内。
