#include <raylib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "map.h"

#define MAX_LINES    MAP_MAX_ROWS
#define MAX_LINE_BUF (MAP_MAX_COLS + 1)
#define PATH_MAX_LEN 1024

/* 把相对路径拼到可执行文件所在目录下，不依赖当前工作目录 */
static void build_exe_path(char *buf, int size, const char *relative)
{
	const char *dir = GetApplicationDirectory();
	size_t dir_len;

	if (dir == NULL)
		dir = "";
	dir_len = strlen(dir);
	if (dir_len > 0 && dir[dir_len - 1] != '/' && dir[dir_len - 1] != '\\')
		snprintf(buf, (size_t)size, "%s/%s", dir, relative);
	else
		snprintf(buf, (size_t)size, "%s%s", dir, relative);
	buf[size - 1] = '\0';
}

/* 读取整个文件，通过 raylib 文件接口访问并返回以 NUL 结尾的副本 */
static char *read_whole_file(const char *path, long *out_size)
{
	int data_size = 0;
	unsigned char *data = LoadFileData(path, &data_size);
	char *buf;

	if (data == NULL || data_size < 0) {
		if (data != NULL)
			UnloadFileData(data);
		return NULL;
	}
	buf = (char *)malloc((size_t)data_size + 1);
	if (buf == NULL) {
		UnloadFileData(data);
		return NULL;
	}
	memcpy(buf, data, (size_t)data_size);
	buf[data_size] = '\0';
	UnloadFileData(data);
	*out_size = (long)data_size;
	return buf;
}

/* 去除 BOM、空行、行首行尾空白以及行内空格与制表符，按行收集有效字符 */
static int format_lines(const char *buf, long size, char lines[MAX_LINES][MAX_LINE_BUF])
{
	long i = 0;
	int line_count = 0;
	int col = 0;

	if (size >= 3 && (unsigned char)buf[0] == 0xEF &&
		(unsigned char)buf[1] == 0xBB && (unsigned char)buf[2] == 0xBF)
		i = 3;

	while (i < size) {
		char c = buf[i];
		i++;

		if (c == '\r')
			continue;

		if (c == '\n') {
			if (col > 0) {
				if (line_count >= MAX_LINES)
					return -1;
				lines[line_count][col] = '\0';
				line_count++;
				col = 0;
			}
			continue;
		}

		if (c == ' ' || c == '\t')
			continue;

		if (line_count >= MAX_LINES || col >= MAX_LINE_BUF - 1)
			return -1;

		lines[line_count][col] = c;
		col++;
	}

	if (col > 0) {
		if (line_count >= MAX_LINES)
			return -1;
		lines[line_count][col] = '\0';
		line_count++;
	}

	return line_count;
}

/* 快速校验中的阻挡格：墙体与未压毁的荆棘陷阱均不可安全通行 */
static int is_blocked_fast(char ch)
{
	return ch == TILE_WALL || ch == TILE_THORN;
}

/* 从起点四方向搜索，判断终点、所有金币与道具是否都可达。
   地图上存在传送门时，拾取后可从任意可达格向周围 5x5 传送一次，
   因此用固定点迭代把传送门带来的新可达区域并入 visited；
   荆棘陷阱视为不可安全通行的格，传送落点同样排除 */
