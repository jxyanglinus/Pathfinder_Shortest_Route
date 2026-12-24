# 音效系统规格

> 状态：已实现并归档（阶段 1~7 全部落地：32 个预生成 WAV 音效 + 20 秒氛围循环音乐、`audio` 模块、`SyncAudio`、全事件接入、局内菜单音量/静音行与顶部提示条、`settings.txt` 持久化；现行规格已同步至 `project_description.md` 与 `README.md`）。

## 1. 目的与范围

在现有像素遗迹探索玩法上加入一套统一、克制、反馈清晰的听觉层，让玩家在移动、收集、使用道具、触发机关、失败与通关时都能得到明确但不喧闹的即时反馈。

已确认的设计取舍：

- **内容范围**：完整音效（UI、探索、道具、机关、失败与通关）+ 一条轻量氛围循环音乐。
- **音色风格**：复古像素合成（方波、三角波、锯齿波、噪声与少量柔和滤波），与现有 Fusion Pixel 像素美术和苔藓遗迹主题一致。
- **音量控制**：局内菜单增加“音量”与“静音”两行作为直观入口，全局快捷键作为辅助；5 档总音量，偏好保存到独立设置文件，不改动 `save.txt` 格式。
- **资产方案**：离线合成并生成 16-bit PCM WAV 文件随仓库分发，构建时同步到运行目录；不引入外部素材、第三方音频库或运行时下载。

明确不做：

- 不改变任何玩法规则、关卡数值、地图文件、存档格式与现有输入语义。
- 不做语音、3D 空间音频、动态自适应配乐、多首分场景曲目或独立音频设置页面（音频入口只集成在局内菜单与全局快捷键中）。
- 不在每帧渲染逻辑中直接触发音效，避免重复播放和渲染帧率影响音效语义。

## 2. 听觉体验原则

1. **反馈优先**：任何玩家主动操作、状态改变和结果结算都有可辨认的声音反馈；关键机关与失败/通关声音比普通脚步更突出。
2. **克制耐听**：单次音效以短促、干净为主，避免刺耳高频堆叠与长时间延音；连续同类事件按节流合并或限频。
3. **层次分明**：
   - 脚步、撞墙等移动反馈最轻；
   - 金币、道具、背包与 UI 为中等响度；
   - 石钥、石门、石墩压毁荆棘、荆棘触发、失败与通关为强调层；
   - 背景音乐始终保持低存在感，仅在失败与通关瞬间短暂避让。
4. **像素遗迹主题**：以简单波形脉冲、石质闷响、低通噪声、短促符文泛音构成统一音色；不使用真实录音采样。
5. **可退化**：音频设备初始化失败、单个音频文件缺失或损坏时，静默禁用对应声音，游戏流程、画面与存档完全不受影响。

## 3. 模块架构与生命周期

### 3.1 新增文件

| 文件 | 职责 |
| ---- | ---- |
| `include/audio.h` | 音效事件枚举、播放/控制/设置接口与只读状态查询 |
| `src/audio.cpp` | raylib 音频设备初始化与释放、音频资源加载、音效总线、背景音乐、节流、音量/静音与设置持久化 |
| `tools/audio_gen.py` | 仅用 Python 3 标准库的离线 WAV 合成脚本，用于复现与调整全部音频资源；不参与 CMake 构建和运行时 |
| `resources/audio/sfx/*.wav` | 预生成的音效资源 |
| `resources/audio/bgm/bgm_ambient.wav` | 预生成的轻量氛围循环音乐 |

### 3.2 生命周期

- `main.cpp` 在 `InitWindow` 之后、`render_init` 之前调用 `audio_init()`；在退出主循环后、`CloseWindow()` 之前调用 `audio_shutdown()`。
- `audio_init()` 依次执行：读取设置文件 → 初始化 raylib 音频设备 → 加载 SFX 与 BGM → 应用总线音量 → 启动低音量循环音乐（约 500ms 淡入）。
- 任意阶段失败不抛错、不弹窗：`audio_available` 置为 0，后续所有播放与控制接口按无操作处理；单个资源加载失败时仅该资源不可用，其余声音正常工作。
- 主循环每帧在 `input_handle(&state)` 之后调用 `audio_update(dt)`，推进背景音乐流、淡入淡出、避让恢复与节流计时；渲染阶段只读取音频状态（如音量提示条），不得产生播放副作用。
- 不新增 `<windows.h>` 依赖；路径统一通过 `GetApplicationDirectory()` 拼接可执行文件旁的 `audio/` 目录，不依赖当前工作目录。

