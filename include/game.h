#ifndef GAME_H
#define GAME_H

#include <raylib.h>
#include "platform.h"
#include <math.h>

/* 地图尺寸上下限、格子与窗口像素尺寸：每关地图的行列数由地图文件决定 */
#define MAP_MIN_COLS 5
#define MAP_MIN_ROWS 5
#define MAP_MAX_COLS 64
#define MAP_MAX_ROWS 64
#define CELL_SIZE    100
#define WIN_W        1280
#define WIN_H        720

/* 单格移动过渡：角色滑动时长、镜头缓动时间常数与最大滞后距离 */
#define MOVE_ANIM_MS      160
#define CAM_FOLLOW_TAU_MS 90.0
#define CAM_MAX_LAG       72.0

/* 进关开场动画：左右石门合拢、闭合停留与向两侧展开时长 */
#define INTRO_CLOSE_MS 350
#define INTRO_HOLD_MS  300
#define INTRO_OPEN_MS  550
#define INTRO_TOTAL_MS (INTRO_CLOSE_MS + INTRO_HOLD_MS + INTRO_OPEN_MS)

/* 吸铁石吸附金币：同时飞向主角的飞行金币数量上限 */
#define MAGNET_FLY_MAX 64

/* 迷雾地图与雾灯：玩家可见半径、雾灯照明半径与清雾过渡时间轴 */
#define FOG_VIEW_RADIUS 225
#define FOG_LAMP_RADIUS 100
#define FOG_LAMP_FEATHER 40.0
#define FOG_CLEAR_OPEN_MS 250
#define FOG_CLEAR_HOLD_MS 6000
#define FOG_CLEAR_REFRESH_HOLD_MS 8000
#define FOG_CLEAR_CLOSE_MS 1750
#define FOG_CLEAR_MAX_RADIUS 800.0

/* 黑白同心圆过渡：圆心为屏幕中心（角色最中心），从中心扩散到覆盖窗口四角，收起时收缩回中心 */
#define GRAY_RING_RADIUS 0.0
#define GRAY_MAX_RADIUS  735.0
#define GRAY_OPEN_MS     750
#define GRAY_CLOSE_MS    500

/* 圆环背包展开与收回动画：整体从屏幕中心放大 / 缩回 */
#define RING_OPEN_MS  280
#define RING_CLOSE_MS 220

/* 传送门过场动画：双门展开 -> 角色下沉 -> 镜头移至终点并升起 -> 双门消失 */
#define PORTAL_OPEN_MS   220
#define PORTAL_SINK_MS   240
#define PORTAL_RISE_MS   240
#define PORTAL_CLOSE_MS  200
#define PORTAL_SINK_DIST 112.0
#define PORTAL_GROUND_RX 52.0
#define PORTAL_GROUND_RY 24.0
#define PORTAL_GROUND_Y_OFFSET 26

/* 超出步数上限后的藤蔓吞噬失败动画时长 */
#define FAIL_ANIM_MS 1500

/* 石钥开启符文石门的视觉动画时长 */
#define DOOR_UNLOCK_MS 380

/* 无石钥撞门时符文石门抖动/红闪反馈时长 */
#define DOOR_BUMP_MS 420

/* 地图文件中的网格字符 */
#define TILE_EMPTY  '0'
#define TILE_WALL   '1'
#define TILE_START  'S'
#define TILE_END    'E'
#define TILE_COIN   'C'
#define TILE_PORTAL 'T'
#define TILE_MAGNET 'M'
#define TILE_LAMP   'L'
#define TILE_BOULDER 'B'
#define TILE_THORN   'X'
#define TILE_KEY     'K'
#define TILE_DOOR    'D'

/* 机关数量上限：石墩、石钥、符文石门各不超过 8 个，荆棘不限 */
#define MECH_MAX_BOULDERS 8
#define MECH_MAX_KEYS     8
#define MECH_MAX_DOORS    8