static int is_reachable(char tiles[MAP_MAX_ROWS][MAP_MAX_COLS],
	int rows, int cols, int sc, int sr, int ec, int er)
{
	static int visited[MAP_MAX_ROWS][MAP_MAX_COLS];
	static int old_visited[MAP_MAX_ROWS][MAP_MAX_COLS];
	static int portal_used[MAP_MAX_ROWS][MAP_MAX_COLS];
	static int que_c[MAP_MAX_ROWS * MAP_MAX_COLS];
	static int que_r[MAP_MAX_ROWS * MAP_MAX_COLS];
	static const int dir_c[4] = { 1, -1, 0, 0 };
	static const int dir_r[4] = { 0, 0, 1, -1 };
	int head = 0;
	int tail = 0;
	int r, c, k;
	int changed;

	for (r = 0; r < rows; r++)
		for (c = 0; c < cols; c++) {
			visited[r][c] = 0;
			portal_used[r][c] = 0;
		}

	que_c[tail] = sc;
	que_r[tail] = sr;
	tail++;
	visited[sr][sc] = 1;

	while (head < tail) {
		int cc = que_c[head];
		int cr = que_r[head];
		head++;

		for (k = 0; k < 4; k++) {
			int nc = cc + dir_c[k];
			int nr = cr + dir_r[k];

			if (nc < 0 || nc >= cols || nr < 0 || nr >= rows)
				continue;
			if (visited[nr][nc])
				continue;
			if (is_blocked_fast(tiles[nr][nc]))
				continue;

			visited[nr][nc] = 1;
			que_c[tail] = nc;
			que_r[tail] = nr;
			tail++;
		}
	}

	/* 每次消耗一枚已可达的传送门，把当前可达区域周围的 5x5 非墙格并入，
	   并从新增格子继续四方向扩散，使传送后的整片连通区域都可达 */
	changed = 1;
	while (changed) {
		int pr = -1, pc = -1;

		changed = 0;
		for (r = 0; r < rows && pr < 0; r++)
			for (c = 0; c < cols; c++) {
				if (tiles[r][c] == TILE_PORTAL && visited[r][c] && !portal_used[r][c]) {
					pr = r;
					pc = c;
					break;
				}
			}

		if (pr < 0)
			break;

		portal_used[pr][pc] = 1;
		changed = 1;
		for (r = 0; r < rows; r++)
			for (c = 0; c < cols; c++)
				old_visited[r][c] = visited[r][c];

		head = 0;
		tail = 0;
		for (r = 0; r < rows; r++)
			for (c = 0; c < cols; c++) {
				int dr, dc;

				if (!old_visited[r][c])
					continue;
				for (dr = -2; dr <= 2; dr++)
					for (dc = -2; dc <= 2; dc++) {
						int nr = r + dr;
						int nc = c + dc;

						if (nc < 0 || nc >= cols || nr < 0 || nr >= rows)
							continue;
						if (is_blocked_fast(tiles[nr][nc]))
							continue;
						if (visited[nr][nc])
							continue;
						visited[nr][nc] = 1;
						que_c[tail] = nc;
						que_r[tail] = nr;
						tail++;
					}
			}

		while (head < tail) {
			int cc = que_c[head];
			int cr = que_r[head];
			head++;

			for (k = 0; k < 4; k++) {
				int nc = cc + dir_c[k];
				int nr = cr + dir_r[k];

				if (nc < 0 || nc >= cols || nr < 0 || nr >= rows)
					continue;
				if (visited[nr][nc])
					continue;
				if (is_blocked_fast(tiles[nr][nc]))
					continue;

				visited[nr][nc] = 1;
				que_c[tail] = nc;
				que_r[tail] = nr;
				tail++;
			}
		}
	}

	if (!visited[er][ec])
		return 0;

	for (r = 0; r < rows; r++)
		for (c = 0; c < cols; c++) {
			if (tiles[r][c] == TILE_COIN && !visited[r][c])
				return 0;
			if ((tiles[r][c] == TILE_PORTAL || tiles[r][c] == TILE_MAGNET ||
				tiles[r][c] == TILE_LAMP) && !visited[r][c])
				return 0;
		}

	return 1;
}

/* ===== 含机关（B/K/D）地图的状态空间可达性校验 ===== */

#define MECH_MAX_PORTALS 64
#define MECH_MAX_STATES  500000

/* 搜索状态：玩家与石墩位置、被压毁荆棘、已拾取石钥/已开启石门、传送门持有与拾取情况 */
typedef struct {
	short player;
	short boulders[MECH_MAX_BOULDERS];
	short broken_x[MECH_MAX_BOULDERS];
	unsigned char key_mask;
	unsigned char door_mask;
	unsigned char portals_held;
	unsigned char reserved;
	unsigned long long portal_mask;
} MechState;

typedef struct {
	int rows;
	int cols;
	const char (*orig)[MAP_MAX_COLS];
	signed char k_idx[MAP_MAX_ROWS * MAP_MAX_COLS];
	signed char d_idx[MAP_MAX_ROWS * MAP_MAX_COLS];
	signed char t_idx[MAP_MAX_ROWS * MAP_MAX_COLS];
	short b_orig[MECH_MAX_BOULDERS];
	int b_total;
	short k_pos[MECH_MAX_KEYS];
	int k_total;
	short d_pos[MECH_MAX_DOORS];
	int d_total;
	short t_pos[MECH_MAX_PORTALS];
	int t_total;
} MechCtx;