### 3.3 对外接口约定

接口以语义事件为单位，调用方不直接接触 raylib `Sound`/`Music`：

```c
typedef enum {
    SOUND_UI_MOVE = 0,
    SOUND_UI_CONFIRM,
    SOUND_UI_BACK,
    SOUND_UI_DENY,
    SOUND_LEVEL_START,
    SOUND_MENU_TOGGLE,
    SOUND_STEP_1,
    SOUND_STEP_2,
    SOUND_WALL_BUMP,
    SOUND_COIN,
    SOUND_MAGNET_PULL,
    SOUND_BACKPACK_OPEN,
    SOUND_BACKPACK_CLOSE,
    SOUND_ITEM_PICKUP,
    SOUND_ITEM_DROP,
    SOUND_MAGNET_USE,
    SOUND_LAMP_USE,
    SOUND_PORTAL_CHARGE,
    SOUND_PORTAL_ENTER,
    SOUND_PORTAL_ARRIVE,
    SOUND_PORTAL_CANCEL,
    SOUND_TRANSITION,
    SOUND_KEY_PICKUP,
    SOUND_DOOR_UNLOCK,
    SOUND_DOOR_BUMP,
    SOUND_BOULDER_PUSH,
    SOUND_BOULDER_BREAK,
    SOUND_FAIL_THORN,
    SOUND_FAIL_STEP_LIMIT,
    SOUND_CLEAR,
    SOUND_RESTART,
    SOUND_ERROR,
    SOUND_COUNT
} SoundId;
```

- `void audio_init(void);`
- `void audio_shutdown(void);`
- `void audio_update(float dt_seconds);`
- `void audio_play(SoundId id);`：按事件节流规则播放一次；连续同类事件在节流窗口内忽略。
- `void audio_play_coin_burst(int count);`：吸铁石连收金币时立即播放首枚，并按间隔补播后续最多 6 枚。
- `void audio_set_duck(float factor, int hold_ms);`：背景音乐临时避让（factor 如 0.35），保持后平滑恢复；重复调用覆盖当前目标。
- `void audio_set_menu_open(int open);`：局内菜单打开时音乐降至 50%，关闭后恢复。
- `void audio_toggle_mute(void);`：切换全局静音；不改变当前音量档位。
- `int audio_volume_step(int delta);`、`int audio_volume_set(int index);`：音量步进用于快捷键，直接设档用于局内菜单音量条点击，均返回是否实际改变档位。
- 只读查询：`audio_is_ready`、`audio_is_muted`、`audio_volume_index`、`audio_volume_percent`、`audio_toast_active` 与 `audio_toast_text`。
- 所有音量、静音与提示状态集中在音频模块；渲染只负责把提示条画到统一界面层。

## 4. 音效与音乐资产规范

### 4.1 格式与母带约定

- 全部资产为 **WAV，PCM 16-bit，单声道，44100 Hz**；不依赖 Vorbis/MP3 解码。
- 文件名使用小写蛇形命名，与 `SoundId` 一一对应。
- SFX：时长 50~900ms；峰值归一化到约 -3 dBFS（线性幅度 ≤ 0.70）；首尾加 3~5ms 淡入淡出，避免爆音与直流偏移。
- BGM：时长 16~24 秒无缝循环；峰值 ≤ -12 dBFS（线性幅度 ≤ 0.25）；首尾相位与包络连续，循环点不得出现可闻突变或静音缺口。
- 不使用外部采样、音源、字体或第三方授权素材；全部波形由 `tools/audio_gen.py` 在仓库内确定性合成，随机种子固定，重复运行产出相同文件。
- `tools/audio_gen.py` 只使用标准库（如 `math`、`wave`、`struct`、`random`、`array`）；生成结果直接写入 `resources/audio/`。构建与运行不要求安装 Python。