/* 道具类型与背包槽位 */
#define BACKPACK_SLOTS 6
#define ITEM_NONE      0
#define ITEM_PORTAL    1
#define ITEM_MAGNET    2
#define ITEM_LAMP      3

/* 关卡清单上限与关卡选择网格布局：4 列 × 2 行可见，超出后垂直滚动 */
#define LEVEL_MAX          256
#define LEVEL_CARD_COLS    4
#define LEVEL_VISIBLE_ROWS 2

/* 地图加载结果 */
typedef enum {
	MAP_OK = 0,
	MAP_ERR_MISSING,
	MAP_ERR_FORMAT
} MapStatus;

/* 地图玩法类型：后续新增类型时在此扩展，并同步 levels.txt 类型字段解析与渲染分支 */
typedef enum {
	MAP_TYPE_NORMAL = 0,
	MAP_TYPE_FOG
} MapType;

/* 应用界面 */
typedef enum {
	SCREEN_SPLASH = 0,
	SCREEN_LEVEL_SELECT,
	SCREEN_GAME
} AppScreen;

/* 关卡清单加载结果 */
typedef enum {
	LEVEL_LIST_OK = 0,
	LEVEL_LIST_ERR_MISSING,
	LEVEL_LIST_ERR_FORMAT
} LevelListStatus;

/* 关卡信息：清单解析结果与本地进度合并后的数据 */
typedef struct {
	int id;
	char name[64];
	char map_path[128];
	MapType map_type;
	int step_limit;
	int target_steps;
	int unlocked;
	int cleared;
	int best_steps;
	int best_coins;
	int best_stars;
} LevelInfo;

/* 单局星级：通关 1 星，金币全收 +1 星，金币全收且步数不超过目标步数再 +1 星 */
static int level_stars_for(int steps, int coins, int total_coins, int target_steps)
{
	int stars = 1;

	if (coins >= total_coins)
		stars++;
	if (coins >= total_coins && steps <= target_steps)
		stars++;
	return stars;
}

/* 按通关记录刷新解锁状态：第 1 关始终解锁，其余关卡需上一关已通关 */
static void levels_refresh_unlocks(LevelInfo *levels, int count)
{
	int i;

	for (i = 0; i < count; i++)
		levels[i].unlocked = (i == 0) || (levels[i - 1].cleared != 0);
}

/* 地图数据，行列均从 0 开始，仅内部使用；cols/rows 为当前关卡实际尺寸 */
typedef struct {
	int cols;
	int rows;
	char tiles[MAP_MAX_ROWS][MAP_MAX_COLS];
	char original[MAP_MAX_ROWS][MAP_MAX_COLS];
	int start_col;
	int start_row;
	int end_col;
	int end_row;
	int coin_total;
	int key_total;
} MapData;

/* 地图是否包含遗迹石钥或符文石门：决定 HUD 是否显示石钥气泡 */
static int map_has_key_door(const MapData *map)
{
	int c, r;

	for (r = 0; r < map->rows; r++)
		for (c = 0; c < map->cols; c++) {
			char ch = map->original[r][c];

			if (ch == TILE_KEY || ch == TILE_DOOR)
				return 1;
		}
	return 0;
}

static int map_pixel_w(const MapData *map)
{
	return map->cols * CELL_SIZE;
}

static int map_pixel_h(const MapData *map)
{
	return map->rows * CELL_SIZE;
}

/* 游戏阶段 */
typedef enum {
	PHASE_PLAYING = 0,
	PHASE_INTRO,
	PHASE_PAUSED,
	PHASE_CLEARED,
	PHASE_FAILING,
	PHASE_FAILED,
	PHASE_FATAL
} GamePhase;

/* 进关开场过渡：合拢阶段保持原屏幕内容，闭合后再切换到新关卡或重置关卡并展开 */
typedef enum {
	INTRO_STAGE_NONE = 0,
	INTRO_STAGE_CLOSING,
	INTRO_STAGE_REVEAL
} IntroStage;