typedef struct {
	MechState *states;
	int count;
	int cap;
	int *table;
	int table_cap;
} MechSearch;

static unsigned int mech_popcount_u32(unsigned int v)
{
	unsigned int n = 0;

	while (v != 0) {
		n += v & 1u;
		v >>= 1;
	}
	return n;
}

static int mech_keys_held(const MechState *s)
{
	return (int)mech_popcount_u32((unsigned int)s->key_mask) -
		(int)mech_popcount_u32((unsigned int)s->door_mask);
}

static int mech_boulder_at(const MechState *s, const MechCtx *ctx, int cell)
{
	int i;

	for (i = 0; i < ctx->b_total; i++)
		if (s->boulders[i] == cell)
			return i;
	return -1;
}

static int mech_x_broken(const MechState *s, int cell)
{
	int i;

	for (i = 0; i < MECH_MAX_BOULDERS; i++) {
		if (s->broken_x[i] < 0)
			break;
		if (s->broken_x[i] == cell)
			return 1;
	}
	return 0;
}

/* 按升序把被压毁的荆棘格插入列表，保持状态结构规范化便于去重 */
static void mech_add_broken_x(MechState *s, int cell)
{
	int pos = 0;
	int i;

	for (i = 0; i < MECH_MAX_BOULDERS; i++) {
		if (s->broken_x[i] < 0)
			break;
		if (cell > s->broken_x[i])
			pos++;
	}
	for (i = MECH_MAX_BOULDERS - 1; i > pos; i--)
		s->broken_x[i] = s->broken_x[i - 1];
	s->broken_x[pos] = (short)cell;
}

/* 石墩能否推入指定格：0 不可推入，1 推入空地，2 推入荆棘并同归于尽 */
static int mech_push_dest(const MechState *s, const MechCtx *ctx, int r, int c)
{
	char ch;
	int cell;

	if (r < 0 || r >= ctx->rows || c < 0 || c >= ctx->cols)
		return 0;
	cell = r * ctx->cols + c;
	ch = ctx->orig[r][c];
	if (ch == TILE_WALL)
		return 0;
	if (mech_boulder_at(s, ctx, cell) >= 0)
		return 0;
	if (ch == TILE_THORN)
		return mech_x_broken(s, cell) ? 1 : 2;
	if (ch == TILE_EMPTY || ch == TILE_BOULDER)
		return 1;
	if (ch == TILE_KEY) {
		int ki = ctx->k_idx[cell];

		return (ki >= 0 && (s->key_mask & (1u << ki))) ? 1 : 0;
	}
	if (ch == TILE_DOOR) {
		int di = ctx->d_idx[cell];

		return (di >= 0 && (s->door_mask & (1u << di))) ? 1 : 0;
	}
	if (ch == TILE_PORTAL) {
		int ti = ctx->t_idx[cell];

		return (ti >= 0 && (s->portal_mask & (1ULL << ti))) ? 1 : 0;
	}
	return 0;
}

/* 玩家进入某格后的自动到达效果：记录到访、自动拾取石钥与传送门 */
static void mech_enter_cell(MechState *ns, const MechCtx *ctx, int r, int c,
	int *ever)
{
	int cell = r * ctx->cols + c;
	char ch = ctx->orig[r][c];

	ever[cell] = 1;
	if (ch == TILE_KEY) {
		int ki = ctx->k_idx[cell];

		if (ki >= 0)
			ns->key_mask |= (unsigned char)(1u << ki);
	} else if (ch == TILE_PORTAL) {
		int ti = ctx->t_idx[cell];

		if (ti >= 0 && !(ns->portal_mask & (1ULL << ti))) {
			ns->portal_mask |= (1ULL << ti);
			ns->portals_held++;
		}
	}
}

static unsigned int mech_state_hash(const MechState *s)
{
	const unsigned char *p = (const unsigned char *)s;
	unsigned int h = 2166136261u;
	size_t i;

	for (i = 0; i < sizeof(MechState); i++) {
		h ^= (unsigned int)p[i];
		h *= 16777619u;
	}
	return h;
}

