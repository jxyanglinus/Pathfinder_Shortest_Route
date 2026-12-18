#include <graphics.h>
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "game.h"
#include "render.h"
#include "sprite.h"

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
#define COL_END         RGB(216, 174, 80)
#define COL_END_MARKER  RGB(214, 82, 82)
#define COL_COIN        RGB(240, 196, 72)
#define COL_COIN_BACK   RGB(212, 168, 58)
#define COL_COIN_HI     RGB(255, 226, 132)
#define COL_COIN_LO     RGB(170, 118, 30)
#define COL_COIN_TEXT   RGB(104, 68, 14)

#define COIN_SPIN_PERIOD_MS 2000.0
#define COIN_PI 3.14159265358979323846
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
	lf.lfQuality = NONANTIALIASED_QUALITY;
	strcpy(lf.lfFaceName, "微软雅黑");
	settextstyle(&lf);
}

static void text_center(int cx, int y, const char *text)
{
	outtextxy(cx - textwidth(text) / 2, y, text);
}

static COLORREF mix_color(COLORREF a, COLORREF b, double t)
{
	int r = (int)(GetRValue(a) * (1.0 - t) + GetRValue(b) * t + 0.5);
	int g = (int)(GetGValue(a) * (1.0 - t) + GetGValue(b) * t + 0.5);
	int bl = (int)(GetBValue(a) * (1.0 - t) + GetBValue(b) * t + 0.5);

	return RGB(r, g, bl);
}

/* 圆形金币：外圈描边、内圈高光，中间为美刀符号（静态，用于侧边栏） */
static void draw_coin(int cx, int cy, int radius)
{
	setlinestyle(PS_SOLID, 2);
	setfillcolor(COL_COIN);
	setlinecolor(COL_COIN_LO);
	solidcircle(cx, cy, radius);
	circle(cx, cy, radius);

	setlinecolor(COL_COIN_HI);
	circle(cx, cy, radius - 4);

	ui_font(radius * 3 / 2, FW_BOLD);
	settextcolor(COL_COIN_TEXT);
	outtextxy(cx - textwidth("$") / 2, cy - textheight("$") / 2, "$");
}

/* 把美刀符号水平镜像绘制到金币背面：先画到品红底色的临时位图，再翻转，
   最后用 TransparentBlt 去掉底色，不遮挡币面与高光环 */
static void draw_dollar_mirrored(int cx, int cy, int height, COLORREF fg)
{
	const COLORREF key = RGB(255, 0, 255);
	HDC screen = GetImageHDC(NULL);
	HDC mem_src;
	HDC mem_flip;
	HBITMAP src_bmp;
	HBITMAP flip_bmp;
	HGDIOBJ old_src;
	HGDIOBJ old_flip;
	HGDIOBJ old_font_src;
	HGDIOBJ old_font_flip;
	HFONT font;
	LOGFONT lf;
	SIZE sz;
	HBRUSH brush;
	RECT rc;
	int tw, th;

	if (screen == NULL)
		return;

	ZeroMemory(&lf, sizeof(lf));
	lf.lfHeight = height;
	lf.lfWeight = FW_BOLD;
	lf.lfCharSet = GB2312_CHARSET;
	lf.lfQuality = NONANTIALIASED_QUALITY;
	strcpy(lf.lfFaceName, "微软雅黑");
	font = CreateFontIndirectA(&lf);
	if (font == NULL)
		return;

	mem_src = CreateCompatibleDC(screen);
	mem_flip = CreateCompatibleDC(screen);
	if (mem_src == NULL || mem_flip == NULL) {
		if (mem_src != NULL)
			DeleteDC(mem_src);
		if (mem_flip != NULL)
			DeleteDC(mem_flip);
		DeleteObject(font);
		return;
	}

	old_font_src = SelectObject(mem_src, font);
	GetTextExtentPoint32A(mem_src, "$", 1, &sz);
	tw = sz.cx + 4;
	th = sz.cy + 4;

	src_bmp = CreateCompatibleBitmap(screen, tw, th);
	if (src_bmp == NULL) {
		SelectObject(mem_src, old_font_src);
		DeleteObject(font);
		DeleteDC(mem_src);
		DeleteDC(mem_flip);
		return;
	}
	old_src = SelectObject(mem_src, src_bmp);

	rc.left = 0;
	rc.top = 0;
	rc.right = tw;
	rc.bottom = th;
	brush = CreateSolidBrush(key);
	FillRect(mem_src, &rc, brush);
	DeleteObject(brush);
	SetBkMode(mem_src, TRANSPARENT);
	SetTextColor(mem_src, fg);
	TextOutA(mem_src, 2, 2, "$", 1);

	flip_bmp = CreateCompatibleBitmap(screen, tw, th);
	if (flip_bmp == NULL) {
		SelectObject(mem_src, old_src);
		DeleteObject(src_bmp);
		SelectObject(mem_src, old_font_src);
		DeleteObject(font);
		DeleteDC(mem_src);
		DeleteDC(mem_flip);
		return;
	}
	old_flip = SelectObject(mem_flip, flip_bmp);
	old_font_flip = SelectObject(mem_flip, font);
	SetBkMode(mem_flip, TRANSPARENT);
	/* 先铺满透明色，避免镜像翻转时留下未覆盖的边缘像素 */
	brush = CreateSolidBrush(key);
	FillRect(mem_flip, &rc, brush);
	DeleteObject(brush);
	/* 负宽度把字形水平镜像到翻转位图 */
	StretchBlt(mem_flip, tw, 0, -tw, th, mem_src, 0, 0, tw, th, SRCCOPY);

	TransparentBlt(screen, cx - tw / 2, cy - th / 2, tw, th,
		mem_flip, 0, 0, tw, th, key);

	SelectObject(mem_flip, old_flip);
	SelectObject(mem_flip, old_font_flip);
	SelectObject(mem_src, old_src);
	SelectObject(mem_src, old_font_src);
	DeleteObject(flip_bmp);
	DeleteObject(src_bmp);
	DeleteObject(font);
	DeleteDC(mem_flip);
	DeleteDC(mem_src);
}

