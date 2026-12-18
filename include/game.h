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
} GameState;

#endif