static int mech_table_grow(MechSearch *ms)
{
	int new_cap = ms->table_cap * 2;
	int *nt = (int *)calloc((size_t)new_cap, sizeof(int));
	int i;

	if (nt == NULL)
		return 0;
	for (i = 0; i < ms->count; i++) {
		unsigned int mask = (unsigned int)(new_cap - 1);
		unsigned int h = mech_state_hash(&ms->states[i]) & mask;

		while (nt[h] != 0)
			h = (h + 1) & mask;
		nt[h] = i + 1;
	}
	free(ms->table);
	ms->table = nt;
	ms->table_cap = new_cap;
	return 1;
}

/* 新状态入队：返回 1 新增、0 已存在、-1 超过状态上限或分配失败 */
static int mech_state_add(MechSearch *ms, const MechState *s)
{
	unsigned int mask, h;

	if (ms->count >= MECH_MAX_STATES)
		return -1;
	if ((ms->count + 1) * 10 >= ms->table_cap * 7) {
		if (!mech_table_grow(ms))
			return -1;
	}
	mask = (unsigned int)(ms->table_cap - 1);
	h = mech_state_hash(s) & mask;
	while (ms->table[h] != 0) {
		if (memcmp(&ms->states[ms->table[h] - 1], s, sizeof(MechState)) == 0)
			return 0;
		h = (h + 1) & mask;
	}
	if (ms->count >= ms->cap) {
		int new_cap = ms->cap == 0 ? 1024 : ms->cap * 2;
		MechState *ns;

		if (new_cap > MECH_MAX_STATES)
			new_cap = MECH_MAX_STATES;
		ns = (MechState *)realloc(ms->states, sizeof(MechState) * (size_t)new_cap);
		if (ns == NULL)
			return -1;
		ms->states = ns;
		ms->cap = new_cap;
	}
	ms->states[ms->count] = *s;
	ms->table[h] = ms->count + 1;
	ms->count++;
	return 1;
}

static void mech_ctx_init(MechCtx *ctx, const char tiles[MAP_MAX_ROWS][MAP_MAX_COLS],
	int rows, int cols)
{
	int r, c, i;

	ctx->rows = rows;
	ctx->cols = cols;
	ctx->orig = tiles;
	for (i = 0; i < MAP_MAX_ROWS * MAP_MAX_COLS; i++) {
		ctx->k_idx[i] = -1;
		ctx->d_idx[i] = -1;
		ctx->t_idx[i] = -1;
	}
	ctx->b_total = 0;
	ctx->k_total = 0;
	ctx->d_total = 0;
	ctx->t_total = 0;

	for (r = 0; r < rows; r++)
		for (c = 0; c < cols; c++) {
			int cell = r * cols + c;
			char ch = tiles[r][c];

			if (ch == TILE_BOULDER) {
				if (ctx->b_total < MECH_MAX_BOULDERS)
					ctx->b_orig[ctx->b_total++] = (short)cell;
			} else if (ch == TILE_KEY) {
				if (ctx->k_total < MECH_MAX_KEYS) {
					ctx->k_idx[cell] = (signed char)ctx->k_total;
					ctx->k_pos[ctx->k_total++] = (short)cell;
				}
			} else if (ch == TILE_DOOR) {
				if (ctx->d_total < MECH_MAX_DOORS) {
					ctx->d_idx[cell] = (signed char)ctx->d_total;
					ctx->d_pos[ctx->d_total++] = (short)cell;
				}
			} else if (ch == TILE_PORTAL) {
				if (ctx->t_total < MECH_MAX_PORTALS) {
					ctx->t_idx[cell] = (signed char)ctx->t_total;
					ctx->t_pos[ctx->t_total++] = (short)cell;
				}
			}
		}
}