#define INTRO_PENDING_NONE        0
#define INTRO_PENDING_ENTER_LEVEL 1
#define INTRO_PENDING_RESET       2

/* 失败原因：决定失败结算框的原因说明文案 */
typedef enum {
	FAIL_REASON_STEP_LIMIT = 0,
	FAIL_REASON_THORN
} FailReason;

/* 结算框选项：2x2 排布 */
#define CHOICE_NEXT         0
#define CHOICE_RESTART      1
#define CHOICE_LEVEL_SELECT 2
#define CHOICE_EXIT         3
#define CHOICE_COUNT        4

/* 失败结算框选项 */
#define FAIL_CHOICE_RESTART      0
#define FAIL_CHOICE_LEVEL_SELECT 1
#define FAIL_CHOICE_EXIT         2
#define FAIL_CHOICE_COUNT        3

/* 局内菜单选项：新增“音量”与“静音”两行设置项 */
#define PAUSE_RESUME       0
#define PAUSE_VOLUME       1
#define PAUSE_MUTE         2
#define PAUSE_RESTART      3
#define PAUSE_LEVEL_SELECT 4
#define PAUSE_SPLASH       5
#define PAUSE_EXIT         6
#define PAUSE_COUNT        7

/* 开屏界面按钮 */
#define SPLASH_START 0
#define SPLASH_EXIT  1

/* 角色朝向 */
typedef enum {
	FACE_DOWN = 0,
	FACE_UP,
	FACE_LEFT,
	FACE_RIGHT
} Facing;

/* 背景黑白过渡状态 */
typedef enum {
	GRAY_TRANS_NONE = 0,
	GRAY_TRANS_OPENING,
	GRAY_TRANS_CLOSING
} GrayTransition;

/* 圆环背包展开/收回动画状态 */
typedef enum {
	RING_ANIM_NONE = 0,
	RING_ANIM_OPENING,
	RING_ANIM_CLOSING
} RingAnim;

/* 传送门过场动画阶段 */
typedef enum {
	PORTAL_ANIM_NONE = 0,
	PORTAL_ANIM_OPENING,
	PORTAL_ANIM_SINKING,
	PORTAL_ANIM_RISING,
	PORTAL_ANIM_CLOSING
} PortalAnimPhase;

/* 临时清雾阶段：扩散 -> 全清保持 -> 收缩 */
typedef enum {
	FOG_CLEAR_NONE = 0,
	FOG_CLEAR_OPENING,
	FOG_CLEAR_HOLDING,
	FOG_CLEAR_CLOSING
} FogClearPhase;

