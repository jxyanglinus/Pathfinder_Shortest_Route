#include <graphics.h>
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "game.h"
#include "render.h"
#include "sprite.h"

/* 配色 */
#define COL_BG          RGB(0, 0, 0)
#define COL_UI_BG       RGB(30, 36, 48)
#define COL_UI_BORDER   RGB(58, 70, 92)
#define COL_TITLE       RGB(242, 245, 250)
#define COL_FLOOR_A     RGB(54, 61, 54)
#define COL_FLOOR_B     RGB(47, 54, 48)
#define COL_GRID        RGB(30, 35, 31)
#define COL_STONE_SEAM  RGB(26, 31, 27)
#define COL_STONE_HI    RGB(84, 94, 82)
#define COL_STONE_LO    RGB(34, 40, 35)
#define COL_STONE_PIT   RGB(22, 26, 23)
#define COL_MOSS_DARK   RGB(38, 70, 46)
#define COL_MOSS_MID    RGB(62, 106, 64)
#define COL_MOSS_LIGHT  RGB(96, 148, 84)
#define COL_MOSS_GLOW   RGB(150, 224, 138)
#define COL_WALL_TOP    RGB(66, 78, 84)
#define COL_WALL_TOP_HI RGB(98, 114, 120)
#define COL_WALL_TOP_LO RGB(40, 50, 56)
#define COL_WALL_MORTAR RGB(23, 29, 34)
#define COL_WALL_FACE   RGB(44, 54, 60)
#define COL_WALL_FACE_HI RGB(108, 126, 130)
#define COL_WALL_FACE_LO RGB(20, 26, 31)
#define COL_WALL_EDGE   RGB(14, 18, 22)
#define COL_START       RGB(74, 134, 188)
#define COL_END         RGB(216, 174, 80)
#define COL_END_MARKER  RGB(214, 82, 82)
#define COL_COIN        RGB(240, 196, 72)
#define COL_COIN_BACK   RGB(212, 168, 58)
#define COL_COIN_HI     RGB(255, 226, 132)
#define COL_COIN_LO     RGB(170, 118, 30)
#define COL_COIN_TEXT   RGB(104, 68, 14)

#define COIN_SWING_PERIOD_MS 3000.0
#define COIN_PI 3.14159265358979323846
#define COIN_SWING_AMP (COIN_PI / 3.0)
#define COL_TEXT        RGB(214, 220, 232)
#define COL_TEXT_DIM    RGB(130, 138, 156)
#define COL_ACCENT      RGB(96, 206, 255)
#define COL_WARN        RGB(232, 122, 112)
#define COL_ITEM_PORTAL       RGB(108, 92, 220)
#define COL_ITEM_PORTAL_DARK  RGB(38, 32, 78)
#define COL_ITEM_PORTAL_MID   RGB(84, 68, 190)
#define COL_ITEM_PORTAL_LIGHT RGB(150, 232, 255)
#define COL_ITEM_MAGNET       RGB(220, 76, 68)
#define COL_ITEM_MAGNET_DARK  RGB(70, 24, 22)
#define COL_ITEM_MAGNET_HI    RGB(246, 132, 120)
#define COL_ITEM_MAGNET_TIP   RGB(220, 224, 234)
#define COL_ITEM_LAMP         RGB(246, 190, 86)
#define COL_ITEM_LAMP_DARK    RGB(84, 56, 22)
#define COL_ITEM_LAMP_MID     RGB(190, 128, 44)
#define COL_ITEM_LAMP_HI      RGB(255, 248, 206)
#define COL_GROUND_SHADOW     RGB(40, 43, 37)

#define RING_RADIUS    92
#define RING_SLOT_SIZE 40

/* 地图像素贴图：每格 25×25 逻辑像素、每像素 4×4 屏幕像素，与主角像素画比例一致 */
#define TILE_PX         4
#define TILE_LP         (CELL_SIZE / TILE_PX)
#define FLOOR_VARIANTS  8
#define WALL_VARIANTS   2

/* 相机偏移，每帧渲染前由玩家所在格计算 */
static int s_cam_x = 0;
static int s_cam_y = 0;

static void ring_slot_center(int index, int *cx, int *cy)
{
	double angle = -COIN_PI / 2.0 + index * (2.0 * COIN_PI / BACKPACK_SLOTS);
	double ox = cos(angle) * RING_RADIUS;
	double oy = sin(angle) * RING_RADIUS;

	*cx = WIN_W / 2 + (int)(ox + (ox >= 0 ? 0.5 : -0.5));
	*cy = WIN_H / 2 + (int)(oy + (oy >= 0 ? 0.5 : -0.5));
}

int backpack_hit_slot(int mx, int my)
{
	int i;
	int half = RING_SLOT_SIZE / 2;

	for (i = 0; i < BACKPACK_SLOTS; i++) {
		int cx, cy;

		ring_slot_center(i, &cx, &cy);
		if (mx >= cx - half && mx <= cx + half &&
			my >= cy - half && my <= cy + half)
			return i;
	}

	return -1;
}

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

/* 圆形金币：外圈描边、内圈高光，中间为美刀符号（静态，用于右上角金币气泡） */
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

/* 道具图标：传送门为多层旋涡圆环，吸铁石为带描边与高光的 U 形磁铁，地图与背包槽位共用 */
static void draw_item_icon(int cx, int cy, int item, int r)
{
	if (item == ITEM_PORTAL) {
		int rim = (r >= 20) ? 3 : 1;
		int i;

		setlinestyle(PS_SOLID, rim);
		setfillcolor(COL_ITEM_PORTAL_DARK);
		solidcircle(cx, cy, r);
		setlinecolor(COL_ITEM_PORTAL_MID);
		circle(cx, cy, r - rim);

		setfillcolor(COL_ITEM_PORTAL);
		solidcircle(cx, cy, r * 9 / 10);

		setfillcolor(COL_ITEM_PORTAL_DARK);
		solidcircle(cx, cy, r * 7 / 10);

		setfillcolor(COL_ITEM_PORTAL_MID);
		solidcircle(cx, cy, r * 11 / 20);

		setfillcolor(COL_ITEM_PORTAL_LIGHT);
		solidcircle(cx, cy, r * 3 / 10);

		setfillcolor(RGB(236, 252, 255));
		solidcircle(cx, cy, r / 6);

		/* 左上方高光弧与环绕光点，增强旋涡层次 */
		setlinecolor(COL_ITEM_PORTAL_LIGHT);
		setlinestyle(PS_SOLID, rim);
		arc(cx - r * 4 / 5, cy - r * 4 / 5, cx + r * 4 / 5, cy + r * 4 / 5,
			COIN_PI * 1.05, COIN_PI * 1.55);

		setfillcolor(COL_ITEM_PORTAL_LIGHT);
		for (i = 0; i < 4; i++) {
			double ang = COIN_PI / 4.0 + i * COIN_PI / 2.0;
			int dx = (int)(cos(ang) * r * 0.62);
			int dy = (int)(sin(ang) * r * 0.62);
			solidcircle(cx + dx, cy + dy, r / 12 + 1);
		}
	} else if (item == ITEM_MAGNET) {
		int t = r * 2 / 5;
		int hx = r * 3 / 5;
		int top = cy - r;
		int bot = cy + r / 3;
		int ow = (r >= 20) ? 3 : 1;
		int hi_w = t / 4;

		if (t < 3)
			t = 3;
		if (hi_w < 1)
			hi_w = 1;

		/* 深色描边与底部圆角 */
		setlinestyle(PS_SOLID, t + ow * 2);
		setlinecolor(COL_ITEM_MAGNET_DARK);
		line(cx - hx, top + t / 2, cx - hx, bot);
		line(cx - hx, bot, cx + hx, bot);
		line(cx + hx, bot, cx + hx, top + t / 2);
		setfillcolor(COL_ITEM_MAGNET_DARK);
		solidcircle(cx - hx, bot, (t + ow * 2) / 2);
		solidcircle(cx + hx, bot, (t + ow * 2) / 2);

		/* 红色磁体 */
		setlinestyle(PS_SOLID, t);
		setlinecolor(COL_ITEM_MAGNET);
		line(cx - hx, top + t / 2, cx - hx, bot);
		line(cx - hx, bot, cx + hx, bot);
		line(cx + hx, bot, cx + hx, top + t / 2);
		setfillcolor(COL_ITEM_MAGNET);
		solidcircle(cx - hx, bot, t / 2);
		solidcircle(cx + hx, bot, t / 2);

		/* 磁体高光 */
		setlinestyle(PS_SOLID, hi_w);
		setlinecolor(COL_ITEM_MAGNET_HI);
		line(cx - hx - t / 5, top + t, cx - hx - t / 5, bot - t / 2);
		line(cx - hx + t / 2, bot - t / 5, cx + hx - t / 2, bot - t / 5);

		/* 银白磁极与描边 */
		setlinestyle(PS_SOLID, t + ow * 2);
		setlinecolor(COL_ITEM_MAGNET_DARK);
		line(cx - hx, top, cx - hx, top + t / 2);
		line(cx + hx, top, cx + hx, top + t / 2);
		setfillcolor(COL_ITEM_MAGNET_DARK);
		solidcircle(cx - hx, top, (t + ow * 2) / 2);
		solidcircle(cx + hx, top, (t + ow * 2) / 2);

		setlinestyle(PS_SOLID, t);
		setlinecolor(COL_ITEM_MAGNET_TIP);
		line(cx - hx, top, cx - hx, top + t / 2);
		line(cx + hx, top, cx + hx, top + t / 2);
		setfillcolor(COL_ITEM_MAGNET_TIP);
		solidcircle(cx - hx, top, t / 2);
		solidcircle(cx + hx, top, t / 2);

		setlinestyle(PS_SOLID, hi_w);
		setlinecolor(RGB(255, 255, 255));
		line(cx - hx - t / 5, top + t / 8, cx - hx - t / 5, top + t / 3);
		line(cx + hx - t / 5, top + t / 8, cx + hx - t / 5, top + t / 3);
	} else if (item == ITEM_LAMP) {
		int ow = (r >= 20) ? 3 : 1;
		int body_w = r * 7 / 10;
		int body_h = r * 8 / 10;
		int top = cy - body_h / 2;
		int bot = cy + body_h / 2;

		/* 暖色光晕 */
		setfillcolor(COL_ITEM_LAMP_MID);
		solidcircle(cx, cy, r);

		/* 提手 */
		setlinestyle(PS_SOLID, ow + 1);
		setlinecolor(COL_ITEM_LAMP_DARK);
		arc(cx - r / 3, top - r * 2 / 3, cx + r / 3, top + r / 6,
			COIN_PI, COIN_PI * 2.0);

		/* 灯帽与底座 */
		setfillcolor(COL_ITEM_LAMP_DARK);
		solidrectangle(cx - body_w / 2 - ow, top - ow,
			cx + body_w / 2 + ow, top + ow + 1);
		solidrectangle(cx - body_w / 2 - ow, bot - ow - 1,
			cx + body_w / 2 + ow, bot + ow);

		/* 灯身外框、暖黄玻璃与灯芯 */
		setlinestyle(PS_SOLID, ow + 1);
		setlinecolor(COL_ITEM_LAMP_DARK);
		setfillcolor(COL_ITEM_LAMP);
		solidroundrect(cx - body_w / 2, top, cx + body_w / 2, bot,
			body_w / 3, body_w / 3);

		setfillcolor(COL_ITEM_LAMP_HI);
		solidcircle(cx, cy, r / 4);
		setfillcolor(RGB(255, 255, 240));
		solidcircle(cx, cy, r / 8);
	}
}

/* 把美刀符号按币面横向比例缩放绘制：先画到品红底色的临时位图，背面时水平翻转，
   再用 TransparentBlt 去掉底色，使符号随翻转一起收窄、不遮挡币面与高光环 */