### 4.2 资源目录与构建同步

```text
resources/audio/
  sfx/
    sfx_ui_move.wav
    sfx_ui_confirm.wav
    ...
  bgm/
    bgm_ambient.wav
```

- `CMakeLists.txt` 新增 `SyncAudio` 目标，仿照 `SyncMaps` / `SyncFonts` 每次构建把 `resources/audio` 同步到 `$<TARGET_FILE_DIR:Pathfinder>/audio`，并依赖 `Pathfinder`。
- `src/audio.cpp` 从可执行文件旁 `audio/sfx/` 与 `audio/bgm/` 加载资源；不读取源码目录或当前工作目录。
- 仓库提交预生成的 WAV 文件；构建过程不运行 Python 脚本。

### 4.3 总线与响度

- 全局 5 档音量映射：`{0.20, 0.40, 0.60, 0.80, 1.00}`，默认第 4 档（索引 3，80%）。
- 全局静音为独立布尔开关；静音时有效总线增益为 0，取消静音后恢复当前档位。
- 固定总线增益：音效总线 `0.85`，音乐总线 `1.15`（初版 `0.45` 偏小，先提高到 `0.85`，再进一步提高以提升背景音乐可听度）；最终播放音量 = 母带归一化后的文件 × 单事件基础增益 × 对应总线增益 × 全局档位增益（静音时为 0）。
- 背景音乐播放期间保持低音量；失败动画开始与通关瞬间通过 `audio_set_duck(0.35, 1200)` 短暂避让，之后平滑恢复至原音乐音量。打开局内菜单时音乐降至 50%，关闭后恢复；不暂停或重启音乐流。
- 不使用逐帧动态限幅或复杂混响；单事件基础增益与节流已保证叠加不刺耳。

### 4.4 单事件基础增益与节流