static int is_reachable_mechanics(const char tiles[MAP_MAX_ROWS][MAP_MAX_COLS],
	int rows, int cols, int sc, int sr, int ec, int er)
{
	static MechCtx ctx;
	static int ever[MAP_MAX_ROWS * MAP_MAX_COLS];
	static const int dir_c[4] = { 1, -1, 0, 0 };
	static const int dir_r[4] = { 0, 0, 1, -1 };
	MechSearch ms;
	MechState init;
	int i, qi, r, c, ok;
	int total_cells = rows * cols;

	mech_ctx_init(&ctx, tiles, rows, cols);
	for (i = 0; i < total_cells; i++)
		ever[i] = 0;

	memset(&init, 0, sizeof(init));
	for (i = 0; i < MECH_MAX_BOULDERS; i++) {
		init.boulders[i] = -1;
		init.broken_x[i] = -1;
	}
	for (i = 0; i < ctx.b_total; i++)
		init.boulders[i] = ctx.b_orig[i];
	init.player = (short)(sr * cols + sc);
	ever[sr * cols + sc] = 1;

	memset(&ms, 0, sizeof(ms));
	ms.table_cap = 1024;
	ms.table = (int *)calloc((size_t)ms.table_cap, sizeof(int));
	if (ms.table == NULL)
		return 0;
	if (mech_state_add(&ms, &init) < 0) {
		free(ms.table);
		free(ms.states);
		return 0;
	}

	ok = 1;
	for (qi = 0; qi < ms.count && ok; qi++) {
		MechState cur = ms.states[qi];
		int pr = cur.player / cols;
		int pc = cur.player % cols;
		int k;

		/* 四方向行走、开门与推墩 */
		for (k = 0; k < 4; k++) {
			int nr = pr + dir_r[k];
			int nc = pc + dir_c[k];
			int cell;
			int bi;
			char ch;
			MechState ns;

			if (nc < 0 || nc >= cols || nr < 0 || nr >= rows)
				continue;
			cell = nr * cols + nc;
			ch = tiles[nr][nc];
			if (ch == TILE_WALL)
				continue;

			bi = mech_boulder_at(&cur, &ctx, cell);
			if (bi >= 0) {
				int br = nr + dir_r[k];
				int bc = nc + dir_c[k];
				int res = mech_push_dest(&cur, &ctx, br, bc);

				if (res == 0)
					continue;
				ns = cur;
				if (res == 2) {
					ns.boulders[bi] = -1;
					mech_add_broken_x(&ns, br * cols + bc);
				} else {
					ns.boulders[bi] = (short)(br * cols + bc);
				}
				ns.player = (short)cell;
				mech_enter_cell(&ns, &ctx, nr, nc, ever);
				if (mech_state_add(&ms, &ns) < 0)
					ok = 0;
				continue;
			}

			if (ch == TILE_THORN) {
				if (!mech_x_broken(&cur, cell))
					continue;
			}
			ns = cur;
			if (ch == TILE_DOOR) {
				int di = ctx.d_idx[cell];

				if (di >= 0 && !(cur.door_mask & (1u << di))) {
					if (mech_keys_held(&cur) <= 0)
						continue;
					ns.door_mask |= (unsigned char)(1u << di);
				}
			}
			ns.player = (short)cell;
			mech_enter_cell(&ns, &ctx, nr, nc, ever);
			if (mech_state_add(&ms, &ns) < 0)
				ok = 0;
		}

		/* 持有传送门时向周围 5x5 合法落点传送一次 */
		if (ok && cur.portals_held > 0) {
			int dr, dc;

			for (dr = -2; dr <= 2 && ok; dr++)
				for (dc = -2; dc <= 2 && ok; dc++) {
					int nr = pr + dr;
					int nc = pc + dc;
					int cell;
					char ch;
					MechState ns;

					if (dr == 0 && dc == 0)
						continue;
					if (nc < 0 || nc >= cols || nr < 0 || nr >= rows)
						continue;
					cell = nr * cols + nc;
					ch = tiles[nr][nc];
					if (ch == TILE_WALL)
						continue;
					if (mech_boulder_at(&cur, &ctx, cell) >= 0)
						continue;
					if (ch == TILE_THORN && !mech_x_broken(&cur, cell))
						continue;
					if (ch == TILE_DOOR) {
						int di = ctx.d_idx[cell];

						if (di >= 0 && !(cur.door_mask & (1u << di)))
							continue;
					}
					ns = cur;
					ns.portals_held--;
					ns.player = (short)cell;
					mech_enter_cell(&ns, &ctx, nr, nc, ever);
					if (mech_state_add(&ms, &ns) < 0)
						ok = 0;
				}
		}
	}

	if (ok && !ever[er * cols + ec])
		ok = 0;
	if (ok) {
		for (r = 0; r < rows && ok; r++)
			for (c = 0; c < cols; c++) {
				char ch = tiles[r][c];
				int cell = r * cols + c;

				if (ch == TILE_COIN || ch == TILE_PORTAL ||
					ch == TILE_MAGNET || ch == TILE_LAMP ||
					ch == TILE_KEY) {
					if (!ever[cell]) {
						ok = 0;
						break;
					}
				}
			}
	}

	free(ms.table);
	free(ms.states);
	return ok;
}