/* 全局游戏状态 */
typedef struct {
	AppScreen screen;
	LevelListStatus level_list_status;
	LevelInfo levels[LEVEL_MAX];
	int level_count;
	int current_level;
	int fatal_from_select;
	int splash_choice;
	int select_choice;
	int select_scroll_row;
	int select_scroll_drag;
	int select_scroll_grab;
	int pause_choice;
	unsigned long pause_tick;
	unsigned long visual_clock;
	unsigned long visual_tick;
	int play_menu_hover;
	MapData map;
	MapStatus map_status;
	int player_col;
	int player_row;
	int facing;
	int steps;
	int coins_collected;
	GamePhase phase;
	int intro_stage;
	unsigned long intro_start;
	int intro_pending_action;
	int intro_pending_level;
	MapData intro_pending_map;
	MapStatus intro_pending_map_status;
	int choice;
	int run_stars;
	int fail_reason;
	unsigned long fail_anim_start;
	int keys_held;
	unsigned long push_start;
	int push_active;
	int push_from_col;
	int push_from_row;
	int push_to_col;
	int push_to_row;
	int push_destroyed;
	int door_anim_active;
	unsigned long door_anim_start;
	int door_anim_col;
	int door_anim_row;
	unsigned long door_notice_until;
	int door_bump_active;
	unsigned long door_bump_start;
	int door_bump_col;
	int door_bump_row;
	int quit;
	int backpack[BACKPACK_SLOTS];
	int magnet_uses;
	int selected_slot;
	int backpack_open;
	int portal_targeting;
	int portal_pending_slot;
	int portal_hover_col;
	int portal_hover_row;
	unsigned long notice_until;
	int gray_trans;
	unsigned long gray_trans_start;
	double gray_trans_from;
	int ring_anim;
	unsigned long ring_anim_start;
	double ring_anim_from;
	int portal_anim;
	unsigned long portal_anim_start;
	int portal_src_col;
	int portal_src_row;
	int portal_dst_col;
	int portal_dst_row;
	unsigned long move_anim_start;
	int move_active;
	double move_from_x;
	double move_from_y;
	unsigned long move_start;
	double cam_x;
	double cam_y;
	unsigned long cam_tick;
	int magnet_fly_count;
	int magnet_fly_col[MAGNET_FLY_MAX];
	int magnet_fly_row[MAGNET_FLY_MAX];
	int magnet_fly_dur[MAGNET_FLY_MAX];
	unsigned long magnet_fly_start;
	int fog_clear_phase;
	unsigned long fog_clear_phase_start;
	unsigned long fog_clear_open_ms;
	unsigned long fog_clear_hold_ms;
	double fog_clear_from_radius;
} GameState;

/* 按首次退散的固定速度计算从指定半径扩散到全屏所需时长 */
static unsigned long fog_clear_open_ms_for(double from_radius)
{
	double speed = (FOG_CLEAR_MAX_RADIUS - (double)FOG_VIEW_RADIUS) /
		(double)FOG_CLEAR_OPEN_MS;
	double dist = FOG_CLEAR_MAX_RADIUS - from_radius;
	unsigned long ms;

	if (dist <= 0.0)
		return 0;
	ms = (unsigned long)(dist / speed + 0.5);
	if (ms < 1)
		ms = 1;
	return ms;
}

/* 推进清雾阶段，超过当前阶段时长后进入下一阶段 */
static void fog_clear_advance(GameState *state, unsigned long now)
{
	if (state->fog_clear_phase == FOG_CLEAR_OPENING &&
		now - state->fog_clear_phase_start >= state->fog_clear_open_ms) {
		state->fog_clear_phase_start += state->fog_clear_open_ms;
		state->fog_clear_phase = FOG_CLEAR_HOLDING;
	}
	if (state->fog_clear_phase == FOG_CLEAR_HOLDING &&
		now - state->fog_clear_phase_start >= state->fog_clear_hold_ms) {
		state->fog_clear_phase_start += state->fog_clear_hold_ms;
		state->fog_clear_phase = FOG_CLEAR_CLOSING;
	}
	if (state->fog_clear_phase == FOG_CLEAR_CLOSING &&
		now - state->fog_clear_phase_start >= (unsigned long)FOG_CLEAR_CLOSE_MS) {
		state->fog_clear_phase = FOG_CLEAR_NONE;
		state->fog_clear_phase_start = 0;
	}
}

/* 当前清雾圆半径：不在清雾状态或已结束时返回 -1 */
static double fog_clear_radius_at(const GameState *state, unsigned long now)
{
	unsigned long elapsed;
	double t, eased;

	if (state->fog_clear_phase == FOG_CLEAR_OPENING) {
		elapsed = now - state->fog_clear_phase_start;
		if (state->fog_clear_open_ms == 0 ||
			elapsed >= state->fog_clear_open_ms)
			return FOG_CLEAR_MAX_RADIUS;
		t = (double)elapsed / (double)state->fog_clear_open_ms;
		{
			double u = 1.0 - t;
			eased = 1.0 - u * u * u;
		}
		return state->fog_clear_from_radius +
			eased * (FOG_CLEAR_MAX_RADIUS - state->fog_clear_from_radius);
	}
	if (state->fog_clear_phase == FOG_CLEAR_HOLDING)
		return FOG_CLEAR_MAX_RADIUS;
	if (state->fog_clear_phase == FOG_CLEAR_CLOSING) {
		elapsed = now - state->fog_clear_phase_start;
		if (elapsed >= (unsigned long)FOG_CLEAR_CLOSE_MS)
			return -1.0;
		t = (double)elapsed / (double)FOG_CLEAR_CLOSE_MS;
		eased = t * t * (3.0 - 2.0 * t);
		return FOG_CLEAR_MAX_RADIUS +
			eased * ((double)FOG_VIEW_RADIUS - FOG_CLEAR_MAX_RADIUS);
	}
	return -1.0;
}