| SoundId | 文件 | 基础增益 | 最小触发间隔 | 说明 |
| ---- | ---- | ---- | ---- | ---- |
| `SOUND_UI_MOVE` | `sfx_ui_move.wav` | 0.50 | 40ms | 界面选中项变化 |
| `SOUND_UI_CONFIRM` | `sfx_ui_confirm.wav` | 0.65 | 60ms | 确认/进入/接受操作 |
| `SOUND_UI_BACK` | `sfx_ui_back.wav` | 0.55 | 60ms | 返回/取消/关闭 |
| `SOUND_UI_DENY` | `sfx_ui_deny.wav` | 0.50 | 200ms | 无效操作、未解锁关卡、背包不可执行操作 |
| `SOUND_LEVEL_START` | `sfx_level_start.wav` | 0.60 | 150ms | 新进入关卡或从选关/结算确认进入 |
| `SOUND_MENU_TOGGLE` | `sfx_menu_toggle.wav` | 0.50 | 100ms | 打开或关闭局内菜单 |
| `SOUND_STEP_1` / `SOUND_STEP_2` | `sfx_step_1.wav` / `sfx_step_2.wav` | 0.32 | 70ms | 有效移动交替播放，避免机械重复 |
| `SOUND_WALL_BUMP` | `sfx_wall_bump.wav` | 0.32 | 180ms | 撞墙、撞边界、推动石墩失败等不可通行反馈；无钥撞门改用 `SOUND_DOOR_BUMP` |
| `SOUND_COIN` | `sfx_coin.wav` | 0.58 | 35ms | 单枚金币入账；吸铁石连收时按最小间隔限频 |
| `SOUND_MAGNET_PULL` | `sfx_magnet_pull.wav` | 0.52 | 250ms | 吸铁石吸附启动 |
| `SOUND_BACKPACK_OPEN` | `sfx_backpack_open.wav` | 0.45 | 120ms | 展开圆环背包 |
| `SOUND_BACKPACK_CLOSE` | `sfx_backpack_close.wav` | 0.42 | 120ms | 收起圆环背包 |
| `SOUND_ITEM_PICKUP` | `sfx_item_pickup.wav` | 0.58 | 120ms | 道具拾取入背包 |
| `SOUND_ITEM_DROP` | `sfx_item_drop.wav` | 0.50 | 120ms | 道具丢弃 |
| `SOUND_MAGNET_USE` | `sfx_magnet_use.wav` | 0.58 | 250ms | 使用吸铁石 |
| `SOUND_LAMP_USE` | `sfx_lamp_use.wav` | 0.58 | 300ms | 使用雾灯并开始清雾 |
| `SOUND_PORTAL_CHARGE` | `sfx_portal_charge.wav` | 0.58 | 250ms | 确认传送落点并放置传送门 |
| `SOUND_PORTAL_ENTER` | `sfx_portal_enter.wav` | 0.55 | 300ms | 传送门过场开始、角色下沉 |
| `SOUND_PORTAL_ARRIVE` | `sfx_portal_arrive.wav` | 0.55 | 300ms | 传送落点抵达、角色升起 |
| `SOUND_PORTAL_CANCEL` | `sfx_portal_cancel.wav` | 0.42 | 120ms | 取消传送门选点 |
| `SOUND_TRANSITION` | `sfx_transition.wav` | 0.42 | 500ms | 黑白同心圆过渡开始 |
| `SOUND_KEY_PICKUP` | `sfx_key_pickup.wav` | 0.72 | 120ms | 拾取遗迹石钥 |
| `SOUND_DOOR_UNLOCK` | `sfx_door_unlock.wav` | 0.72 | 150ms | 持钥开门，匹配 380ms 开门动画 |
| `SOUND_DOOR_BUMP` | `sfx_door_bump.wav` | 0.52 | 250ms | 无钥撞门，匹配 420ms 抖动红闪反馈 |
| `SOUND_BOULDER_PUSH` | `sfx_boulder_push.wav` | 0.56 | 120ms | 推动石墩，匹配 160ms 推动动画 |
| `SOUND_BOULDER_BREAK` | `sfx_boulder_break.wav` | 0.70 | 150ms | 石墩压毁荆棘，匹配约 200ms 碎屑动画 |
| `SOUND_FAIL_THORN` | `sfx_fail_thorn.wav` | 0.80 | — | 踩中荆棘触发失败 |
| `SOUND_FAIL_STEP_LIMIT` | `sfx_fail_step_limit.wav` | 0.74 | — | 步数上限触发失败，配合藤蔓吞噬动画 |
| `SOUND_CLEAR` | `sfx_clear.wav` | 0.78 | — | 抵达终点通关短旋律 |
| `SOUND_RESTART` | `sfx_restart.wav` | 0.52 | 150ms | 游玩中快速重开、失败动画中按 R 重开 |
| `SOUND_ERROR` | `sfx_error.wav` | 0.62 | — | 关卡清单或地图加载错误终态 |

- 背景音乐不参与 SFX 节流表，单独由音乐总线控制。
- 若两个事件同帧竞争导致听感拥挤（例如通关与最后金币），通关/失败类强调音优先且不受普通 SFX 节流遮挡；其余事件按各自节流自然合并。

## 5. 事件触发时机

所有音效由 `input.cpp` 中已确认的状态变更触发；只在实际结果发生的那一刻调用一次，禁止在渲染循环中每帧调用。

### 5.1 界面与全局

| 事件 | 触发时机 |
| ---- | ---- |
| 界面选中移动 | 开屏、选关、局内菜单（含“音量”“静音”两行）、结算/失败结算的选中项发生变化；鼠标悬停导致选中项改变时同样触发 |
| 确认 | 成功执行确认：开始游戏、选中已解锁关卡进入、菜单确认、结算/失败框确认、跳过失败动画等 |
| 返回/取消 | Esc 关闭菜单/返回选关、取消传送选点、右键取消等；若动作同时触发别的语义音，只取主语义一种，避免叠播 |
| 无效操作 | 点击/确认未解锁关卡、背包满拾取失败、背包不可丢弃、非空地尝试丢弃等被拒绝操作 |
| 关卡开始 | 从选关进入关卡、从结算框进入下一关或重新进入时；快速重开改用 `SOUND_RESTART`，不叠播 |
| 局内菜单开关 | 打开或关闭局内菜单时 |
| 菜单内音量调整 | 局内菜单音量行档位实际变化时播放 `SOUND_UI_MOVE`（即时试听反馈）；档位未变化（已达最低/最高档或点击当前档位）时播放 `SOUND_UI_DENY` |
| 菜单内静音切换 | 局内菜单静音行切换静音状态时播放 `SOUND_UI_CONFIRM` |
| 错误终态 | 进入关卡时地图加载失败、切入 `PHASE_FATAL` 展示地图错误页时播放 `SOUND_ERROR`；启动时关卡清单缺失或格式错误直接展示错误页，不播放音效 |
| 音量提示 | 见第 6 节，不属于声音事件，由音频模块驱动并绘制提示条 |