MapStatus map_load(MapData *map, const char *relative_path, MapType map_type)
{
	char path[PATH_MAX_LEN];
	char rel[PATH_MAX_LEN];
	char *buf;
	long size = 0;
	char lines[MAX_LINES][MAX_LINE_BUF];
	char tiles[MAP_MAX_ROWS][MAP_MAX_COLS];
	int line_count;
	int rows, cols;
	int start_count = 0;
	int end_count = 0;
	int coin_count = 0;
	int boulder_count = 0;
	int key_count = 0;
	int door_count = 0;
	int sc = 0, sr = 0, ec = 0, er = 0;
	int r, c;

	snprintf(rel, sizeof(rel), "maps\\%s", relative_path);
	rel[sizeof(rel) - 1] = '\0';
	build_exe_path(path, PATH_MAX_LEN, rel);
	buf = read_whole_file(path, &size);
	if (buf == NULL)
		return MAP_ERR_MISSING;

	line_count = format_lines(buf, size, lines);
	free(buf);
	if (line_count < MAP_MIN_ROWS || line_count > MAP_MAX_ROWS)
		return MAP_ERR_FORMAT;

	rows = line_count;
	cols = (int)strlen(lines[0]);
	if (cols < MAP_MIN_COLS || cols > MAP_MAX_COLS)
		return MAP_ERR_FORMAT;

	for (r = 0; r < rows; r++) {
		if ((int)strlen(lines[r]) != cols)
			return MAP_ERR_FORMAT;
	}

	for (r = 0; r < rows; r++) {
		for (c = 0; c < cols; c++) {
			char ch = lines[r][c];

			if (ch == TILE_START) {
				start_count++;
				sc = c;
				sr = r;
			} else if (ch == TILE_END) {
				end_count++;
				ec = c;
				er = r;
			} else if (ch == TILE_COIN) {
				coin_count++;
			} else if (ch == TILE_LAMP) {
				/* 雾灯只能出现在迷雾地图 */
				if (map_type != MAP_TYPE_FOG)
					return MAP_ERR_FORMAT;
			} else if (ch == TILE_BOULDER) {
				boulder_count++;
			} else if (ch == TILE_THORN) {
				/* 荆棘陷阱不设数量上限 */
			} else if (ch == TILE_KEY) {
				key_count++;
			} else if (ch == TILE_DOOR) {
				door_count++;
			} else if (ch != TILE_EMPTY && ch != TILE_WALL &&
				ch != TILE_PORTAL && ch != TILE_MAGNET) {
				return MAP_ERR_FORMAT;
			}

			tiles[r][c] = ch;
		}
	}

	if (start_count != 1 || end_count != 1)
		return MAP_ERR_FORMAT;
	if (boulder_count > MECH_MAX_BOULDERS ||
		key_count > MECH_MAX_KEYS ||
		door_count > MECH_MAX_DOORS)
		return MAP_ERR_FORMAT;

	if (boulder_count > 0 || key_count > 0 || door_count > 0) {
		if (!is_reachable_mechanics(tiles, rows, cols, sc, sr, ec, er))
			return MAP_ERR_FORMAT;
	} else {
		if (!is_reachable(tiles, rows, cols, sc, sr, ec, er))
			return MAP_ERR_FORMAT;
	}

	map->cols = cols;
	map->rows = rows;
	map->start_col = sc;
	map->start_row = sr;
	map->end_col = ec;
	map->end_row = er;
	map->coin_total = coin_count;
	map->key_total = key_count;
	for (r = 0; r < rows; r++)
		for (c = 0; c < cols; c++) {
			map->tiles[r][c] = tiles[r][c];
			map->original[r][c] = tiles[r][c];
		}

	return MAP_OK;
}

static char *trim_inplace(char *s)
{
	char *e;

	while (*s == ' ' || *s == '\t')
		s++;
	e = s + strlen(s);
	while (e > s && (e[-1] == ' ' || e[-1] == '\t'))
		*--e = '\0';
	return s;
}

