# Raylib 现代化优化方向 Spec

> 状态：全部计划项已完成并归档，详见第 5 节“实现状态”。本文件作为历史方案保存在 `dev-details/archive/`，不再作为现行开发约束。
> 基线：Raylib 迁移与窗口缩放完成后（`feat/raylib-migration` 分支，提交 `3c132a0` 之后）。
> 目标：清理从 EasyX 时代遗留下来的绘制、窗口、输入、计时与文件访问方式，改用 raylib 5.5 原生且更现代的接口，同时保持现有画面、交互与固定 1280×720 逻辑视口行为不变。

## 1. 背景与判定口径

项目已完成从 EasyX 到 raylib 5.5 的迁移，但为了降低迁移风险，部分代码仍保留了 EasyX 时代的抽象方式：

- 使用 `COLORREF`、`RGB` 位操作宏与 `gfx_set_*` 全局状态，再逐次转换到 raylib `Color`。
- 用自定义 `gfx_*` 函数模拟 EasyX/GDI 的闭区间坐标、粗线圆与圆弧绘制语义。
- 用 Win32 GDI 懒烘焙中文字形并手动拼装纹理图集，再逐字 `DrawTexturePro`。
- 把 raylib 输入轮询包装成与旧 Win32 消息循环等价的 `UiMouseEvent`，并手动维护按键边沿数组。
- 用 `winmm` 定时器精度、QPC 高精度计时与 `Sleep` + 忙等自行实现 60 帧节拍。
- 用 Win32 API 处理窗口图标、全屏和 DPI，用 ANSI `GetModuleFileNameA` + `fopen` 读写地图与存档。
- 静态地砖和开屏背景先生成到多个 `RenderTexture2D`；迷雾遮罩在 CPU 上逐像素计算后每帧上传纹理。

以下内容属于有意保留的设计，不在本 Spec 要求重构的范围内：

- 灰度同心圆去色已经是 raylib 全屏 `RenderTexture2D` + GLSL 着色器实现，只需保持与后续优化兼容。
- 像素风视觉本身、1280×720 固定逻辑视口、等比缩放与黑边、鼠标反算逻辑坐标、最小 640×360、F11/Alt+Enter 全屏等已确认行为必须保持不变。
- 玩法世界坐标已按 M12 迁移为 `Camera2D` + `BeginMode2D/EndMode2D` + `GetWorldToScreen2D/GetScreenToWorld2D`，`s_cam_x/s_cam_y` 已移除；HUD、迷雾、圆环背包、结算与暂停等仍保持在固定逻辑屏幕空间。

## 2. 优化方向总表