### 5.2 探索与收集

| 事件 | 触发时机 |
| ---- | ---- |
| 脚步 | 每次有效移动开始时在 `sfx_step_1` / `sfx_step_2` 间交替；推动石墩、开门、传送落点抵达等已有机关注释或专属音效时，不额外叠播脚步 |
| 撞墙/不可通行 | 目标为墙体/越界且未产生状态变化时；推动石墩失败沿用此反馈 |
| 金币 | 金币从地图移除并计入已收集数量时；吸铁石联动连收由 `SOUND_COIN` 节流合并为快速点列，同时启动时播一次 `SOUND_MAGNET_PULL` |
| 背包展开/收起 | 长按 `Tab` 打开与松开关闭生效时 |
| 道具拾取/丢弃 | 道具成功进入背包或从背包放置/丢弃生效时 |
| 吸铁石使用 | 从背包使用吸铁石并开始吸附效果时 |
| 雾灯使用 | 从背包使用雾灯并启动清雾过渡时 |
| 传送门选点确认/取消 | 左键确认落点成功放置时；右键/Esc 取消选点时 |
| 传送门进入/抵达 | 传送过场开始角色下沉时播 `SOUND_PORTAL_ENTER`；落点升至地面时播 `SOUND_PORTAL_ARRIVE` |
| 黑白过渡 | 进入或退出黑白去色过渡开始时；同一次过渡收放只播一次，不连续触发 |

### 5.3 遗迹机关

| 事件 | 触发时机 |
| ---- | ---- |
| 石钥拾取 | 主角到达石钥格并完成自动拾取时 |
| 石门开启 | 持钥走入符文石门、消耗石钥并启动 380ms 开门动画时 |
| 无钥撞门 | 无石钥尝试走入符文石门、触发“需要拾取石钥才能开锁”提示与抖动红闪时 |
| 石墩推动 | 石墩被成功推入空地、启动 160ms 推动动画时 |
| 石墩压毁荆棘 | 石墩被推入荆棘、两者消失并启动碎屑动画时；只播放此强调音，不叠播普通推墩声 |
| 荆棘失败 | 主角到达荆棘格、切入 `PHASE_FAILING` 时播 `SOUND_FAIL_THORN`，随后不额外播普通失败音 |
| 步数上限失败 | 有效移动因达到上限触发失败时播 `SOUND_FAIL_STEP_LIMIT`；播完一次后不因动画帧重复触发 |

### 5.4 失败、通关与重开

| 事件 | 触发时机 |
| ---- | ---- |
| 失败避让 | 进入 `PHASE_FAILING` 时调用 `audio_set_duck(0.35, 1200)`，背景音乐短暂避让后恢复 |
| 通关 | 抵达终点、切入通关结算时播放 `SOUND_CLEAR`，并调用 `audio_set_duck(0.35, 1200)` |
| 快速重开 | 游玩中按 `R` 重开成功、失败动画中按 `R` 立即重开、失败结算框选择重开时；重开不会重复播放关卡开始音 |
| 关卡重新进入 | 从结算框/失败框返回选关或进入下一关时先播放对应 UI 确认/开始音，不叠加播放 `SOUND_CLEAR` |

## 6. 音量控制与偏好保存

### 6.1 局内菜单入口（主要入口）