LevelListStatus levels_load(LevelInfo *levels, int *count)
{
	char path[PATH_MAX_LEN];
	char *buf;
	long size = 0;
	long i = 0;
	int n = 0;

	*count = 0;
	build_exe_path(path, PATH_MAX_LEN, "maps\\levels.txt");
	buf = read_whole_file(path, &size);
	if (buf == NULL)
		return LEVEL_LIST_ERR_MISSING;

	if (size >= 3 && (unsigned char)buf[0] == 0xEF &&
		(unsigned char)buf[1] == 0xBB && (unsigned char)buf[2] == 0xBF)
		i = 3;

	while (i < size) {
		char line[512];
		int len = 0;
		char *s;
		char *p1, *p2, *p3, *p4, *p5;
		char *fid, *fpath, *fname, *ftype, *flimit, *ftarget;
		char *endp;
		long id;
		long step_limit, target_steps;
		MapType mtype;
		int k;

		while (i < size && buf[i] != '\n') {
			if (buf[i] != '\r' && len < (int)sizeof(line) - 1)
				line[len++] = buf[i];
			i++;
		}
		if (i < size && buf[i] == '\n')
			i++;
		line[len] = '\0';

		s = trim_inplace(line);
		if (*s == '\0' || *s == '#')
			continue;

		p1 = strchr(s, '|');
		if (p1 == NULL) {
			free(buf);
			return LEVEL_LIST_ERR_FORMAT;
		}
		*p1 = '\0';
		p2 = strchr(p1 + 1, '|');
		if (p2 == NULL) {
			free(buf);
			return LEVEL_LIST_ERR_FORMAT;
		}
		*p2 = '\0';
		p3 = strchr(p2 + 1, '|');
		if (p3 == NULL) {
			free(buf);
			return LEVEL_LIST_ERR_FORMAT;
		}
		*p3 = '\0';
		p4 = strchr(p3 + 1, '|');
		if (p4 == NULL) {
			free(buf);
			return LEVEL_LIST_ERR_FORMAT;
		}
		*p4 = '\0';
		p5 = strchr(p4 + 1, '|');
		if (p5 == NULL) {
			free(buf);
			return LEVEL_LIST_ERR_FORMAT;
		}
		*p5 = '\0';
		if (strchr(p5 + 1, '|') != NULL) {
			free(buf);
			return LEVEL_LIST_ERR_FORMAT;
		}

		fid = trim_inplace(s);
		fpath = trim_inplace(p1 + 1);
		fname = trim_inplace(p2 + 1);
		ftype = trim_inplace(p3 + 1);
		flimit = trim_inplace(p4 + 1);
		ftarget = trim_inplace(p5 + 1);

		/* 第 4 列地图类型必填：normal 或 fog */
		if (strcmp(ftype, "normal") == 0) {
			mtype = MAP_TYPE_NORMAL;
		} else if (strcmp(ftype, "fog") == 0) {
			mtype = MAP_TYPE_FOG;
		} else {
			free(buf);
			return LEVEL_LIST_ERR_FORMAT;
		}

		id = strtol(fid, &endp, 10);
		if (endp == fid || *endp != '\0' || id <= 0 || id > 1000000) {
			free(buf);
			return LEVEL_LIST_ERR_FORMAT;
		}
		step_limit = strtol(flimit, &endp, 10);
		if (endp == flimit || *endp != '\0' ||
			step_limit <= 0 || step_limit > 1000000) {
			free(buf);
			return LEVEL_LIST_ERR_FORMAT;
		}
		target_steps = strtol(ftarget, &endp, 10);
		if (endp == ftarget || *endp != '\0' ||
			target_steps <= 0 || target_steps > step_limit) {
			free(buf);
			return LEVEL_LIST_ERR_FORMAT;
		}
		if (*fpath == '\0' || *fname == '\0' || n >= LEVEL_MAX) {
			free(buf);
			return LEVEL_LIST_ERR_FORMAT;
		}
		for (k = 0; k < n; k++) {
			if (levels[k].id == (int)id) {
				free(buf);
				return LEVEL_LIST_ERR_FORMAT;
			}
		}

		levels[n].id = (int)id;
		snprintf(levels[n].map_path, sizeof(levels[n].map_path), "%s", fpath);
		levels[n].map_path[sizeof(levels[n].map_path) - 1] = '\0';
		snprintf(levels[n].name, sizeof(levels[n].name), "%s", fname);
		levels[n].name[sizeof(levels[n].name) - 1] = '\0';
		levels[n].map_type = mtype;
		levels[n].step_limit = (int)step_limit;
		levels[n].target_steps = (int)target_steps;
		levels[n].unlocked = 0;
		levels[n].cleared = 0;
		levels[n].best_steps = 0;
		levels[n].best_coins = 0;
		levels[n].best_stars = 0;
		n++;
	}
	free(buf);

	if (n == 0)
		return LEVEL_LIST_ERR_FORMAT;

	/* 按编号升序排列 */
	for (i = 1; i < n; i++) {
		LevelInfo tmp = levels[i];
		int j = (int)i - 1;

		while (j >= 0 && levels[j].id > tmp.id) {
			levels[j + 1] = levels[j];
			j--;
		}
		levels[j + 1] = tmp;
	}

	*count = n;
	return LEVEL_LIST_OK;
}