| 编号 | 模块与位置 | 当前实现（EasyX 遗留特征） | Raylib 更现代实现方式 | 收益 | 风险与验收要点 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- |
| M1 | 颜色体系：`src/render.cpp` 顶部颜色宏、`gfx_col`、`mix_color` 及全文件 `COLORREF` 用法 | 自定义 `typedef unsigned int COLORREF`、`RGB/GetRValue/GetGValue/GetBValue` BGR 位操作宏；绘制前通过 `gfx_col` 转成 raylib `Color`，颜色插值手写 `mix_color` | 全部改用 raylib `Color`（`CLITERAL(Color){ r, g, b, a }` 或自定义十六进制转 `Color` 的 constexpr/内联辅助）；透明度用 `ColorAlpha`/`Fade`，插值用 `ColorLerp`，明暗调整用 `ColorBrightness`/`ColorTint` | 去掉 BGR/RGB 混用与逐次转换，颜色值可直接传给所有 raylib 绘制和着色器接口，减少隐式错误 | 纯机械替换量大；必须逐项确认 RGB 通道顺序（原 `RGB()` 宏内部就是 BGR 位序）；用现有界面截图做像素对比，避免整体色偏 | P1 |
| M2 | 绘制原语封装：`src/render.cpp` 的 `gfx_set_*`、`gfx_box_fill/stroke`、`gfx_disc_stroke`、`gfx_oval_stroke`、`gfx_arc_draw`、`gfx_round_box_*` | 通过全局 `s_fill_color/s_line_color/s_line_width` 模拟 EasyX 状态式绘图；粗线圆用 `for` 循环逐层 `DrawCircleLines`，粗线椭圆同样逐层描边，椭圆弧按 0.06 弧度采样后逐段 `DrawLineEx`；闭区间坐标与 GDI 风格手写兼容 | 直接复用 raylib 原语并显式传入 `Color`；圆环/粗圆改用 `DrawRing`/`DrawRingLines`，扇形/圆弧改用 `DrawCircleSector*`/`DrawRing`，矩形与圆角矩形保留 `DrawRectangle*`/`DrawRectangleRounded*`；裁剪用 `BeginScissorMode`；椭圆弧可保留单一采样辅助或通过矩阵缩放 `DrawRing` | 减少循环绘制和重复代码，统一为 raylib 绘制习惯；后续接入着色器、批处理与裁剪更容易 | 粗线圆的线宽扩张方式、闭区间尺寸、圆角半径与像素对齐可能产生 1px 差异；需保留像素风观感并做各界面截图回归 | P1 |
| M3 | 中文字体与文字绘制：`src/render.cpp` 的 `GfxFontStyle`/`gfx_get_style`/`gfx_get_glyph`/`gfx_text_*`，`src/platform.cpp` 的 `platform_gdi_font_*` | 用 GDI 非抗锯齿微软雅黑按需烘焙单个字形到 1024×1024 纹理图集（`CreateDIBSection` + `TextOutW` 拷贝像素 + `UpdateTextureRec`）；手写字宽计算、换行与逐字 `DrawTexturePro` | 随项目携带可再分发的像素/非抗锯齿中文 TTF/OTF 字体，使用 `LoadFontEx`/`LoadFontFromMemory` 和 raylib `Font`；文字改用 `DrawTextEx`/`DrawTextPro`，测量改用 `MeasureTextEx`；字形纹理设 `TEXTURE_FILTER_POINT`；按尺寸缓存或使用单图集缩放 | 移除运行期 GDI 字形烘焙与平台字体依赖，文字管线统一为 raylib 原生接口；便于字体资源热替换、跨平台和后续多字号排版 | 需要确认字体授权与中文字符覆盖；字体度量、行高、字距和现有手工排版会有差异，必须保持所有文案不裁切、不重叠、不乱码；若找不到合适字体可保留 GDI 方案作为兜底 | P1 |
| M4 | 静态地砖/开屏背景生成：`src/render.cpp` 的 `s_floor_tiles`、`s_wall_tiles`、`ensure_tiles_ready`、`s_splash_bg`、`gfx_draw_canvas` | 启动时创建 8 张地板 + 16 种邻接掩码 × 2 变体 = 40 个 `RenderTexture2D`，逐个 `BeginTextureMode` 后用即时绘制指令画像素；开屏背景也使用 `RenderTexture2D`；每格绘制都按纹理绑定调用 `DrawTexturePro` | 在 CPU 端用 `Image`（RGBA 像素缓冲或 `ImageDrawRectangle` 等 `Image*` API）生成所有静态贴图，再 `LoadTextureFromImage` 转为 `Texture2D`；地板/墙体合并为带内边距的图集纹理，绘制时统一用 `DrawTextureRec/Pro`；开屏背景同样转为普通 `Texture2D`，必要时 `GenTextureMipmaps` | 减少 40 个离屏帧缓冲与大量纹理绑定切换；静态资源变成普通纹理，可统一管理过滤、图集与卸载；初始化阶段更容易离屏调试 | 需保持每格变体哈希映射和像素图案一致；图集需留 padding 防止双线性采样渗边；确认启动阶段不再嵌套 `BeginTextureMode` 的约束仍然满足 | P1 |
| M5 | 角色与贴图精灵：`src/render.cpp` 的 `sprite_color`、`draw_sprite_pixel`、`draw_player`，`include/sprite.h` 的 25×25 ASCII 像素图 | 角色每帧按 25×25 字符矩阵遍历非空像素，逐块调用 `gfx_box_fill` → `DrawRectangle`；传送门裁剪靠 `portal_sprite_hidden` 跳过像素，镜像靠计算源坐标；每帧数百次矩形绘制 | 启动时把正/背/侧各朝向及关键帧预烘焙为 `Image` → `Texture2D` 精灵图集（或保留少量按部件叠加的纹理），用 `DrawTexturePro`/`DrawTextureRec` 一次绘制；镜像用负宽度源矩形或 `DrawTexturePro` 配合翻转；门底裁剪改用 `BeginScissorMode` 按水平裁剪线裁切 | 大幅减少角色绘制调用，便于使用纹理过滤、旋转缩放、动画帧和后续精灵扩展；裁剪逻辑从逐像素判断改为状态裁剪 | 必须逐个核对四朝向、呼吸/耳朵/眨眼/尾巴/移动点头动画、传送下沉升起的像素位置，确保像素级一致；注意 `Camera2D` 逻辑画布下 scissor 与坐标的关系 | P2 |
| M6 | 迷雾遮罩：`src/render.cpp` 的 `s_fog_vis`、`fog_add_circle_blocks`、`fog_quantize_block`、`apply_fog_mask` | 每帧在 CPU 清零 320×180 可见度数组，遍历玩家视野、所有雾灯与清雾圆按块算距离并写 RGBA，再 `UpdateTexture` 上传，最后点采样放大到 1280×720 | 将可见度并集与 Bayer 有序抖动、2 级阶梯量化移到低分辨率 `RenderTexture2D`（320×180）或 GLSL 片元着色器：着色器接收玩家/雾灯/清雾圆参数或预计算掩码纹理，输出像素块状透明度，再点采样放大；参考现有灰度着色器方案 | 移除每帧 CPU 距离场计算与纹理上传，迷雾关性能更稳定；可复用现有 shader 管线，便于调参和扩展效果 | 必须保持 4×4 像素块、Bayer 图案、2 级量化、玩家视野/雾灯/临时清雾半径及清雾动画完全一致；需对比迷雾关、雾灯清雾、暂停冻结场景的截图和帧耗时 | P2 |
| M7 | 输入轮询与事件封装：`src/input.cpp` 的 `UiMouseEvent`、`s_key_prev`、`poll_key_edge`、`input_handle` 中的鼠标派发段 | 注释明确为“转换为与旧消息循环等价的离散事件”；手动维护 `s_key_prev[512]` 判断按下边沿，每帧比较鼠标位置并手动构造 MOVE/DOWN/UP/WHEEL 事件；Alt+Enter 的 Enter 抑制在 `poll_key_edge` 内手写 | 按键边沿直接用 raylib `IsKeyPressed`/`IsKeyReleased`/`IsKeyPressedRepeat`（按需保留长按逻辑）；鼠标用 `IsMouseButtonPressed/Released`、`GetMouseWheelMoveV`/`GetMouseDelta`；只在需要“按下与抬起必须命中同一目标”的 UI 控件上保留按下目标状态；集中封装前台过滤与 Alt+Enter 抑制 | 去掉重复的边沿状态机与“旧消息循环等价层”，降低漏键/重复触发风险，直接使用 raylib 输入语义 | 自定义主循环与 raylib 事件更新时序、暂停返回、菜单切换时残留边沿、背包长按 Tab、传送选点取消等行为必须逐一回归；Alt+Enter 不得误触确认 | P2 |
| M8 | 主循环计时与帧节拍：`src/main.cpp` 主循环、`src/platform.cpp` 的 `platform_set_timer_precision`/`platform_hires_*`/`platform_sleep_ms`/`platform_now_ms` | 链接 `winmm`，`timeBeginPeriod(1)` 提高定时器精度；QPC 计算频率与 tick，`Sleep` 后忙等补齐到 1/60 秒；动画与暂停补偿使用 `GetTickCount` 毫秒绝对时间 | 使用 raylib `SetTargetFPS(60)` 与 `WaitTime` 控制帧间隔，`GetTime()`/`GetFrameTime()` 提供时间基准；把绝对毫秒时间戳改为基于 `GetTime()` 的双精度毫秒或累计时钟，保留暂停冻结/补偿逻辑；移除 `winmm` 与 QPC 封装 | 去掉自己维护的平台计时与忙等循环，减少平台依赖，向 raylib 推荐帧循环靠拢，便于调整帧率策略 | 历史上 `Sleep` 量化曾导致卡顿，需实测帧间隔稳定性；所有动画时间常数、暂停冻结、恢复补偿、视觉时钟相位必须不变；若 raylib 节拍仍有抖动可保留高精度等待作为兜底 | P2 |
| M9 | 窗口集成：`src/platform.cpp` 的窗口图标、全屏切换、DPI 感知，`resources/app.rc`、`resources/app.ico` | 图标通过 Win32 `LoadImageA` + `WM_SETICON` 设置；全屏自行保存 `GWL_STYLE`/`WINDOWPLACEMENT`，用 `WS_POPUP` + `SetWindowPos` 覆盖显示器；DPI 通过 `GetProcAddress` 调用 `SetProcessDPIAware` | 图标转换为 PNG/内置 RGBA 像素后使用 `SetWindowIcon(Image)`/`SetWindowIcons`；全屏优先评估 raylib 5.5 的 `ToggleBorderlessWindowed()`，或 `SetWindowState(FLAG_WINDOW_UNDECORATED)` + `SetWindowMonitor`/`SetWindowSize`/`SetWindowPosition`，还原尺寸/位置可配合 `IsWindowMaximized`、`GetWindowPosition`、`GetWindowSize`；DPI 可评估 `FLAG_WINDOW_HIGHDPI` 或保留手动 DPI 感知 | 减少 Win32 窗口代码与资源路径依赖，改用 raylib 跨平台窗口状态接口 | 本机 125% DPI 下已验证 raylib `ToggleFullscreen()` 表现异常；必须先验证 `ToggleBorderlessWindowed` 与还原最大化状态的精确性，不达标则保留现有 Win32 封装；`ImmDisableIME`、前台判断等无 raylib 等价接口的部分继续保留在 `platform.cpp` | P3 |
| M10 | 地图与存档文件 I/O：`src/map.cpp` 的 `build_exe_path`、`read_whole_file`、`save_write`、`save_load` | 包含 `<windows.h>`，用 ANSI `GetModuleFileNameA` 拼可执行文件目录，`fopen/fread/fwrite` 读写；路径受 `MAX_PATH` 与 ANSI 编码限制，中文用户名/安装路径可能失败 | 用 raylib `GetApplicationDirectory()` 获取可执行文件目录，`FileExists`、`LoadFileText`/`LoadFileData`、`SaveFileText`/`SaveFileData` 及对应 `Unload*` 接口；拼接 UTF-8 路径，移除 `map.cpp` 的 `<windows.h>` 依赖 | 去掉 Win32 路径拼接与 ANSI 限制，统一 UTF-8，简化资源加载，减少平台相关代码 | 必须验证地图清单/关卡读取校验、缺失/错误地图错误页、存档写入格式（`编号 最佳步数 最佳金币`）与旧存档完全兼容；测试含中文路径/非 ASCII 路径和空存档场景 | P1 |
| M11 | 资源生命周期管理：`src/render.cpp` 各静态纹理/着色器/字体，`src/main.cpp` 退出路径 | 全局静态 `RenderTexture2D`/`Texture2D`/`Shader`/字体样式只创建不卸载；退出只调用 `CloseWindow()` | 新增 `render_shutdown()` 与必要的平台清理，按序 `UnloadShader`、`UnloadTexture`、`UnloadRenderTexture`、`UnloadFont`/释放字体缓存；可在退出流程中调用；为后续资源重载和调试泄漏检测打基础 | 生命周期完整，便于测试和未来热重载；避免依赖进程退出回收 | 低风险；需确认退出与错误页路径不重复释放或使用短暂释放后的资源；不改变运行期画面 | P3 |
| M12 | 玩法世界坐标系统：`src/render.cpp` 的 `s_cam_x/s_cam_y`、`draw_gameplay_base`、`draw_gameplay_overlays`、迷雾/传送门/角色绘制，`src/input.cpp` 的 `camera_offset_x/y` 命中计算，`include/game.h` 的 `camera_offset_x/y` | 世界坐标（`列×100`、`行×100`、`cam_x/cam_y`）已经存在，但世界→逻辑屏幕变换靠所有绘制处手动加 `s_cam_x/s_cam_y`；鼠标命中靠逻辑坐标减 `camera_offset_x/y`；全屏 `Camera2D` 目前只用于最终逻辑画布呈现，不参与玩法世界 | 增加玩法世界 `Camera2D`：`target=(cam_x, cam_y)`、`offset=(640, 360)`、`zoom=1`、`rotation=0`；用 `BeginMode2D/EndMode2D` 包裹地图/角色/传送门等世界空间绘制并直接传世界坐标；鼠标物理坐标→逻辑画布坐标后，再用 `GetScreenToWorld2D` 得到世界坐标命中；需要逻辑屏幕坐标的迷雾/传送提示/HUD 用 `GetWorldToScreen2D` 或分层绘制处理；固定视口呈现仍保留现有独立 `Camera2D` | 统一世界坐标与屏幕坐标换算，去掉散落各绘制函数的 `s_cam_x/s_cam_y` 手写偏移，减少相机/鼠标/粒子/提示坐标不一致的风险，更接近 raylib 标准 2D 工作流，便于后续粒子、裁剪与调试绘制 | 改动面大：需拆分世界空间与屏幕空间图层（HUD、迷雾、圆环背包、暂停/结算覆盖层保持屏幕空间），确认 `BeginMode2D` 在 `BeginTextureMode` 目标（含灰度 `s_scene_rt` 路径）内的嵌套顺序；镜头 `cam_x/cam_y` 当前经 `(int)(x+0.5)` 取整，迁移时必须处理浮点 target 与像素对齐，避免画面抖动或模糊；逐项回归移动/镜头缓动、传送过场、迷雾清雾、鼠标选点与黑边命中 | P2 |