- 现有五项局内菜单扩展为七项，竖排顺序为：`继续游戏`、`音量`、`静音`、`重新开始本关`、`返回关卡选择`、`返回主菜单`、`退出游戏`；默认选中仍为 `继续游戏`。`PAUSE_COUNT` 由 5 增至 7，菜单面板高度与行距按 7 行重新居中排布，保持 340 像素宽、像素风按钮样式与硬阴影，并在 1280×720 逻辑视口内完整显示且不遮挡标题或超出面板。
- `W`/`S` 与上下方向键在 7 行间移动，鼠标悬停即选中；`Enter`、鼠标点击在按钮行按下并在同一行抬起触发，沿用现有局内菜单交互习惯。`Esc` 仍关闭菜单并继续游戏；`A`/`D` 与左右方向键在非音量行不触发动作，保持现有行为。
- **音量行**：
  - 左侧显示标签 `音量`，右侧绘制 5 段像素音量条（分别对应 20%、40%、60%、80%、100%）与当前百分比文本（如 `80%`）；选中高亮沿用现有按钮选中样式。
  - 选中该行时，`A`/左方向键降低一档，`D`/右方向键升高一档；最低档不能再降、最高档不能再升，不做循环。到达边界时保持原档位并播放 `SOUND_UI_DENY`。
  - 鼠标点击 5 段音量条的任一格直接设为该格对应档位（按下并在同一格抬起生效）；点击音量行其他区域仅选中该行，不改变档位。
  - 档位实际变化立即作用于音效与背景音乐，行内音量条与百分比同步刷新，播放一次 `SOUND_UI_MOVE` 作为即时试听反馈（音乐此时处于菜单 50% 状态，仍可听出变化），同时显示第 6.3 节顶部提示条并写回设置文件。
  - 在音量行按 `Enter` 不执行退出/继续等动作，仅保持选中。
- **静音行**：
  - 左侧显示标签 `静音`，右侧显示当前状态 `关闭`（未静音）或 `开启`（已静音）；选中高亮同上。
  - 选中该行后按 `Enter`，或用鼠标在该行内按下并在同一行抬起，切换静音状态并播放 `SOUND_UI_CONFIRM`；该行状态文本、顶部提示条与设置文件同步更新。
  - 静音状态下仍可调整音量档位，音量行继续显示并修改“取消静音后生效”的档位；静音行状态保持 `开启`。
- 其余五个动作项行为、快捷键与暂停逻辑保持不变；打开局内菜单时背景音乐仍按第 7 节降至 50%，关闭后恢复。

### 6.2 全局快捷键（辅助入口）

- `M`：切换全局静音；不改变当前音量档位，仅切换 `muted`，效果与菜单静音行一致。
- `-`（主键盘减号）：音量降低一档；已为最低档时保持不变。
- `=`（主键盘等号）：音量升高一档；已为最高档时保持不变。
- 仅在窗口为前台时生效，走现有按键边沿接口，不响应长按自动连发；在开屏、选关、游戏进行中、局内菜单、结算框、失败动画与失败结算框中均可用，不被弹窗或动画输入锁定屏蔽。
- 局内菜单打开时快捷键仍可用，并即时刷新菜单中音量条、百分比与静音状态文本；音量已在边界时按 `-`/`=` 不改变档位、不循环，仍给出提示。
- 这些按键不新增玩法动作、不影响移动与现有快捷键；实现时需同步写入 `README.md` 操作说明表，并确认不与现有按键冲突（`M` 未被现有操作占用，`-`/`=` 与菜单 `W`/`S`/`A`/`D` 独立）。

### 6.3 屏幕提示条

- 每次静音切换或音量调整尝试（包括菜单内操作、全局快捷键及已达边界的操作），在屏幕顶部居中显示一条短提示，持续 1.2 秒（按真实时间计时，不受暂停补偿影响）。
- 文案：
  - 静音切换：`已静音` / `取消静音`；
  - 音量调整：`音量 20%`、`音量 40%`、`音量 60%`、`音量 80%`、`音量 100%`；若当前处于静音状态，追加 `（静音中）`，提示调整的是静音恢复后的档位。
- 局内菜单内调整时，行内音量条/静音文字即时更新，顶部提示条仍按同一文案显示，保证菜单与快捷键反馈一致。
- 提示条沿用统一提示框配色（A 雾蓝灰）与现有中文字体绘制方式；新增汉字需补充到 `include/font_charset.h` 并确认 Fusion Pixel 字体覆盖。
- 提示条不拦截任何输入，优先级低于现有核心错误页与模态弹窗；在局内菜单、失败动画期间仍显示，避免玩家误以为按键或点击无效。