/* 地图上的金币：绕竖直轴做立体翻转。angle 增大时左缘先转向观察者，
   即从上方俯视的逆时针方向；转到侧面时露出金币厚度并收窄 */
static void draw_coin_spin(int cx, int cy, int radius, double angle)
{
	double c = cos(angle);
	double s = sin(angle);
	double ac = fabs(c);
	int w = (int)(radius * ac + 0.5);
	int ring_w;
	int thickness = 4;
	int face_dx;
	int face_x;
	int back_x;
	double face_t;

	if (w < 1)
		w = 1;

	/* 正对观察者的面与背面在水平方向错开，露出侧边厚度 */
	face_dx = (int)(s * thickness / 2.0 + (c >= 0 ? 0.5 : -0.5));
	face_x = cx + face_dx;
	back_x = cx - face_dx;

	setlinestyle(PS_SOLID, 2);
	setfillcolor(COL_COIN_LO);
	setlinecolor(COL_COIN_LO);
	/* 沿前后两面的偏移方向连续叠放椭圆，形成贴合币面轮廓的厚度侧边 */
	if (face_x == back_x) {
		solidellipse(back_x - w, cy - radius, back_x + w, cy + radius);
	} else {
		int step = (face_x > back_x) ? 1 : -1;
		int x;
		for (x = back_x; x != face_x + step; x += step)
			solidellipse(x - w, cy - radius, x + w, cy + radius);
	}

	/* 可见面：背面比正面略暗，翻转时呈现明暗变化 */
	face_t = ac * (c >= 0 ? 1.0 : 0.85);
	setfillcolor(mix_color(COL_COIN_BACK, COL_COIN, face_t));
	setlinecolor(COL_COIN_LO);
	solidellipse(face_x - w, cy - radius, face_x + w, cy + radius);
	ellipse(face_x - w, cy - radius, face_x + w, cy + radius);

	if (w >= 3) {
		ring_w = (int)((radius - 4) * ac + 0.5);
		if (ring_w < 1)
			ring_w = 1;
		setlinecolor(mix_color(COL_COIN_LO, COL_COIN_HI, face_t));
		ellipse(face_x - ring_w, cy - (radius - 4), face_x + ring_w, cy + (radius - 4));
	}

	/* 美刀符号随币面收窄逐渐淡出，接近侧面时隐藏，避免溢出币面；
	   背面朝向观察者时符号水平镜像，呈现翻转后的样子 */
	if (w >= radius * 0.45) {
		COLORREF text_color = mix_color(COL_COIN, COL_COIN_TEXT, face_t);

		if (c >= 0) {
			ui_font(radius * 3 / 2, FW_BOLD);
			settextcolor(text_color);
			outtextxy(face_x - textwidth("$") / 2, cy - textheight("$") / 2, "$");
		} else {
			draw_dollar_mirrored(face_x, cy, radius * 3 / 2, text_color);
		}
	}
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

/* 格子内的空心方框标记，起点与终点共用同一造型 */
static void draw_cell_box(int col, int row, COLORREF color)
{
	int x = col * CELL_SIZE;
	int y = row * CELL_SIZE;
	int x2 = x + CELL_SIZE - 1;
	int y2 = y + CELL_SIZE - 1;

	setfillcolor(color);
	solidrectangle(x + 4, y + 4, x2 - 4, y + 7);
	solidrectangle(x + 4, y2 - 7, x2 - 4, y2 - 4);
	solidrectangle(x + 4, y + 4, x + 7, y2 - 4);
	solidrectangle(x2 - 7, y + 4, x2 - 4, y2 - 4);
}

static void draw_start_marker(const GameState *state)
{
	draw_cell_box(state->map.start_col, state->map.start_row, COL_START);
}

static void draw_end_marker(const GameState *state)
{
	draw_cell_box(state->map.end_col, state->map.end_row, COL_END_MARKER);
}

static void draw_map(const GameState *state)
{
	DWORD now = GetTickCount();
	double base_angle = 2.0 * COIN_PI * (double)(now % (DWORD)COIN_SPIN_PERIOD_MS) / COIN_SPIN_PERIOD_MS;
	int r, c;

	for (r = 0; r < ROWS; r++)
		for (c = 0; c < COLS; c++)
			draw_floor(c, r);

	draw_grid();

	for (r = 0; r < ROWS; r++)
		for (c = 0; c < COLS; c++)
			if (state->map.tiles[r][c] == TILE_WALL)
				draw_wall(c, r);

	for (r = 0; r < ROWS; r++)
		for (c = 0; c < COLS; c++) {
			if (state->map.tiles[r][c] == TILE_COIN) {
				/* 按行列错开相位，避免所有金币整齐划一地同步翻转 */
				double phase = (double)((r * 5 + c * 11) % 16) * (2.0 * COIN_PI / 16.0);
				draw_coin_spin(c * CELL_SIZE + CELL_SIZE / 2,
					r * CELL_SIZE + CELL_SIZE / 2, 16, base_angle + phase);
			}
		}

	/* 玩家站在起点上时不再重复绘制起点标记，避免外圈露出蓝框 */
	if (state->player_col != state->map.start_col ||
		state->player_row != state->map.start_row)
		draw_start_marker(state);

	draw_end_marker(state);
}

static COLORREF sprite_color(char ch)
{
	switch (ch) {
	case 'O':
		return RGB(24, 26, 32);
	case 'F':
		return RGB(217, 139, 74);
	case 'W':
		return RGB(242, 226, 196);
	case 'E':
		return RGB(32, 34, 40);
	case 'P':
		return RGB(226, 150, 150);
	case 'H':
		return RGB(200, 162, 100);
	case 'R':
		return RGB(178, 70, 47);
	case 'B':
		return RGB(122, 90, 56);
	case 'N':
		return RGB(85, 64, 31);
	default:
		return RGB(0, 0, 0);
	}
}

/* 把 20x20 的角色像素图按 2 倍放大绘制到网格上，朝右时水平镜像侧面图 */
static void draw_player(const GameState *state)
{
	const char *const *sprite;
	int mirror = 0;
	int x0 = state->player_col * CELL_SIZE;
	int y0 = state->player_row * CELL_SIZE;
	int y, x;

	if (state->facing == FACE_UP) {
		sprite = SPRITE_BACK;
	} else if (state->facing == FACE_LEFT || state->facing == FACE_RIGHT) {
		sprite = SPRITE_SIDE;
		mirror = (state->facing == FACE_RIGHT);
	} else {
		sprite = SPRITE_FRONT;
	}

	for (y = 0; y < SPRITE_SIZE; y++) {
		for (x = 0; x < SPRITE_SIZE; x++) {
			char ch = sprite[y][mirror ? (SPRITE_SIZE - 1 - x) : x];
			int px = x0 + x * SPRITE_SCALE;
			int py = y0 + y * SPRITE_SCALE;

			if (ch == '.')
				continue;

			setfillcolor(sprite_color(ch));
			solidrectangle(px, py, px + SPRITE_SCALE - 1, py + SPRITE_SCALE - 1);
		}
	}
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

	ui_font(22, FW_NORMAL);
	settextcolor(COL_TEXT_DIM);
	outtextxy(tx, 252, "金币收集");

	draw_coin(tx + 18, 303, 16);
	snprintf(buf, sizeof(buf), "%d / %d",
		state->coins_collected, state->map.coin_total);
	ui_font(38, FW_BOLD);
	settextcolor(COL_TEXT);
	outtextxy(tx + 46, 284, buf);

	snprintf(buf, sizeof(buf), "(%d, %d)", state->player_col, state->player_row);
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
		solidrectangle(x, y, x + w, y + h);
		setlinecolor(COL_ACCENT);
	} else {
		setfillcolor(RGB(42, 46, 56));
		solidrectangle(x, y, x + w, y + h);
		setlinecolor(RGB(62, 68, 82));
	}

	setlinestyle(PS_SOLID, 2);
	rectangle(x, y, x + w, y + h);

	ui_font(24, FW_BOLD);
	settextcolor(selected ? RGB(240, 250, 255) : RGB(166, 174, 190));
	outtextxy(x + (w - textwidth(label)) / 2, y + (h - textheight(label)) / 2, label);
}