## 3. 建议实施顺序

1. **先建立基线**：在改造前保存关键画面截图（开屏、选关、普通关、迷雾关、背包灰度过渡、传送选点/过场、暂停、结算、错误页，以及 1280×720/1600×1000/全屏尺寸）和迷雾关帧耗时基线。
2. **阶段一（低耦合清理）**：M10（文件 I/O）→ M1（颜色体系）→ M2（绘制封装）→ M11（资源卸载）。其中 M10 独立且收益明确；M1/M2 为后续 M3~M6 提供统一颜色与绘制基础。
3. **阶段二（资产与文字管线）**：M4（地砖/开屏贴图图集）→ M5（角色精灵预烘焙）→ M3（字体资源化）。先做静态贴图与精灵可降低文字字体替换带来的视觉排查复杂度。
4. **阶段三（运行时与平台）**：M6（迷雾 GPU 化）→ M7（输入边沿）→ M8（计时）→ M9（窗口集成）。每项都需单独开关/提交，出现行为偏差时便于回退。
5. **阶段四（可选大重构）**：M12（玩法世界坐标系统统一到 `Camera2D`）。建议建立在 M2/M4/M5 完成之后，并在独立分支实施；先在普通关与迷雾关做最小验证，再全量替换 `s_cam_x/s_cam_y` 与 `camera_offset_x/y` 的手写偏移。
6. 每个阶段结束后按第 1 步基线回归，确认画面与交互一致、构建无新警告、帧率稳定。