### 6.4 设置文件

- 路径为可执行文件旁 `settings.txt`（通过 `GetApplicationDirectory()` 拼接），运行期生成，不纳入版本控制。
- 固定键值行格式，UTF-8 纯文本：

```text
volume=3
muted=0
```

- `volume` 为 0~4 的音量档位索引，越界值夹紧到合法范围；`muted` 为 0 或 1；缺失、未知字段、空行、BOM、空白与损坏内容宽松忽略，使用默认值（`volume=3`、`muted=0`）继续启动。
- 每次用户通过局内菜单或全局快捷键改变音量/静音后立即写回完整文件；写入失败静默忽略，不影响本次会话内已生效的音量状态。
- 不读写 `save.txt`，不改动其四列格式与读取兼容逻辑；首次没有 `settings.txt` 时不主动创建文件，直到用户首次调整音量或静音。

## 7. 背景音乐

- 仅一条轻量氛围循环曲目 `resources/audio/bgm/bgm_ambient.wav`，在开屏、选关与全部关卡中统一使用，不按界面或地图类型切换曲目。
- 曲风为缓慢、稀疏的像素遗迹氛围：低音量持续 pad 与偶发柔和脉冲/钟琴点缀，无强节奏鼓点，不抢占音效反馈。
- `audio_init()` 成功后以约 500ms 淡入开始循环；主循环期间由 `audio_update()` 持续推进音乐流。
- 跨界面与跨关卡不重启、不中断；`audio_shutdown()` 平滑停止并释放资源。
- 局内菜单打开时降至音乐目标音量的 50%，关闭后平滑恢复；失败动画与通关瞬间通过避让接口临时降至 35%，保持约 1.2 秒后平滑恢复。
- 全局静音对音乐与音效同时生效；取消静音后恢复当前档位与避让状态。

## 8. 资源清单

全部文件位于 `resources/audio/`，由 `tools/audio_gen.py` 生成：

| 目录 | 文件 | 时长参考 |
| ---- | ---- | ---- |
| `sfx/` | `sfx_ui_move.wav`、`sfx_ui_confirm.wav`、`sfx_ui_back.wav`、`sfx_ui_deny.wav`、`sfx_level_start.wav`、`sfx_menu_toggle.wav` | 50~180ms |
| `sfx/` | `sfx_step_1.wav`、`sfx_step_2.wav`、`sfx_wall_bump.wav`、`sfx_coin.wav`、`sfx_magnet_pull.wav` | 50~200ms |
| `sfx/` | `sfx_backpack_open.wav`、`sfx_backpack_close.wav`、`sfx_item_pickup.wav`、`sfx_item_drop.wav`、`sfx_magnet_use.wav`、`sfx_lamp_use.wav` | 100~400ms |
| `sfx/` | `sfx_portal_charge.wav`、`sfx_portal_enter.wav`、`sfx_portal_arrive.wav`、`sfx_portal_cancel.wav`、`sfx_transition.wav` | 100~500ms |
| `sfx/` | `sfx_key_pickup.wav`、`sfx_door_unlock.wav`、`sfx_door_bump.wav`、`sfx_boulder_push.wav`、`sfx_boulder_break.wav` | 150~450ms |
| `sfx/` | `sfx_fail_thorn.wav`、`sfx_fail_step_limit.wav`、`sfx_clear.wav`、`sfx_restart.wav`、`sfx_error.wav` | 150~900ms |
| `bgm/` | `bgm_ambient.wav` | 16~24s 无缝循环 |

文件名与第 4.4 节事件表一一对应；不得额外引入未在事件表登记的音频文件或依赖。

## 9. 实施步骤

