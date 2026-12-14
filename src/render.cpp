#include <graphics.h>
#include <windows.h>
#include <stdio.h>
#include <string.h>

#include "game.h"
#include "render.h"

/* 配色 */
#define COL_BG          RGB(22, 24, 30)
#define COL_PANEL_BG    RGB(18, 20, 26)
#define COL_PANEL_LINE  RGB(44, 48, 60)
#define COL_FLOOR_A     RGB(64, 67, 59)
#define COL_FLOOR_B     RGB(58, 61, 54)
#define COL_GRID        RGB(50, 53, 47)
#define COL_WALL_BODY   RGB(92, 97, 110)
#define COL_WALL_HI     RGB(132, 139, 154)
#define COL_WALL_LO     RGB(58, 62, 72)
#define COL_WALL_SHADOW RGB(32, 34, 39)
#define COL_START       RGB(74, 134, 188)
#define COL_START_IN    RGB(26, 42, 58)
#define COL_END         RGB(216, 174, 80)
#define COL_PLAYER      RGB(96, 206, 255)
#define COL_PLAYER_HI   RGB(224, 245, 255)
#define COL_PLAYER_SH   RGB(18, 56, 78)
#define COL_TEXT        RGB(214, 220, 232)
#define COL_TEXT_DIM    RGB(130, 138, 156)
#define COL_ACCENT      RGB(96, 206, 255)
#define COL_WARN        RGB(232, 122, 112)

static void ui_font(int height, int weight)
{
	LOGFONT lf;

	ZeroMemory(&lf, sizeof(lf));
	lf.lfHeight = height;
	lf.lfWeight = weight;
	lf.lfCharSet = GB2312_CHARSET;
	lf.lfQuality = CLEARTYPE_QUALITY;
	strcpy(lf.lfFaceName, "微软雅黑");
	settextstyle(&lf);
}

static void text_center(int cx, int y, const char *text)
{
	outtextxy(cx - textwidth(text) / 2, y, text);
}

static void draw_floor(int c, int r)
{
	int x = c * CELL_SIZE;
	int y = r * CELL_SIZE;

	setfillcolor(((c + r) % 2 == 0) ? COL_FLOOR_A : COL_FLOOR_B);
	solidrectangle(x, y, x + CELL_SIZE - 1, y + CELL_SIZE - 1);
}

static void draw_grid(void)
{
	int i;

	setlinecolor(COL_GRID);
	setlinestyle(PS_SOLID, 1);
	for (i = 1; i < COLS; i++)
		line(i * CELL_SIZE, 0, i * CELL_SIZE, MAP_PIXEL_H - 1);
	for (i = 1; i < ROWS; i++)
		line(0, i * CELL_SIZE, MAP_PIXEL_W - 1, i * CELL_SIZE);
}

/* 墙体由投影、主体、亮面、暗面四层叠出立体感 */
static void draw_wall(int c, int r)
{
	int x = c * CELL_SIZE;
	int y = r * CELL_SIZE;
	int x2 = x + CELL_SIZE - 1;
	int y2 = y + CELL_SIZE - 1;

	setfillcolor(COL_WALL_SHADOW);
	solidrectangle(x + 3, y2 - 3, x2 + 3, y2 + 3);
	solidrectangle(x2 - 3, y + 3, x2 + 3, y2);

	setfillcolor(COL_WALL_BODY);
	solidrectangle(x, y, x2, y2);

	setfillcolor(COL_WALL_HI);
	solidrectangle(x, y, x2, y + 3);
	solidrectangle(x, y, x + 3, y2);

	setfillcolor(COL_WALL_LO);
	solidrectangle(x, y2 - 3, x2, y2);
	solidrectangle(x2 - 3, y, x2, y2);
}

static void draw_start_marker(const GameState *state)
{
	int cx = state->map.start_col * CELL_SIZE + CELL_SIZE / 2;
	int cy = state->map.start_row * CELL_SIZE + CELL_SIZE / 2;

	setfillcolor(COL_START);
	solidcircle(cx, cy, 13);
	setfillcolor(COL_START_IN);
	solidcircle(cx, cy, 8);
}