/* 暂停时冻结动画时间：使用打开菜单那一刻的时间戳 */
static unsigned long anim_time_now(const GameState *state)
{
	return (state->phase == PHASE_PAUSED) ? state->pause_tick : platform_now_ms();
}

/* 待机与环境动效使用的视觉时钟：仅在局内菜单暂停时冻结，恢复后从冻结相位继续 */
static unsigned long visual_time_now(const GameState *state)
{
	return state->visual_clock;
}

/* 玩家当前渲染位置的世界像素中心：普通移动按缓出曲线从起点滑向目标格 */
static void player_render_center(const GameState *state, unsigned long now,
	double *wx, double *wy)
{
	double to_x = state->player_col * CELL_SIZE + CELL_SIZE / 2.0;
	double to_y = state->player_row * CELL_SIZE + CELL_SIZE / 2.0;

	if (state->move_active && state->move_start != 0) {
		unsigned long elapsed = now >= state->move_start ? now - state->move_start : 0;

		if (elapsed < (unsigned long)MOVE_ANIM_MS) {
			double t = (double)elapsed / (double)MOVE_ANIM_MS;
			double u = 1.0 - t;
			double eased = 1.0 - u * u;

			*wx = state->move_from_x + (to_x - state->move_from_x) * eased;
			*wy = state->move_from_y + (to_y - state->move_from_y) * eased;
			return;
		}
	}
	*wx = to_x;
	*wy = to_y;
}

/* 玩法世界相机：target 为镜头中心世界坐标，offset 为固定逻辑视口中心，zoom=1 保持像素对齐；
   世界坐标经 GetWorldToScreen2D 转换为逻辑屏幕坐标，鼠标逻辑坐标经 GetScreenToWorld2D 反算世界坐标 */
static Camera2D game_world_camera(const GameState *state)
{
	Camera2D cam;

	cam.target = (Vector2){ (float)(int)(state->cam_x + 0.5),
		(float)(int)(state->cam_y + 0.5) };
	cam.offset = (Vector2){ (float)WIN_W * 0.5f, (float)WIN_H * 0.5f };
	cam.rotation = 0.0f;
	cam.zoom = 1.0f;
	return cam;
}

static Vector2 world_to_logical_screen(const GameState *state, double wx, double wy)
{
	return GetWorldToScreen2D((Vector2){ (float)wx, (float)wy }, game_world_camera(state));
}

static Vector2 logical_screen_to_world(const GameState *state, int sx, int sy)
{
	return GetScreenToWorld2D((Vector2){ (float)sx, (float)sy }, game_world_camera(state));
}

