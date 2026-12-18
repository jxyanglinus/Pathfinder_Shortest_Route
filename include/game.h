#ifndef GAME_H
#define GAME_H

/* 地图与窗口尺寸（格数 / 像素） */
#define COLS        16
#define ROWS        16
#define CELL_SIZE   50

#define MAP_PIXEL_W (COLS * CELL_SIZE)
#define MAP_PIXEL_H (ROWS * CELL_SIZE)
#define PANEL_W     400
#define WIN_W       (MAP_PIXEL_W + PANEL_W)
#define WIN_H       MAP_PIXEL_H

/* 地图文件中的网格字符 */
#define TILE_EMPTY  '0'
#define TILE_WALL   '1'
#define TILE_START  'S'
#define TILE_END    'E'
#define TILE_COIN   'C'
#define TILE_PORTAL 'T'
#define TILE_MAGNET 'M'

/* 道具类型与背包槽位 */
#define BACKPACK_SLOTS 6
#define ITEM_NONE      0
#define ITEM_PORTAL    1
#define ITEM_MAGNET    2

/* 地图加载结果 */
typedef enum {
	MAP_OK = 0,
	MAP_ERR_MISSING,
	MAP_ERR_FORMAT
} MapStatus;

/* 地图数据，行列均从 0 开始，仅内部使用 */
typedef struct {
	char tiles[ROWS][COLS];
	char original[ROWS][COLS];
	int start_col;
	int start_row;
	int end_col;
	int end_row;
	int coin_total;
} MapData;

/* 游戏阶段 */
typedef enum {
	PHASE_PLAYING = 0,
	PHASE_CLEARED,
	PHASE_FATAL
} GamePhase;

/* 结算框选项 */
#define CHOICE_EXIT    0
#define CHOICE_RESTART 1

/* 角色朝向 */
typedef enum {
	FACE_DOWN = 0,
	FACE_UP,
	FACE_LEFT,
	FACE_RIGHT
} Facing;

/* 全局游戏状态 */
typedef struct {
	MapData map;
	MapStatus map_status;
	int player_col;
	int player_row;
	int facing;
	int steps;
	int coins_collected;
	GamePhase phase;
	int choice;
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
} GameState;

static int tile_to_item(char ch)
{
	if (ch == TILE_PORTAL)
		return ITEM_PORTAL;
	if (ch == TILE_MAGNET)
		return ITEM_MAGNET;
	return ITEM_NONE;
}

static char item_to_tile(int item)
{
	if (item == ITEM_PORTAL)
		return TILE_PORTAL;
	if (item == ITEM_MAGNET)
		return TILE_MAGNET;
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
	if (c < 0 || c >= COLS || r < 0 || r >= ROWS)
		return 0;
	if (state->map.tiles[r][c] == TILE_WALL)
		return 0;
	if (c == state->player_col && r == state->player_row)
		return 0;

	return 1;
}

#endif