1. **资源脚本与资产生成**：编写 `tools/audio_gen.py`，定义各音效的波形、包络、噪声与时长；先生成一小批代表性样板（如 `sfx_step_1`、`sfx_coin`、`sfx_key_pickup`、`sfx_clear` 与 `bgm_ambient` 片段）检查时长、峰值与听感方向，再铺开全部资产。
2. **音频模块**：新增 `include/audio.h`、`src/audio.cpp`，实现设备初始化/释放、资源加载与缺失降级、SFX 播放与节流、音乐流更新、避让、音量/静音、`settings.txt` 读写及提示条状态。
3. **构建与同步**：在 `CMakeLists.txt` 加入 `SyncAudio` 目标；确认 `resources/audio/` 同步到 `build/audio/`，并保持 `CMAKE_CXX_STANDARD 11` 与既有链接库不变。
4. **主循环接入**：`src/main.cpp` 在 `InitWindow` 后调用 `audio_init`、`audio_update`、`audio_shutdown`。
5. **事件接入**：按第 5 节在 `src/input.cpp` 对应状态变更处触发 `audio_play`；检查所有分支（撞墙、快速重开、失败跳过、框体确认等）不重复、不遗漏。
6. **局内菜单与提示条 UI**：扩展局内菜单为 7 行（新增“音量”与“静音”两行），在 `include/game.h` 调整 `PAUSE_COUNT`，在 `src/input.cpp` 处理上下选择、左右调音量、确认切换静音与鼠标点击音量条/静音行，在 `src/render.cpp` 绘制 5 段音量条、百分比与静音状态；同时绘制音量/静音顶部提示条，补充 `include/font_charset.h` 的新汉字并确认 Fusion Pixel 字体覆盖。
7. **文档与验收**：完成后同步 `dev-details/project_description.md`（局内菜单项、音量/静音交互与音频系统）、`README.md`（操作表增加局内菜单音量/静音行与 `M`/`-`/`=`，说明 `settings.txt` 与静音/音量）、`AGENTS.md`（资源同步与音频约束），并将本规格按惯例移入 `dev-details/archive/audio-system-spec.md` 并更新状态行。

## 10. 验收标准

### 10.1 功能与资源

- 32 个音效与 1 条循环音乐全部存在，均为单声道 44100 Hz 16-bit PCM WAV；SFX 峰值不超过 -3 dBFS，BGM 峰值不超过 -12 dBFS，首尾无爆音，BGM 循环点无可闻突变。
- `tools/audio_gen.py` 仅用标准库可在干净环境复现同样资源；构建与运行不依赖 Python。
- `cmake --build build` 通过，`build/audio/` 已存在完整 `sfx/` 与 `bgm/`，`build/maps/`、`build/fonts/` 不受影响。
- 现有 30 关、机关、道具、迷雾、存档与步数规则回归不变；`save.txt` 格式保持四列不变。

### 10.2 行为与体验

- 所有登记事件在对应操作发生时触发一次且仅一次；快速移动、吸铁石连收金币、反复撞墙/撞门按节流合并，不出现无限叠音或卡顿。
- 进入关卡、快速重开、失败动画、跳过动画、失败框、通关结算、传送过场与黑白过渡的音效切换符合事件表，无叠播冲突。
- 无音频设备、删除 `audio/` 目录或单个 WAV 损坏时游戏仍可正常启动、游玩与存档，无报错崩溃。
- 局内菜单按 7 行完整显示且无重叠/裁切；`A`/左方向键与 `D`/右方向键在音量行每次调整一档且到边界不循环，鼠标点击 5 段音量条可直接设档，静音行按 `Enter` 或点击可切换状态，行内百分比/音量条/状态文本与提示条同步更新。
- `M` 切换静音与 `-`/`=` 调整 5 档音量在所有界面、局内菜单与失败动画/结算期间生效，并同步刷新局内菜单显示；提示条显示正确、1.2 秒后消失，文字字形完整。
- 音量与静音偏好无论通过局内菜单还是快捷键修改，都写入可执行文件旁 `settings.txt`，重启游戏后恢复；文件缺失、损坏或字段越界时回退默认值且可继续正常运行。
- 背景音乐跨界面持续循环，局内菜单降低至 50%，失败/通关短暂避让至 35% 后恢复，静音时完全静音。

### 10.3 文档

- 实现完成后更新 `project_description.md`（音频系统、局内菜单新增项、快捷键、设置文件、资源结构）、`README.md`（操作说明含局内菜单音量/静音行与快捷键、设置保存、构建同步）与 `AGENTS.md`（音频资源同步与约束），本规格归档并标注已实现状态。