/* 当前过渡半径：打开时从起始半径缓出到全屏，收起时从起始半径平滑收缩回角色中心 */
static double gray_transition_radius(const GameState *state)
{
	double from = state->gray_trans_from;
	double to;
	double t;
	double eased;
	unsigned long elapsed;
	int duration;

	if (state->gray_trans == GRAY_TRANS_OPENING) {
		to = GRAY_MAX_RADIUS;
		duration = GRAY_OPEN_MS;
	} else if (state->gray_trans == GRAY_TRANS_CLOSING) {
		to = GRAY_RING_RADIUS;
		duration = GRAY_CLOSE_MS;
	} else {
		return 0.0;
	}

	elapsed = (unsigned long)(platform_now_ms() - state->gray_trans_start);
	t = (double)elapsed / (double)duration;
	if (t < 0.0)
		t = 0.0;
	if (t > 1.0)
		t = 1.0;

	if (state->gray_trans == GRAY_TRANS_OPENING) {
		double u = 1.0 - t;
		eased = 1.0 - u * u * u;
	} else {
		eased = t * t * (3.0 - 2.0 * t);
	}

	return from + eased * (to - from);
}

/* 收起过渡是否仍在进行，用于锁定移动、拾取与圆环交互 */
static int gray_transition_closing(const GameState *state)
{
	return state->gray_trans == GRAY_TRANS_CLOSING &&
		(unsigned long)(platform_now_ms() - state->gray_trans_start) < GRAY_CLOSE_MS;
}

/* 当前圆环动画进度 0..1：展开时缓出放大，收回时平滑缩回；无动画时按背包是否打开取 0 或 1 */
static double ring_anim_progress(const GameState *state)
{
	double from = state->ring_anim_from;
	double to;
	double t;
	double eased;
	unsigned long elapsed;
	int duration;

	if (state->ring_anim == RING_ANIM_OPENING) {
		to = 1.0;
		duration = RING_OPEN_MS;
	} else if (state->ring_anim == RING_ANIM_CLOSING) {
		to = 0.0;
		duration = RING_CLOSE_MS;
	} else {
		return state->backpack_open ? 1.0 : 0.0;
	}

	elapsed = (unsigned long)(platform_now_ms() - state->ring_anim_start);
	t = (double)elapsed / (double)duration;
	if (t < 0.0)
		t = 0.0;
	if (t > 1.0)
		t = 1.0;

	if (state->ring_anim == RING_ANIM_OPENING) {
		double u = 1.0 - t;

		eased = 1.0 - u * u * u;
	} else {
		eased = t * t * (3.0 - 2.0 * t);
	}

	return from + eased * (to - from);
}

/* 圆环收回动画是否仍在进行，用于在背包逻辑关闭后继续绘制收缩过程 */
static int ring_anim_closing_active(const GameState *state)
{
	return state->ring_anim == RING_ANIM_CLOSING &&
		(unsigned long)(platform_now_ms() - state->ring_anim_start) < RING_CLOSE_MS;
}

static int tile_to_item(char ch)
{
	if (ch == TILE_PORTAL)
		return ITEM_PORTAL;
	if (ch == TILE_MAGNET)
		return ITEM_MAGNET;
	if (ch == TILE_LAMP)
		return ITEM_LAMP;
	return ITEM_NONE;
}

static char item_to_tile(int item)
{
	if (item == ITEM_PORTAL)
		return TILE_PORTAL;
	if (item == ITEM_MAGNET)
		return TILE_MAGNET;
	if (item == ITEM_LAMP)
		return TILE_LAMP;
	return TILE_EMPTY;
}

/* 传送门落点：以玩家为中心的 5x5 内、非墙体、地图内，且不能原地传送 */
static int portal_target_valid(const GameState *state, int c, int r)
{
	int dc = c - state->player_col;
	int dr = r - state->player_row;

	if (dc < 0)
		dc = -dc;
	if (dr < 0)
		dr = -dr;

	if (dc > 2 || dr > 2)
		return 0;
	if (c < 0 || c >= state->map.cols || r < 0 || r >= state->map.rows)
		return 0;
	if (state->map.tiles[r][c] == TILE_WALL ||
		state->map.tiles[r][c] == TILE_BOULDER ||
		state->map.tiles[r][c] == TILE_THORN ||
		state->map.tiles[r][c] == TILE_DOOR)
		return 0;
	if (c == state->player_col && r == state->player_row)
		return 0;

	return 1;
}

#endif
