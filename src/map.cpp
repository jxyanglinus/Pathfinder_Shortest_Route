#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "game.h"
#include "map.h"

#define MAX_LINES    64
#define MAX_LINE_BUF 64

/* 地图固定从可执行文件旁边的 maps/map.dat 读取，不依赖当前工作目录 */
static void build_map_path(char *buf, int size)
{
	char exe[MAX_PATH];
	char *slash;

	GetModuleFileNameA(NULL, exe, MAX_PATH);
	slash = strrchr(exe, '\\');
	if (slash != NULL)
		*slash = '\0';

	snprintf(buf, (size_t)size, "%s\\maps\\map.dat", exe);
	buf[size - 1] = '\0';
}

static char *read_whole_file(const char *path, long *out_size)
{
	FILE *fp;
	long size;
	char *buf;
	size_t got;

	fp = fopen(path, "rb");
	if (fp == NULL)
		return NULL;

	if (fseek(fp, 0, SEEK_END) != 0) {
		fclose(fp);
		return NULL;
	}
	size = ftell(fp);
	if (size < 0) {
		fclose(fp);
		return NULL;
	}
	rewind(fp);

	buf = (char *)malloc((size_t)size + 1);
	if (buf == NULL) {
		fclose(fp);
		return NULL;
	}

	got = fread(buf, 1, (size_t)size, fp);
	fclose(fp);
	buf[got] = '\0';
	*out_size = (long)got;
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

/* 从起点四方向搜索，判断终点、所有金币与道具是否都可达。
   地图上存在传送门时，拾取后可从任意可达格向周围 5x5 传送一次，
   因此用固定点迭代把传送门带来的新可达区域并入 visited */
static int is_reachable(char tiles[ROWS][COLS], int sc, int sr, int ec, int er)
{
	static int visited[ROWS][COLS];
	static int old_visited[ROWS][COLS];
	static int portal_used[ROWS][COLS];
	static int que_c[ROWS * COLS];
	static int que_r[ROWS * COLS];
	static const int dir_c[4] = { 1, -1, 0, 0 };
	static const int dir_r[4] = { 0, 0, 1, -1 };
	int head = 0;
	int tail = 0;
	int r, c, k;
	int changed;

	for (r = 0; r < ROWS; r++)
		for (c = 0; c < COLS; c++) {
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

			if (nc < 0 || nc >= COLS || nr < 0 || nr >= ROWS)
				continue;
			if (visited[nr][nc])
				continue;
			if (tiles[nr][nc] == TILE_WALL)
				continue;

			visited[nr][nc] = 1;
			que_c[tail] = nc;
			que_r[tail] = nr;
			tail++;
		}
	}

	/* 每次消耗一枚已可达的传送门，把当前可达区域周围的 5x5 非墙格并入 */
	changed = 1;
	while (changed) {
		int pr = -1, pc = -1;

		changed = 0;
		for (r = 0; r < ROWS && pr < 0; r++)
			for (c = 0; c < COLS; c++) {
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
		for (r = 0; r < ROWS; r++)
			for (c = 0; c < COLS; c++)
				old_visited[r][c] = visited[r][c];

		for (r = 0; r < ROWS; r++)
			for (c = 0; c < COLS; c++) {
				int dr, dc;

				if (!old_visited[r][c])
					continue;
				for (dr = -2; dr <= 2; dr++)
					for (dc = -2; dc <= 2; dc++) {
						int nr = r + dr;
						int nc = c + dc;

						if (nc < 0 || nc >= COLS || nr < 0 || nr >= ROWS)
							continue;
						if (tiles[nr][nc] == TILE_WALL)
							continue;
						visited[nr][nc] = 1;
					}
			}
	}

	if (!visited[er][ec])
		return 0;

	for (r = 0; r < ROWS; r++)
		for (c = 0; c < COLS; c++) {
			if (tiles[r][c] == TILE_COIN && !visited[r][c])
				return 0;
			if ((tiles[r][c] == TILE_PORTAL || tiles[r][c] == TILE_MAGNET) &&
				!visited[r][c])
				return 0;
		}

	return 1;
}

MapStatus map_load(MapData *map)
{
	char path[MAX_PATH];
	char *buf;
	long size = 0;
	char lines[MAX_LINES][MAX_LINE_BUF];
	char tiles[ROWS][COLS];
	int line_count;
	int start_count = 0;
	int end_count = 0;
	int coin_count = 0;
	int sc = 0, sr = 0, ec = 0, er = 0;
	int r, c;

	build_map_path(path, MAX_PATH);
	buf = read_whole_file(path, &size);
	if (buf == NULL)
		return MAP_ERR_MISSING;

	line_count = format_lines(buf, size, lines);
	free(buf);
	if (line_count != ROWS)
		return MAP_ERR_FORMAT;

	for (r = 0; r < ROWS; r++) {
		if ((int)strlen(lines[r]) != COLS)
			return MAP_ERR_FORMAT;
	}

	for (r = 0; r < ROWS; r++) {
		for (c = 0; c < COLS; c++) {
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
			} else if (ch != TILE_EMPTY && ch != TILE_WALL &&
				ch != TILE_PORTAL && ch != TILE_MAGNET) {
				return MAP_ERR_FORMAT;
			}

			tiles[r][c] = ch;
		}
	}

	if (start_count != 1 || end_count != 1)
		return MAP_ERR_FORMAT;

	if (!is_reachable(tiles, sc, sr, ec, er))
		return MAP_ERR_FORMAT;

	map->start_col = sc;
	map->start_row = sr;
	map->end_col = ec;
	map->end_row = er;
	map->coin_total = coin_count;
	for (r = 0; r < ROWS; r++)
		for (c = 0; c < COLS; c++) {
			map->tiles[r][c] = tiles[r][c];
			map->original[r][c] = tiles[r][c];
		}

	return MAP_OK;
}