static void draw_end_marker(const GameState *state)
{
	int cx = state->map.end_col * CELL_SIZE + CELL_SIZE / 2;
	int cy = state->map.end_row * CELL_SIZE + CELL_SIZE / 2;
	POINT pts[4];

	pts[0].x = cx;
	pts[0].y = cy - 14;
	pts[1].x = cx + 12;
	pts[1].y = cy;
	pts[2].x = cx;
	pts[2].y = cy + 14;
	pts[3].x = cx - 12;
	pts[3].y = cy;

	setfillcolor(COL_END);
	solidpolygon(pts, 4);
}

static void draw_map(const GameState *state)
{
	int r, c;

	for (r = 0; r < ROWS; r++)
		for (c = 0; c < COLS; c++)
			draw_floor(c, r);

	draw_grid();

	for (r = 0; r < ROWS; r++)
		for (c = 0; c < COLS; c++)
			if (state->map.tiles[r][c] == TILE_WALL)
				draw_wall(c, r);

	draw_start_marker(state);
	draw_end_marker(state);
}

static void draw_player(int c, int r)
{
	int x = c * CELL_SIZE;
	int y = r * CELL_SIZE;

	setfillcolor(COL_PLAYER_SH);
	solidroundrect(x + 6, y + 8, x + CELL_SIZE - 5, y + CELL_SIZE - 1, 12, 12);

	setfillcolor(COL_PLAYER);
	solidroundrect(x + 6, y + 4, x + CELL_SIZE - 5, y + CELL_SIZE - 7, 12, 12);

	setfillcolor(COL_PLAYER_HI);
	solidroundrect(x + 10, y + 8, x + CELL_SIZE - 9, y + 15, 8, 8);
}

static void draw_panel_item(int x, int y, const char *label, const char *value, int value_height)
{
	ui_font(22, FW_NORMAL);
	settextcolor(COL_TEXT_DIM);
	outtextxy(x, y, label);

	ui_font(value_height, FW_BOLD);
	settextcolor(COL_TEXT);
	outtextxy(x, y + 32, value);
}

static void draw_panel(const GameState *state)
{
	char buf[64];
	int px = MAP_PIXEL_W;
	int tx = px + 40;

	setfillcolor(COL_PANEL_BG);
	solidrectangle(px, 0, WIN_W - 1, WIN_H - 1);

	setfillcolor(COL_PANEL_LINE);
	solidrectangle(px, 0, px + 1, WIN_H - 1);

	setfillcolor(COL_ACCENT);
	solidrectangle(px, 0, px + 1, 150);

	setfillcolor(COL_PANEL_LINE);
	solidrectangle(tx - 8, 214, WIN_W - 40, 215);
	solidrectangle(tx - 8, 374, WIN_W - 40, 375);

	snprintf(buf, sizeof(buf), "%d", state->steps);
	draw_panel_item(tx, 92, "步数", buf, 54);

	snprintf(buf, sizeof(buf), "%d × %d", COLS, ROWS);
	draw_panel_item(tx, 252, "地图大小", buf, 38);

	snprintf(buf, sizeof(buf), "(%d, %d)", state->player_col + 1, state->player_row + 1);
	draw_panel_item(tx, 412, "当前坐标", buf, 38);
}

/* 以半透明黑色压暗整个窗口，做结算框的底衬 */
static void dim_screen(int left, int top, int right, int bottom)
{
	HDC hdc = GetImageHDC(NULL);
	BITMAPINFO bmi;
	BLENDFUNCTION bf;
	HBITMAP bmp;
	HDC mem;
	HGDIOBJ old;
	void *bits = NULL;
	DWORD pixel;

	if (hdc == NULL)
		return;

	ZeroMemory(&bmi, sizeof(bmi));
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = 1;
	bmi.bmiHeader.biHeight = 1;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;

	mem = CreateCompatibleDC(hdc);
	bmp = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
	if (bmp == NULL || bits == NULL) {
		if (bmp != NULL)
			DeleteObject(bmp);
		DeleteDC(mem);
		return;
	}

	pixel = ((DWORD)130) << 24;
	*(DWORD *)bits = pixel;

	old = SelectObject(mem, bmp);
	bf.BlendOp = AC_SRC_OVER;
	bf.BlendFlags = 0;
	bf.SourceConstantAlpha = 255;
	bf.AlphaFormat = AC_SRC_ALPHA;
	AlphaBlend(hdc, left, top, right - left, bottom - top, mem, 0, 0, 1, 1, bf);
	SelectObject(mem, old);
	DeleteObject(bmp);
	DeleteDC(mem);
}