## 4. 全局验收标准

- 固定 1280×720 逻辑视口、等比缩放居中、黑边、最小客户区 640×360、最大化、F11/Alt+Enter 全屏与还原行为不变。
- 若实施 M12，世界坐标与逻辑屏幕坐标换算结果必须与当前手写偏移等价；镜头缓动、地图/角色像素对齐、迷雾中心和鼠标命中在任意窗口尺寸下保持一致。
- 所有界面文案使用 UTF-8，中文不乱码、不裁切、不重叠；非 ASCII 路径下地图和存档可正常读写。
- 像素风视觉与既有配色、动画时序（移动/镜头缓动、传送过场、圆环背包、灰度过渡、迷雾清雾、待机动画）保持一致。
- 鼠标悬停/点击/滚轮/背包槽位/传送选点/选关滚动在任意窗口尺寸与黑边区域行为不变。
- 主循环稳定约 60 帧/秒，暂停冻结与恢复补偿不跳变；迷雾关不出现明显掉帧。
- 保持 `CMAKE_CXX_STANDARD 11` 与 UTF-8 源码；不要重新引入 `<raylib.h>` 与 `<windows.h>` 同编译单元冲突；不新增 raylib 之外的第三方依赖（字体资源除外，需确认授权）。
- 每次行为或界面变更同步更新 `README.md`、`AGENTS.md` 与 `dev-details/project_description.md` 的对应说明。