/* 结算框与按钮的布局，绘制与鼠标命中检测共用，保证坐标一致 */
typedef struct {
	int left;
	int top;
	int w;
	int h;
	int btn_x[2];
	int btn_y;
	int btn_w;
	int btn_h;
} DialogLayout;

static void dialog_layout(DialogLayout *dl)
{
	int cx = WIN_W / 2;
	int cy = WIN_H / 2;
	int gap = 32;

	dl->w = 560;
	dl->h = 300;
	dl->left = cx - dl->w / 2;
	dl->top = cy - dl->h / 2;
	dl->btn_w = 190;
	dl->btn_h = 58;
	dl->btn_y = dl->top + dl->h - 96;
	dl->btn_x[CHOICE_EXIT] = cx - gap / 2 - dl->btn_w;
	dl->btn_x[CHOICE_RESTART] = cx + gap / 2;
}

int dialog_hit_button(int mx, int my)
{
	DialogLayout dl;
	int i;

	dialog_layout(&dl);
	for (i = 0; i < 2; i++) {
		if (mx >= dl.btn_x[i] && mx <= dl.btn_x[i] + dl.btn_w &&
			my >= dl.btn_y && my <= dl.btn_y + dl.btn_h)
			return i;
	}

	return -1;
}

static void draw_cleared(const GameState *state)
{
	char buf[64];
	char buf2[64];
	int x;
	int w1, w2;
	int text_gap = 44;
	int cx = WIN_W / 2;
	DialogLayout dl;

	dialog_layout(&dl);

	dim_screen(0, 0, WIN_W, WIN_H);

	setfillcolor(RGB(10, 11, 15));
	solidrectangle(dl.left + 8, dl.top + 10, dl.left + dl.w + 8, dl.top + dl.h + 10);

	setfillcolor(RGB(30, 33, 42));
	solidrectangle(dl.left, dl.top, dl.left + dl.w, dl.top + dl.h);

	setfillcolor(COL_END);
	solidrectangle(dl.left + 20, dl.top + 2, dl.left + dl.w - 20, dl.top + 5);

	ui_font(34, FW_BOLD);
	settextcolor(COL_TEXT);
	text_center(cx, dl.top + 44, "恭喜你到达终点！");

	snprintf(buf, sizeof(buf), "步数：%d", state->steps);
	snprintf(buf2, sizeof(buf2), "金币：%d / %d",
		state->coins_collected, state->map.coin_total);
	ui_font(26, FW_NORMAL);
	settextcolor(RGB(198, 206, 220));
	w1 = textwidth(buf);
	w2 = textwidth(buf2);
	x = cx - (w1 + text_gap + w2) / 2;
	outtextxy(x, dl.top + 104, buf);
	outtextxy(x + w1 + text_gap, dl.top + 104, buf2);

	draw_button(dl.btn_x[CHOICE_EXIT], dl.btn_y, dl.btn_w, dl.btn_h,
		"结束游戏", state->choice == CHOICE_EXIT);
	draw_button(dl.btn_x[CHOICE_RESTART], dl.btn_y, dl.btn_w, dl.btn_h,
		"重新开始", state->choice == CHOICE_RESTART);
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
	draw_player(state);
	draw_panel(state);

	if (state->phase == PHASE_CLEARED)
		draw_cleared(state);
}