static void draw_button(int x, int y, int w, int h, const char *label, int selected)
{
	if (selected) {
		setfillcolor(RGB(36, 86, 120));
		solidroundrect(x, y, x + w, y + h, 14, 14);
		setlinecolor(COL_ACCENT);
	} else {
		setfillcolor(RGB(42, 46, 56));
		solidroundrect(x, y, x + w, y + h, 14, 14);
		setlinecolor(RGB(62, 68, 82));
	}

	setlinestyle(PS_SOLID, 2);
	roundrect(x, y, x + w, y + h, 14, 14);

	ui_font(24, FW_BOLD);
	settextcolor(selected ? RGB(240, 250, 255) : RGB(166, 174, 190));
	outtextxy(x + (w - textwidth(label)) / 2, y + (h - textheight(label)) / 2, label);
}

static void draw_cleared(const GameState *state)
{
	char buf[64];
	int cx = WIN_W / 2;
	int cy = WIN_H / 2;
	int w = 560;
	int h = 300;
	int left = cx - w / 2;
	int top = cy - h / 2;
	int bw = 190;
	int bh = 58;
	int gap = 32;
	int by = top + h - 96;
	int bx_exit = cx - gap / 2 - bw;
	int bx_restart = cx + gap / 2;

	dim_screen(0, 0, WIN_W, WIN_H);

	setfillcolor(RGB(10, 11, 15));
	solidroundrect(left + 8, top + 10, left + w + 8, top + h + 10, 20, 20);

	setfillcolor(RGB(30, 33, 42));
	solidroundrect(left, top, left + w, top + h, 20, 20);

	setfillcolor(COL_END);
	solidrectangle(left + 20, top + 2, left + w - 20, top + 5);

	ui_font(34, FW_BOLD);
	settextcolor(COL_TEXT);
	text_center(cx, top + 44, "恭喜你到达终点！");

	snprintf(buf, sizeof(buf), "步数：%d", state->steps);
	ui_font(26, FW_NORMAL);
	settextcolor(RGB(198, 206, 220));
	text_center(cx, top + 104, buf);

	draw_button(bx_exit, by, bw, bh, "结束游戏", state->choice == CHOICE_EXIT);
	draw_button(bx_restart, by, bw, bh, "重新开始", state->choice == CHOICE_RESTART);
}

static void draw_fatal(const GameState *state)
{
	const char *msg;

	if (state->map_status == MAP_ERR_MISSING)
		msg = "地图文件缺失";
	else
		msg = "地图文件格式错误";

	setbkcolor(COL_BG);
	cleardevice();

	setfillcolor(COL_PANEL_LINE);
	solidrectangle(0, 0, WIN_W - 1, 3);

	ui_font(40, FW_BOLD);
	settextcolor(COL_WARN);
	text_center(WIN_W / 2, WIN_H / 2 - 70, msg);

	ui_font(22, FW_NORMAL);
	settextcolor(COL_TEXT_DIM);
	text_center(WIN_W / 2, WIN_H / 2 + 10, "按回车键退出游戏");
}

void render_frame(const GameState *state)
{
	setbkmode(TRANSPARENT);

	if (state->phase == PHASE_FATAL) {
		draw_fatal(state);
		return;
	}

	draw_map(state);
	draw_player(state->player_col, state->player_row);
	draw_panel(state);

	if (state->phase == PHASE_CLEARED)
		draw_cleared(state);
}