void save_load(LevelInfo *levels, int count)
{
	char path[PATH_MAX_LEN];
	char *buf;
	long size = 0;
	long i = 0;
	int k;

	build_exe_path(path, PATH_MAX_LEN, "save.txt");
	buf = read_whole_file(path, &size);
	if (buf == NULL)
		return;

	while (i < size) {
		char line[256];
		int len = 0;
		const char *p;
		char *endp;
		long id, steps, coins, stars;

		while (i < size && buf[i] != '\n') {
			if (buf[i] != '\r' && len < (int)sizeof(line) - 1)
				line[len++] = buf[i];
			i++;
		}
		if (i < size && buf[i] == '\n')
			i++;
		line[len] = '\0';

		/* 逐项解析整数并拒绝多余内容，避免损坏行被部分采纳；
		   第 4 列星级可省略，旧版三列记录按 1 星兼容 */
		p = line;
		while (*p == ' ' || *p == '\t')
			p++;
		if (*p == '\0')
			continue;
		id = strtol(p, &endp, 10);
		if (endp == p)
			continue;
		p = endp;
		steps = strtol(p, &endp, 10);
		if (endp == p)
			continue;
		p = endp;
		coins = strtol(p, &endp, 10);
		if (endp == p)
			continue;
		p = endp;
		while (*p == ' ' || *p == '\t')
			p++;
		if (*p == '\0') {
			stars = 1;
		} else {
			stars = strtol(p, &endp, 10);
			if (endp == p)
				continue;
			p = endp;
			while (*p == ' ' || *p == '\t')
				p++;
			if (*p != '\0')
				continue;
			if (stars < 1 || stars > 3)
				continue;
		}
		if (id <= 0 || steps < 0 || coins < 0 ||
			steps > 1000000 || coins > 1000000)
			continue;

		for (k = 0; k < count; k++) {
			if (levels[k].id != (int)id)
				continue;
			if (!levels[k].cleared) {
				levels[k].cleared = 1;
				levels[k].best_steps = (int)steps;
				levels[k].best_coins = (int)coins;
				levels[k].best_stars = (int)stars;
			} else {
				if (steps < levels[k].best_steps)
					levels[k].best_steps = (int)steps;
				if (coins > levels[k].best_coins)
					levels[k].best_coins = (int)coins;
				if (stars > levels[k].best_stars)
					levels[k].best_stars = (int)stars;
			}
			break;
		}
	}
	free(buf);
}

void save_write(const LevelInfo *levels, int count)
{
	char path[PATH_MAX_LEN];
	char *out;
	size_t used = 0;
	size_t cap;
	int i;

	build_exe_path(path, PATH_MAX_LEN, "save.txt");
	cap = (size_t)(count + 1) * 48 + 1;
	out = (char *)malloc(cap);
	if (out == NULL)
		return;
	out[0] = '\0';
	for (i = 0; i < count; i++) {
		if (levels[i].cleared) {
			int written = snprintf(out + used, cap - used, "%d %d %d %d\n",
				levels[i].id, levels[i].best_steps, levels[i].best_coins,
				levels[i].best_stars);

			if (written > 0)
				used += (size_t)written;
		}
	}
	SaveFileText(path, out);
	free(out);
}