## 5. 实现状态

| 编号 | 状态 | 说明 |
| --- | --- | --- |
| M1 | 已完成 | 移除 `COLORREF/RGB/GetRValue` 体系，统一使用 raylib `Color`、`ColorLerp` 与 `COL_RGB` 常量 |
| M2 | 已完成 | 移除 `s_fill_color/s_line_color/s_text_color/s_line_width` 与 `gfx_set_*` 全局状态；各绘制函数使用局部样式变量并把 `Color`/线宽显式传入原语；粗线圆改用 `DrawRing`，椭圆粗线与椭圆弧保留采样/分层辅助 |
| M3 | 已完成 | 随项目分发 Fusion Pixel 12px proportional `zh_hans` 字体（OFL 1.1，覆盖完整界面与关卡字符），使用 `LoadFontData` 按需生成字号字形并阈值二值化为硬边像素后 `GenImageFontAtlas` 打包，以 `DrawTextEx`/`MeasureTextEx` 绘制与测量；新增 `font_charset.h` 收集界面与关卡字符；移除 GDI 字形烘焙与 `platform_gdi_*`；修复中文换行按完整 UTF-8 码点处理 |
| M4 | 已完成 | 地砖与墙体启动时烘焙为单张 `Texture2D` 图集，开屏背景缓存为 `Texture2D` |
| M5 | 已完成 | 角色正/背/侧面、眨眼、耳朵、尾巴变体预烘焙为精灵纹理，正常游玩用 `DrawTexturePro` 绘制；传送过场保留逐像素门底裁剪 |
| M6 | 已完成 | 迷雾主路径改为 GLSL 片元着色器按 4×4 像素块与 Bayer 抖动合成；保留 CPU 路径作为着色器失败兜底 |
| M7 | 已完成 | 按键边沿改用 raylib `IsKeyPressed`，移除自维护 `s_key_prev` 与菜单按键同步轮询，保留前台与 Alt 抑制判断 |
| M8 | 已完成 | 主循环改由 `SetTargetFPS(60)`/`EndDrawing` 控制，`platform_now_ms` 改基于 `GetTime()`；`winmm` 仅作为 raylib 内部依赖保留链接 |
| M9 | 已完成（保留 Win32 全屏） | 窗口图标改用 `load_window_icon` + `SetWindowIcon`；全屏先评估 raylib `ToggleBorderlessWindowed()`，但实测 Windows 全屏切换后 GL 帧缓冲/视口未同步、画面停留在旧尺寸左上角，最终保留 `platform_toggle_fullscreen` 的 Win32 无边框全屏（可触发正常 WM_SIZE 更新视口并精确还原）；平台层保留 DPI 感知、IME 禁用、前台判断与全屏辅助 |
| M10 | 已完成 | `map.cpp` 移除 `<windows.h>`，改用 `GetApplicationDirectory`、`LoadFileData`、`SaveFileText` |
| M11 | 已完成 | 新增 `render_shutdown` 释放字体、精灵、图集、背景、迷雾、着色器与离屏画布资源 |
| M12 | 已完成 | 玩法世界空间改用独立 `Camera2D`（整数 target 保持像素对齐），世界层以 `BeginMode2D/EndMode2D` 按世界坐标绘制；鼠标选点用 `GetScreenToWorld2D`，迷雾等屏幕叠加层用 `GetWorldToScreen2D` |