static void draw_dollar(int cx, int cy, int height, COLORREF fg, double scale_x, int mirror)
{
	const COLORREF key = RGB(255, 0, 255);
	HDC screen = GetImageHDC(NULL);
	HDC mem_src;
	HDC mem_flip = NULL;
	HDC src_dc;
	HBITMAP src_bmp;
	HBITMAP flip_bmp = NULL;
	HGDIOBJ old_src;
	HGDIOBJ old_flip;
	HGDIOBJ old_font_src;
	HGDIOBJ old_font_flip;
	HFONT font;
	LOGFONT lf;
	SIZE sz;
	HBRUSH brush;
	RECT rc;
	int tw, th, dest_w;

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
	if (mem_src == NULL) {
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

	src_dc = mem_src;
	if (mirror) {
		mem_flip = CreateCompatibleDC(screen);
		if (mem_flip != NULL) {
			flip_bmp = CreateCompatibleBitmap(screen, tw, th);
			if (flip_bmp != NULL) {
				old_flip = SelectObject(mem_flip, flip_bmp);
				old_font_flip = SelectObject(mem_flip, font);
				SetBkMode(mem_flip, TRANSPARENT);
				/* 先铺满透明色，避免镜像翻转时留下未覆盖的边缘像素 */
				brush = CreateSolidBrush(key);
				FillRect(mem_flip, &rc, brush);
				DeleteObject(brush);
				/* 负宽度把字形水平镜像到翻转位图 */
				StretchBlt(mem_flip, tw, 0, -tw, th, mem_src, 0, 0, tw, th, SRCCOPY);
				src_dc = mem_flip;
			}
		}
	}

	dest_w = (int)(tw * scale_x + 0.5);
	if (dest_w < 1)
		dest_w = 1;

	TransparentBlt(screen, cx - dest_w / 2, cy - th / 2, dest_w, th,
		src_dc, 0, 0, tw, th, key);

	if (flip_bmp != NULL) {
		SelectObject(mem_flip, old_flip);
		SelectObject(mem_flip, old_font_flip);
		DeleteObject(flip_bmp);
	}
	if (mem_flip != NULL)
		DeleteDC(mem_flip);
	SelectObject(mem_src, old_src);
	SelectObject(mem_src, old_font_src);
	DeleteObject(src_bmp);
	DeleteObject(font);
	DeleteDC(mem_src);
}

/* 地图上的金币：绕竖直轴做小幅立体摆动。angle 为当前偏转角，增大时左缘先转向观察者，
   即从上方俯视的逆时针方向；偏转时币面收窄并露出金币厚度 */
static void draw_coin_spin(int cx, int cy, int radius, double angle)
{
	double c = cos(angle);
	double s = sin(angle);
	double ac = fabs(c);
	int w = (int)(radius * ac + 0.5);
	int lw = (radius >= 24) ? 3 : 2;
	int thickness = radius / 4;
	int rim = radius / 5;
	int ring_w;
	int face_dx;
	int face_x;
	int back_x;
	double face_t;

	if (thickness < 2)
		thickness = 2;
	if (w < 1)
		w = 1;

	/* 正对观察者的面与背面在水平方向错开，露出侧边厚度 */
	face_dx = (int)(s * thickness / 2.0 + (c >= 0 ? 0.5 : -0.5));
	face_x = cx + face_dx;
	back_x = cx - face_dx;

	setlinestyle(PS_SOLID, lw);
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

	if (w >= rim + 2) {
		ring_w = (int)((radius - rim) * ac + 0.5);
		if (ring_w < 1)
			ring_w = 1;
		setlinecolor(mix_color(COL_COIN_LO, COL_COIN_HI, face_t));
		setlinestyle(PS_SOLID, (radius >= 24) ? 2 : 1);
		ellipse(face_x - ring_w, cy - (radius - rim), face_x + ring_w, cy + (radius - rim));

		if (w >= rim * 2 + 2) {
			int inner_w = (int)((radius - rim * 2) * ac + 0.5);
			if (inner_w < 1)
				inner_w = 1;
			setlinecolor(mix_color(COL_COIN_LO, COL_COIN_HI, face_t * 0.45));
			ellipse(face_x - inner_w, cy - (radius - rim * 2),
				face_x + inner_w, cy + (radius - rim * 2));
		}
	}

	/* 左上方高光斑，增强金属质感 */
	if (w >= rim * 2) {
		int gx = face_x - w * 2 / 5;
		int gy = cy - radius * 2 / 5;
		int gw = radius / 8;
		int gh = radius / 12;
		setfillcolor(mix_color(COL_COIN_HI, RGB(255, 255, 255), 0.35 * face_t));
		solidellipse(gx - gw, gy - gh, gx + gw, gy + gh);
	}

	/* 美刀符号与币面同步横向收窄、随明暗淡出；背面朝向观察者时水平镜像 */
	draw_dollar(face_x, cy, radius * 3 / 2,
		mix_color(COL_COIN, COL_COIN_TEXT, face_t), ac, c < 0);
}

/* 地图像素贴图缓存：地板与墙体按变体预先生成一次，绘制时整格贴图 */
static IMAGE *s_floor_tiles[FLOOR_VARIANTS];
static IMAGE *s_wall_tiles[16 * WALL_VARIANTS];
static int s_tiles_ready = 0;

/* 确定性哈希：让每个格子的变体、苔藓与裂纹稳定分布，不随帧闪烁 */
static unsigned int tile_hash(int c, int r, unsigned int salt)
{
	unsigned int h = (unsigned int)(c * 374761393) ^ (unsigned int)(r * 668265263) ^
		(salt * 2246822519u);

	h ^= h >> 13;
	h *= 1274126177u;
	h ^= h >> 16;
	return h;
}

/* 在当前工作图像内按逻辑像素（4x4）填充矩形 */
static void tile_px(int lx, int ly, int lw, int lh, COLORREF col)
{
	setfillcolor(col);
	solidrectangle(lx * TILE_PX, ly * TILE_PX,
		(lx + lw) * TILE_PX - 1, (ly + lh) * TILE_PX - 1);
}

static void tile_px_clip(int lx, int ly, int lw, int lh, COLORREF col,
	int clip_l, int clip_t, int clip_r, int clip_b)
{
	int x0 = lx;
	int y0 = ly;
	int x1 = lx + lw;
	int y1 = ly + lh;

	if (x0 < clip_l)
		x0 = clip_l;
	if (y0 < clip_t)
		y0 = clip_t;
	if (x1 > clip_r)
		x1 = clip_r;
	if (y1 > clip_b)
		y1 = clip_b;
	if (x0 >= x1 || y0 >= y1)
		return;
	tile_px(x0, y0, x1 - x0, y1 - y0, col);
}

/* 抖动边缘的苔藓斑块：中心偏亮、外圈偏暗 */
static void tile_moss_blob(int cx, int cy, int radius, unsigned int seed,
	int clip_l, int clip_t, int clip_r, int clip_b)
{
	int dx, dy;

	for (dy = -radius; dy <= radius; dy++)
		for (dx = -radius; dx <= radius; dx++) {
			int d2 = dx * dx + dy * dy;
			int x = cx + dx;
			int y = cy + dy;
			unsigned int h;
			COLORREF col;

			if (d2 > radius * radius)
				continue;
			h = tile_hash(x, y, seed);
			if (h % 6 == 0)
				continue;
			if (d2 <= (radius - 1) * (radius - 1) && (h & 3) != 0)
				col = COL_MOSS_MID;
			else
				col = COL_MOSS_DARK;
			if (d2 <= 1 && (h & 1))
				col = COL_MOSS_LIGHT;
			tile_px_clip(x, y, 1, 1, col, clip_l, clip_t, clip_r, clip_b);
		}
}

/* 随机游走的石面裂纹，带少量分叉 */
static void tile_crack(int x, int y, int steps, unsigned int seed,
	int clip_l, int clip_t, int clip_r, int clip_b)
{
	int i;

	for (i = 0; i < steps; i++) {
		unsigned int h = tile_hash(x + i * 3, y, seed + (unsigned int)i);
		int dir = (int)(h % 3) - 1;

		tile_px_clip(x, y, 1, 1, COL_STONE_PIT, clip_l, clip_t, clip_r, clip_b);
		if (h % 5 == 0)
			tile_px_clip(x + (dir >= 0 ? 1 : -1), y + 1, 1, 1,
				COL_STONE_PIT, clip_l, clip_t, clip_r, clip_b);
		x += dir;
		y += (int)((h >> 4) % 2);
		if (x < clip_l + 1 || x > clip_r - 2 || y > clip_b - 2)
			break;
	}
}

/* 地板贴图：苔藓遗迹石板，外圈接缝与倒角形成网格感，内部错落石板缝、裂纹与苔藓 */
static void build_floor_tile(int variant)
{
	unsigned int seed = (unsigned int)(variant * 7919 + 13);
	COLORREF base = mix_color(COL_FLOOR_A, COL_FLOOR_B, (double)(variant % 4) / 4.0);
	int bands[4];
	int nb = 0;
	int i, b;
	int x, y;

	tile_px(0, 0, TILE_LP, TILE_LP, base);

	/* 外圈接缝与内圈明暗倒角 */
	for (i = 0; i < TILE_LP; i++) {
		tile_px(i, 0, 1, 1, mix_color(base, COL_STONE_SEAM, 0.75));
		tile_px(0, i, 1, 1, mix_color(base, COL_STONE_SEAM, 0.75));
		tile_px(i, TILE_LP - 1, 1, 1, COL_STONE_SEAM);
		tile_px(TILE_LP - 1, i, 1, 1, COL_STONE_SEAM);
	}
	for (i = 1; i < TILE_LP - 1; i++) {
		tile_px(i, 1, 1, 1, mix_color(base, COL_STONE_HI, 0.38));
		tile_px(1, i, 1, 1, mix_color(base, COL_STONE_HI, 0.30));
		tile_px(i, TILE_LP - 2, 1, 1, mix_color(base, COL_STONE_LO, 0.65));
		tile_px(TILE_LP - 2, i, 1, 1, mix_color(base, COL_STONE_LO, 0.55));
	}

	/* 横向石板缝按变体错落，缝间再插入错开的竖向石缝 */
	bands[nb++] = 0;
	if (variant % 3 == 0) {
		bands[nb++] = 12;
	} else if (variant % 3 == 1) {
		bands[nb++] = 8;
		bands[nb++] = 17;
	} else {
		bands[nb++] = 9;
		bands[nb++] = 18;
	}
	bands[nb] = TILE_LP;

	for (b = 0; b < nb; b++) {
		int top = bands[b];
		int bottom = bands[b + 1];
		int vx;
		int y0, y1;

		if (top > 0) {
			for (x = 1; x < TILE_LP - 1; x++) {
				tile_px(x, top, 1, 1, COL_STONE_SEAM);
				if (tile_hash(x, top, seed) % 4 != 0)
					tile_px(x, top + 1, 1, 1, mix_color(base, COL_STONE_LO, 0.45));
				if (top + 2 < bottom && tile_hash(x, top, seed + 3) % 5 != 0)
					tile_px(x, top - 1, 1, 1, mix_color(base, COL_STONE_HI, 0.32));
			}
		}

		vx = 6 + (int)(tile_hash(variant, b, seed + 29) % 12);
		y0 = top + (top > 0 ? 1 : 2);
		y1 = bottom - (bottom < TILE_LP ? 1 : 2);
		for (y = y0; y < y1; y++) {
			tile_px(vx, y, 1, 1, COL_STONE_SEAM);
			if (vx + 1 < TILE_LP - 1 && tile_hash(vx, y, seed + 5) % 5 != 0)
				tile_px(vx + 1, y, 1, 1, mix_color(base, COL_STONE_LO, 0.40));
			if (vx - 1 > 0 && tile_hash(vx, y, seed + 7) % 6 != 0)
				tile_px(vx - 1, y, 1, 1, mix_color(base, COL_STONE_HI, 0.26));
		}
	}

	/* 裂纹 */
	if (variant % 2 == 0 || variant >= 6) {
		unsigned int h = tile_hash(variant, 3, seed + 41);

		tile_crack(3 + (int)(h % 18), 3 + (int)((h >> 5) % 14),
			5 + (int)((h >> 9) % 4), seed + 43, 2, 2, TILE_LP - 1, TILE_LP - 1);
	}

	/* 苔藓：变体越靠后越浓密 */
	{
		int moss_count = (variant < 3) ? 1 : (variant < 6 ? 2 : 3);
		int k;

		for (k = 0; k < moss_count; k++) {
			unsigned int h = tile_hash(variant, k, seed + 61);
			int mx = 3 + (int)(h % 19);
			int my = 3 + (int)((h >> 6) % 19);
			int mr = (variant >= 6) ? 3 : 2;

			tile_moss_blob(mx, my, mr, seed + 67 + (unsigned int)k * 13,
				1, 1, TILE_LP - 1, TILE_LP - 1);
		}
	}

	/* 小石粒与坑点 */
	{
		int k;

		for (k = 0; k < 4; k++) {
			unsigned int h = tile_hash(variant, k, seed + 83);
			int px = 3 + (int)(h % 19);
			int py = 3 + (int)((h >> 7) % 19);

			if (h % 3 == 0)
				tile_px(px, py, 1, 1, COL_STONE_PIT);
			else
				tile_px(px, py, 1, 1, mix_color(base, COL_STONE_HI, 0.55));
		}
	}
}

/* 墙体贴图：顶面砖块 + 朝向空地的立面，按四邻墙位掩码拼接；mask 位 1/2/4/8 表示北/东/南/西为墙 */
static void build_wall_tile(int mask, int variant)
{
	unsigned int seed = (unsigned int)(mask * 131 + variant * 17 + 5);
	int open_n = (mask & 1) == 0;
	int open_e = (mask & 2) == 0;
	int open_s = (mask & 4) == 0;
	int open_w = (mask & 8) == 0;
	int top_end = open_s ? 18 : TILE_LP;
	COLORREF top_base = mix_color(COL_WALL_TOP, COL_WALL_TOP_HI,
		variant == 0 ? 0.0 : 0.10);
	int y, x, course;

	tile_px(0, 0, TILE_LP, top_end, top_base);

	/* 顶面砖块：每 6 行一层，层内错缝 */
	for (course = 0; course * 6 < top_end; course++) {
		int cy = course * 6;
		int ch = top_end - cy;
		int seam1, seam2;

		if (ch > 6)
			ch = 6;
		if (ch >= 2) {
			for (x = 0; x < TILE_LP; x++) {
				if (tile_hash(x, cy, seed + 11) % 5 != 0)
					tile_px(x, cy, 1, 1, mix_color(top_base, COL_WALL_TOP_HI, 0.52));
				if (ch >= 3)
					tile_px(x, cy + ch - 1, 1, 1, COL_WALL_MORTAR);
			}
		}
		if (ch >= 4) {
			unsigned int h = tile_hash(course, variant, seed + 23);

			seam1 = 4 + (int)(h % 7);
			seam2 = 13 + (int)((h >> 6) % 7);
			for (y = cy + 1; y < cy + ch - 1; y++) {
				tile_px(seam1, y, 1, 1, COL_WALL_MORTAR);
				tile_px(seam2, y, 1, 1, COL_WALL_MORTAR);
				if (tile_hash(seam1, y, seed) % 4 == 0)
					tile_px(seam1 + 1, y, 1, 1, mix_color(top_base, COL_WALL_TOP_HI, 0.30));
			}
			for (x = 1; x < TILE_LP - 1; x++) {
				if (tile_hash(x, cy + ch - 2, seed + 31) % 7 == 0)
					tile_px(x, cy + ch - 2, 1, 1, mix_color(top_base, COL_WALL_TOP_LO, 0.55));
				if (tile_hash(x, cy + 2, seed + 37) % 9 == 0)
					tile_px(x, cy + 2, 2, 1, mix_color(top_base, COL_WALL_TOP_HI, 0.35));
			}
		}
	}
	if (!open_s) {
		for (x = 0; x < TILE_LP; x++)
			tile_px(x, TILE_LP - 1, 1, 1, COL_WALL_MORTAR);
	}

	/* 顶面右缘竖向砖缝，使相邻墙体块面清晰 */
	for (y = 0; y < top_end; y++) {
		if (tile_hash(TILE_LP - 1, y, seed + 43) % 6 != 0)
			tile_px(TILE_LP - 1, y, 1, 1, COL_WALL_MORTAR);
	}

	/* 顶面裂纹 */
	if ((mask + variant) % 3 == 0) {
		unsigned int h = tile_hash(mask, variant, seed + 47);

		tile_crack(4 + (int)(h % 14), 3 + (int)((h >> 5) % 9),
			4 + (int)((h >> 9) % 3), seed + 53, 2, 2, TILE_LP - 1, top_end - 1);
	}

	/* 顶面苔藓：贴近边缘与砖缝分布 */
	{
		int count = 1 + (int)(tile_hash(mask, variant, seed + 59) % 2);
		int k;

		for (k = 0; k < count; k++) {
			unsigned int h = tile_hash(mask, variant + k, seed + 61);
			int mx = 2 + (int)(h % 21);
			int my = 2 + (int)((h >> 6) % (top_end > 6 ? top_end - 4 : 4));

			tile_moss_blob(mx, my, 2 + (int)((h >> 11) % 2),
				seed + 67 + (unsigned int)k * 17, 1, 1, TILE_LP - 1, top_end - 1);
		}
	}

	/* 朝向空地的侧边描边与倒角 */
	if (open_n) {
		for (x = 0; x < TILE_LP; x++) {
			tile_px(x, 0, 1, 1, COL_WALL_EDGE);
			if (top_end > 2)
				tile_px(x, 1, 1, 1, mix_color(top_base, COL_WALL_TOP_HI, 0.35));
		}
	}
	if (open_w) {
		for (y = 0; y < top_end; y++) {
			tile_px(0, y, 1, 1, COL_WALL_EDGE);
			tile_px(1, y, 1, 1, mix_color(top_base, COL_WALL_TOP_HI, 0.28));
		}
	}
	if (open_e) {
		for (y = 0; y < top_end; y++) {
			tile_px(TILE_LP - 1, y, 1, 1, COL_WALL_EDGE);
			tile_px(TILE_LP - 2, y, 1, 1, mix_color(top_base, COL_WALL_TOP_LO, 0.45));
		}
	}

	/* 下方朝向空地时的墙体立面：顶沿受光棱线、砖缝、底部阴影与垂挂苔藓 */
	if (open_s) {
		int fy = top_end;
		int sx1, sx2;
		unsigned int h;

		tile_px(0, fy, TILE_LP, TILE_LP - fy, COL_WALL_FACE);

		for (x = 0; x < TILE_LP; x++)
			tile_px(x, fy, 1, 1, mix_color(COL_WALL_FACE_HI, COL_WALL_TOP_HI,
				tile_hash(x, fy, seed + 71) % 4 == 0 ? 0.15 : 0.0));

		h = tile_hash(mask, variant, seed + 73);
		sx1 = 5 + (int)(h % 5);
		sx2 = 15 + (int)((h >> 5) % 6);

		/* 上层砖块竖缝（行 19~21）与横缝（行 22） */
		for (y = fy + 1; y < fy + 4; y++) {
			tile_px(sx1, y, 1, 1, COL_WALL_FACE_LO);
			tile_px(sx2, y, 1, 1, COL_WALL_FACE_LO);
		}
		for (x = 0; x < TILE_LP; x++) {
			tile_px(x, fy + 4, 1, 1, COL_WALL_FACE_LO);
			if (tile_hash(x, fy + 4, seed + 77) % 5 == 0)
				tile_px(x, fy + 5, 1, 1, mix_color(COL_WALL_FACE, COL_WALL_FACE_HI, 0.25));
		}
		/* 下层砖块竖缝（行 23）与底部暗影（行 24） */
		for (y = fy + 5; y < TILE_LP - 1; y++) {
			tile_px(sx1 + 2, y, 1, 1, COL_WALL_FACE_LO);
			tile_px(sx2 - 2, y, 1, 1, COL_WALL_FACE_LO);
		}
		for (x = 0; x < TILE_LP; x++)
			tile_px(x, TILE_LP - 1, 1, 1, COL_WALL_FACE_LO);

		/* 垂挂苔藓与藤蔓 */
		{
			int k;
			int strands = 2 + (int)(tile_hash(mask, variant, seed + 79) % 2);

			for (k = 0; k < strands; k++) {
				unsigned int vh = tile_hash(mask, variant + k * 7, seed + 83);
				int vx = 2 + (int)(vh % (TILE_LP - 4));
				int len = 2 + (int)((vh >> 6) % 5);
				int j;

				if (len > TILE_LP - 2 - fy)
					len = TILE_LP - 2 - fy;
				for (j = 0; j < len; j++) {
					int yy = fy + 1 + j;
					int xx = vx + ((j > 2 && ((vh >> (j + 8)) & 1)) ? 1 : 0);

					if (xx >= TILE_LP - 1)
						xx = TILE_LP - 2;
					tile_px(xx, yy, 1, 1, j < 2 ? COL_MOSS_MID : COL_MOSS_DARK);
				}
			}
		}

		if (open_w) {
			for (y = fy; y < TILE_LP; y++)
				tile_px(0, y, 1, 1, COL_WALL_EDGE);
		}
		if (open_e) {
			for (y = fy; y < TILE_LP; y++)
				tile_px(TILE_LP - 1, y, 1, 1, COL_WALL_EDGE);
		}
	}
}

static void ensure_tiles_ready(void)
{
	int i, m, v;

	if (s_tiles_ready)
		return;

	for (i = 0; i < FLOOR_VARIANTS; i++) {
		s_floor_tiles[i] = new IMAGE(CELL_SIZE, CELL_SIZE);
		SetWorkingImage(s_floor_tiles[i]);
		build_floor_tile(i);
	}
	for (m = 0; m < 16; m++) {
		for (v = 0; v < WALL_VARIANTS; v++) {
			IMAGE *img = new IMAGE(CELL_SIZE, CELL_SIZE);

			s_wall_tiles[m * WALL_VARIANTS + v] = img;
			SetWorkingImage(img);
			build_wall_tile(m, v);
		}
	}
	SetWorkingImage(NULL);
	s_tiles_ready = 1;
}

/* 计算当前镜头下可见的格子范围，并对地图边界做裁剪；大尺寸地图只绘制可见区域 */
static void visible_cell_range(const GameState *state, int *c0, int *c1, int *r0, int *r1)
{
	int cc0 = (-s_cam_x) / CELL_SIZE - 1;
	int cc1 = (WIN_W - s_cam_x) / CELL_SIZE + 1;
	int rr0 = (-s_cam_y) / CELL_SIZE - 1;
	int rr1 = (WIN_H - s_cam_y) / CELL_SIZE + 1;

	if (cc0 < 0)
		cc0 = 0;
	if (rr0 < 0)
		rr0 = 0;
	if (cc1 >= state->map.cols)
		cc1 = state->map.cols - 1;
	if (rr1 >= state->map.rows)
		rr1 = state->map.rows - 1;
	*c0 = cc0;
	*c1 = cc1;
	*r0 = rr0;
	*r1 = rr1;
}

/* 四邻墙位掩码：地图外按墙体处理，使边界墙自然衔接；位 1/2/4/8 为北/东/南/西 */
static int wall_neighbor_mask(const GameState *state, int c, int r)
{
	int mask = 0;

	if (r - 1 < 0 || state->map.tiles[r - 1][c] == TILE_WALL)
		mask |= 1;
	if (c + 1 >= state->map.cols || state->map.tiles[r][c + 1] == TILE_WALL)
		mask |= 2;
	if (r + 1 >= state->map.rows || state->map.tiles[r + 1][c] == TILE_WALL)
		mask |= 4;
	if (c - 1 < 0 || state->map.tiles[r][c - 1] == TILE_WALL)
		mask |= 8;
	return mask;
}

/* 在屏幕坐标下按逻辑像素（4x4）填充矩形 */
static void screen_px(int x0, int y0, int lx, int ly, int lw, int lh, COLORREF col)
{
	setfillcolor(col);
	solidrectangle(x0 + lx * TILE_PX, y0 + ly * TILE_PX,
		x0 + (lx + lw) * TILE_PX - 1, y0 + (ly + lh) * TILE_PX - 1);
}

/* 起终点标记：像素符文空心方框，蓝起红终，四边中点带脉动光点 */
static void draw_cell_marker(int col, int row, int is_end, unsigned long now)
{
	int x0 = col * CELL_SIZE + s_cam_x;
	int y0 = row * CELL_SIZE + s_cam_y;
	COLORREF base = is_end ? COL_END_MARKER : COL_START;
	COLORREF light = mix_color(base, RGB(255, 255, 255), 0.45);
	COLORREF dark = mix_color(base, RGB(0, 0, 0), 0.48);
	COLORREF glow;
	double pulse = 0.5 + 0.5 * sin((double)(now % 2400) / 2400.0 * 2.0 * COIN_PI);

	/* 外框占 2..22，厚 2 逻辑像素（8px），中空保持地板可见 */
	screen_px(x0, y0, 2, 2, 21, 2, base);
	screen_px(x0, y0, 2, 21, 21, 2, base);
	screen_px(x0, y0, 2, 4, 2, 17, base);
	screen_px(x0, y0, 21, 4, 2, 17, base);

	/* 倒角高光与暗边 */
	screen_px(x0, y0, 2, 2, 21, 1, light);
	screen_px(x0, y0, 2, 2, 1, 17, light);
	screen_px(x0, y0, 2, 22, 21, 1, dark);
	screen_px(x0, y0, 22, 4, 1, 19, dark);

	/* 内圈阴刻 */
	screen_px(x0, y0, 4, 4, 17, 1, dark);
	screen_px(x0, y0, 4, 20, 17, 1, dark);
	screen_px(x0, y0, 4, 4, 1, 17, dark);
	screen_px(x0, y0, 20, 4, 1, 17, dark);

	/* 四角缺口装饰 */
	screen_px(x0, y0, 2, 2, 2, 2, light);
	screen_px(x0, y0, 21, 2, 2, 2, light);
	screen_px(x0, y0, 2, 21, 2, 2, dark);
	screen_px(x0, y0, 21, 21, 2, 2, dark);

	/* 四边中点脉动符文点 */
	glow = mix_color(base, RGB(255, 255, 255), 0.35 + 0.5 * pulse);
	screen_px(x0, y0, 12, 2, 1, 2, glow);
	screen_px(x0, y0, 12, 21, 1, 2, glow);
	screen_px(x0, y0, 2, 12, 2, 1, glow);
	screen_px(x0, y0, 21, 12, 2, 1, glow);
}

/* 苔藓微光：墙体顶面与浓苔藓地板上按格确定性散布 1 个缓慢明灭的光点 */
static void draw_moss_glow(const GameState *state, unsigned long now,
	int c0, int c1, int r0, int r1)
{
	int r, c;

	for (r = r0; r <= r1; r++)
		for (c = c0; c <= c1; c++) {
			int is_wall = (state->map.tiles[r][c] == TILE_WALL);
			unsigned int h;
			int lx, ly, x, y;
			double pulse;
			COLORREF col;

			if (!is_wall) {
				int fv = (int)(tile_hash(c, r, 7) % FLOOR_VARIANTS);

				if (fv < 6)
					continue;
			}

			h = tile_hash(c, r, 131);
			lx = 3 + (int)((h >> 3) % 19);
			ly = is_wall ? (2 + (int)((h >> 9) % 14)) : (3 + (int)((h >> 9) % 19));
			x = c * CELL_SIZE + s_cam_x + lx * TILE_PX;
			y = r * CELL_SIZE + s_cam_y + ly * TILE_PX;
			pulse = 0.5 + 0.5 * sin((double)(now % 2600) / 2600.0 * 2.0 * COIN_PI +
				(double)(h % 100) * 0.0628);
			col = mix_color(COL_MOSS_DARK, COL_MOSS_GLOW, 0.15 + 0.55 * pulse);
			setfillcolor(col);
			solidrectangle(x, y, x + TILE_PX - 1, y + TILE_PX - 1);
		}
}

/* 空气中缓慢漂浮的孢子光尘：位置由时间确定性计算，限制在地图可见范围内 */
static void draw_drifting_spores(const GameState *state, unsigned long now)
{
	int mx0 = s_cam_x;
	int my0 = s_cam_y;
	int x0 = mx0 > 0 ? mx0 : 0;
	int y0 = my0 > 0 ? my0 : 0;
	int x1 = mx0 + map_pixel_w(&state->map) < WIN_W ?
		mx0 + map_pixel_w(&state->map) : WIN_W;
	int y1 = my0 + map_pixel_h(&state->map) < WIN_H ?
		my0 + map_pixel_h(&state->map) : WIN_H;
	int w = x1 - x0;
	int h = y1 - y0;
	double sec = (double)(now % 1000000) / 1000.0;
	int i;

	if (w <= 0 || h <= 0)
		return;

	for (i = 0; i < 18; i++) {
		unsigned int hs = tile_hash(i, 3, 211);
		double speed = 4.0 + (double)(hs % 7);
		double px = (double)(hs % 1000) / 1000.0 * (double)w + sec * speed;
		double py = (double)((hs >> 10) % 1000) / 1000.0 * (double)h -
			sec * (speed * 0.35);
		double sway = sin(sec * 0.9 + (double)i * 1.7) * 6.0;
		double twinkle;
		COLORREF col;
		int x, y;

		px = fmod(px + sway, (double)w);
		if (px < 0.0)
			px += w;
		py = fmod(py, (double)h);
		if (py < 0.0)
			py += h;
		x = x0 + (int)px;
		y = y0 + (int)py;
		twinkle = 0.5 + 0.5 * sin(sec * 1.6 + (double)i * 2.3);
		col = mix_color(COL_MOSS_DARK, COL_MOSS_GLOW, 0.18 + 0.30 * twinkle);
		setfillcolor(col);
		if (i % 5 == 0)
			solidrectangle(x, y, x + 2, y + 2);
		else
			solidrectangle(x, y, x + 1, y + 1);
	}
}

static void draw_map(const GameState *state)
{
	/* 局内菜单暂停时冻结金币摆动、苔藓微光与孢子漂浮 */
	unsigned long now = anim_time_now(state);
	double t = (double)(now % (unsigned long)COIN_SWING_PERIOD_MS) /
		COIN_SWING_PERIOD_MS;
	int r, c;
	int c0, c1, r0, r1;

	ensure_tiles_ready();
	visible_cell_range(state, &c0, &c1, &r0, &r1);

	/* 地板：预生成像素贴图按格拼接，接缝与倒角形成网格感 */
	for (r = r0; r <= r1; r++)
		for (c = c0; c <= c1; c++) {
			int x = c * CELL_SIZE + s_cam_x;
			int y = r * CELL_SIZE + s_cam_y;
			int fv = (int)(tile_hash(c, r, 7) % FLOOR_VARIANTS);

			putimage(x, y, s_floor_tiles[fv]);
		}

	/* 墙体：按四邻墙位掩码选择带立面、描边与砖块的预生成贴图 */
	for (r = r0; r <= r1; r++)
		for (c = c0; c <= c1; c++) {
			if (state->map.tiles[r][c] == TILE_WALL) {
				int x = c * CELL_SIZE + s_cam_x;
				int y = r * CELL_SIZE + s_cam_y;
				int mask = wall_neighbor_mask(state, c, r);
				int wv = (int)(tile_hash(c, r, 19) % WALL_VARIANTS);

				putimage(x, y, s_wall_tiles[mask * WALL_VARIANTS + wv]);
			}
		}

	/* 轻微环境动效：苔藓微光与漂浮孢子 */
	draw_moss_glow(state, now, c0, c1, r0, r1);
	draw_drifting_spores(state, now);

	for (r = r0; r <= r1; r++)
		for (c = c0; c <= c1; c++) {
			char tile = state->map.tiles[r][c];

			if (tile == TILE_PORTAL || tile == TILE_MAGNET || tile == TILE_LAMP) {
				int cx = c * CELL_SIZE + CELL_SIZE / 2 + s_cam_x;
				int cy = r * CELL_SIZE + CELL_SIZE / 2 + s_cam_y;

				setfillcolor(COL_GROUND_SHADOW);
				solidellipse(cx - 26, cy + 22, cx + 26, cy + 38);
				draw_item_icon(cx, cy, tile_to_item(tile), 30);
			}
		}

	for (r = r0; r <= r1; r++)
		for (c = c0; c <= c1; c++) {
			if (state->map.tiles[r][c] == TILE_COIN) {
				/* 按行列错开相位，避免所有金币整齐划一地同步摆动 */
				double phase = (double)((r * 5 + c * 11) % 16) * (2.0 * COIN_PI / 16.0);
				double angle = COIN_SWING_AMP * sin(2.0 * COIN_PI * t + phase);
				int cx = c * CELL_SIZE + CELL_SIZE / 2 + s_cam_x;
				int cy = r * CELL_SIZE + CELL_SIZE / 2 + s_cam_y;

				setfillcolor(COL_GROUND_SHADOW);
				solidellipse(cx - 22, cy + 24, cx + 22, cy + 36);
				draw_coin_spin(cx, cy, 30, angle);
			}
		}

	/* 玩家站在起点上时不再重复绘制起点标记，避免外圈露出蓝框 */
	if (state->player_col != state->map.start_col ||
		state->player_row != state->map.start_row)
		draw_cell_marker(state->map.start_col, state->map.start_row, 0, now);

	draw_cell_marker(state->map.end_col, state->map.end_row, 1, now);
}

/* 吸铁石吸附中的飞行金币：按缓入曲线加速飞向主角并逐渐缩小，暂停时冻结 */
static void draw_magnet_coins(const GameState *state)
{
	unsigned long now = anim_time_now(state);
	double pwx, pwy;
	int pcx, pcy;
	int i;

	if (state->magnet_fly_count <= 0 || state->magnet_fly_start == 0)
		return;

	player_render_center(state, now, &pwx, &pwy);
	pcx = (int)(pwx + s_cam_x + 0.5);
	pcy = (int)(pwy + s_cam_y + 0.5);

	for (i = 0; i < state->magnet_fly_count; i++) {
		int dur = state->magnet_fly_dur[i];
		unsigned long elapsed;
		double t, eased;
		int sx, sy, cx, cy;
		double radius, angle;

		if (dur <= 0)
			continue;
		elapsed = now >= state->magnet_fly_start ? now - state->magnet_fly_start : 0;
		if (elapsed >= (unsigned long)dur)
			continue;

		t = (double)elapsed / (double)dur;
		eased = t * t;
		sx = state->magnet_fly_col[i] * CELL_SIZE + CELL_SIZE / 2 + s_cam_x;
		sy = state->magnet_fly_row[i] * CELL_SIZE + CELL_SIZE / 2 + s_cam_y;
		cx = sx + (int)((pcx - sx) * eased + (pcx >= sx ? 0.5 : -0.5));
		cy = sy + (int)((pcy - sy) * eased + (pcy >= sy ? 0.5 : -0.5));
		radius = 30.0 * (1.0 - 0.55 * t);
		angle = t * 4.0 * COIN_PI +
			(double)((state->magnet_fly_row[i] * 5 + state->magnet_fly_col[i] * 11) % 16) *
			(2.0 * COIN_PI / 16.0);
		draw_coin_spin(cx, cy, (int)(radius + 0.5), angle);
	}
}

static COLORREF sprite_color(char ch)
{
	switch (ch) {
	case 'O':
		return RGB(24, 26, 32);
	case 'F':
		return RGB(217, 139, 74);
	case 'L':
		return RGB(246, 190, 112);
	case 'D':
		return RGB(164, 92, 40);
	case 'W':
		return RGB(242, 226, 196);
	case 'E':
		return RGB(32, 34, 40);
	case 'K':
		return RGB(250, 252, 255);
	case 'P':
		return RGB(226, 150, 150);
	case 'H':
		return RGB(200, 162, 100);
	case 'R':
		return RGB(178, 70, 47);
	case 'r':
		return RGB(232, 112, 90);
	case 'B':
		return RGB(122, 90, 56);
	case 'b':
		return RGB(160, 120, 76);
	case 'N':
		return RGB(85, 64, 31);
	default:
		return RGB(0, 0, 0);
	}
}

/* 传送门裁剪：下沉与升起时角色位于门体前沿之上，仅隐藏门底边缘以下的像素 */
static int s_portal_clip_mode = 0;
static double s_portal_clip_cy = 0.0;

static int portal_sprite_hidden(int py)
{
	if (s_portal_clip_mode == 0)
		return 0;
	return ((double)py + SPRITE_SCALE * 0.5) > (s_portal_clip_cy + PORTAL_GROUND_RY);
}

/* 绘制单个角色像素块：dx/dy 为屏幕像素偏移，朝右时水平镜像源坐标 */
static void draw_sprite_pixel(int x0, int y0, int mirror, int sx, int sy, char ch, int dx, int dy)
{
	int px, py;

	if (ch == '.')
		return;

	px = x0 + (mirror ? (SPRITE_SIZE - 1 - sx) : sx) * SPRITE_SCALE + dx;
	py = y0 + sy * SPRITE_SCALE + dy;
	if (portal_sprite_hidden(py))
		return;
	setfillcolor(sprite_color(ch));
	solidrectangle(px, py, px + SPRITE_SCALE - 1, py + SPRITE_SCALE - 1);
}

/* 传送动画中角色的垂直偏移与门底裁剪位置 */
static void portal_player_pose(const GameState *state, unsigned long now,
	double *dy, int *clip, double *clip_cy)
{
	unsigned long elapsed;

	*dy = 0.0;
	*clip = 0;
	*clip_cy = 0.0;

	if (state->portal_anim != PORTAL_ANIM_SINKING &&
		state->portal_anim != PORTAL_ANIM_RISING)
		return;

	elapsed = now >= state->portal_anim_start ? now - state->portal_anim_start : 0;
	if (state->portal_anim == PORTAL_ANIM_SINKING) {
		double t = (double)elapsed / (double)PORTAL_SINK_MS;
		double e;

		if (t > 1.0)
			t = 1.0;
		e = t * t * (3.0 - 2.0 * t);
		*dy = PORTAL_SINK_DIST * e;
		*clip = 1;
		*clip_cy = state->portal_src_row * CELL_SIZE + CELL_SIZE / 2.0 + s_cam_y +
			PORTAL_GROUND_Y_OFFSET;
	} else {
		double t = (double)elapsed / (double)PORTAL_RISE_MS;
		double e;

		if (t > 1.0)
			t = 1.0;
		e = t * t * (3.0 - 2.0 * t);
		*dy = PORTAL_SINK_DIST * (1.0 - e);
		*clip = 1;
		*clip_cy = state->portal_dst_row * CELL_SIZE + CELL_SIZE / 2.0 + s_cam_y +
			PORTAL_GROUND_Y_OFFSET;
	}
}

/* 传送门展开/收缩进度：展开缓出放大，消失平滑缩回 */
static double portal_anim_scale(const GameState *state, unsigned long now)
{
	unsigned long elapsed = now >= state->portal_anim_start ? now - state->portal_anim_start : 0;

	if (state->portal_anim == PORTAL_ANIM_OPENING) {
		double t = (double)elapsed / (double)PORTAL_OPEN_MS;
		double u;

		if (t > 1.0)
			t = 1.0;
		u = 1.0 - t;
		return 1.0 - u * u * u;
	}
	if (state->portal_anim == PORTAL_ANIM_CLOSING) {
		double t = (double)elapsed / (double)PORTAL_CLOSE_MS;
		double e;

		if (t > 1.0)
			t = 1.0;
		e = t * t * (3.0 - 2.0 * t);
		return 1.0 - e;
	}
	return 1.0;
}

/* 释放出的地面传送门：蓝/红椭圆旋涡，与背包里的传送门装置图标区分 */
static void draw_portal_floor(int cx, int cy, double scale, int exit_side, unsigned long now)
{
	COLORREF dark, mid, rim, light, core;
	int rx, ry, i;
	double spin, pulse;
	int crx, cry;

	if (scale <= 0.0)
		return;

	if (exit_side) {
		dark = RGB(64, 12, 20);
		mid = RGB(150, 32, 44);
		rim = RGB(255, 96, 92);
		light = RGB(255, 190, 170);
		core = RGB(255, 238, 228);
	} else {
		dark = RGB(10, 26, 62);
		mid = RGB(26, 78, 158);
		rim = RGB(80, 170, 255);
		light = RGB(170, 230, 255);
		core = RGB(232, 248, 255);
	}

	rx = (int)(PORTAL_GROUND_RX * scale + 0.5);
	ry = (int)(PORTAL_GROUND_RY * scale + 0.5);
	if (rx < 2 || ry < 2)
		return;

	setlinestyle(PS_SOLID, 1);
	setfillcolor(dark);
	solidellipse(cx - rx - 6, cy - ry - 5, cx + rx + 6, cy + ry + 5);
	solidellipse(cx - rx, cy - ry, cx + rx, cy + ry);

	setlinestyle(PS_SOLID, rx >= 26 ? 4 : 2);
	setlinecolor(rim);
	ellipse(cx - rx, cy - ry, cx + rx, cy + ry);

	setlinestyle(PS_SOLID, 2);
	setlinecolor(mid);
	ellipse(cx - rx * 3 / 4, cy - ry * 3 / 4, cx + rx * 3 / 4, cy + ry * 3 / 4);

	spin = (double)(now % 1000) / 1000.0 * 2.0 * COIN_PI;
	if (exit_side)
		spin = -spin;
	setlinecolor(light);
	arc(cx - rx * 11 / 20, cy - ry * 11 / 20, cx + rx * 11 / 20, cy + ry * 11 / 20,
		spin, spin + 1.2);
	arc(cx - rx * 3 / 5, cy - ry * 3 / 5, cx + rx * 3 / 5, cy + ry * 3 / 5,
		spin + 2.1, spin + 3.3);

	pulse = 0.75 + 0.25 * sin((double)(now % 800) / 800.0 * 2.0 * COIN_PI);
	crx = (int)(rx * 0.32 * pulse + 0.5);
	cry = (int)(ry * 0.32 * pulse + 0.5);
	if (crx >= 1 && cry >= 1) {
		setfillcolor(mid);
		solidellipse(cx - crx, cy - cry, cx + crx, cy + cry);
		setfillcolor(light);
		solidellipse(cx - crx / 2, cy - cry / 2, cx + crx / 2, cy + cry / 2);
	}

	for (i = 0; i < 3; i++) {
		double ang = spin * 1.3 + i * (2.0 * COIN_PI / 3.0);
		int px = cx + (int)(cos(ang) * rx * 0.82);
		int py = cy + (int)(sin(ang) * ry * 0.82);

		setfillcolor(core);
		solidcircle(px, py, rx >= 30 ? 2 : 1);
	}
}

/* 门体前沿高光弧，绘制在角色之上强化下沉/升起的遮挡关系 */
static void draw_portal_front_rim(int cx, int cy, double scale, int exit_side)
{
	COLORREF rim, light;
	int rx, ry;

	if (scale <= 0.0)
		return;
	if (exit_side) {
		rim = RGB(255, 96, 92);
		light = RGB(255, 190, 170);
	} else {
		rim = RGB(80, 170, 255);
		light = RGB(170, 230, 255);
	}
	rx = (int)(PORTAL_GROUND_RX * scale + 0.5);
	ry = (int)(PORTAL_GROUND_RY * scale + 0.5);
	if (rx < 2 || ry < 2)
		return;

	setlinestyle(PS_SOLID, rx >= 26 ? 4 : 2);
	setlinecolor(rim);
	arc(cx - rx, cy - ry, cx + rx, cy + ry, 0.0, COIN_PI);
	setlinestyle(PS_SOLID, 2);
	setlinecolor(light);
	arc(cx - rx * 3 / 4, cy - ry * 3 / 4, cx + rx * 3 / 4, cy + ry * 3 / 4,
		0.15, COIN_PI - 0.15);
}

/* 把 25x25 的角色像素图按 4 倍放大绘制到网格上：
   身体与阴影固定，头部独立做待机呼吸与移动点头；附带眨眼、耳朵抖动、侧面尾巴摆动与阴影呼吸 */
static void draw_player(const GameState *state)
{
	const char *const *sprite;
	int mirror = 0;
	unsigned long now = anim_time_now(state);
	double pwx, pwy;
	int pcx, pcy, base_pcy;
	int x0, y0;
	int anim = (state->phase == PHASE_PLAYING && !state->backpack_open &&
		!state->portal_targeting && state->portal_anim == PORTAL_ANIM_NONE);
	double breath = 0.0;
	int head_dy = 0;
	int ear_dx = 0;
	int tail_dx = 0;
	int blinking = 0;
	int shadow_w = 36;
	int shadow_h = 9;
	double portal_dy = 0.0;
	int portal_clip = 0;
	double clip_cy = 0.0;
	int y, x;

	/* 普通移动时角色世界坐标随动画插值，镜头缓动跟随，角色在屏幕内平滑滑动 */
	player_render_center(state, now, &pwx, &pwy);
	pcx = (int)(pwx + s_cam_x + 0.5);
	base_pcy = (int)(pwy + s_cam_y + 0.5);
	portal_player_pose(state, now, &portal_dy, &portal_clip, &clip_cy);
	pcy = base_pcy + (int)(portal_dy + 0.5);
	x0 = pcx - CELL_SIZE / 2;
	y0 = pcy - CELL_SIZE / 2;

	if (anim) {
		double phase = (double)(now % 2000) / 2000.0;
		unsigned long ear_phase = (now + 900) % 2800;
		unsigned long move_elapsed;

		breath = sin(2.0 * COIN_PI * phase);
		head_dy = (int)(breath * 2.0 + (breath >= 0 ? 0.5 : -0.5));
		shadow_w = 36 + (int)(breath * 2.0 + (breath >= 0 ? 0.5 : -0.5));
		shadow_h = 9 + (int)(breath + (breath >= 0 ? 0.5 : -0.5));

		if (ear_phase < 90 || (ear_phase >= 150 && ear_phase < 240))
			ear_dx = 1;
		if (breath > 0.25)
			tail_dx = 1;
		if (((now + 1700) % 4200) < 120)
			blinking = 1;

		if (state->move_anim_start != 0) {
			move_elapsed = now - state->move_anim_start;
			if (move_elapsed < 180) {
				double nt = (double)move_elapsed / 180.0;
				head_dy += (int)(sin(COIN_PI * nt) * 4.0 + 0.5);
			}
		}
	}

	if (portal_clip) {
		double remain = 1.0 - portal_dy / PORTAL_SINK_DIST;
		int sw, sh;

		if (remain < 0.0)
			remain = 0.0;
		sw = (int)(36.0 * remain + 0.5);
		sh = (int)(9.0 * remain + 0.5);
		if (sw >= 2) {
			setfillcolor(COL_GROUND_SHADOW);
			solidellipse(pcx - sw, base_pcy + 39 - sh, pcx + sw, base_pcy + 39 + sh);
		}
	} else {
		setfillcolor(COL_GROUND_SHADOW);
		solidellipse(pcx - shadow_w, pcy + 39 - shadow_h,
			pcx + shadow_w, pcy + 39 + shadow_h);
	}

	s_portal_clip_mode = portal_clip;
	s_portal_clip_cy = clip_cy;

	if (state->facing == FACE_UP) {
		sprite = SPRITE_BACK;
	} else if (state->facing == FACE_LEFT || state->facing == FACE_RIGHT) {
		sprite = SPRITE_SIDE;
		mirror = (state->facing == FACE_RIGHT);
	} else {
		sprite = SPRITE_FRONT;
	}

	/* 身体行（第 18 行起）固定不动；侧面尾巴随呼吸向外摆动 1 像素 */
	for (y = 18; y < SPRITE_SIZE; y++) {
		for (x = 0; x < SPRITE_SIZE; x++) {
			char ch = sprite[y][x];
			int dx = 0;

			if (ch == '.')
				continue;

			if (sprite == SPRITE_SIDE && y >= 20 && x >= 17 && tail_dx) {
				dx = mirror ? -1 : 1;
				draw_sprite_pixel(x0, y0, mirror, x, y, ch, dx, 0);
			} else {
				draw_sprite_pixel(x0, y0, mirror, x, y, ch, 0, 0);
			}
		}
	}

	/* 尾巴外摆时，在原尾根处补 1 像素描边衔接，避免露出缝隙 */
	if (sprite == SPRITE_SIDE && tail_dx) {
		int base_px = x0 + (mirror ? (SPRITE_SIZE - 1 - 17) : 17) * SPRITE_SCALE;
		int gap_x = mirror ? base_px + SPRITE_SCALE - 1 : base_px;

		if (!portal_sprite_hidden(y0 + 20 * SPRITE_SCALE)) {
			setfillcolor(sprite_color('O'));
			solidrectangle(gap_x, y0 + 20 * SPRITE_SCALE, gap_x, y0 + 22 * SPRITE_SCALE + SPRITE_SCALE - 1);
		}
	}

	/* 固定颈部衔接行（围巾），头部上移时填补与身体之间的空隙 */
	for (x = 0; x < SPRITE_SIZE; x++)
		draw_sprite_pixel(x0, y0, mirror, x, 17, sprite[17][x], 0, 0);

	/* 头部行（0～17）随呼吸与点头上下偏移；耳朵行可横向抖动；眨眼时覆盖眼睛行 */
	for (y = 0; y < 18; y++) {
		for (x = 0; x < SPRITE_SIZE; x++) {
			char ch = sprite[y][x];
			int dx = 0;

			if (ch == '.')
				continue;

			if (blinking) {
				if (sprite == SPRITE_FRONT && y >= 11 && y <= 13) {
					if (x >= 8 && x <= 10)
						ch = (y == 12 && x <= 9) ? 'E' : 'F';
					else if (x >= 14 && x <= 16)
						ch = (y == 12 && x >= 15) ? 'E' : 'F';
				} else if (sprite == SPRITE_SIDE && y >= 11 && y <= 13 && x >= 9 && x <= 10) {
					ch = (y == 12) ? 'E' : 'F';
				}
			}

			if (ear_dx && y >= 4 && y <= 7)
				dx = mirror ? -ear_dx : ear_dx;

			draw_sprite_pixel(x0, y0, mirror, x, y, ch, dx, head_dy);
		}
	}
	s_portal_clip_mode = 0;
}

/* 统一提示框：A 雾蓝灰底色、圆角与细边框 */
static void draw_round_box(int left, int top, int right, int bottom, int radius,
	COLORREF bg, COLORREF border)
{
	setfillcolor(bg);
	setlinecolor(border);
	setlinestyle(PS_SOLID, 1);
	fillroundrect(left, top, right, bottom, radius * 2, radius * 2);
}

/* 右上角气泡 HUD：步数、金币收集、当前坐标竖排右对齐 */
#define HUD_MARGIN_RIGHT 24
#define HUD_MARGIN_TOP   20
#define HUD_GAP          10
#define HUD_HEIGHT       44
#define HUD_MIN_WIDTH    150
#define HUD_PAD_X        14
#define HUD_ITEM_GAP     10
#define HUD_CORNER       12
#define HUD_COIN_RADIUS  11
#define HUD_COIN_GAP     6

static int hud_bubble_width(const char *label, const char *value, int show_coin)
{
	int label_w, value_w, content;

	ui_font(18, FW_NORMAL);
	label_w = textwidth(label);
	ui_font(22, FW_BOLD);
	value_w = textwidth(value);

	content = label_w + HUD_ITEM_GAP + value_w;
	if (show_coin)
		content += HUD_COIN_RADIUS * 2 + HUD_COIN_GAP;

	if (content + HUD_PAD_X * 2 < HUD_MIN_WIDTH)
		return HUD_MIN_WIDTH;
	return content + HUD_PAD_X * 2;
}

static void draw_hud_bubble(int top, int width, const char *label,
	const char *value, int show_coin)
{
	int right = WIN_W - HUD_MARGIN_RIGHT;
	int left = right - width;
	int cy = top + HUD_HEIGHT / 2;
	int label_w, label_h, value_w, value_h;
	int x;

	draw_round_box(left, top, right, top + HUD_HEIGHT - 1, HUD_CORNER,
		COL_UI_BG, COL_UI_BORDER);

	ui_font(18, FW_NORMAL);
	label_w = textwidth(label);
	label_h = textheight(label);
	ui_font(22, FW_BOLD);
	value_w = textwidth(value);
	value_h = textheight(value);

	x = left + HUD_PAD_X;

	ui_font(18, FW_NORMAL);
	settextcolor(COL_TEXT_DIM);
	outtextxy(x, cy - label_h / 2, label);
	x += label_w + HUD_ITEM_GAP;

	if (show_coin) {
		draw_coin(x + HUD_COIN_RADIUS, cy, HUD_COIN_RADIUS);
		x += HUD_COIN_RADIUS * 2 + HUD_COIN_GAP;
	}

	ui_font(22, FW_BOLD);
	settextcolor(COL_TEXT);
	outtextxy(x, cy - value_h / 2, value);
}

static void draw_hud(const GameState *state)
{
	char buf[64];
	int top = HUD_MARGIN_TOP;
	int w;

	snprintf(buf, sizeof(buf), "%d", state->steps);
	w = hud_bubble_width("步数", buf, 0);
	draw_hud_bubble(top, w, "步数", buf, 0);
	top += HUD_HEIGHT + HUD_GAP;

	snprintf(buf, sizeof(buf), "%d / %d",
		state->coins_collected, state->map.coin_total);
	w = hud_bubble_width("金币收集", buf, 1);
	draw_hud_bubble(top, w, "金币收集", buf, 1);
	top += HUD_HEIGHT + HUD_GAP;

	snprintf(buf, sizeof(buf), "(%d, %d)", state->player_col, state->player_row);
	w = hud_bubble_width("当前坐标", buf, 0);
	draw_hud_bubble(top, w, "当前坐标", buf, 0);
}

/* 左上角菜单图标：与右上角 HUD 对齐，点击打开局内菜单 */
#define PLAY_MENU_X     24
#define PLAY_MENU_Y     20
#define PLAY_MENU_SIZE  48

int play_menu_hit(int mx, int my)
{
	return mx >= PLAY_MENU_X && mx < PLAY_MENU_X + PLAY_MENU_SIZE &&
		my >= PLAY_MENU_Y && my < PLAY_MENU_Y + PLAY_MENU_SIZE;
}

static void draw_play_menu_button(const GameState *state)
{
	int hover = state->play_menu_hover;
	int i;

	draw_round_box(PLAY_MENU_X, PLAY_MENU_Y,
		PLAY_MENU_X + PLAY_MENU_SIZE - 1, PLAY_MENU_Y + PLAY_MENU_SIZE - 1,
		12, hover ? RGB(36, 86, 120) : COL_UI_BG,
		hover ? COL_ACCENT : COL_UI_BORDER);

	setfillcolor(hover ? RGB(240, 250, 255) : COL_TEXT_DIM);
	setlinecolor(hover ? RGB(240, 250, 255) : COL_TEXT_DIM);
	for (i = 0; i < 3; i++) {
		int top = PLAY_MENU_Y + 12 + i * 10;

		fillroundrect(PLAY_MENU_X + 13, top, PLAY_MENU_X + 35, top + 3, 4, 4);
	}
}

/* 站在道具格上时提示拾取；尝试拾取而背包已满时短暂提示 */
static void draw_prompt(const GameState *state)
{
	const char *text = NULL;
	int full = 0;
	int pcx = WIN_W / 2;
	int pcy = WIN_H / 2;
	int tw, th, bx, by;

	if (GetTickCount() < state->notice_until) {
		text = "背包已满";
		full = 1;
	} else if (tile_to_item(state->map.tiles[state->player_row][state->player_col]) != ITEM_NONE) {
		text = "按 F 拾取道具";
	}

	if (text == NULL)
		return;

	ui_font(18, FW_BOLD);
	tw = textwidth(text);
	th = textheight(text);
	bx = pcx - tw / 2 - 10;
	by = pcy - CELL_SIZE / 2 - th - 14;
	if (by < 4)
		by = pcy + CELL_SIZE / 2 + 6;
	if (bx < 4)
		bx = 4;
	if (bx + tw + 20 > WIN_W - 4)
		bx = WIN_W - 4 - tw - 20;
	if (by + th + 10 > WIN_H - 4)
		by = WIN_H - 4 - th - 10;

	draw_round_box(bx, by, bx + tw + 20, by + th + 10, 8, COL_UI_BG, COL_UI_BORDER);
	settextcolor(full ? COL_WARN : COL_TEXT);
	outtextxy(bx + 10, by + 5, text);
}

/* 传送门选点状态：高亮 5x5 内合法落点与当前悬停格 */
static void draw_portal_overlay(const GameState *state)
{
	const char *tip = "选择传送位置：左键确认，右键取消";
	int dr, dc;
	int tw, th, bx, by;

	for (dr = -2; dr <= 2; dr++)
		for (dc = -2; dc <= 2; dc++) {
			int c = state->player_col + dc;
			int r = state->player_row + dr;
			int x, y;

			if (!portal_target_valid(state, c, r))
				continue;

			x = c * CELL_SIZE + s_cam_x;
			y = r * CELL_SIZE + s_cam_y;
			if (c == state->portal_hover_col && r == state->portal_hover_row) {
				setlinestyle(PS_SOLID, 5);
				setlinecolor(COL_ACCENT);
				rectangle(x + 8, y + 8, x + CELL_SIZE - 9, y + CELL_SIZE - 9);
				setfillcolor(COL_ACCENT);
				solidrectangle(x + 8, y + 8, x + 17, y + 17);
				solidrectangle(x + CELL_SIZE - 18, y + 8, x + CELL_SIZE - 9, y + 17);
				solidrectangle(x + 8, y + CELL_SIZE - 18, x + 17, y + CELL_SIZE - 9);
				solidrectangle(x + CELL_SIZE - 18, y + CELL_SIZE - 18,
					x + CELL_SIZE - 9, y + CELL_SIZE - 9);
			} else {
				setlinestyle(PS_SOLID, 2);
				setlinecolor(RGB(70, 150, 190));
				rectangle(x + 10, y + 10, x + CELL_SIZE - 11, y + CELL_SIZE - 11);
			}
		}

	ui_font(22, FW_BOLD);
	tw = textwidth(tip);
	th = textheight(tip);
	bx = WIN_W / 2 - tw / 2 - 18;
	by = 14;
	draw_round_box(bx, by, bx + tw + 36, by + th + 16, 10, COL_UI_BG, COL_ACCENT);
	setlinecolor(COL_ACCENT);
	setlinestyle(PS_SOLID, 2);
	roundrect(bx, by, bx + tw + 36, by + th + 16, 20, 20);
	settextcolor(COL_TEXT);
	outtextxy(bx + 18, by + 8, tip);
}

/* 屏幕中心固定的 6 槽圆环背包，内容保持彩色；整体按动画进度从中心放大 / 缩回 */
static void draw_backpack_ring(const GameState *state)
{
	const char *tip = "左键使用 · 右键丢弃 · 松开 Tab 关闭";
	double p = ring_anim_progress(state);
	int pcx = WIN_W / 2;
	int pcy = WIN_H / 2;
	int ring_r;
	int i;
	int tw, th, bx, by;

	if (p <= 0.0)
		return;

	ring_r = (int)(RING_RADIUS * p + 0.5);
	if (ring_r >= 1) {
		setlinestyle(PS_SOLID, 3);
		setlinecolor(RGB(78, 86, 108));
		circle(pcx, pcy, ring_r);
	}

	for (i = 0; i < BACKPACK_SLOTS; i++) {
		double angle = -COIN_PI / 2.0 + i * (2.0 * COIN_PI / BACKPACK_SLOTS);
		double ox = cos(angle) * RING_RADIUS * p;
		double oy = sin(angle) * RING_RADIUS * p;
		int sx = pcx + (int)(ox + (ox >= 0 ? 0.5 : -0.5));
		int sy = pcy + (int)(oy + (oy >= 0 ? 0.5 : -0.5));
		int half = (int)((RING_SLOT_SIZE / 2.0) * p + 0.5);
		int shx = (int)(3.0 * p + 0.5);
		int shy = (int)(4.0 * p + 0.5);
		int selected = (state->selected_slot == i);

		if (half < 1)
			continue;

		setfillcolor(RGB(10, 11, 15));
		solidrectangle(sx - half + shx, sy - half + shy, sx + half + shx, sy + half + shy);

		setfillcolor(selected ? RGB(40, 74, 96) : RGB(28, 31, 40));
		solidrectangle(sx - half, sy - half, sx + half, sy + half);
		setlinecolor(selected ? COL_ACCENT : RGB(70, 76, 94));
		setlinestyle(PS_SOLID, selected ? 3 : 1);
		rectangle(sx - half, sy - half, sx + half, sy + half);

		if (state->backpack[i] != ITEM_NONE) {
			int ir = (int)(14.0 * p + 0.5);

			if (ir >= 2)
				draw_item_icon(sx, sy, state->backpack[i], ir);
		} else {
			int dot = (int)(5.0 * p + 0.5);

			if (dot >= 1) {
				setlinecolor(RGB(62, 68, 84));
				setlinestyle(PS_SOLID, 1);
				circle(sx, sy, dot);
			}
		}
	}

	if (!state->backpack_open)
		return;

	ui_font(18, FW_NORMAL);
	tw = textwidth(tip);
	th = textheight(tip);
	bx = WIN_W / 2 - tw / 2 - 14;
	by = WIN_H - th - 26;
	draw_round_box(bx, by, bx + tw + 28, by + th + 12, 8, COL_UI_BG, COL_UI_BORDER);
	settextcolor(COL_TEXT);
	outtextxy(bx + 14, by + 6, tip);
}

static void get_cursor_client(int *mx, int *my)
{
	POINT pt;

	pt.x = 0;
	pt.y = 0;
	GetCursorPos(&pt);
	ScreenToClient(GetHWnd(), &pt);
	*mx = (int)pt.x;
	*my = (int)pt.y;
}

/* 按字符宽度自动换行，中文按双字节字符处理；返回行数 */
static int wrap_text(const char *text, int max_width, char lines[][128], int max_lines)
{
	char cur[128];
	int cur_len = 0;
	int count = 0;
	const char *p = text;

	cur[0] = '\0';
	while (*p != '\0' && count < max_lines) {
		char ch[3];
		int clen;
		unsigned char uc = (unsigned char)*p;

		if (uc < 0x80) {
			ch[0] = *p;
			ch[1] = '\0';
			clen = 1;
		} else {
			ch[0] = p[0];
			ch[1] = (p[1] != '\0') ? p[1] : '\0';
			ch[2] = '\0';
			clen = (p[1] != '\0') ? 2 : 1;
		}

		if (cur_len + clen >= (int)sizeof(cur))
			break;

		cur[cur_len] = ch[0];
		if (clen == 2)
			cur[cur_len + 1] = ch[1];
		cur[cur_len + clen] = '\0';

		if (textwidth(cur) > max_width && cur_len > 0) {
			cur[cur_len] = '\0';
			strcpy(lines[count], cur);
			count++;
			if (count >= max_lines)
				break;
			strcpy(cur, ch);
			cur_len = clen;
		} else {
			cur_len += clen;
		}
		p += clen;
	}

	if (cur_len > 0 && count < max_lines) {
		strcpy(lines[count], cur);
		count++;
	}

	return count;
}

/* 圆环背包悬停非空槽位时，跟随鼠标显示道具名称与介绍 */
static void draw_tooltip(const GameState *state)
{
	const char *title;
	const char *body;
	char extra[64];
	char lines[8][128];
	char extra_lines[2][128];
	int item;
	int mx, my;
	int box_w = 260;
	int pad = 12;
	int max_text_w = box_w - pad * 2;
	int title_h, line_h;
	int line_count = 0;
	int extra_count = 0;
	int gap_title_body = 6;
	int line_gap = 4;
	int gap_extra = 6;
	int h, x, y, ty, i;

	if (!state->backpack_open || state->portal_targeting)
		return;
	if (state->selected_slot < 0 || state->selected_slot >= BACKPACK_SLOTS)
		return;

	item = state->backpack[state->selected_slot];
	if (item == ITEM_NONE)
		return;

	extra[0] = '\0';
	if (item == ITEM_PORTAL) {
		title = "传送门装置";
		body = "使用后在当前位置展开蓝色入口，并在选定的 5x5 区域内目标格展开红色出口，将角色传送过去，单次使用后失效。";
	} else if (item == ITEM_MAGNET) {
		title = "吸铁石";
		body = "吸附并收集以玩家为中心的 5x5 区域内所有金币，每次使用范围边长 +1。";
		snprintf(extra, sizeof(extra), "当前范围：%dx%d",
			5 + state->magnet_uses, 5 + state->magnet_uses);
	} else if (item == ITEM_LAMP) {
		title = "雾灯";
		body = "使用后驱散迷雾 8 秒：前 0.25 秒圆形退散，保持全清 6 秒，最后 1.75 秒收缩恢复迷雾。位于地图上时照亮半径 100 像素区域。";
	} else {
		return;
	}

	ui_font(18, FW_BOLD);
	title_h = textheight(title);
	ui_font(18, FW_NORMAL);
	line_h = textheight("国");
	line_count = wrap_text(body, max_text_w, lines, 8);
	if (extra[0] != '\0')
		extra_count = wrap_text(extra, max_text_w, extra_lines, 2);

	h = pad * 2 + title_h + gap_title_body;
	if (line_count > 0)
		h += line_count * line_h + (line_count - 1) * line_gap;
	if (extra_count > 0)
		h += gap_extra + extra_count * line_h + (extra_count - 1) * line_gap;

	get_cursor_client(&mx, &my);
	x = mx + 18;
	y = my + 18;
	if (x + box_w > WIN_W)
		x = mx - 18 - box_w;
	if (y + h > WIN_H)
		y = my - 18 - h;
	if (x < 12)
		x = 12;
	if (y < 12)
		y = 12;
	if (x + box_w > WIN_W - 12)
		x = WIN_W - 12 - box_w;
	if (y + h > WIN_H - 12)
		y = WIN_H - 12 - h;

	draw_round_box(x, y, x + box_w, y + h, 10, COL_UI_BG, COL_ACCENT);

	ty = y + pad;
	ui_font(18, FW_BOLD);
	settextcolor(COL_TITLE);
	outtextxy(x + pad, ty, title);
	ty += title_h + gap_title_body;

	ui_font(18, FW_NORMAL);
	settextcolor(COL_TEXT);
	for (i = 0; i < line_count; i++) {
		outtextxy(x + pad, ty, lines[i]);
		ty += line_h;
		if (i + 1 < line_count)
			ty += line_gap;
	}
	if (extra_count > 0) {
		ty += gap_extra;
		for (i = 0; i < extra_count; i++) {
			outtextxy(x + pad, ty, extra_lines[i]);
			ty += line_h;
			if (i + 1 < extra_count)
				ty += line_gap;
		}
	}
}

/* 把以屏幕中心为圆心、当前半径内的画面转为黑白，圆周外围叠一圈黑边，黑边外保持彩色 */
#define GRAY_EDGE_RING 6.0

static void apply_gray_circle(double radius)
{
	HDC hdc;
	HDC mem;
	BITMAPINFO bmi;
	HBITMAP dib;
	HGDIOBJ old;
	void *bits = NULL;
	DWORD *pixels;
	int cx = WIN_W / 2;
	int cy = WIN_H / 2;
	int bound;
	int min_x, max_x, min_y, max_y;
	int x, y;
	double r2 = radius * radius;
	double r_outer = radius + GRAY_EDGE_RING;
	double r_outer2 = r_outer * r_outer;

	if (radius <= 0.0)
		return;

	hdc = GetImageHDC(NULL);
	if (hdc == NULL)
		return;

	ZeroMemory(&bmi, sizeof(bmi));
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = WIN_W;
	bmi.bmiHeader.biHeight = -WIN_H;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;

	mem = CreateCompatibleDC(hdc);
	if (mem == NULL)
		return;

	dib = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
	if (dib == NULL || bits == NULL) {
		if (dib != NULL)
			DeleteObject(dib);
		DeleteDC(mem);
		return;
	}

	old = SelectObject(mem, dib);
	BitBlt(mem, 0, 0, WIN_W, WIN_H, hdc, 0, 0, SRCCOPY);
	GdiFlush();

	bound = (int)ceil(r_outer);
	min_x = cx - bound;
	max_x = cx + bound;
	min_y = cy - bound;
	max_y = cy + bound;
	if (min_x < 0)
		min_x = 0;
	if (max_x > WIN_W - 1)
		max_x = WIN_W - 1;
	if (min_y < 0)
		min_y = 0;
	if (max_y > WIN_H - 1)
		max_y = WIN_H - 1;

	pixels = (DWORD *)bits;
	for (y = min_y; y <= max_y; y++) {
		double dy = y - cy;
		double dy2 = dy * dy;
		DWORD *row = pixels + y * WIN_W;

		for (x = min_x; x <= max_x; x++) {
			double dx = x - cx;
			double d2 = dx * dx + dy2;
			DWORD p;
			int r, g, b, gray;

			if (d2 > r_outer2)
				continue;

			p = row[x];
			if (d2 > r2) {
				row[x] = p & 0xFF000000;
				continue;
			}

			b = (int)(p & 0xFF);
			g = (int)((p >> 8) & 0xFF);
			r = (int)((p >> 16) & 0xFF);
			gray = (int)(r * 0.299 + g * 0.587 + b * 0.114 + 0.5);
			if (gray < 0)
				gray = 0;
			if (gray > 255)
				gray = 255;
			row[x] = (p & 0xFF000000) |
				((DWORD)gray << 16) | ((DWORD)gray << 8) | (DWORD)gray;
		}
	}
	GdiFlush();
	BitBlt(hdc, 0, 0, WIN_W, WIN_H, mem, 0, 0, SRCCOPY);

	SelectObject(mem, old);
	DeleteObject(dib);
	DeleteDC(mem);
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

/* 迷雾地图：以玩家中心与地图上的雾灯亮区取并集，并叠加雾灯触发的临时清雾时间轴 */
#define COL_FOG RGB(14, 20, 32)
#define FOG_EDGE_FEATHER 60.0

static unsigned char s_fog_vis[WIN_W * WIN_H];

/* 固定半径的亮区预生成贴图，避免每帧重复计算距离与柔边曲线 */
typedef struct {
	int reach;
	int size;
	unsigned char *data;
} FogStamp;

static FogStamp s_fog_view_stamp;
static FogStamp s_fog_lamp_stamp;
static int s_fog_stamps_ready = 0;

/* 迷雾叠加层：常驻 DIB 与可见度到预乘 ARGB 的查找表 */
static HDC s_fog_mem = NULL;
static HBITMAP s_fog_dib = NULL;
static DWORD *s_fog_bits = NULL;
static DWORD s_fog_table[256];

/* 把一个圆形亮区按柔边系数并入可见度缓冲，同一像素取最大可见度 */
static void fog_stamp_circle(int cx, int cy, double radius, double feather)
{
	double outer = radius + feather;
	double outer2 = outer * outer;
	double radius2 = radius * radius;
	int reach = (int)outer + 2;
	int x0 = cx - reach;
	int x1 = cx + reach;
	int y0 = cy - reach;
	int y1 = cy + reach;
	int x, y;

	if (x0 < 0)
		x0 = 0;
	if (y0 < 0)
		y0 = 0;
	if (x1 >= WIN_W)
		x1 = WIN_W - 1;
	if (y1 >= WIN_H)
		y1 = WIN_H - 1;
	if (x0 > x1 || y0 > y1)
		return;

	for (y = y0; y <= y1; y++) {
		double dy = y - cy;
		double dy2 = dy * dy;
		unsigned char *row = s_fog_vis + y * WIN_W;

		for (x = x0; x <= x1; x++) {
			double dx = x - cx;
			double d2 = dx * dx + dy2;
			unsigned char v;

			if (d2 >= outer2)
				continue;
			if (d2 <= radius2) {
				v = 255;
			} else {
				double t = (sqrt(d2) - radius) / feather;
				double eased = t * t * (3.0 - 2.0 * t);

				v = (unsigned char)((1.0 - eased) * 255.0 + 0.5);
			}
			if (v > row[x])
				row[x] = v;
		}
	}
}

static void fog_build_stamp(FogStamp *st, double radius, double feather)
{
	double outer = radius + feather;
	double outer2 = outer * outer;
	double radius2 = radius * radius;
	int reach = (int)outer + 2;
	int size = reach * 2 + 1;
	int x, y;

	st->reach = reach;
	st->size = size;
	st->data = (unsigned char *)malloc((size_t)size * (size_t)size);
	if (st->data == NULL)
		return;
	memset(st->data, 0, (size_t)size * (size_t)size);

	for (y = 0; y < size; y++) {
		double dy = y - reach;
		double dy2 = dy * dy;
		unsigned char *row = st->data + y * size;

		for (x = 0; x < size; x++) {
			double dx = x - reach;
			double d2 = dx * dx + dy2;
			unsigned char v;

			if (d2 >= outer2)
				continue;
			if (d2 <= radius2) {
				v = 255;
			} else {
				double t = (sqrt(d2) - radius) / feather;
				double eased = t * t * (3.0 - 2.0 * t);

				v = (unsigned char)((1.0 - eased) * 255.0 + 0.5);
			}
			row[x] = v;
		}
	}
}

/* 把预生成亮区贴图按最大可见度并入缓冲 */
static void fog_apply_stamp(const FogStamp *st, int cx, int cy)
{
	int x0, y0, sx0, sy0, sx1, sy1, sx, sy;

	if (st->data == NULL || st->size <= 0)
		return;

	x0 = cx - st->reach;
	y0 = cy - st->reach;
	sx0 = x0 < 0 ? -x0 : 0;
	sy0 = y0 < 0 ? -y0 : 0;
	sx1 = st->size - 1;
	sy1 = st->size - 1;
	if (cx + st->reach >= WIN_W)
		sx1 -= cx + st->reach - (WIN_W - 1);
	if (cy + st->reach >= WIN_H)
		sy1 -= cy + st->reach - (WIN_H - 1);
	if (sx0 > sx1 || sy0 > sy1)
		return;

	for (sy = sy0; sy <= sy1; sy++) {
		const unsigned char *srow = st->data + sy * st->size;
		unsigned char *drow = s_fog_vis + (y0 + sy) * WIN_W + x0;

		for (sx = sx0; sx <= sx1; sx++) {
			unsigned char v = srow[sx];

			if (v > drow[sx])
				drow[sx] = v;
		}
	}
}

static int fog_overlay_ensure(HDC hdc)
{
	BITMAPINFO bmi;

	if (s_fog_bits != NULL)
		return 1;

	ZeroMemory(&bmi, sizeof(bmi));
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = WIN_W;
	bmi.bmiHeader.biHeight = -WIN_H;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;

	s_fog_mem = CreateCompatibleDC(hdc);
	if (s_fog_mem == NULL)
		return 0;
	s_fog_dib = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, (void **)&s_fog_bits, NULL, 0);
	if (s_fog_dib == NULL || s_fog_bits == NULL) {
		if (s_fog_dib != NULL)
			DeleteObject(s_fog_dib);
		DeleteDC(s_fog_mem);
		s_fog_mem = NULL;
		s_fog_dib = NULL;
		s_fog_bits = NULL;
		return 0;
	}
	SelectObject(s_fog_mem, s_fog_dib);
	return 1;
}

static void apply_fog_mask(const GameState *state)
{
	HDC hdc;
	unsigned long now = anim_time_now(state);
	int fr = (int)GetRValue(COL_FOG);
	int fg = (int)GetGValue(COL_FOG);
	int fb = (int)GetBValue(COL_FOG);
	double clear_radius = -1.0;
	double pwx, pwy;
	int pcx, pcy;
	int r, c, x, y;

	/* 临时清雾：按当前阶段（扩散 / 全清保持 / 收缩）计算清雾圆半径 */
	if (state->fog_clear_phase != FOG_CLEAR_NONE)
		clear_radius = fog_clear_radius_at(state, now);

	/* 全清阶段或扩散完成：直接保持原画面 */
	if (clear_radius >= FOG_CLEAR_MAX_RADIUS)
		return;

	hdc = GetImageHDC(NULL);
	if (hdc == NULL)
		return;
	if (!fog_overlay_ensure(hdc))
		return;

	if (!s_fog_stamps_ready) {
		fog_build_stamp(&s_fog_view_stamp, (double)FOG_VIEW_RADIUS, FOG_EDGE_FEATHER);
		fog_build_stamp(&s_fog_lamp_stamp, (double)FOG_LAMP_RADIUS, FOG_LAMP_FEATHER);
		s_fog_stamps_ready = 1;
	}

	/* 可见度到预乘 ARGB 的查找表，叠加层用 AlphaBlend 一次贴回屏幕 */
	for (x = 0; x < 256; x++) {
		int a = 255 - x;
		int pr = (fr * a + 127) / 255;
		int pg = (fg * a + 127) / 255;
		int pb = (fb * a + 127) / 255;

		s_fog_table[x] = ((DWORD)a << 24) | ((DWORD)pr << 16) |
			((DWORD)pg << 8) | (DWORD)pb;
	}

	memset(s_fog_vis, 0, sizeof(s_fog_vis));
	/* 视野圆跟随玩家的插值屏幕位置，移动中不会与角色错位 */
	player_render_center(state, now, &pwx, &pwy);
	pcx = (int)(pwx + s_cam_x + 0.5);
	pcy = (int)(pwy + s_cam_y + 0.5);
	fog_apply_stamp(&s_fog_view_stamp, pcx, pcy);
	for (r = 0; r < state->map.rows; r++)
		for (c = 0; c < state->map.cols; c++) {
			if (state->map.tiles[r][c] == TILE_LAMP) {
				int cx = c * CELL_SIZE + CELL_SIZE / 2 + s_cam_x;
				int cy = r * CELL_SIZE + CELL_SIZE / 2 + s_cam_y;

				fog_apply_stamp(&s_fog_lamp_stamp, cx, cy);
			}
		}
	if (clear_radius > 0.0)
		fog_stamp_circle(pcx, pcy, clear_radius, FOG_EDGE_FEATHER);

	for (y = 0; y < WIN_H; y++) {
		DWORD *row = s_fog_bits + y * WIN_W;
		const unsigned char *vrow = s_fog_vis + y * WIN_W;

		for (x = 0; x < WIN_W; x++)
			row[x] = s_fog_table[vrow[x]];
	}
	GdiFlush();

	{
		BLENDFUNCTION bf;

		bf.BlendOp = AC_SRC_OVER;
		bf.BlendFlags = 0;
		bf.SourceConstantAlpha = 255;
		bf.AlphaFormat = AC_SRC_ALPHA;
		AlphaBlend(hdc, 0, 0, WIN_W, WIN_H, s_fog_mem, 0, 0, WIN_W, WIN_H, bf);
	}
}

static void draw_button(int x, int y, int w, int h, const char *label, int selected, int enabled)
{
	if (!enabled) {
		setfillcolor(RGB(30, 33, 40));
		solidrectangle(x, y, x + w, y + h);
		setlinecolor(RGB(48, 54, 66));
	} else if (selected) {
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
	if (!enabled)
		settextcolor(RGB(86, 94, 110));
	else
		settextcolor(selected ? RGB(240, 250, 255) : RGB(166, 174, 190));
	outtextxy(x + (w - textwidth(label)) / 2, y + (h - textheight(label)) / 2, label);
}

/* 静态像素画绘制，用于开屏界面装饰主角 */
static void draw_sprite_static(int x0, int y0, const char *const *sprite, int mirror)
{
	int x, y;

	for (y = 0; y < SPRITE_SIZE; y++)
		for (x = 0; x < SPRITE_SIZE; x++) {
			char ch = sprite[y][x];

			if (ch != '.')
				draw_sprite_pixel(x0, y0, mirror, x, y, ch, 0, 0);
		}
}

/* 开屏界面按钮布局，绘制与命中检测共用 */
#define SPLASH_BTN_W   320
#define SPLASH_BTN_H   68
#define SPLASH_BTN_GAP 24

static void splash_button_rect(int index, int *x, int *y, int *w, int *h)
{
	*w = SPLASH_BTN_W;
	*h = SPLASH_BTN_H;
	*x = (WIN_W - SPLASH_BTN_W) / 2;
	*y = 466 + index * (SPLASH_BTN_H + SPLASH_BTN_GAP);
}

int splash_hit_button(int mx, int my)
{
	int i;

	for (i = 0; i < 2; i++) {
		int x, y, w, h;

		splash_button_rect(i, &x, &y, &w, &h);
		if (mx >= x && mx <= x + w && my >= y && my <= y + h)
			return i;
	}

	return -1;
}

static void draw_splash(const GameState *state)
{
	int r, c, i;
	int btn_x, btn_y, btn_w, btn_h;
	int grid_cols = (WIN_W + CELL_SIZE - 1) / CELL_SIZE;
	int grid_rows = (WIN_H + CELL_SIZE - 1) / CELL_SIZE;

	/* 复用游戏内地砖网格作为背景，再整体压暗以突出标题与按钮 */
	for (r = 0; r < grid_rows; r++)
		for (c = 0; c < grid_cols; c++) {
			setfillcolor(((c + r) % 2 == 0) ? COL_FLOOR_A : COL_FLOOR_B);
			solidrectangle(c * CELL_SIZE, r * CELL_SIZE,
				c * CELL_SIZE + CELL_SIZE - 1, r * CELL_SIZE + CELL_SIZE - 1);
		}
	setlinecolor(COL_GRID);
	setlinestyle(PS_SOLID, 2);
	for (i = 1; i < grid_cols; i++)
		line(i * CELL_SIZE, 0, i * CELL_SIZE, WIN_H - 1);
	for (i = 1; i < grid_rows; i++)
		line(0, i * CELL_SIZE, WIN_W - 1, i * CELL_SIZE);
	dim_screen(0, 0, WIN_W, WIN_H);

	/* 装饰素材：金币、传送门、主角与吸铁石 */
	draw_coin(210, 330, 46);
	draw_item_icon(990, 330, ITEM_PORTAL, 48);
	setfillcolor(COL_GROUND_SHADOW);
	solidellipse(160, 642, 260, 660);
	draw_sprite_static(110, 540, SPRITE_FRONT, 0);
	setfillcolor(COL_GROUND_SHADOW);
	solidellipse(940, 646, 1040, 664);
	draw_item_icon(990, 600, ITEM_MAGNET, 46);

	ui_font(72, FW_BOLD);
	settextcolor(COL_TITLE);
	text_center(WIN_W / 2, 150, "探路者：最短路径");

	setfillcolor(COL_ACCENT);
	solidrectangle(WIN_W / 2 - 140, 248, WIN_W / 2 + 140, 252);

	ui_font(24, FW_NORMAL);
	settextcolor(COL_TEXT_DIM);
	text_center(WIN_W / 2, 276, "收集金币与道具，找到通往终点的最短路径");

	for (i = 0; i < 2; i++) {
		splash_button_rect(i, &btn_x, &btn_y, &btn_w, &btn_h);
		draw_button(btn_x, btn_y, btn_w, btn_h,
			i == SPLASH_START ? "开始游戏" : "退出游戏",
			state->splash_choice == i, 1);
	}
}

/* 关卡选择布局：4 列 × 3 行紧凑卡片视口，超出后垂直滚动；底部固定返回按钮 */
#define LEVEL_CARD_W     250
#define LEVEL_CARD_H     168
#define LEVEL_CARD_GAP_X 20
#define LEVEL_CARD_GAP_Y 18
#define LEVEL_VIEW_TOP   136
#define LEVEL_SCROLL_W   12
#define LEVEL_SCROLL_X   (WIN_W - 52)

typedef struct {
	int x;
	int y;
	int w;
	int h;
} CardRect;

typedef struct {
	int x;
	int y;
	int w;
	int h;
	int thumb_y;
	int thumb_h;
	int total_rows;
	int max_scroll;
} LevelScrollMetrics;

static int level_grid_left(void)
{
	int total_w = LEVEL_CARD_COLS * LEVEL_CARD_W +
		(LEVEL_CARD_COLS - 1) * LEVEL_CARD_GAP_X;

	return (WIN_W - total_w) / 2;
}

static int level_view_h(void)
{
	return LEVEL_VISIBLE_ROWS * LEVEL_CARD_H +
		(LEVEL_VISIBLE_ROWS - 1) * LEVEL_CARD_GAP_Y;
}

static int level_total_rows(const GameState *state)
{
	return (state->level_count + LEVEL_CARD_COLS - 1) / LEVEL_CARD_COLS;
}

static int level_max_scroll(const GameState *state)
{
	int max_scroll = level_total_rows(state) - LEVEL_VISIBLE_ROWS;

	return max_scroll > 0 ? max_scroll : 0;
}

static void level_scroll_metrics(const GameState *state, LevelScrollMetrics *m)
{
	int span;

	m->x = LEVEL_SCROLL_X;
	m->y = LEVEL_VIEW_TOP;
	m->w = LEVEL_SCROLL_W;
	m->h = level_view_h();
	m->total_rows = level_total_rows(state);
	m->max_scroll = level_max_scroll(state);
	if (m->max_scroll <= 0) {
		m->thumb_y = m->y;
		m->thumb_h = m->h;
		return;
	}
	m->thumb_h = m->h * LEVEL_VISIBLE_ROWS / m->total_rows;
	if (m->thumb_h < 48)
		m->thumb_h = 48;
	if (m->thumb_h > m->h)
		m->thumb_h = m->h;
	span = m->h - m->thumb_h;
	m->thumb_y = m->y + span * state->select_scroll_row / m->max_scroll;
}

static void level_card_rect(const GameState *state, int index, CardRect *rc)
{
	int row = index / LEVEL_CARD_COLS;
	int col = index % LEVEL_CARD_COLS;

	rc->w = LEVEL_CARD_W;
	rc->h = LEVEL_CARD_H;
	rc->x = level_grid_left() + col * (LEVEL_CARD_W + LEVEL_CARD_GAP_X);
	rc->y = LEVEL_VIEW_TOP +
		(row - state->select_scroll_row) * (LEVEL_CARD_H + LEVEL_CARD_GAP_Y);
}

static void level_back_rect(int *x, int *y, int *w, int *h)
{
	*w = 240;
	*h = 54;
	*x = (WIN_W - *w) / 2;
	*y = WIN_H - 84;
}

int level_select_hit(const GameState *state, int mx, int my)
{
	int i;
	int bx, by, bw, bh;
	int start = state->select_scroll_row * LEVEL_CARD_COLS;
	int end = start + LEVEL_VISIBLE_ROWS * LEVEL_CARD_COLS;

	level_back_rect(&bx, &by, &bw, &bh);
	if (mx >= bx && mx <= bx + bw && my >= by && my <= by + bh)
		return state->level_count;

	if (end > state->level_count)
		end = state->level_count;
	if (my < LEVEL_VIEW_TOP || my > LEVEL_VIEW_TOP + level_view_h())
		return -1;

	for (i = start; i < end; i++) {
		CardRect rc;

		level_card_rect(state, i, &rc);
		if (mx >= rc.x && mx <= rc.x + rc.w && my >= rc.y && my <= rc.y + rc.h)
			return i;
	}

	return -1;
}

int level_select_scrollbar_hit(const GameState *state, int mx, int my)
{
	LevelScrollMetrics m;

	level_scroll_metrics(state, &m);
	if (m.max_scroll <= 0)
		return 0;
	if (mx < m.x - 4 || mx > m.x + m.w + 4 || my < m.y || my > m.y + m.h)
		return 0;
	if (my >= m.thumb_y && my <= m.thumb_y + m.thumb_h)
		return 2;
	return my < m.thumb_y ? 1 : 3;
}

int level_select_scrollbar_grab(const GameState *state, int my)
{
	LevelScrollMetrics m;
	int grab;

	level_scroll_metrics(state, &m);
	grab = my - m.thumb_y;
	if (grab < 0)
		grab = 0;
	if (grab > m.thumb_h)
		grab = m.thumb_h;
	return grab;
}

int level_select_scrollbar_row(const GameState *state, int my, int grab)
{
	LevelScrollMetrics m;
	int span;
	int y;
	int row;

	level_scroll_metrics(state, &m);
	if (m.max_scroll <= 0)
		return 0;
	span = m.h - m.thumb_h;
	if (span <= 0)
		return 0;
	y = my - grab - m.y;
	if (y < 0)
		y = 0;
	if (y > span)
		y = span;
	row = (int)((double)y * (double)m.max_scroll / (double)span + 0.5);
	if (row < 0)
		row = 0;
	if (row > m.max_scroll)
		row = m.max_scroll;
	return row;
}

static void draw_lock_icon(int cx, int cy, COLORREF color)
{
	setlinecolor(color);
	setlinestyle(PS_SOLID, 4);
	circle(cx, cy - 8, 14);
	setfillcolor(color);
	fillroundrect(cx - 22, cy - 6, cx + 22, cy + 24, 8, 8);
	setfillcolor(RGB(22, 26, 34));
	solidcircle(cx, cy + 7, 4);
}

static void draw_level_card(const GameState *state, int index)
{
	CardRect rc;
	const LevelInfo *lv = &state->levels[index];
	int selected = (state->select_choice == index);
	int cx;
	char buf[64];

	level_card_rect(state, index, &rc);
	cx = rc.x + rc.w / 2;

	setfillcolor(RGB(8, 10, 14));
	setlinecolor(RGB(8, 10, 14));
	fillroundrect(rc.x + 5, rc.y + 7, rc.x + rc.w + 5, rc.y + rc.h + 7, 20, 20);

	if (!lv->unlocked) {
		draw_round_box(rc.x, rc.y, rc.x + rc.w, rc.y + rc.h, 14,
			RGB(22, 26, 34), RGB(44, 50, 64));
	} else {
		draw_round_box(rc.x, rc.y, rc.x + rc.w, rc.y + rc.h, 14,
			selected ? RGB(34, 42, 58) : COL_UI_BG,
			selected ? COL_ACCENT : COL_UI_BORDER);
	}
	if (selected && lv->unlocked) {
		setlinecolor(COL_ACCENT);
		setlinestyle(PS_SOLID, 3);
		roundrect(rc.x, rc.y, rc.x + rc.w, rc.y + rc.h, 28, 28);
	}

	setfillcolor(lv->cleared ? COL_END : (lv->unlocked ? COL_ACCENT : RGB(52, 58, 72)));
	solidrectangle(rc.x + 16, rc.y + 2, rc.x + rc.w - 16, rc.y + 6);

	snprintf(buf, sizeof(buf), "第 %d 关", lv->id);
	ui_font(17, FW_NORMAL);
	settextcolor(lv->unlocked ? COL_TEXT_DIM : RGB(84, 92, 108));
	text_center(cx, rc.y + 22, buf);

	if (!lv->unlocked) {
		draw_lock_icon(cx, rc.y + 76, RGB(96, 104, 122));
		ui_font(17, FW_NORMAL);
		settextcolor(RGB(100, 108, 126));
		text_center(cx, rc.y + rc.h - 28, "通关上一关后解锁");
		return;
	}

	ui_font(26, FW_BOLD);
	settextcolor(COL_TITLE);
	text_center(cx, rc.y + 52, lv->name);

	if (lv->cleared) {
		ui_font(18, FW_BOLD);
		settextcolor(COL_END);
		text_center(cx, rc.y + 88, "已通关");

		ui_font(19, FW_NORMAL);
		settextcolor(COL_TEXT);
		snprintf(buf, sizeof(buf), "最佳步数：%d", lv->best_steps);
		text_center(cx, rc.y + 112, buf);
		snprintf(buf, sizeof(buf), "最佳金币：%d", lv->best_coins);
		text_center(cx, rc.y + 137, buf);
	} else {
		ui_font(20, FW_NORMAL);
		settextcolor(COL_ACCENT);
		text_center(cx, rc.y + 96, "可进入");

		ui_font(17, FW_NORMAL);
		settextcolor(COL_TEXT_DIM);
		text_center(cx, rc.y + 131, "按 Enter 或点击进入");
	}
}

static void draw_level_select(const GameState *state)
{
	int i;
	int cleared = 0;
	int bx, by, bw, bh;
	int start, end;
	int max_scroll;
	char buf[96];

	/* 背景细网格，与开屏界面呼应 */
	setlinecolor(RGB(22, 26, 34));
	setlinestyle(PS_SOLID, 1);
	for (i = 1; i < WIN_W / CELL_SIZE; i++)
		line(i * CELL_SIZE, 0, i * CELL_SIZE, WIN_H - 1);
	for (i = 1; i < WIN_H / CELL_SIZE; i++)
		line(0, i * CELL_SIZE, WIN_W - 1, i * CELL_SIZE);

	for (i = 0; i < state->level_count; i++)
		if (state->levels[i].cleared)
			cleared++;

	ui_font(44, FW_BOLD);
	settextcolor(COL_TITLE);
	text_center(WIN_W / 2, 38, "选择关卡");

	snprintf(buf, sizeof(buf), "已通关 %d / %d", cleared, state->level_count);
	ui_font(22, FW_NORMAL);
	settextcolor(COL_TEXT_DIM);
	text_center(WIN_W / 2, 100, buf);

	start = state->select_scroll_row * LEVEL_CARD_COLS;
	end = start + LEVEL_VISIBLE_ROWS * LEVEL_CARD_COLS;
	if (end > state->level_count)
		end = state->level_count;
	for (i = start; i < end; i++)
		draw_level_card(state, i);

	max_scroll = level_max_scroll(state);
	if (max_scroll > 0) {
		LevelScrollMetrics sm;

		level_scroll_metrics(state, &sm);
		setfillcolor(RGB(20, 24, 34));
		setlinecolor(RGB(20, 24, 34));
		fillroundrect(sm.x, sm.y, sm.x + sm.w, sm.y + sm.h, 8, 8);
		setfillcolor(state->select_scroll_drag ? COL_ACCENT : RGB(86, 104, 132));
		setlinecolor(state->select_scroll_drag ? COL_ACCENT : RGB(86, 104, 132));
		fillroundrect(sm.x, sm.thumb_y, sm.x + sm.w, sm.thumb_y + sm.thumb_h, 8, 8);

		snprintf(buf, sizeof(buf), "当前显示：第 %d-%d 关（共 %d 关）",
			state->levels[start].id, state->levels[end - 1].id,
			state->level_count);
		ui_font(18, FW_NORMAL);
		settextcolor(COL_TEXT_DIM);
		text_center(WIN_W / 2, WIN_H - 110, buf);
	}

	level_back_rect(&bx, &by, &bw, &bh);
	draw_button(bx, by, bw, bh, "返回主菜单",
		state->select_choice == state->level_count, 1);
}

/* 局内菜单布局与命中检测 */
typedef struct {
	int left;
	int top;
	int w;
	int h;
	int btn_x;
	int btn_y[PAUSE_COUNT];
	int btn_w;
	int btn_h;
} PauseLayout;

static const char *const PAUSE_LABELS[PAUSE_COUNT] = {
	"继续游戏",
	"重新开始本关",
	"返回关卡选择",
	"返回主菜单",
	"退出游戏"
};

static void pause_layout(PauseLayout *pl)
{
	int i;
	int gap = 12;

	pl->w = 440;
	pl->h = 468;
	pl->left = WIN_W / 2 - pl->w / 2;
	pl->top = WIN_H / 2 - pl->h / 2;
	pl->btn_w = 340;
	pl->btn_h = 54;
	pl->btn_x = WIN_W / 2 - pl->btn_w / 2;
	for (i = 0; i < PAUSE_COUNT; i++)
		pl->btn_y[i] = pl->top + 104 + i * (pl->btn_h + gap);
}

int pause_hit_button(int mx, int my)
{
	PauseLayout pl;
	int i;

	pause_layout(&pl);
	for (i = 0; i < PAUSE_COUNT; i++) {
		if (mx >= pl.btn_x && mx <= pl.btn_x + pl.btn_w &&
			my >= pl.btn_y[i] && my <= pl.btn_y[i] + pl.btn_h)
			return i;
	}

	return -1;
}

static void draw_pause_menu(const GameState *state)
{
	PauseLayout pl;
	int i;

	dim_screen(0, 0, WIN_W, WIN_H);
	pause_layout(&pl);

	setfillcolor(RGB(10, 11, 15));
	setlinecolor(RGB(10, 11, 15));
	fillroundrect(pl.left + 8, pl.top + 10, pl.left + pl.w + 8,
		pl.top + pl.h + 10, 28, 28);
	draw_round_box(pl.left, pl.top, pl.left + pl.w, pl.top + pl.h, 14,
		COL_UI_BG, COL_UI_BORDER);

	setfillcolor(COL_ACCENT);
	solidrectangle(pl.left + 20, pl.top + 2, pl.left + pl.w - 20, pl.top + 5);

	ui_font(32, FW_BOLD);
	settextcolor(COL_TITLE);
	text_center(WIN_W / 2, pl.top + 36, "游戏菜单");

	for (i = 0; i < PAUSE_COUNT; i++)
		draw_button(pl.btn_x, pl.btn_y[i], pl.btn_w, pl.btn_h,
			PAUSE_LABELS[i], state->pause_choice == i, 1);
}

/* 结算框与按钮的布局，绘制与鼠标命中检测共用，保证坐标一致 */
typedef struct {
	int left;
	int top;
	int w;
	int h;
	int btn_x[CHOICE_COUNT];
	int btn_y[CHOICE_COUNT];
	int btn_w;
	int btn_h;
} DialogLayout;

static void dialog_layout(DialogLayout *dl)
{
	int cx = WIN_W / 2;
	int cy = WIN_H / 2;
	int gap_x = 20;
	int gap_y = 16;
	int i;

	dl->w = 620;
	dl->h = 360;
	dl->left = cx - dl->w / 2;
	dl->top = cy - dl->h / 2;
	dl->btn_w = 250;
	dl->btn_h = 56;
	for (i = 0; i < CHOICE_COUNT; i++) {
		dl->btn_x[i] = dl->left + (dl->w - (dl->btn_w * 2 + gap_x)) / 2 +
			(i % 2) * (dl->btn_w + gap_x);
		dl->btn_y[i] = dl->top + 198 + (i / 2) * (dl->btn_h + gap_y);
	}
}

static int dialog_choice_enabled(const GameState *state, int choice)
{
	if (choice == CHOICE_NEXT)
		return state->current_level + 1 < state->level_count;
	return choice >= 0 && choice < CHOICE_COUNT;
}

int dialog_hit_button(const GameState *state, int mx, int my)
{
	DialogLayout dl;
	int i;

	dialog_layout(&dl);
	for (i = 0; i < CHOICE_COUNT; i++) {
		if (!dialog_choice_enabled(state, i))
			continue;
		if (mx >= dl.btn_x[i] && mx <= dl.btn_x[i] + dl.btn_w &&
			my >= dl.btn_y[i] && my <= dl.btn_y[i] + dl.btn_h)
			return i;
	}

	return -1;
}

static void draw_cleared(const GameState *state)
{
	static const char *const labels[CHOICE_COUNT] = {
		"下一关", "重新开始", "返回关卡选择", "退出游戏"
	};
	char buf[64];
	char buf2[64];
	int x;
	int w1, w2;
	int text_gap = 44;
	int cx = WIN_W / 2;
	int i;
	DialogLayout dl;

	dialog_layout(&dl);

	dim_screen(0, 0, WIN_W, WIN_H);

	setfillcolor(RGB(10, 11, 15));
	solidrectangle(dl.left + 8, dl.top + 10, dl.left + dl.w + 8, dl.top + dl.h + 10);

	draw_round_box(dl.left, dl.top, dl.left + dl.w, dl.top + dl.h, 14,
		COL_UI_BG, COL_UI_BORDER);

	setfillcolor(COL_END);
	solidrectangle(dl.left + 20, dl.top + 2, dl.left + dl.w - 20, dl.top + 5);

	ui_font(34, FW_BOLD);
	settextcolor(COL_TEXT);
	text_center(cx, dl.top + 34, "恭喜你到达终点！");

	if (state->current_level >= 0 && state->current_level < state->level_count) {
		snprintf(buf, sizeof(buf), "第 %d 关 · %s",
			state->levels[state->current_level].id,
			state->levels[state->current_level].name);
		ui_font(22, FW_NORMAL);
		settextcolor(COL_ACCENT);
		text_center(cx, dl.top + 94, buf);
	}

	snprintf(buf, sizeof(buf), "步数：%d", state->steps);
	snprintf(buf2, sizeof(buf2), "金币：%d / %d",
		state->coins_collected, state->map.coin_total);
	ui_font(24, FW_NORMAL);
	settextcolor(COL_TEXT);
	w1 = textwidth(buf);
	w2 = textwidth(buf2);
	x = cx - (w1 + text_gap + w2) / 2;
	outtextxy(x, dl.top + 134, buf);
	outtextxy(x + w1 + text_gap, dl.top + 134, buf2);

	for (i = 0; i < CHOICE_COUNT; i++)
		draw_button(dl.btn_x[i], dl.btn_y[i], dl.btn_w, dl.btn_h, labels[i],
			state->choice == i, dialog_choice_enabled(state, i));
}

static void draw_fatal(const GameState *state)
{
	const char *msg;
	const char *hint;
	int box_w = 520;
	int box_h = 220;
	int left = WIN_W / 2 - box_w / 2;
	int top = WIN_H / 2 - box_h / 2;

	if (state->level_list_status == LEVEL_LIST_ERR_MISSING) {
		msg = "关卡列表缺失";
		hint = "按回车键退出游戏";
	} else if (state->level_list_status == LEVEL_LIST_ERR_FORMAT) {
		msg = "关卡列表格式错误";
		hint = "按回车键退出游戏";
	} else if (state->fatal_from_select) {
		msg = (state->map_status == MAP_ERR_MISSING) ? "关卡地图缺失" : "关卡地图格式错误";
		hint = "按回车键返回关卡选择";
	} else if (state->map_status == MAP_ERR_MISSING) {
		msg = "地图文件缺失";
		hint = "按回车键退出游戏";
	} else {
		msg = "地图文件格式错误";
		hint = "按回车键退出游戏";
	}

	setbkcolor(COL_BG);
	cleardevice();

	draw_round_box(left, top, left + box_w, top + box_h, 16, COL_UI_BG, COL_WARN);
	setlinecolor(COL_WARN);
	setlinestyle(PS_SOLID, 2);
	roundrect(left, top, left + box_w, top + box_h, 32, 32);

	ui_font(40, FW_BOLD);
	settextcolor(COL_WARN);
	text_center(WIN_W / 2, top + 58, msg);

	ui_font(22, FW_NORMAL);
	settextcolor(COL_TEXT);
	text_center(WIN_W / 2, top + 136, hint);
}

void render_frame(const GameState *state)
{
	double gray_radius = 0.0;
	int portal_active = (state->portal_anim != PORTAL_ANIM_NONE);

	setbkmode(TRANSPARENT);
	setbkcolor(COL_BG);
	cleardevice();

	if (state->screen == SCREEN_SPLASH) {
		draw_splash(state);
		return;
	}
	if (state->screen == SCREEN_LEVEL_SELECT) {
		draw_level_select(state);
		return;
	}

	if (state->phase == PHASE_FATAL) {
		draw_fatal(state);
		return;
	}

	s_cam_x = camera_offset_x(state);
	s_cam_y = camera_offset_y(state);

	draw_map(state);
	if (state->current_level >= 0 && state->current_level < state->level_count &&
		state->levels[state->current_level].map_type == MAP_TYPE_FOG)
		apply_fog_mask(state);
	draw_magnet_coins(state);
	if (!portal_active)
		draw_player(state);
	if (state->phase == PHASE_PLAYING && !portal_active)
		draw_prompt(state);
	draw_hud(state);
	if (state->phase == PHASE_PLAYING)
		draw_play_menu_button(state);

	/* 计算当前黑白同心圆半径：传送选点与完全展开时为全屏，过渡中取插值半径 */
	if (state->phase == PHASE_PLAYING) {
		if (state->portal_targeting) {
			gray_radius = GRAY_MAX_RADIUS;
		} else if (state->backpack_open) {
			if (state->gray_trans == GRAY_TRANS_OPENING)
				gray_radius = gray_transition_radius(state);
			else
				gray_radius = GRAY_MAX_RADIUS;
		} else if (state->gray_trans == GRAY_TRANS_CLOSING) {
			if (gray_transition_closing(state))
				gray_radius = gray_transition_radius(state);
		}
	}

	if (gray_radius > 0.5)
		apply_gray_circle(gray_radius);

	/* 圆环、道具介绍与传送选点提示始终绘制在灰度层之上并保持彩色 */
	if (state->phase == PHASE_PLAYING) {
		if (portal_active) {
			unsigned long now = GetTickCount();
			double scale = portal_anim_scale(state, now);
			int scx = state->portal_src_col * CELL_SIZE + CELL_SIZE / 2 + s_cam_x;
			int scy = state->portal_src_row * CELL_SIZE + CELL_SIZE / 2 + s_cam_y +
				PORTAL_GROUND_Y_OFFSET;
			int dcx = state->portal_dst_col * CELL_SIZE + CELL_SIZE / 2 + s_cam_x;
			int dcy = state->portal_dst_row * CELL_SIZE + CELL_SIZE / 2 + s_cam_y +
				PORTAL_GROUND_Y_OFFSET;

			/* 蓝色入口在起点、红色出口在终点；角色与双门绘制在灰度层之上保持彩色 */
			draw_portal_floor(dcx, dcy, scale, 1, now);
			draw_portal_floor(scx, scy, scale, 0, now);
			/* 角色始终位于门体前沿高光弧之上，下沉与升起仅按门底边缘裁剪 */
			draw_portal_front_rim(dcx, dcy, scale, 1);
			draw_portal_front_rim(scx, scy, scale, 0);
			draw_player(state);
		} else if (state->portal_targeting) {
			draw_portal_overlay(state);
		} else if (state->backpack_open || ring_anim_closing_active(state)) {
			draw_backpack_ring(state);
			if (state->backpack_open)
				draw_tooltip(state);
		}
	}

	if (state->phase == PHASE_CLEARED)
		draw_cleared(state);
	else if (state->phase == PHASE_PAUSED)
		draw_pause_menu(state);
}
