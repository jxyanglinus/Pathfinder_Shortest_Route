#include <raylib.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "render.h"
#include "sprite.h"
#include "platform.h"
#include "font_charset.h"
#include "audio.h"

/* 颜色统一使用 raylib Color，像素配色以 RGB 宏直接声明 */
#define COL_RGB(r, g, b) ((Color){ (unsigned char)(r), (unsigned char)(g), (unsigned char)(b), 255 })
#define FW_NORMAL 400
#define FW_BOLD   700

/* 配色 */
#define COL_BG          COL_RGB(0, 0, 0)
#define COL_UI_BG       COL_RGB(30, 36, 48)
#define COL_UI_BORDER   COL_RGB(58, 70, 92)
#define COL_TITLE       COL_RGB(242, 245, 250)
#define COL_FLOOR_A     COL_RGB(54, 61, 54)
#define COL_FLOOR_B     COL_RGB(47, 54, 48)
#define COL_GRID        COL_RGB(30, 35, 31)
#define COL_STONE_SEAM  COL_RGB(26, 31, 27)
#define COL_STONE_HI    COL_RGB(84, 94, 82)
#define COL_STONE_LO    COL_RGB(34, 40, 35)
#define COL_STONE_PIT   COL_RGB(22, 26, 23)
#define COL_MOSS_DARK   COL_RGB(38, 70, 46)
#define COL_MOSS_MID    COL_RGB(62, 106, 64)
#define COL_MOSS_LIGHT  COL_RGB(96, 148, 84)
#define COL_MOSS_GLOW   COL_RGB(150, 224, 138)
#define COL_VINE_DARK   COL_RGB(22, 42, 30)
#define COL_VINE_SHADOW COL_RGB(12, 22, 16)
#define COL_VINE_MID    COL_RGB(44, 86, 50)
#define COL_VINE_BODY   COL_RGB(32, 62, 42)
#define COL_VINE_LIGHT  COL_RGB(86, 140, 76)
#define COL_VINE_HI     COL_RGB(156, 212, 128)
#define COL_WALL_TOP    COL_RGB(66, 78, 84)
#define COL_WALL_TOP_HI COL_RGB(98, 114, 120)
#define COL_WALL_TOP_LO COL_RGB(40, 50, 56)
#define COL_WALL_MORTAR COL_RGB(23, 29, 34)
#define COL_WALL_FACE   COL_RGB(44, 54, 60)
#define COL_WALL_FACE_HI COL_RGB(108, 126, 130)
#define COL_WALL_FACE_LO COL_RGB(20, 26, 31)
#define COL_WALL_EDGE   COL_RGB(14, 18, 22)
#define COL_START       COL_RGB(74, 134, 188)
#define COL_END         COL_RGB(216, 174, 80)
#define COL_END_MARKER  COL_RGB(214, 82, 82)
#define COL_COIN        COL_RGB(240, 196, 72)
#define COL_COIN_BACK   COL_RGB(212, 168, 58)
#define COL_COIN_HI     COL_RGB(255, 226, 132)
#define COL_COIN_LO     COL_RGB(170, 118, 30)
#define COL_COIN_TEXT   COL_RGB(104, 68, 14)

#define COIN_SWING_PERIOD_MS 3000.0
#define COIN_PI 3.14159265358979323846
#define COIN_SWING_AMP (COIN_PI / 3.0)
#define PORTAL_ICON_SPIN_MS 4800
#define MAGNET_FLOAT_MS 2200
#define MAGNET_FLOAT_AMP 6.0
#define LAMP_FLAME_MS 1600
#define COL_TEXT        COL_RGB(214, 220, 232)
#define COL_TEXT_DIM    COL_RGB(130, 138, 156)
#define COL_ACCENT      COL_RGB(96, 206, 255)
#define COL_WARN        COL_RGB(232, 122, 112)
#define COL_ITEM_PORTAL       COL_RGB(108, 92, 220)
#define COL_ITEM_PORTAL_DARK  COL_RGB(38, 32, 78)
#define COL_ITEM_PORTAL_MID   COL_RGB(84, 68, 190)
#define COL_ITEM_PORTAL_LIGHT COL_RGB(150, 232, 255)
#define COL_ITEM_MAGNET       COL_RGB(220, 76, 68)
#define COL_ITEM_MAGNET_DARK  COL_RGB(70, 24, 22)
#define COL_ITEM_MAGNET_HI    COL_RGB(246, 132, 120)
#define COL_ITEM_MAGNET_TIP   COL_RGB(220, 224, 234)
#define COL_ITEM_LAMP         COL_RGB(246, 190, 86)
#define COL_ITEM_LAMP_DARK    COL_RGB(84, 56, 22)
#define COL_ITEM_LAMP_MID     COL_RGB(190, 128, 44)
#define COL_ITEM_LAMP_HI      COL_RGB(255, 248, 206)
#define COL_ITEM_LAMP_FLAME   COL_RGB(255, 142, 42)
#define COL_ITEM_LAMP_FLAME_CORE COL_RGB(255, 244, 176)
#define COL_GROUND_SHADOW     COL_RGB(40, 43, 37)

/* 遗迹机关配色：苔藓石墩、荆棘陷阱、遗迹石钥与符文石门 */
#define COL_BOULDER_BASE   COL_RGB(94, 106, 90)
#define COL_BOULDER_HI     COL_RGB(146, 160, 132)
#define COL_BOULDER_LO     COL_RGB(52, 62, 54)
#define COL_BOULDER_EDGE   COL_RGB(24, 30, 26)
#define COL_KEY_STONE      COL_RGB(206, 212, 200)
#define COL_KEY_HI         COL_RGB(246, 250, 240)
#define COL_KEY_LO         COL_RGB(118, 126, 120)
#define COL_KEY_EDGE       COL_RGB(38, 44, 42)
#define COL_KEY_RUNE       COL_RGB(240, 196, 72)
#define COL_THORN_PIT      COL_RGB(16, 22, 18)
#define COL_THORN_BONE     COL_RGB(220, 210, 184)
#define COL_THORN_BONE_HI  COL_RGB(255, 248, 224)
#define COL_DOOR_FRAME     COL_RGB(84, 96, 92)
#define COL_DOOR_FRAME_HI  COL_RGB(128, 142, 132)
#define COL_DOOR_LEAF      COL_RGB(42, 50, 56)
#define COL_DOOR_LEAF_HI   COL_RGB(62, 74, 78)
#define COL_DOOR_RUNE      COL_RGB(108, 214, 238)

#define RING_RADIUS    92
#define RING_SLOT_SIZE 40

/* 地图像素贴图：每格 25×25 逻辑像素、每像素 4×4 屏幕像素，与主角像素画比例一致 */
#define TILE_PX         4
#define TILE_LP         (CELL_SIZE / TILE_PX)
#define FLOOR_VARIANTS  8
#define WALL_VARIANTS   2

/* ===== Raylib 绘制辅助：以 raylib 为唯一后端，保留原像素风的闭区间坐标与线条风格 ===== */
static void gfx_draw_canvas(RenderTexture2D rt, int x, int y)
{
	if (rt.id == 0)
		return;
	DrawTexturePro(rt.texture,
		(Rectangle){ 0.0f, 0.0f, (float)rt.texture.width, (float)-rt.texture.height },
		(Rectangle){ (float)x, (float)y, (float)rt.texture.width, (float)rt.texture.height },
		(Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
}

/* 原生分辨率视口画布：按窗口尺寸等比计算设备像素视口，逻辑坐标在视口相机下直接按设备像素渲染 */
static RenderTexture2D s_frame_rt = { 0 };
static int s_view_w = WIN_W;
static int s_view_h = WIN_H;
static float s_render_scale = 1.0f;
static int s_view_ready = 0;

static void gfx_release_font_styles(void);

/* 呈现/输入换算相机：目标为 1280×720 逻辑视口中心，偏移为窗口中心，zoom 按窗口等比缩放 */
static Camera2D gfx_present_camera(void)
{
	int sw = GetScreenWidth();
	int sh = GetScreenHeight();
	float sx, sy, scale;
	Camera2D cam;

	if (sw <= 0)
		sw = WIN_W;
	if (sh <= 0)
		sh = WIN_H;
	sx = (float)sw / (float)WIN_W;
	sy = (float)sh / (float)WIN_H;
	scale = (sx < sy) ? sx : sy;
	if (scale <= 0.0f)
		scale = 1.0f;
	cam.offset = (Vector2){ (float)sw * 0.5f, (float)sh * 0.5f };
	cam.target = (Vector2){ (float)WIN_W * 0.5f, (float)WIN_H * 0.5f };
	cam.rotation = 0.0f;
	cam.zoom = scale;
	return cam;
}

void screen_to_logical(int sx, int sy, int *lx, int *ly)
{
	Camera2D cam = gfx_present_camera();
	Vector2 world = GetScreenToWorld2D((Vector2){ (float)sx, (float)sy }, cam);

	if (lx != NULL)
		*lx = (int)floorf(world.x);
	if (ly != NULL)
		*ly = (int)floorf(world.y);
}

/* 视口相机：逻辑坐标 (0,0)-(1280,720) 映射到原生视口纹理的像素范围 */
static Camera2D gfx_viewport_camera(void)
{
	Camera2D cam;

	cam.offset = (Vector2){ 0.0f, 0.0f };
	cam.target = (Vector2){ 0.0f, 0.0f };
	cam.rotation = 0.0f;
	cam.zoom = s_render_scale;
	return cam;
}

static void gfx_ensure_frame_rt(void)
{
	int sw = GetScreenWidth();
	int sh = GetScreenHeight();
	float scale, zoom;
	int vw, vh;

	if (sw <= 0)
		sw = WIN_W;
	if (sh <= 0)
		sh = WIN_H;
	scale = (float)sw / (float)WIN_W;
	if ((float)sh / (float)WIN_H < scale)
		scale = (float)sh / (float)WIN_H;
	if (scale <= 0.0f)
		scale = 1.0f;
	vw = (int)floorf((float)WIN_W * scale + 0.5f);
	vh = (int)floorf((float)WIN_H * scale + 0.5f);
	if (vw < 1)
		vw = 1;
	if (vh < 1)
		vh = 1;
	if (vw > sw)
		vw = sw;
	if (vh > sh)
		vh = sh;
	zoom = (float)vw / (float)WIN_W;
	if ((float)vh / (float)WIN_H < zoom)
		zoom = (float)vh / (float)WIN_H;
	if (!s_view_ready || fabsf(zoom - s_render_scale) > 0.0001f) {
		if (s_view_ready)
			gfx_release_font_styles();
		s_render_scale = zoom;
	}
	s_view_w = vw;
	s_view_h = vh;
	s_view_ready = 1;
	if (s_frame_rt.id == 0 || s_frame_rt.texture.width != vw || s_frame_rt.texture.height != vh) {
		if (s_frame_rt.id != 0) {
			UnloadRenderTexture(s_frame_rt);
			s_frame_rt.id = 0;
		}
		s_frame_rt = LoadRenderTexture(vw, vh);
		if (s_frame_rt.id != 0)
			SetTextureFilter(s_frame_rt.texture, TEXTURE_FILTER_POINT);
	}
}

static void gfx_present_frame(void)
{
	int sw, sh, ox, oy;

	if (s_frame_rt.id == 0 || GetScreenWidth() <= 0 || GetScreenHeight() <= 0)
		return;
	sw = GetScreenWidth();
	sh = GetScreenHeight();
	ox = (sw - s_view_w) / 2;
	oy = (sh - s_view_h) / 2;
	DrawTexturePro(s_frame_rt.texture,
		(Rectangle){ 0.0f, 0.0f, (float)s_view_w, -(float)s_view_h },
		(Rectangle){ (float)ox, (float)oy, (float)s_view_w, (float)s_view_h },
		(Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
}

static int s_text_height = 18;
static int s_text_weight = FW_NORMAL;

static int gfx_line_width(int w)
{
	return (w > 0) ? w : 1;
}

/* 矩形使用闭区间坐标，与原有像素 UI 布局保持一致；颜色与线宽由调用方显式传入 */
static void gfx_box_fill(int x1, int y1, int x2, int y2, Color color)
{
	if (x2 < x1 || y2 < y1)
		return;
	DrawRectangle(x1, y1, x2 - x1 + 1, y2 - y1 + 1, color);
}

static void gfx_box_stroke(int x1, int y1, int x2, int y2, int line_width, Color color)
{
	if (x2 < x1 || y2 < y1)
		return;
	DrawRectangleLinesEx((Rectangle){ (float)x1, (float)y1,
		(float)(x2 - x1 + 1), (float)(y2 - y1 + 1) },
		(float)(line_width > 0 ? line_width : 1), color);
}

static void gfx_segment(int x1, int y1, int x2, int y2, int line_width, Color color)
{
	if (line_width <= 1)
		DrawLine(x1, y1, x2, y2, color);
	else
		DrawLineEx((Vector2){ (float)x1, (float)y1 },
			(Vector2){ (float)x2, (float)y2 }, (float)line_width, color);
}

static void gfx_disc_fill(int cx, int cy, int r, Color color)
{
	if (r < 0)
		return;
	DrawCircle(cx, cy, (float)r, color);
}

static void gfx_disc_stroke(int cx, int cy, int r, int line_width, Color color)
{
	if (r < 0)
		return;
	if (line_width <= 1) {
		DrawCircleLines(cx, cy, (float)r, color);
		return;
	}
	{
		float half = (float)(line_width - 1) * 0.5f;
		float inner = (float)r - half - 0.5f;
		float outer = (float)r + half + 0.5f;
		int segments = (int)((float)r * 4.0f);

		if (inner < 0.0f)
			inner = 0.0f;
		if (segments < 24)
			segments = 24;
		if (segments > 64)
			segments = 64;
		DrawRing((Vector2){ (float)cx, (float)cy }, inner, outer,
			0.0f, 360.0f, segments, color);
	}
}

static void gfx_oval_fill(int x1, int y1, int x2, int y2, Color color)
{
	float cx = (float)(x1 + x2) * 0.5f;
	float cy = (float)(y1 + y2) * 0.5f;
	float rx = (float)(x2 - x1) * 0.5f;
	float ry = (float)(y2 - y1) * 0.5f;

	if (rx < 0.0f || ry < 0.0f)
		return;
	DrawEllipse((int)floorf(cx + 0.5f), (int)floorf(cy + 0.5f), rx, ry, color);
}

static void gfx_oval_stroke(int x1, int y1, int x2, int y2, int line_width, Color color)
{
	float cx = (float)(x1 + x2) * 0.5f;
	float cy = (float)(y1 + y2) * 0.5f;
	float rx = (float)(x2 - x1) * 0.5f;
	float ry = (float)(y2 - y1) * 0.5f;
	int i;

	if (rx < 0.0f || ry < 0.0f)
		return;
	if (line_width <= 1) {
		DrawEllipseLines((int)floorf(cx + 0.5f), (int)floorf(cy + 0.5f), rx, ry, color);
		return;
	}
	for (i = 0; i < line_width; i++) {
		float off = (float)i - (float)(line_width - 1) * 0.5f;
		float trx = rx + off;
		float try_ = ry + off;

		if (trx >= 0.0f && try_ >= 0.0f)
			DrawEllipseLines((int)floorf(cx + 0.5f), (int)floorf(cy + 0.5f),
				trx, try_, color);
	}
}

/* 椭圆弧：raylib 未提供椭圆弧原语，按起止弧度采样并用 DrawLineEx 描边 */
static void gfx_arc_draw(int x1, int y1, int x2, int y2, double start, double end,
	int line_width, Color color)
{
	float cx = (float)(x1 + x2) * 0.5f;
	float cy = (float)(y1 + y2) * 0.5f;
	float rx = (float)(x2 - x1) * 0.5f;
	float ry = (float)(y2 - y1) * 0.5f;
	double span = end - start;
	int steps;
	int i;
	Vector2 prev;
	double first = start;

	if (rx <= 0.0f || ry <= 0.0f)
		return;
	if (span < 0.0) {
		double tmp = start;
		start = end;
		end = tmp;
		span = -span;
	}
	steps = (int)(span / 0.06);
	if (steps < 8)
		steps = 8;
	if (steps > 240)
		steps = 240;
	prev = (Vector2){ cx + rx * (float)cos(first), cy + ry * (float)sin(first) };
	for (i = 1; i <= steps; i++) {
		double a = start + span * (double)i / (double)steps;
		Vector2 cur = { cx + rx * (float)cos(a), cy + ry * (float)sin(a) };

		DrawLineEx(prev, cur, (float)line_width, color);
		prev = cur;
	}
}

static void gfx_round_box_fill(int x1, int y1, int x2, int y2, int ew, int eh, Color color)
{
	int w = x2 - x1 + 1;
	int h = y2 - y1 + 1;
	float radius;
	float roundness;

	if (w <= 0 || h <= 0)
		return;
	if (ew <= 0 || eh <= 0) {
		gfx_box_fill(x1, y1, x2, y2, color);
		return;
	}
	radius = (float)((ew < eh ? ew : eh) * 0.5);
	roundness = radius / (float)(w < h ? w : h);
	if (roundness > 1.0f)
		roundness = 1.0f;
	DrawRectangleRounded((Rectangle){ (float)x1, (float)y1, (float)w, (float)h },
		roundness, 8, color);
}

static void gfx_round_box_stroke(int x1, int y1, int x2, int y2, int ew, int eh,
	int line_width, Color color)
{
	int w = x2 - x1 + 1;
	int h = y2 - y1 + 1;
	float radius;
	float roundness;

	if (w <= 0 || h <= 0)
		return;
	if (ew <= 0 || eh <= 0) {
		gfx_box_stroke(x1, y1, x2, y2, line_width, color);
		return;
	}
	radius = (float)((ew < eh ? ew : eh) * 0.5);
	roundness = radius / (float)(w < h ? w : h);
	if (roundness > 1.0f)
		roundness = 1.0f;
	DrawRectangleRoundedLinesEx((Rectangle){ (float)x1, (float)y1, (float)w, (float)h },
		roundness, 8, (float)(line_width > 0 ? line_width : 1), color);
}

/* ===== 像素风文字：加载随项目分发的中文像素字体，阈值化字形为硬边像素，按需生成字号样式 ===== */
#define GFX_FONT_REL_PATH "fonts/fusion-pixel-12px-zh_hans.ttf"
#define GFX_FONT_MAX_CODEPOINTS 512

typedef struct GfxFontStyle {
	int height;
	int device_height;
	int owns_font;
	int line_height;
	Font font;
	struct GfxFontStyle *next;
} GfxFontStyle;

static GfxFontStyle *s_font_styles = NULL;
static int s_font_codepoints[GFX_FONT_MAX_CODEPOINTS];
static int s_font_codepoint_count = 0;
static int s_font_codepoints_ready = 0;

static int gfx_cp_compare(const void *a, const void *b)
{
	int ca = *(const int *)a;
	int cb = *(const int *)b;

	return (ca > cb) - (ca < cb);
}

static void gfx_build_font_codepoints(void)
{
	const char *p;
	int i, j;
	int n = 0;

	if (s_font_codepoints_ready)
		return;
	for (i = 32; i <= 126 && n < GFX_FONT_MAX_CODEPOINTS; i++)
		s_font_codepoints[n++] = i;
	p = FONT_CHARSET_TEXT;
	while (*p != '\0') {
		int size = 0;
		int cp = GetCodepointNext(p, &size);

		if (size <= 0)
			break;
		if (cp > 126 && n < GFX_FONT_MAX_CODEPOINTS)
			s_font_codepoints[n++] = cp;
		p += size;
	}
	qsort(s_font_codepoints, (size_t)n, sizeof(int), gfx_cp_compare);
	j = 0;
	for (i = 0; i < n; i++) {
		if (j == 0 || s_font_codepoints[i] != s_font_codepoints[j - 1])
			s_font_codepoints[j++] = s_font_codepoints[i];
	}
	s_font_codepoint_count = j;
	s_font_codepoints_ready = 1;
}

static Font gfx_load_crisp_font(const char *path, int height)
{
	Font font = { 0 };
	int data_size = 0;
	unsigned char *file_data;
	GlyphInfo *glyphs;
	Image atlas;
	int i;

	file_data = LoadFileData(path, &data_size);
	if (file_data == NULL || data_size <= 0)
		return font;
	glyphs = LoadFontData(file_data, data_size, height, s_font_codepoints, s_font_codepoint_count, FONT_DEFAULT);
	UnloadFileData(file_data);
	if (glyphs == NULL)
		return font;
	for (i = 0; i < s_font_codepoint_count; i++) {
		Image *img = &glyphs[i].image;
		unsigned char *px;
		int p, total;

		if (img->data == NULL || img->width <= 0 || img->height <= 0)
			continue;
		if (img->format != PIXELFORMAT_UNCOMPRESSED_GRAYSCALE)
			continue;
		px = (unsigned char *)img->data;
		total = img->width * img->height;
		for (p = 0; p < total; p++)
			px[p] = (px[p] >= 110) ? 255 : 0;
	}
	font.glyphCount = s_font_codepoint_count;
	font.glyphPadding = 4;
	atlas = GenImageFontAtlas(glyphs, &font.recs, s_font_codepoint_count, height, font.glyphPadding, 1);
	if (atlas.data != NULL) {
		font.texture = LoadTextureFromImage(atlas);
		UnloadImage(atlas);
	}
	if (font.texture.id == 0) {
		UnloadFontData(glyphs, s_font_codepoint_count);
		return font;
	}
	font.baseSize = height;
	font.glyphs = glyphs;
	SetTextureFilter(font.texture, TEXTURE_FILTER_POINT);
	return font;
}

static void gfx_release_font_styles(void)
{
	GfxFontStyle *st = s_font_styles;

	while (st != NULL) {
		GfxFontStyle *next = st->next;

		if (st->owns_font && st->font.texture.id != 0)
			UnloadFont(st->font);
		free(st);
		st = next;
	}
	s_font_styles = NULL;
}

/* 与当前渲染比例匹配的设备像素字号，用于按原生分辨率生成字形并 1:1 绘制 */
static float gfx_text_draw_size(const GfxFontStyle *st)
{
	if (st->owns_font && st->font.baseSize > 0)
		return (float)st->font.baseSize / s_render_scale;
	return (float)st->height;
}

static int gfx_bold_px(void)
{
	int px = (int)floorf(s_render_scale + 0.5f);

	return (px > 0) ? px : 1;
}

static GfxFontStyle *gfx_get_style(int height, int weight)
{
	GfxFontStyle *st;
	char path[1024];
	const char *dir;
	int device_h;

	(void)weight;
	device_h = (int)floorf((float)height * s_render_scale + 0.5f);
	if (device_h < 1)
		device_h = 1;
	for (st = s_font_styles; st != NULL; st = st->next) {
		if (st->height == height && st->device_height == device_h)
			return st;
	}
	st = (GfxFontStyle *)calloc(1, sizeof(GfxFontStyle));
	if (st == NULL)
		return NULL;
	gfx_build_font_codepoints();
	st->height = height;
	st->device_height = device_h;
	st->line_height = height;
	dir = GetApplicationDirectory();
	if (dir == NULL)
		dir = "";
	snprintf(path, sizeof(path), "%s%s", dir, GFX_FONT_REL_PATH);
	path[sizeof(path) - 1] = '\0';
	if (FileExists(path)) {
		st->font = gfx_load_crisp_font(path, device_h);
		if (st->font.texture.id != 0)
			st->owns_font = 1;
	}
	if (st->font.texture.id == 0) {
		st->font = GetFontDefault();
		st->owns_font = 0;
	}
	st->next = s_font_styles;
	s_font_styles = st;
	return st;
}

static int gfx_measure_run(GfxFontStyle *st, const char *text, int len, int weight)
{
	int i = 0;
	double total = 0.0;
	double font_size = (double)gfx_text_draw_size(st);
	double base_size = (st->font.baseSize > 0) ? (double)st->font.baseSize : 1.0;

	while (i < len) {
		int size = 0;
		int cp = GetCodepointNext(text + i, &size);
		int index;

		if (size <= 0 || i + size > len)
			break;
		i += size;
		index = GetGlyphIndex(st->font, cp);
		if (index >= 0 && index < st->font.glyphCount)
			total += (double)st->font.glyphs[index].advanceX * (font_size / base_size);
	}
	{
		int w = (int)floor(total + 0.5);

		if (weight >= FW_BOLD)
			w += 1;
		return w;
	}
}

static int gfx_text_width(const char *text)
{
	GfxFontStyle *st;
	int len = (int)strlen(text);
	int max_w = 0;
	int start = 0;
	int i;

	st = gfx_get_style(s_text_height, s_text_weight);
	if (st == NULL)
		return 0;
	for (i = 0; i <= len; i++) {
		if (i == len || text[i] == '\n') {
			int w = gfx_measure_run(st, text + start, i - start, s_text_weight);

			if (w > max_w)
				max_w = w;
			start = i + 1;
		}
	}
	return max_w;
}

static int gfx_text_height(const char *text)
{
	GfxFontStyle *st = gfx_get_style(s_text_height, s_text_weight);

	(void)text;
	return (st != NULL) ? st->line_height : s_text_height;
}

static void gfx_draw_text_run(GfxFontStyle *st, const char *text, int len,
	int x, int y, int weight, Color color)
{
	char buf[1024];

	if (len >= (int)sizeof(buf))
		len = (int)sizeof(buf) - 1;
	if (len < 0)
		len = 0;
	memcpy(buf, text, (size_t)len);
	buf[len] = '\0';
	if (len == 0)
		return;
	{
		float font_size = gfx_text_draw_size(st);
		float sx = floorf((float)x * s_render_scale + 0.5f) / s_render_scale;
		float sy = floorf((float)y * s_render_scale + 0.5f) / s_render_scale;

		DrawTextEx(st->font, buf, (Vector2){ sx, sy }, font_size, 0.0f, color);
		if (weight >= FW_BOLD)
			DrawTextEx(st->font, buf,
				(Vector2){ sx + (float)gfx_bold_px() / s_render_scale, sy },
				font_size, 0.0f, color);
	}
}

static void gfx_text_out(int x, int y, const char *text, Color color)
{
	GfxFontStyle *st;
	int len = (int)strlen(text);
	int start = 0;
	int i;

	st = gfx_get_style(s_text_height, s_text_weight);
	if (st == NULL)
		return;
	for (i = 0; i <= len; i++) {
		if (i == len || text[i] == '\n') {
			gfx_draw_text_run(st, text + start, i - start, x, y, s_text_weight, color);
			y += st->line_height;
			start = i + 1;
		}
	}
}

/* 单个符号居中绘制并支持横向缩放与镜像，用于金币上的美刀符号 */
static void gfx_draw_symbol_centered(int cx, int cy, int height, int weight,
	const char *text, Color fg, float scale_x, int mirror)
{
	GfxFontStyle *st = gfx_get_style(height, weight);
	int size = 0;
	int cp;
	int index;
	Rectangle rec;
	int dest_w;
	int dest_h;
	Rectangle src;
	Rectangle dst;

	if (st == NULL || scale_x <= 0.0f)
		return;
	cp = GetCodepointNext(text, &size);
	index = GetGlyphIndex(st->font, cp);
	if (index < 0 || index >= st->font.glyphCount)
		return;
	rec = st->font.recs[index];
	if (rec.width <= 0.0f || rec.height <= 0.0f)
		return;
	dest_w = (int)(rec.width * scale_x + 0.5f);
	if (dest_w < 1)
		dest_w = 1;
	dest_h = (int)rec.height;
	if (mirror)
		src = (Rectangle){ rec.x + rec.width, rec.y, -rec.width, rec.height };
	else
		src = (Rectangle){ rec.x, rec.y, rec.width, rec.height };
	{
		float dev_x = floorf((float)cx * s_render_scale - (float)dest_w * 0.5f + 0.5f);
		float dev_y = floorf((float)cy * s_render_scale - (float)dest_h * 0.5f + 0.5f);

		dst = (Rectangle){ dev_x / s_render_scale, dev_y / s_render_scale,
			(float)dest_w / s_render_scale, (float)dest_h / s_render_scale };
	}
	DrawTexturePro(st->font.texture, src, dst, (Vector2){ 0.0f, 0.0f }, 0.0f, fg);
	if (weight >= FW_BOLD)
		DrawTexturePro(st->font.texture, src,
			(Rectangle){ dst.x + (float)gfx_bold_px() / s_render_scale, dst.y,
				dst.width, dst.height },
			(Vector2){ 0.0f, 0.0f }, 0.0f, fg);
}

/* 玩法世界相机：每帧按镜头中心世界坐标构造，世界空间图层通过 BeginMode2D 直接使用世界坐标绘制 */
static Camera2D s_world_cam = { 0 };

/* 把世界坐标换算为逻辑屏幕坐标（用于迷雾等屏幕空间叠加层） */
static Vector2 world_to_screen_point(double wx, double wy)
{
	return GetWorldToScreen2D((Vector2){ (float)wx, (float)wy }, s_world_cam);
}

/* 世界图层绘制相机：把逻辑世界相机叠加视口缩放，直接在原生分辨率纹理中按设备像素绘制 */
static Camera2D gfx_world_draw_camera(void)
{
	Camera2D cam = s_world_cam;

	cam.offset.x *= s_render_scale;
	cam.offset.y *= s_render_scale;
	cam.zoom *= s_render_scale;
	return cam;
}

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
	s_text_height = height;
	s_text_weight = weight;
}

static void text_center(int cx, int y, const char *text, Color color)
{
	gfx_text_out(cx - gfx_text_width(text) / 2, y, text, color);
}

static Color mix_color(Color a, Color b, double t)
{
	Color out = ColorLerp(a, b, (float)t);

	return out;
}

/* 圆形金币：外圈描边、内圈高光，中间为美刀符号（静态，用于右上角金币气泡） */
static void draw_coin(int cx, int cy, int radius)
{
	Color st_fill = { 0, 0, 0, 255 };
	Color st_line = { 0, 0, 0, 255 };
	int st_width = 1;
	Color st_tcolor = { 255, 255, 255, 255 };

	st_width = gfx_line_width(2);
	st_fill = COL_COIN;
	st_line = COL_COIN_LO;
	gfx_disc_fill(cx, cy, radius, st_fill);
	gfx_disc_stroke(cx, cy, radius, st_width, st_line);

	st_line = COL_COIN_HI;
	gfx_disc_stroke(cx, cy, radius - 4, st_width, st_line);

	ui_font(radius * 3 / 2, FW_BOLD);
	st_tcolor = COL_COIN_TEXT;
	gfx_text_out(cx - gfx_text_width("$") / 2, cy - gfx_text_height("$") / 2, "$", st_tcolor);
}

/* 遗迹石钥像素图标：放大的镂空石质圆环柄内嵌金色菱形符文，钥身带高光与肩领、右侧两枚阶梯钥齿；
   glow 0..1 控制符文亮度，同一套比例兼顾地图大图标与 HUD 小图标 */
static void draw_key_icon(int cx, int cy, int r, double glow)
{
	Color st_fill = { 0, 0, 0, 255 };
	int ring_r = (r * 11 + 10) / 20;
	int ring_cy = cy - r / 3;
	int hole_r = ring_r * 3 / 5;
	int rune_r = ring_r * 2 / 5;
	int shaft_half = r / 5;
	int shaft_top, shaft_bottom, xL, xR, hi_w, shadow_w;
	int tooth_h, tooth_gap, tooth_short, tooth_long, tooth_y1, tooth_y2;
	int collar_pad, collar_h, collar_y;
	int hx, hy, hw, hh, bx, by, bw, bh;
	Color rune, rune_hi;

	if (ring_r < 4)
		ring_r = 4;
	if (hole_r < 2)
		hole_r = 2;
	if (rune_r < 2)
		rune_r = 2;
	if (shaft_half < 1)
		shaft_half = 1;
	shaft_top = ring_cy + ring_r / 2;
	shaft_bottom = cy + r - 1;
	xL = cx - shaft_half;
	xR = cx + shaft_half;
	hi_w = (shaft_half * 2 + 1) / 4;
	if (hi_w < 1)
		hi_w = 1;
	shadow_w = hi_w / 2;
	if (shadow_w < 1)
		shadow_w = 1;

	/* 钥身：暗边包裹石质长条，左侧高光、右侧暗面 */
	st_fill = COL_KEY_EDGE;
	gfx_box_fill(xL - 1, shaft_top, xR + 1, shaft_bottom + 1, st_fill);
	st_fill = COL_KEY_STONE;
	gfx_box_fill(xL, shaft_top, xR, shaft_bottom, st_fill);
	st_fill = COL_KEY_HI;
	gfx_box_fill(xL, shaft_top, xL + hi_w - 1, shaft_bottom - 1, st_fill);
	if (shaft_half >= 2) {
		st_fill = COL_KEY_LO;
		gfx_box_fill(xR - shadow_w + 1, shaft_top, xR, shaft_bottom - 1, st_fill);
	}

	/* 钥齿：右侧两枚阶梯齿，上短下长，与钥身石质连通 */
	tooth_h = r / 8;
	if (tooth_h < 2)
		tooth_h = 2;
	tooth_gap = r / 6;
	if (tooth_gap < 2)
		tooth_gap = 2;
	tooth_short = r / 3;
	tooth_long = r / 2;
	tooth_y1 = cy + r / 3;
	tooth_y2 = tooth_y1 + tooth_h + tooth_gap;
	for (int i = 0; i < 2; i++) {
		int len = (i == 0) ? tooth_short : tooth_long;
		int y0 = (i == 0) ? tooth_y1 : tooth_y2;
		int y1 = y0 + tooth_h - 1;

		st_fill = COL_KEY_EDGE;
		gfx_box_fill(xR + 1, y0 - 1, xR + len + 1, y1 + 1, st_fill);
		st_fill = COL_KEY_STONE;
		gfx_box_fill(xR + 1, y0, xR + len, y1, st_fill);
	}

	/* 肩领：圆环柄与钥身交界的加宽石质横档 */
	collar_pad = r / 8;
	if (collar_pad < 2)
		collar_pad = 2;
	collar_h = r / 10;
	if (collar_h < 2)
		collar_h = 2;
	collar_y = ring_cy + ring_r + 1;
	st_fill = COL_KEY_EDGE;
	gfx_box_fill(xL - collar_pad - 1, collar_y - 1, xR + collar_pad + 1,
		collar_y + collar_h, st_fill);
	st_fill = COL_KEY_STONE;
	gfx_box_fill(xL - collar_pad, collar_y, xR + collar_pad,
		collar_y + collar_h - 1, st_fill);
	st_fill = COL_KEY_HI;
	gfx_box_fill(xL - collar_pad, collar_y, xL - collar_pad + collar_pad / 2,
		collar_y, st_fill);
	st_fill = COL_KEY_LO;
	gfx_box_fill(xR + collar_pad - collar_pad / 2, collar_y + collar_h - 1,
		xR + collar_pad, collar_y + collar_h - 1, st_fill);

	/* 圆环柄：外圈暗边、石质环体与左上/右下明暗块，环心镂空嵌符文 */
	st_fill = COL_KEY_EDGE;
	gfx_disc_fill(cx, ring_cy, ring_r + 2, st_fill);
	st_fill = COL_KEY_STONE;
	gfx_disc_fill(cx, ring_cy, ring_r, st_fill);

	hx = cx - ring_r * 3 / 5;
	hy = ring_cy - ring_r * 3 / 5;
	hw = ring_r / 3;
	if (hw < 2)
		hw = 2;
	hh = ring_r / 4;
	if (hh < 2)
		hh = 2;
	st_fill = COL_KEY_HI;
	gfx_box_fill(hx, hy, hx + hw - 1, hy + hh - 1, st_fill);

	bx = cx + ring_r * 2 / 5;
	by = ring_cy + ring_r * 2 / 5;
	bw = hw;
	bh = hh;
	st_fill = COL_KEY_LO;
	gfx_box_fill(bx, by, bx + bw - 1, by + bh - 1, st_fill);

	st_fill = COL_KEY_EDGE;
	gfx_disc_fill(cx, ring_cy, hole_r, st_fill);

	/* 金色菱形符文：随 glow 提亮，内层再叠一轮亮芯 */
	rune = mix_color(COL_KEY_RUNE, COL_RGB(255, 246, 200), 0.25 + 0.6 * glow);
	rune_hi = mix_color(rune, COL_RGB(255, 255, 255), 0.45);
	for (int dy = -rune_r; dy <= rune_r; dy++) {
		int w = rune_r - (dy < 0 ? -dy : dy);

		if (w > hole_r - 1)
			w = hole_r - 1;
		if (w < 0)
			continue;
		st_fill = rune;
		gfx_box_fill(cx - w, ring_cy + dy, cx + w, ring_cy + dy, st_fill);
	}
	for (int dy = -(rune_r - 2); dy <= rune_r - 2; dy++) {
		int w = rune_r - 2 - (dy < 0 ? -dy : dy);

		if (w < 0)
			continue;
		st_fill = rune_hi;
		gfx_box_fill(cx - w, ring_cy + dy, cx + w, ring_cy + dy, st_fill);
	}
	if (rune_r - 2 < 0) {
		st_fill = rune_hi;
		gfx_box_fill(cx, ring_cy, cx, ring_cy, st_fill);
	}
}

/* 道具图标：传送门为多层旋涡圆环，吸铁石为带描边与高光的 U 形磁铁，雾灯为玻璃罩油灯，地图与背包槽位共用；
   now 为动画时间（暂停时由调用方传入冻结时间戳），用于传送门的公转、呼吸与旋涡高光弧及雾灯火焰摇曳 */
static void draw_item_icon(int cx, int cy, int item, int r, unsigned long now)
{
	Color st_fill = { 0, 0, 0, 255 };
	Color st_line = { 0, 0, 0, 255 };
	int st_width = 1;

	if (item == ITEM_PORTAL) {
		int rim = (r >= 20) ? 3 : 1;
		int i;
		double spin = (double)(now % (unsigned long)PORTAL_ICON_SPIN_MS) /
			(double)PORTAL_ICON_SPIN_MS * 2.0 * COIN_PI;
		double breathe = 0.5 + 0.5 * sin(spin * 2.0);
		int core_r = r / 6 + (int)(breathe * (r >= 20 ? 1.6 : 0.9));

		st_width = gfx_line_width(rim);
		st_fill = COL_ITEM_PORTAL_DARK;
		gfx_disc_fill(cx, cy, r, st_fill);
		st_line = COL_ITEM_PORTAL_MID;
		gfx_disc_stroke(cx, cy, r - rim, st_width, st_line);

		st_fill = COL_ITEM_PORTAL;
		gfx_disc_fill(cx, cy, r * 9 / 10, st_fill);

		st_fill = COL_ITEM_PORTAL_DARK;
		gfx_disc_fill(cx, cy, r * 7 / 10, st_fill);

		st_fill = COL_ITEM_PORTAL_MID;
		gfx_disc_fill(cx, cy, r * 11 / 20, st_fill);

		/* 内圈光核随呼吸明暗变化 */
		st_fill = mix_color(COL_ITEM_PORTAL_LIGHT, COL_RGB(236, 252, 255),
			0.15 + 0.35 * breathe);
		gfx_disc_fill(cx, cy, r * 3 / 10, st_fill);

		st_fill = mix_color(COL_RGB(236, 252, 255), COL_ITEM_PORTAL_LIGHT,
			0.35 * (1.0 - breathe));
		gfx_disc_fill(cx, cy, core_r, st_fill);

		/* 缓慢旋转的旋涡高光弧与环绕光点 */
		st_line = COL_ITEM_PORTAL_LIGHT;
		st_width = gfx_line_width(rim);
		gfx_arc_draw(cx - r * 4 / 5, cy - r * 4 / 5, cx + r * 4 / 5, cy + r * 4 / 5,
			spin + COIN_PI * 1.05, spin + COIN_PI * 1.55, st_width, st_line);

		for (i = 0; i < 4; i++) {
			double ang = spin + COIN_PI / 4.0 + i * COIN_PI / 2.0;
			double pulse = 0.5 + 0.5 * sin(spin * 2.0 + i * COIN_PI / 2.0);
			int dx = (int)(cos(ang) * r * 0.62);
			int dy = (int)(sin(ang) * r * 0.62);

			st_fill = mix_color(COL_ITEM_PORTAL_LIGHT, COL_RGB(236, 252, 255),
				0.25 + 0.65 * pulse);
			gfx_disc_fill(cx + dx, cy + dy, r / 12 + 1, st_fill);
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
		st_width = gfx_line_width(t + ow * 2);
		st_line = COL_ITEM_MAGNET_DARK;
		gfx_segment(cx - hx, top + t / 2, cx - hx, bot, st_width, st_line);
		gfx_segment(cx - hx, bot, cx + hx, bot, st_width, st_line);
		gfx_segment(cx + hx, bot, cx + hx, top + t / 2, st_width, st_line);
		st_fill = COL_ITEM_MAGNET_DARK;
		gfx_disc_fill(cx - hx, bot, (t + ow * 2) / 2, st_fill);
		gfx_disc_fill(cx + hx, bot, (t + ow * 2) / 2, st_fill);

		/* 红色磁体 */
		st_width = gfx_line_width(t);
		st_line = COL_ITEM_MAGNET;
		gfx_segment(cx - hx, top + t / 2, cx - hx, bot, st_width, st_line);
		gfx_segment(cx - hx, bot, cx + hx, bot, st_width, st_line);
		gfx_segment(cx + hx, bot, cx + hx, top + t / 2, st_width, st_line);
		st_fill = COL_ITEM_MAGNET;
		gfx_disc_fill(cx - hx, bot, t / 2, st_fill);
		gfx_disc_fill(cx + hx, bot, t / 2, st_fill);

		/* 磁体高光 */
		st_width = gfx_line_width(hi_w);
		st_line = COL_ITEM_MAGNET_HI;
		gfx_segment(cx - hx - t / 5, top + t, cx - hx - t / 5, bot - t / 2, st_width, st_line);
		gfx_segment(cx - hx + t / 2, bot - t / 5, cx + hx - t / 2, bot - t / 5, st_width, st_line);

		/* 银白磁极与描边 */
		st_width = gfx_line_width(t + ow * 2);
		st_line = COL_ITEM_MAGNET_DARK;
		gfx_segment(cx - hx, top, cx - hx, top + t / 2, st_width, st_line);
		gfx_segment(cx + hx, top, cx + hx, top + t / 2, st_width, st_line);
		st_fill = COL_ITEM_MAGNET_DARK;
		gfx_disc_fill(cx - hx, top, (t + ow * 2) / 2, st_fill);
		gfx_disc_fill(cx + hx, top, (t + ow * 2) / 2, st_fill);

		st_width = gfx_line_width(t);
		st_line = COL_ITEM_MAGNET_TIP;
		gfx_segment(cx - hx, top, cx - hx, top + t / 2, st_width, st_line);
		gfx_segment(cx + hx, top, cx + hx, top + t / 2, st_width, st_line);
		st_fill = COL_ITEM_MAGNET_TIP;
		gfx_disc_fill(cx - hx, top, t / 2, st_fill);
		gfx_disc_fill(cx + hx, top, t / 2, st_fill);

		st_width = gfx_line_width(hi_w);
		st_line = COL_RGB(255, 255, 255);
		gfx_segment(cx - hx - t / 5, top + t / 8, cx - hx - t / 5, top + t / 3, st_width, st_line);
		gfx_segment(cx + hx - t / 5, top + t / 8, cx + hx - t / 5, top + t / 3, st_width, st_line);
	} else if (item == ITEM_LAMP) {
		int ow = (r >= 20) ? 3 : 1;
		double t = (double)(now % (unsigned long)LAMP_FLAME_MS) /
			(double)LAMP_FLAME_MS;
		double sway = sin(t * 2.0 * COIN_PI) * 0.6 +
			sin(t * 4.0 * COIN_PI + 0.8) * 0.25;
		double stretch = 0.88 +
			0.12 * (0.5 + 0.5 * sin(t * 4.0 * COIN_PI + 0.5));
		double glow = 0.5 + 0.5 * sin(t * 2.0 * COIN_PI + 0.9);
		int flame_cx, flame_base, flame_w, flame_h;
		int tip_dx;

		/* 暖色光晕，随火焰轻微明暗 */
		st_fill = mix_color(COL_ITEM_LAMP_MID, COL_ITEM_LAMP,
			0.20 + 0.20 * glow);
		gfx_disc_fill(cx, cy, r, st_fill);

		/* 金属底座与油壶 */
		st_width = gfx_line_width(ow);
		st_line = COL_ITEM_LAMP_DARK;
		st_fill = COL_ITEM_LAMP_DARK;
		gfx_round_box_fill(cx - r * 2 / 5, cy + r * 2 / 3,
			cx + r * 2 / 5, cy + r * 5 / 6, r / 5, r / 5, st_fill);
		st_fill = COL_ITEM_LAMP_MID;
		gfx_box_fill(cx - r / 4, cy + r * 3 / 4,
			cx + r / 4, cy + r * 5 / 6 - ow, st_fill);

		st_fill = COL_ITEM_LAMP_DARK;
		gfx_oval_fill(cx - r * 2 / 5, cy + r / 3,
			cx + r * 2 / 5, cy + r * 3 / 4, st_fill);
		st_fill = COL_ITEM_LAMP_MID;
		gfx_oval_fill(cx - r * 3 / 10, cy + r * 2 / 5,
			cx + r * 3 / 10, cy + r * 7 / 10, st_fill);
		st_fill = COL_ITEM_LAMP_HI;
		gfx_oval_fill(cx - r / 5, cy + r / 2,
			cx - r / 12, cy + r * 3 / 5, st_fill);

		/* 灯颈/燃烧器 */
		st_fill = COL_ITEM_LAMP_DARK;
		gfx_box_fill(cx - r / 6, cy + r / 5,
			cx + r / 6, cy + r / 2, st_fill);
		st_fill = COL_ITEM_LAMP_MID;
		gfx_box_fill(cx - r / 8, cy + r / 4,
			cx + r / 8, cy + r / 3, st_fill);

		/* 玻璃灯罩：深色外框与暖色内腔 */
		st_fill = COL_ITEM_LAMP_DARK;
		gfx_round_box_fill(cx - r * 3 / 10, cy - r * 2 / 3,
			cx + r * 3 / 10, cy + r / 4, r / 3, r / 3, st_fill);
		st_fill = mix_color(COL_ITEM_LAMP_MID, COL_ITEM_LAMP, 0.35);
		st_line = mix_color(COL_ITEM_LAMP_MID, COL_ITEM_LAMP, 0.35);
		gfx_round_box_fill(cx - r / 5, cy - r * 3 / 5,
			cx + r / 5, cy + r / 6, r / 4, r / 4, st_fill);

		/* 灯芯与双层火焰 */
		st_width = gfx_line_width((r >= 20) ? 2 : 1);
		st_line = COL_ITEM_LAMP_DARK;
		gfx_segment(cx, cy + r / 4, cx, cy + r / 7, st_width, st_line);

		flame_cx = cx + (int)(sway * r * 0.08 + (sway >= 0 ? 0.5 : -0.5));
		flame_base = cy + r / 7;
		flame_w = (int)(r * 0.11 + 0.5);
		if (flame_w < 1)
			flame_w = 1;
		flame_h = (int)(r * 0.42 * stretch + 0.5);
		if (flame_h < 2)
			flame_h = 2;
		tip_dx = (int)(sway * r * 0.04);

		st_fill = COL_ITEM_LAMP_FLAME;
		gfx_oval_fill(flame_cx - flame_w, flame_base - flame_h,
			flame_cx + flame_w, flame_base, st_fill);
		gfx_oval_fill(flame_cx + tip_dx - flame_w * 2 / 3,
			flame_base - flame_h - flame_h / 3,
			flame_cx + tip_dx + flame_w * 2 / 3,
			flame_base - flame_h / 2, st_fill);
		st_fill = COL_ITEM_LAMP_FLAME_CORE;
		gfx_oval_fill(flame_cx - flame_w * 3 / 5, flame_base - flame_h * 2 / 3,
			flame_cx + flame_w * 3 / 5, flame_base, st_fill);

		/* 玻璃高光 */
		st_width = gfx_line_width((r >= 20) ? 2 : 1);
		st_line = COL_ITEM_LAMP_HI;
		gfx_segment(cx - r / 7, cy - r / 2, cx - r / 7, cy - r / 12, st_width, st_line);

		/* 顶部灯帽与旋钮 */
		st_fill = COL_ITEM_LAMP_DARK;
		st_line = COL_ITEM_LAMP_DARK;
		gfx_round_box_fill(cx - r / 5, cy - r * 3 / 4,
			cx + r / 5, cy - r * 3 / 5, r / 6, r / 6, st_fill);
		st_fill = COL_ITEM_LAMP_MID;
		gfx_box_fill(cx - r / 6, cy - r * 7 / 10,
			cx + r / 6, cy - r * 3 / 5 - ow, st_fill);
		st_fill = COL_ITEM_LAMP_DARK;
		gfx_disc_fill(cx, cy - r * 4 / 5, (r / 10 > 1) ? r / 10 : 1, st_fill);
	}
}

/* 把美刀符号按币面横向比例缩放绘制：背面时水平镜像，使符号随翻转一起收窄、不遮挡币面与高光环 */
static void draw_dollar(int cx, int cy, int height, Color fg, double scale_x, int mirror)
{
	gfx_draw_symbol_centered(cx, cy, height, FW_BOLD, "$", fg, (float)scale_x, mirror);
}

/* 地图上的金币：绕竖直轴做小幅立体摆动。angle 为当前偏转角，增大时左缘先转向观察者，
   即从上方俯视的逆时针方向；偏转时币面收窄并露出金币厚度 */
static void draw_coin_spin(int cx, int cy, int radius, double angle)
{
	Color st_fill = { 0, 0, 0, 255 };
	Color st_line = { 0, 0, 0, 255 };
	int st_width = 1;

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

	st_width = gfx_line_width(lw);
	st_fill = COL_COIN_LO;
	st_line = COL_COIN_LO;
	/* 沿前后两面的偏移方向连续叠放椭圆，形成贴合币面轮廓的厚度侧边 */
	if (face_x == back_x) {
		gfx_oval_fill(back_x - w, cy - radius, back_x + w, cy + radius, st_fill);
	} else {
		int step = (face_x > back_x) ? 1 : -1;
		int x;
		for (x = back_x; x != face_x + step; x += step)
			gfx_oval_fill(x - w, cy - radius, x + w, cy + radius, st_fill);
	}

	/* 可见面：背面比正面略暗，翻转时呈现明暗变化 */
	face_t = ac * (c >= 0 ? 1.0 : 0.85);
	st_fill = mix_color(COL_COIN_BACK, COL_COIN, face_t);
	st_line = COL_COIN_LO;
	gfx_oval_fill(face_x - w, cy - radius, face_x + w, cy + radius, st_fill);
	gfx_oval_stroke(face_x - w, cy - radius, face_x + w, cy + radius, st_width, st_line);

	if (w >= rim + 2) {
		ring_w = (int)((radius - rim) * ac + 0.5);
		if (ring_w < 1)
			ring_w = 1;
		st_line = mix_color(COL_COIN_LO, COL_COIN_HI, face_t);
		st_width = gfx_line_width((radius >= 24) ? 2 : 1);
		gfx_oval_stroke(face_x - ring_w, cy - (radius - rim), face_x + ring_w, cy + (radius - rim), st_width, st_line);

		if (w >= rim * 2 + 2) {
			int inner_w = (int)((radius - rim * 2) * ac + 0.5);
			if (inner_w < 1)
				inner_w = 1;
			st_line = mix_color(COL_COIN_LO, COL_COIN_HI, face_t * 0.45);
			gfx_oval_stroke(face_x - inner_w, cy - (radius - rim * 2),
				face_x + inner_w, cy + (radius - rim * 2), st_width, st_line);
		}
	}

	/* 左上方高光斑，增强金属质感 */
	if (w >= rim * 2) {
		int gx = face_x - w * 2 / 5;
		int gy = cy - radius * 2 / 5;
		int gw = radius / 8;
		int gh = radius / 12;
		st_fill = mix_color(COL_COIN_HI, COL_RGB(255, 255, 255), 0.35 * face_t);
		gfx_oval_fill(gx - gw, gy - gh, gx + gw, gy + gh, st_fill);
	}

	/* 美刀符号与币面同步横向收窄、随明暗淡出；背面朝向观察者时水平镜像 */
	draw_dollar(face_x, cy, radius * 3 / 2,
		mix_color(COL_COIN, COL_COIN_TEXT, face_t), ac, c < 0);
}

/* 地图像素贴图缓存：地板与墙体在启动时烘焙为一张纹理图集，绘制时整格取子区域 */
#define TILE_ATLAS_COLS 8
#define TILE_ATLAS_ROWS 5
static Texture2D s_tile_atlas = { 0 };
static int s_tiles_ready = 0;

/* 确定性哈希：让每个格子的变体、苔藓与裂纹稳定分布，不随帧闪烁 */
static unsigned int tile_hash(int c, int r, unsigned int salt)
{
	unsigned int h = (unsigned int)c * 374761393u ^
		(unsigned int)r * 668265263u ^ salt * 2246822519u;

	h ^= h >> 13;
	h *= 1274126177u;
	h ^= h >> 16;
	return h;
}

/* 在当前工作图像内按逻辑像素（4x4）填充矩形 */
static void tile_px(int lx, int ly, int lw, int lh, Color col)
{
	Color st_fill = { 0, 0, 0, 255 };

	st_fill = col;
	gfx_box_fill(lx * TILE_PX, ly * TILE_PX,
		(lx + lw) * TILE_PX - 1, (ly + lh) * TILE_PX - 1, st_fill);
}

static void tile_px_clip(int lx, int ly, int lw, int lh, Color col,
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
			Color col;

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
	Color base = mix_color(COL_FLOOR_A, COL_FLOOR_B, (double)(variant % 4) / 4.0);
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
	Color top_base = mix_color(COL_WALL_TOP, COL_WALL_TOP_HI,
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

static void blit_image_to_image(Image dst, int dx, int dy, Image src)
{
	int y;
	int row_bytes = src.width * 4;

	for (y = 0; y < src.height; y++) {
		unsigned char *dst_row = (unsigned char *)dst.data +
			((size_t)(dy + y) * (size_t)dst.width + (size_t)dx) * 4;
		unsigned char *src_row = (unsigned char *)src.data +
			(size_t)y * (size_t)row_bytes;

		memcpy(dst_row, src_row, (size_t)row_bytes);
	}
}

static void ensure_tiles_ready(void)
{
	int i, m, v;
	Image atlas;
	RenderTexture2D scratch;

	if (s_tiles_ready)
		return;

	atlas = GenImageColor(CELL_SIZE * TILE_ATLAS_COLS, CELL_SIZE * TILE_ATLAS_ROWS, BLANK);
	scratch = LoadRenderTexture(CELL_SIZE, CELL_SIZE);
	if (atlas.data == NULL || scratch.id == 0) {
		if (atlas.data != NULL)
			UnloadImage(atlas);
		if (scratch.id != 0)
			UnloadRenderTexture(scratch);
		return;
	}

	/* 逐个变体在临时画布上按原像素程序生成，读回后拷入图集 */
	for (i = 0; i < FLOOR_VARIANTS; i++) {
		Image tile_img;

		BeginTextureMode(scratch);
		ClearBackground(BLACK);
		build_floor_tile(i);
		EndTextureMode();
		tile_img = LoadImageFromTexture(scratch.texture);
		ImageFlipVertical(&tile_img);
		ImageFormat(&tile_img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
		blit_image_to_image(atlas, (i % TILE_ATLAS_COLS) * CELL_SIZE,
			(i / TILE_ATLAS_COLS) * CELL_SIZE, tile_img);
		UnloadImage(tile_img);
	}
	for (m = 0; m < 16; m++) {
		for (v = 0; v < WALL_VARIANTS; v++) {
			int index = FLOOR_VARIANTS + m * WALL_VARIANTS + v;
			Image tile_img;

			BeginTextureMode(scratch);
			ClearBackground(BLACK);
			build_wall_tile(m, v);
			EndTextureMode();
			tile_img = LoadImageFromTexture(scratch.texture);
			ImageFlipVertical(&tile_img);
			ImageFormat(&tile_img, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
			blit_image_to_image(atlas, (index % TILE_ATLAS_COLS) * CELL_SIZE,
				(index / TILE_ATLAS_COLS) * CELL_SIZE, tile_img);
			UnloadImage(tile_img);
		}
	}
	UnloadRenderTexture(scratch);
	s_tile_atlas = LoadTextureFromImage(atlas);
	SetTextureFilter(s_tile_atlas, TEXTURE_FILTER_POINT);
	UnloadImage(atlas);
	s_tiles_ready = 1;
}

static void draw_tile_atlas(int index, int x, int y)
{
	int col, row;

	if (s_tile_atlas.id == 0)
		return;
	col = index % TILE_ATLAS_COLS;
	row = index / TILE_ATLAS_COLS;
	DrawTextureRec(s_tile_atlas,
		(Rectangle){ (float)(col * CELL_SIZE), (float)(row * CELL_SIZE),
			(float)CELL_SIZE, (float)CELL_SIZE },
		(Vector2){ (float)x, (float)y }, WHITE);
}

/* 计算当前镜头下可见的格子范围，并对地图边界做裁剪；大尺寸地图只绘制可见区域 */
static void visible_cell_range(const GameState *state, int *c0, int *c1, int *r0, int *r1)
{
	Vector2 tl = GetScreenToWorld2D((Vector2){ 0.0f, 0.0f }, s_world_cam);
	Vector2 br = GetScreenToWorld2D((Vector2){ (float)WIN_W, (float)WIN_H }, s_world_cam);
	int cc0 = (int)floorf(tl.x / (float)CELL_SIZE) - 1;
	int cc1 = (int)floorf(br.x / (float)CELL_SIZE) + 1;
	int rr0 = (int)floorf(tl.y / (float)CELL_SIZE) - 1;
	int rr1 = (int)floorf(br.y / (float)CELL_SIZE) + 1;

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
static void screen_px(int x0, int y0, int lx, int ly, int lw, int lh, Color col)
{
	Color st_fill = { 0, 0, 0, 255 };

	st_fill = col;
	gfx_box_fill(x0 + lx * TILE_PX, y0 + ly * TILE_PX,
		x0 + (lx + lw) * TILE_PX - 1, y0 + (ly + lh) * TILE_PX - 1, st_fill);
}

/* 为像素块颜色附加透明度，用于开门、碎屑等短时动效的淡出 */
static Color color_alpha(Color col, double alpha)
{
	if (alpha <= 0.0)
		alpha = 0.0;
	if (alpha >= 1.0)
		alpha = 1.0;
	col.a = (unsigned char)(alpha * 255.0 + 0.5);
	return col;
}

/* 裁剪到 24x24 符石门格范围内的局部像素块绘制，避免开门滑动的门叶越出当前格 */
static void screen_px_clip(int x0, int y0, int lx, int ly, int lw, int lh, Color col)
{
	int x1 = lx + lw;
	int y1 = ly + lh;

	if (lx < 0)
		lx = 0;
	if (ly < 0)
		ly = 0;
	if (x1 > 24)
		x1 = 24;
	if (y1 > 24)
		y1 = 24;
	if (x1 <= lx || y1 <= ly)
		return;
	screen_px(x0, y0, lx, ly, x1 - lx, y1 - ly, col);
}

/* 起终点标记：像素符文空心方框，蓝起红终，四边中点带脉动光点 */
static void draw_cell_marker(int col, int row, int is_end, unsigned long now)
{
	int x0 = col * CELL_SIZE;
	int y0 = row * CELL_SIZE;
	Color base = is_end ? COL_END_MARKER : COL_START;
	Color light = mix_color(base, COL_RGB(255, 255, 255), 0.45);
	Color dark = mix_color(base, COL_RGB(0, 0, 0), 0.48);
	Color glow;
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
	glow = mix_color(base, COL_RGB(255, 255, 255), 0.35 + 0.5 * pulse);
	screen_px(x0, y0, 12, 2, 1, 2, glow);
	screen_px(x0, y0, 12, 21, 1, 2, glow);
	screen_px(x0, y0, 2, 12, 2, 1, glow);
	screen_px(x0, y0, 21, 12, 2, 1, glow);
}

/* 苔藓微光：墙体顶面与浓苔藓地板上按格确定性散布 1 个缓慢明灭的光点 */
static void draw_moss_glow(const GameState *state, unsigned long now,
	int c0, int c1, int r0, int r1)
{
	Color st_fill = { 0, 0, 0, 255 };

	int r, c;

	for (r = r0; r <= r1; r++)
		for (c = c0; c <= c1; c++) {
			int is_wall = (state->map.tiles[r][c] == TILE_WALL);
			unsigned int h;
			int lx, ly, x, y;
			double pulse;
			Color col;

			if (!is_wall) {
				int fv = (int)(tile_hash(c, r, 7) % FLOOR_VARIANTS);

				if (fv < 6)
					continue;
			}

			h = tile_hash(c, r, 131);
			lx = 3 + (int)((h >> 3) % 19);
			ly = is_wall ? (2 + (int)((h >> 9) % 14)) : (3 + (int)((h >> 9) % 19));
			x = c * CELL_SIZE + lx * TILE_PX;
			y = r * CELL_SIZE + ly * TILE_PX;
			pulse = 0.5 + 0.5 * sin((double)(now % 2600) / 2600.0 * 2.0 * COIN_PI +
				(double)(h % 100) * 0.0628);
			col = mix_color(COL_MOSS_DARK, COL_MOSS_GLOW, 0.15 + 0.55 * pulse);
			st_fill = col;
			gfx_box_fill(x, y, x + TILE_PX - 1, y + TILE_PX - 1, st_fill);
		}
}

/* 空气中缓慢漂浮的孢子光尘：位置由时间确定性计算，限制在地图可见范围内 */
static void draw_drifting_spores(const GameState *state, unsigned long now)
{
	Color st_fill = { 0, 0, 0, 255 };

	int mx0 = (int)floorf(s_world_cam.target.x - s_world_cam.offset.x);
	int my0 = (int)floorf(s_world_cam.target.y - s_world_cam.offset.y);
	int x0 = mx0 > 0 ? mx0 : 0;
	int y0 = my0 > 0 ? my0 : 0;
	int x1 = mx0 + map_pixel_w(&state->map) < mx0 + WIN_W ?
		mx0 + map_pixel_w(&state->map) : mx0 + WIN_W;
	int y1 = my0 + map_pixel_h(&state->map) < my0 + WIN_H ?
		my0 + map_pixel_h(&state->map) : my0 + WIN_H;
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
		Color col;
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
		st_fill = col;
		if (i % 5 == 0)
			gfx_box_fill(x, y, x + 2, y + 2, st_fill);
		else
			gfx_box_fill(x, y, x + 1, y + 1, st_fill);
	}
}

/* ===== 遗迹机关绘制：石墩、荆棘、石钥与符文石门，均按 4px 像素网格程序化绘制 ===== */
static void px_moss_cluster(int x0, int y0, int w, int h, int count, unsigned int seed);

/* 苔藓石墩：72×68 圆角石体，灰绿石面、明暗倒角、顶部苔藓斑块与底部投影，与墙体砖块明显区分 */
static void draw_boulder_at(int cx, int cy, unsigned int seed)
{
	Color st_fill = { 0, 0, 0, 255 };
	int l = ((cx - 36) / 4) * 4;
	int t = ((cy - 34) / 4) * 4;

	st_fill = COL_GROUND_SHADOW;
	gfx_oval_fill(cx - 32, cy + 20, cx + 32, cy + 34, st_fill);

	/* 外轮廓与石体 */
	gfx_round_box_fill(l, t, l + 71, t + 67, 16, 16, COL_BOULDER_EDGE);
	gfx_round_box_fill(l + 4, t + 4, l + 67, t + 63, 12, 12, COL_BOULDER_BASE);

	/* 顶部受光面与底部暗面 */
	gfx_round_box_fill(l + 8, t + 8, l + 63, t + 27, 8, 8,
		mix_color(COL_BOULDER_BASE, COL_BOULDER_HI, 0.38));
	gfx_round_box_fill(l + 8, t + 45, l + 63, t + 59, 8, 8,
		mix_color(COL_BOULDER_BASE, COL_BOULDER_LO, 0.55));

	/* 左侧与顶部倒角高光、右侧与底部暗边 */
	st_fill = COL_BOULDER_HI;
	gfx_box_fill(l + 7, t + 15, l + 10, t + 44, st_fill);
	st_fill = mix_color(COL_BOULDER_HI, COL_BOULDER_BASE, 0.35);
	gfx_box_fill(l + 15, t + 7, l + 52, t + 10, st_fill);
	st_fill = COL_BOULDER_LO;
	gfx_box_fill(l + 61, t + 16, l + 64, t + 48, st_fill);
	gfx_box_fill(l + 16, t + 57, l + 55, t + 60, st_fill);

	/* 石面裂纹 */
	st_fill = COL_BOULDER_EDGE;
	gfx_box_fill(l + 28, t + 22, l + 31, t + 31, st_fill);
	gfx_box_fill(l + 32, t + 32, l + 35, t + 39, st_fill);
	gfx_box_fill(l + 44, t + 34, l + 47, t + 43, st_fill);

	/* 顶部苔藓斑块 */
	px_moss_cluster(l + 12, t + 4, 40, 16, 9, seed);
	px_moss_cluster(l + 40, t + 12, 24, 12, 4, seed + 37);
}

/* 荆棘陷阱：暗色地缝、盘绕的苔藓荆棘与骨白色尖刺，尖刺亮度随视觉时钟轻微脉动 */
static void draw_thorn_tile(int x0, int y0, unsigned long now, unsigned int seed)
{
	Color st_fill = { 0, 0, 0, 255 };
	double pulse = 0.5 + 0.5 * sin(
		(double)((now + (unsigned long)(seed % 16) * 137UL) % 1800UL) / 1800.0 *
		2.0 * COIN_PI);
	Color spike = mix_color(COL_THORN_BONE, COL_THORN_BONE_HI, 0.15 + 0.55 * pulse);
	int i;

	/* 暗色地缝 */
	st_fill = COL_THORN_PIT;
	screen_px(x0, y0, 5, 6, 15, 13, st_fill);
	screen_px(x0, y0, 4, 8, 17, 9, st_fill);
	st_fill = COL_VINE_SHADOW;
	screen_px(x0, y0, 6, 7, 13, 11, st_fill);

	/* 盘绕的苔藓荆棘藤蔓 */
	st_fill = COL_VINE_MID;
	screen_px(x0, y0, 4, 13, 7, 1, st_fill);
	screen_px(x0, y0, 9, 12, 3, 1, st_fill);
	screen_px(x0, y0, 11, 11, 5, 1, st_fill);
	screen_px(x0, y0, 15, 12, 4, 1, st_fill);
	screen_px(x0, y0, 14, 15, 6, 1, st_fill);
	screen_px(x0, y0, 12, 16, 4, 1, st_fill);
	screen_px(x0, y0, 8, 17, 5, 1, st_fill);
	screen_px(x0, y0, 5, 16, 2, 2, st_fill);
	st_fill = COL_VINE_LIGHT;
	screen_px(x0, y0, 7, 10, 2, 1, st_fill);
	screen_px(x0, y0, 13, 9, 2, 1, st_fill);
	screen_px(x0, y0, 18, 13, 1, 2, st_fill);
	screen_px(x0, y0, 10, 18, 2, 1, st_fill);

	/* 骨白色尖刺：按格确定性错落分布 */
	for (i = 0; i < 5; i++) {
		unsigned int h = tile_hash(i, (int)(seed & 0xffu), seed + 53u);
		int bx = 5 + (int)(h % 13u);
		int by = 7 + (int)((h >> 8) % 9u);
		int tall = 2 + (int)((h >> 16) % 2u);

		st_fill = spike;
		screen_px(x0, y0, bx, by, 1, tall, st_fill);
		screen_px(x0, y0, bx - 1, by + tall - 1, 3, 1, st_fill);
		st_fill = mix_color(COL_VINE_DARK, COL_THORN_PIT, 0.5);
		screen_px(x0, y0, bx, by + tall + 1, 1, 1, st_fill);
	}
}

/* 符文石门：石质门框、双扇石板门叶、发光符文印记与门框藤蔓；bump_flash 用于无钥撞门时的红闪反馈 */
static void draw_door_tile(int x0, int y0, unsigned long now, unsigned int seed, double bump_flash)
{
	Color st_fill = { 0, 0, 0, 255 };
	double pulse = 0.5 + 0.5 * sin(
		(double)((now + (unsigned long)(seed % 16) * 151UL) % 2000UL) / 2000.0 *
		2.0 * COIN_PI);
	double bump = bump_flash < 0.0 ? 0.0 : (bump_flash > 1.0 ? 1.0 : bump_flash);
	Color rune = mix_color(COL_DOOR_RUNE, COL_RGB(230, 250, 255), 0.15 + 0.6 * pulse);

	/* 外框暗边与石质门框 */
	st_fill = COL_BOULDER_EDGE;
	screen_px(x0, y0, 1, 1, 23, 23, st_fill);
	st_fill = COL_DOOR_FRAME;
	screen_px(x0, y0, 2, 2, 21, 21, st_fill);
	st_fill = COL_DOOR_FRAME_HI;
	screen_px(x0, y0, 3, 2, 19, 1, st_fill);
	screen_px(x0, y0, 2, 3, 1, 18, st_fill);
	st_fill = COL_BOULDER_LO;
	screen_px(x0, y0, 3, 22, 19, 1, st_fill);
	screen_px(x0, y0, 22, 3, 1, 19, st_fill);

	/* 内凹门扇：双扇石板与中缝 */
	st_fill = COL_DOOR_LEAF;
	screen_px(x0, y0, 4, 4, 17, 17, st_fill);
	st_fill = COL_DOOR_LEAF_HI;
	screen_px(x0, y0, 5, 5, 7, 15, st_fill);
	screen_px(x0, y0, 13, 5, 7, 15, st_fill);
	st_fill = COL_BOULDER_EDGE;
	screen_px(x0, y0, 12, 5, 1, 15, st_fill);
	screen_px(x0, y0, 4, 20, 17, 1, st_fill);

	/* 无石钥撞门：门叶与门框透出短促红闪，符文转为警示亮红 */
	if (bump > 0.01) {
		Color warn_bright = mix_color(COL_WARN, COL_RGB(255, 248, 240), 0.45);

		st_fill = color_alpha(COL_WARN, bump * 0.22);
		screen_px(x0, y0, 4, 4, 17, 17, st_fill);
		st_fill = color_alpha(COL_WARN, bump * 0.36);
		screen_px(x0, y0, 10, 8, 5, 7, st_fill);
		rune = mix_color(rune, warn_bright, bump * 0.90);
	}

	/* 发光符文：菱形印记与左右刻度 */
	st_fill = rune;
	screen_px(x0, y0, 11, 8, 3, 2, st_fill);
	screen_px(x0, y0, 10, 10, 5, 2, st_fill);
	screen_px(x0, y0, 11, 12, 3, 2, st_fill);
	screen_px(x0, y0, 12, 14, 1, 3, st_fill);
	screen_px(x0, y0, 8, 10, 1, 2, st_fill);
	screen_px(x0, y0, 16, 10, 1, 2, st_fill);

	/* 门框藤蔓缠绕 */
	st_fill = COL_MOSS_MID;
	screen_px(x0, y0, 2, 15, 2, 3, st_fill);
	screen_px(x0, y0, 3, 13, 1, 2, st_fill);
	screen_px(x0, y0, 20, 6, 2, 4, st_fill);
	screen_px(x0, y0, 19, 10, 1, 2, st_fill);
	st_fill = COL_MOSS_LIGHT;
	screen_px(x0, y0, 2, 15, 1, 1, st_fill);
	screen_px(x0, y0, 21, 7, 1, 1, st_fill);
}

/* 遗迹石钥：按行列错开浮动相位，带地面投影与金色符文微光 */
static void draw_key_tile(int x0, int y0, int c, int r, unsigned long now)
{
	int cx = x0 + CELL_SIZE / 2;
	int cy = y0 + CELL_SIZE / 2;
	double phase = (double)((r * 5 + c * 11) % 16) * (2.0 * COIN_PI / 16.0);
	double wave = 0.5 + 0.5 * sin((double)(now % 2400UL) / 2400.0 * 2.0 * COIN_PI +
		phase);
	int lift = (int)(wave * 6.0 + 0.5);
	int draw_cy = cy - 3 - lift;
	Color st_fill = { 0, 0, 0, 255 };

	st_fill = COL_GROUND_SHADOW;
	gfx_oval_fill(cx - 20 + lift / 3, cy + 26, cx + 20 - lift / 3, cy + 34, st_fill);
	draw_key_icon(cx, draw_cy, 24, wave);
}

static unsigned long map_push_elapsed(const GameState *state, unsigned long now)
{
	if (!state->push_active || state->push_start == 0 || now < state->push_start)
		return 0;
	return now - state->push_start;
}

static unsigned long map_door_bump_elapsed(const GameState *state, unsigned long now)
{
	if (!state->door_bump_active || state->door_bump_start == 0 ||
		now < state->door_bump_start)
		return 0;
	return now - state->door_bump_start;
}

/* 压毁荆棘时石墩到达终点瞬间消散的少量 4px 碎屑 */
static void draw_push_debris(int c, int r, unsigned long de)
{
	int cx = c * CELL_SIZE + CELL_SIZE / 2;
	int cy = r * CELL_SIZE + CELL_SIZE / 2;
	double t = (double)de / 200.0;
	int i;

	if (t > 1.0)
		t = 1.0;
	for (i = 0; i < 10; i++) {
		unsigned int h = tile_hash(i, r * 7 + c * 13, 61);
		double ang = (double)(h % 360u) / 360.0 * 2.0 * COIN_PI;
		double dist = 8.0 + (double)((h >> 9) % 24u) * (0.4 + t * 0.8);
		int x = cx + (int)(cos(ang) * dist);
		int y = cy - 6 + (int)(sin(ang) * dist * 0.6) - (int)(t * t * 18.0);
		Color col;

		if (i % 3 == 0)
			col = COL_THORN_BONE;
		else if (i % 3 == 1)
			col = COL_BOULDER_BASE;
		else
			col = COL_MOSS_MID;
		if (t > 0.7 && (i % 2 == 0))
			gfx_box_fill(x - 1, y - 1, x, y, col);
		else
			gfx_box_fill(x - 2, y - 2, x + 1, y + 1, col);
	}
}

/* 推动动画：石墩沿缓出曲线滑向目标格；压毁荆棘时到达终点后仅剩碎屑 */
static void draw_push_anim(const GameState *state, unsigned long elapsed)
{
	double fx, fy, tx, ty;
	double t, eased;
	int cx, cy;
	int seed;

	if (!state->push_active || state->push_start == 0)
		return;
	if (elapsed < (unsigned long)MOVE_ANIM_MS) {
		fx = state->push_from_col * CELL_SIZE + CELL_SIZE / 2.0;
		fy = state->push_from_row * CELL_SIZE + CELL_SIZE / 2.0;
		tx = state->push_to_col * CELL_SIZE + CELL_SIZE / 2.0;
		ty = state->push_to_row * CELL_SIZE + CELL_SIZE / 2.0;
		t = (double)elapsed / (double)MOVE_ANIM_MS;
		{
			double u = 1.0 - t;

			eased = 1.0 - u * u;
		}
		cx = (int)(fx + (tx - fx) * eased + 0.5);
		cy = (int)(fy + (ty - fy) * eased + 0.5);
		seed = state->push_from_row * 13 + state->push_from_col * 29 + 11;
		draw_boulder_at(cx, cy, (unsigned int)seed);
	} else if (state->push_destroyed) {
		unsigned long de = elapsed - (unsigned long)MOVE_ANIM_MS;

		if (de < 200UL)
			draw_push_debris(state->push_to_col, state->push_to_row, de);
	}
}

/* 石钥开启符文石门的动效：门叶向两侧滑开并淡出，中央金色符文闪光、菱形符文波扩散与像素火花四散 */
static void draw_door_unlock_anim(const GameState *state)
{
	unsigned long now = anim_time_now(state);
	unsigned long elapsed;
	int x0, y0, cx, cy, r, c;
	double t, open, frame_a, leaf_a, beam, wt;
	int slide, i;
	Color col;

	if (!state->door_anim_active || state->door_anim_start == 0)
		return;
	if (now < state->door_anim_start)
		return;
	elapsed = now - state->door_anim_start;
	if (elapsed >= (unsigned long)DOOR_UNLOCK_MS)
		return;

	c = state->door_anim_col;
	r = state->door_anim_row;
	x0 = c * CELL_SIZE;
	y0 = r * CELL_SIZE;
	cx = x0 + CELL_SIZE / 2;
	cy = y0 + CELL_SIZE / 2;
	t = (double)elapsed / (double)DOOR_UNLOCK_MS;

	/* 0~55% 加速滑开，随后门框与门叶淡出 */
	if (t < 0.55) {
		double u = t / 0.55;

		open = 1.0 - (1.0 - u) * (1.0 - u);
	} else {
		open = 1.0;
	}
	slide = (int)(open * 7.0 + 0.5);
	frame_a = t < 0.30 ? 1.0 : 1.0 - (t - 0.30) / 0.50;
	leaf_a = t < 0.52 ? 1.0 : 1.0 - (t - 0.52) / 0.40;
	if (frame_a < 0.0)
		frame_a = 0.0;
	if (leaf_a < 0.0)
		leaf_a = 0.0;

	/* 门框：与静态符文石门一致的石质边框，整体渐隐 */
	if (frame_a > 0.01) {
		col = color_alpha(COL_BOULDER_EDGE, frame_a);
		screen_px_clip(x0, y0, 1, 1, 23, 23, col);
		col = color_alpha(COL_DOOR_FRAME, frame_a);
		screen_px_clip(x0, y0, 2, 2, 21, 21, col);
		col = color_alpha(COL_DOOR_FRAME_HI, frame_a * 0.95);
		screen_px_clip(x0, y0, 3, 2, 19, 1, col);
		screen_px_clip(x0, y0, 2, 3, 1, 18, col);
		col = color_alpha(COL_BOULDER_LO, frame_a * 0.9);
		screen_px_clip(x0, y0, 3, 22, 19, 1, col);
		screen_px_clip(x0, y0, 22, 3, 1, 19, col);
	}

	/* 门叶：左右两扇石板向两侧滑出视线并淡出 */
	if (leaf_a > 0.01) {
		/* 左门叶 */
		col = color_alpha(COL_DOOR_LEAF, leaf_a);
		screen_px_clip(x0, y0, 4 - slide, 4, 8, 16, col);
		col = color_alpha(COL_DOOR_LEAF_HI, leaf_a);
		screen_px_clip(x0, y0, 5 - slide, 5, 6, 14, col);
		col = color_alpha(COL_BOULDER_EDGE, leaf_a);
		screen_px_clip(x0, y0, 4 - slide, 20, 8, 1, col);

		/* 右门叶 */
		col = color_alpha(COL_DOOR_LEAF, leaf_a);
		screen_px_clip(x0, y0, 13 + slide, 4, 8, 16, col);
		col = color_alpha(COL_DOOR_LEAF_HI, leaf_a);
		screen_px_clip(x0, y0, 14 + slide, 5, 6, 14, col);
		col = color_alpha(COL_BOULDER_EDGE, leaf_a);
		screen_px_clip(x0, y0, 13 + slide, 20, 8, 1, col);
	}

	/* 中央亮缝与金色符文闪光：开门过半时最亮，随后渐隐 */
	beam = t < 0.45 ? t / 0.45 : (1.0 - t) / 0.55;
	if (beam > 0.02) {
		Color bright = mix_color(COL_DOOR_RUNE, COL_RGB(255, 255, 255), 0.72);
		Color gold = mix_color(COL_KEY_RUNE, COL_RGB(255, 250, 220), 0.35 + 0.45 * beam);
		int rd = 2 + (int)(open * 2.0);

		col = color_alpha(COL_DOOR_RUNE, beam * 0.30);
		screen_px_clip(x0, y0, 10, 6, 4, 12, col);
		col = color_alpha(bright, beam * 0.90);
		screen_px_clip(x0, y0, 11, 4, 2, 16, col);

		for (i = -rd; i <= rd; i++) {
			int w = rd - (i < 0 ? -i : i);

			col = color_alpha(gold, beam * 0.85);
			screen_px_clip(x0, y0, 12 - w, 11 + i, w * 2 + 1, 1, col);
		}
	}

	/* 菱形符文波：从门心向外扩散并淡出的青色像素轮廓 */
	if (t > 0.16 && t < 0.95) {
		int rad;
		int dx;

		wt = (t - 0.16) / 0.79;
		rad = 3 + (int)(wt * 9.0 + 0.5);
		col = color_alpha(mix_color(COL_DOOR_RUNE, COL_RGB(255, 255, 255), 0.35),
			(1.0 - wt) * 0.75);
		for (dx = -rad; dx <= rad; dx++) {
			int ad = dx < 0 ? -dx : dx;
			int dy = rad - ad;

			screen_px_clip(x0, y0, 12 + dx, 11 + dy, 1, 1, col);
			if (dy > 0)
				screen_px_clip(x0, y0, 12 + dx, 11 - dy, 1, 1, col);
		}
	}

	/* 解锁火花：青色、金色与白色像素块从门心四散并随高度略微上浮 */
	for (i = 0; i < 12; i++) {
		unsigned int h = tile_hash(i, r * 7 + c * 13, 73);
		double ang = (double)(h % 360u) / 360.0 * 2.0 * COIN_PI;
		double speed = 16.0 + (double)((h >> 9) % 24u);
		double delay = (double)(i % 4) * 0.035;
		double pt = t <= delay ? 0.0 : (t - delay) / (1.0 - delay);
		double dist, alpha;
		int px, py;

		if (pt <= 0.0)
			continue;
		dist = speed * (1.0 - (1.0 - pt) * (1.0 - pt));
		alpha = (1.0 - pt) * 0.95;
		if (pt < 0.18)
			alpha *= pt / 0.18;
		px = cx + (int)(cos(ang) * dist);
		py = cy - 6 + (int)(sin(ang) * dist * 0.85 - pt * 8.0);
		if (i % 3 == 0)
			col = COL_DOOR_RUNE;
		else if (i % 3 == 1)
			col = COL_KEY_RUNE;
		else
			col = COL_RGB(238, 250, 255);
		gfx_box_fill(px - 2, py - 2, px + 1, py + 1, color_alpha(col, alpha));
	}
}

static void draw_map(const GameState *state)
{
	Color st_fill = { 0, 0, 0, 255 };

	/* 局内菜单暂停时冻结金币摆动、苔藓微光与孢子漂浮；使用视觉时钟保证恢复后相位连续 */
	unsigned long now = visual_time_now(state);
	unsigned long push_el = map_push_elapsed(state, anim_time_now(state));
	unsigned long bump_el = map_door_bump_elapsed(state, anim_time_now(state));
	double t = (double)(now % (unsigned long)COIN_SWING_PERIOD_MS) /
		COIN_SWING_PERIOD_MS;
	int r, c;
	int c0, c1, r0, r1;

	ensure_tiles_ready();
	visible_cell_range(state, &c0, &c1, &r0, &r1);

	/* 地板：预生成像素贴图按格拼接，接缝与倒角形成网格感 */
	for (r = r0; r <= r1; r++)
		for (c = c0; c <= c1; c++) {
			int x = c * CELL_SIZE;
			int y = r * CELL_SIZE;
			int fv = (int)(tile_hash(c, r, 7) % FLOOR_VARIANTS);

			draw_tile_atlas(fv, x, y);
		}

	/* 墙体：按四邻墙位掩码选择带立面、描边与砖块的预生成贴图 */
	for (r = r0; r <= r1; r++)
		for (c = c0; c <= c1; c++) {
			if (state->map.tiles[r][c] == TILE_WALL) {
				int x = c * CELL_SIZE;
				int y = r * CELL_SIZE;
				int mask = wall_neighbor_mask(state, c, r);
				int wv = (int)(tile_hash(c, r, 19) % WALL_VARIANTS);

				draw_tile_atlas(FLOOR_VARIANTS + mask * WALL_VARIANTS + wv, x, y);
			}
		}

	/* 轻微环境动效：苔藓微光与漂浮孢子 */
	draw_moss_glow(state, now, c0, c1, r0, r1);
	draw_drifting_spores(state, now);

	/* 地图机关：荆棘陷阱、符文石门与遗迹石钥 */
	for (r = r0; r <= r1; r++)
		for (c = c0; c <= c1; c++) {
			char tile = state->map.tiles[r][c];
			int x = c * CELL_SIZE;
			int y = r * CELL_SIZE;
			unsigned int seed = (unsigned int)(r * 23 + c * 41 + 7);

			if (tile == TILE_THORN)
				draw_thorn_tile(x, y, now, seed);
			else if (tile == TILE_DOOR) {
				int dx = 0;
				double flash = 0.0;

				if (state->door_bump_active && bump_el < (unsigned long)DOOR_BUMP_MS &&
					c == state->door_bump_col && r == state->door_bump_row) {
					double bt = (double)bump_el / (double)DOOR_BUMP_MS;
					double damp = 1.0 - bt;

					dx = (int)(sin(bt * 4.0 * COIN_PI) * 5.0 * damp);
					flash = bt < 0.22 ? bt / 0.22 : (1.0 - bt) / 0.78;
				}
				draw_door_tile(x + dx, y, now, seed, flash);
			} else if (tile == TILE_KEY)
				draw_key_tile(x, y, c, r, now);
		}

	for (r = r0; r <= r1; r++)
		for (c = c0; c <= c1; c++) {
			char tile = state->map.tiles[r][c];

			if (tile == TILE_PORTAL || tile == TILE_MAGNET || tile == TILE_LAMP) {
				int cx = c * CELL_SIZE + CELL_SIZE / 2;
				int cy = r * CELL_SIZE + CELL_SIZE / 2;
				int item = tile_to_item(tile);
				int draw_cy = cy;
				int sh_rx = 26;
				int sh_ry = 8;
				/* 多个传送门按行列错开相位，避免所有光点同步转动 */
				unsigned long pnow = now +
					(unsigned long)((r * 5 + c * 11) % 16) *
					(PORTAL_ICON_SPIN_MS / 16);
				unsigned long inow = pnow;

				if (item == ITEM_LAMP) {
					/* 多个雾灯按行列错开火焰相位 */
					inow = now +
						(unsigned long)((r * 5 + c * 11) % 16) *
						(LAMP_FLAME_MS / 16);
				}

				if (item == ITEM_MAGNET) {
					/* 磁铁缓慢上下浮动，影子随高度同步收缩 */
					unsigned long mnow = now +
						(unsigned long)((r * 5 + c * 11) % 16) *
						(MAGNET_FLOAT_MS / 16);
					double t = (double)(mnow % (unsigned long)MAGNET_FLOAT_MS) /
						(double)MAGNET_FLOAT_MS;
					double wave = 0.5 + 0.5 * sin(t * 2.0 * COIN_PI);
					double lift = 1.0 - wave;

					draw_cy = cy - (int)(lift * MAGNET_FLOAT_AMP + 0.5);
					sh_rx = 26 - (int)(lift * 5.0 + 0.5);
					sh_ry = 8 - (int)(lift * 2.0 + 0.5);
				}

				st_fill = COL_GROUND_SHADOW;
				gfx_oval_fill(cx - sh_rx, cy + 30 - sh_ry,
					cx + sh_rx, cy + 30 + sh_ry, st_fill);
				draw_item_icon(cx, draw_cy, item, 30, inow);
			}
		}

	for (r = r0; r <= r1; r++)
		for (c = c0; c <= c1; c++) {
			if (state->map.tiles[r][c] == TILE_COIN) {
				/* 按行列错开相位，避免所有金币整齐划一地同步摆动 */
				double phase = (double)((r * 5 + c * 11) % 16) * (2.0 * COIN_PI / 16.0);
				double angle = COIN_SWING_AMP * sin(2.0 * COIN_PI * t + phase);
				int cx = c * CELL_SIZE + CELL_SIZE / 2;
				int cy = r * CELL_SIZE + CELL_SIZE / 2;

				st_fill = COL_GROUND_SHADOW;
				gfx_oval_fill(cx - 22, cy + 24, cx + 22, cy + 36, st_fill);
				draw_coin_spin(cx, cy, 30, angle);
			}
		}

	/* 苔藓石墩：推动动画期间跳过终点格的静态绘制，改由滑动石墩接管 */
	for (r = r0; r <= r1; r++)
		for (c = c0; c <= c1; c++) {
			if (state->map.tiles[r][c] != TILE_BOULDER)
				continue;
			if (state->push_active && state->push_start != 0 &&
				push_el < (unsigned long)MOVE_ANIM_MS &&
				c == state->push_to_col && r == state->push_to_row)
				continue;
			draw_boulder_at(c * CELL_SIZE + CELL_SIZE / 2,
				r * CELL_SIZE + CELL_SIZE / 2,
				(unsigned int)(r * 13 + c * 29 + 11));
		}
	draw_push_anim(state, push_el);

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
	pcx = (int)(pwx + 0.5);
	pcy = (int)(pwy + 0.5);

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
		sx = state->magnet_fly_col[i] * CELL_SIZE + CELL_SIZE / 2;
		sy = state->magnet_fly_row[i] * CELL_SIZE + CELL_SIZE / 2;
		cx = sx + (int)((pcx - sx) * eased + (pcx >= sx ? 0.5 : -0.5));
		cy = sy + (int)((pcy - sy) * eased + (pcy >= sy ? 0.5 : -0.5));
		radius = 30.0 * (1.0 - 0.55 * t);
		angle = t * 4.0 * COIN_PI +
			(double)((state->magnet_fly_row[i] * 5 + state->magnet_fly_col[i] * 11) % 16) *
			(2.0 * COIN_PI / 16.0);
		draw_coin_spin(cx, cy, (int)(radius + 0.5), angle);
	}
}

static Color sprite_color(char ch)
{
	switch (ch) {
	case 'O':
		return COL_RGB(24, 26, 32);
	case 'F':
		return COL_RGB(217, 139, 74);
	case 'L':
		return COL_RGB(246, 190, 112);
	case 'D':
		return COL_RGB(164, 92, 40);
	case 'W':
		return COL_RGB(242, 226, 196);
	case 'E':
		return COL_RGB(32, 34, 40);
	case 'K':
		return COL_RGB(250, 252, 255);
	case 'P':
		return COL_RGB(226, 150, 150);
	case 'H':
		return COL_RGB(200, 162, 100);
	case 'R':
		return COL_RGB(178, 70, 47);
	case 'r':
		return COL_RGB(232, 112, 90);
	case 'B':
		return COL_RGB(122, 90, 56);
	case 'b':
		return COL_RGB(160, 120, 76);
	case 'N':
		return COL_RGB(85, 64, 31);
	default:
		return COL_RGB(0, 0, 0);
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
	Color st_fill = { 0, 0, 0, 255 };

	int px, py;

	if (ch == '.')
		return;

	px = x0 + (mirror ? (SPRITE_SIZE - 1 - sx) : sx) * SPRITE_SCALE + dx;
	py = y0 + sy * SPRITE_SCALE + dy;
	if (portal_sprite_hidden(py))
		return;
	st_fill = sprite_color(ch);
	gfx_box_fill(px, py, px + SPRITE_SCALE - 1, py + SPRITE_SCALE - 1, st_fill);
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
		*clip_cy = state->portal_src_row * CELL_SIZE + CELL_SIZE / 2.0 +
			PORTAL_GROUND_Y_OFFSET;
	} else {
		double t = (double)elapsed / (double)PORTAL_RISE_MS;
		double e;

		if (t > 1.0)
			t = 1.0;
		e = t * t * (3.0 - 2.0 * t);
		*dy = PORTAL_SINK_DIST * (1.0 - e);
		*clip = 1;
		*clip_cy = state->portal_dst_row * CELL_SIZE + CELL_SIZE / 2.0 +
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
	Color st_fill = { 0, 0, 0, 255 };
	Color st_line = { 0, 0, 0, 255 };
	int st_width = 1;

	Color dark, mid, rim, light, core;
	int rx, ry, i;
	double spin, pulse;
	int crx, cry;

	if (scale <= 0.0)
		return;

	if (exit_side) {
		dark = COL_RGB(64, 12, 20);
		mid = COL_RGB(150, 32, 44);
		rim = COL_RGB(255, 96, 92);
		light = COL_RGB(255, 190, 170);
		core = COL_RGB(255, 238, 228);
	} else {
		dark = COL_RGB(10, 26, 62);
		mid = COL_RGB(26, 78, 158);
		rim = COL_RGB(80, 170, 255);
		light = COL_RGB(170, 230, 255);
		core = COL_RGB(232, 248, 255);
	}

	rx = (int)(PORTAL_GROUND_RX * scale + 0.5);
	ry = (int)(PORTAL_GROUND_RY * scale + 0.5);
	if (rx < 2 || ry < 2)
		return;

	st_width = gfx_line_width(1);
	st_fill = dark;
	gfx_oval_fill(cx - rx - 6, cy - ry - 5, cx + rx + 6, cy + ry + 5, st_fill);
	gfx_oval_fill(cx - rx, cy - ry, cx + rx, cy + ry, st_fill);

	st_width = gfx_line_width(rx >= 26 ? 4 : 2);
	st_line = rim;
	gfx_oval_stroke(cx - rx, cy - ry, cx + rx, cy + ry, st_width, st_line);

	st_width = gfx_line_width(2);
	st_line = mid;
	gfx_oval_stroke(cx - rx * 3 / 4, cy - ry * 3 / 4, cx + rx * 3 / 4, cy + ry * 3 / 4, st_width, st_line);

	spin = (double)(now % 1000) / 1000.0 * 2.0 * COIN_PI;
	if (exit_side)
		spin = -spin;
	st_line = light;
	gfx_arc_draw(cx - rx * 11 / 20, cy - ry * 11 / 20, cx + rx * 11 / 20, cy + ry * 11 / 20,
		spin, spin + 1.2, st_width, st_line);
	gfx_arc_draw(cx - rx * 3 / 5, cy - ry * 3 / 5, cx + rx * 3 / 5, cy + ry * 3 / 5,
		spin + 2.1, spin + 3.3, st_width, st_line);

	pulse = 0.75 + 0.25 * sin((double)(now % 800) / 800.0 * 2.0 * COIN_PI);
	crx = (int)(rx * 0.32 * pulse + 0.5);
	cry = (int)(ry * 0.32 * pulse + 0.5);
	if (crx >= 1 && cry >= 1) {
		st_fill = mid;
		gfx_oval_fill(cx - crx, cy - cry, cx + crx, cy + cry, st_fill);
		st_fill = light;
		gfx_oval_fill(cx - crx / 2, cy - cry / 2, cx + crx / 2, cy + cry / 2, st_fill);
	}

	for (i = 0; i < 3; i++) {
		double ang = spin * 1.3 + i * (2.0 * COIN_PI / 3.0);
		int px = cx + (int)(cos(ang) * rx * 0.82);
		int py = cy + (int)(sin(ang) * ry * 0.82);

		st_fill = core;
		gfx_disc_fill(px, py, rx >= 30 ? 2 : 1, st_fill);
	}
}

/* 门体前沿高光弧，绘制在角色之上强化下沉/升起的遮挡关系 */
static void draw_portal_front_rim(int cx, int cy, double scale, int exit_side)
{
	Color st_line = { 0, 0, 0, 255 };
	int st_width = 1;

	Color rim, light;
	int rx, ry;

	if (scale <= 0.0)
		return;
	if (exit_side) {
		rim = COL_RGB(255, 96, 92);
		light = COL_RGB(255, 190, 170);
	} else {
		rim = COL_RGB(80, 170, 255);
		light = COL_RGB(170, 230, 255);
	}
	rx = (int)(PORTAL_GROUND_RX * scale + 0.5);
	ry = (int)(PORTAL_GROUND_RY * scale + 0.5);
	if (rx < 2 || ry < 2)
		return;

	st_width = gfx_line_width(rx >= 26 ? 4 : 2);
	st_line = rim;
	gfx_arc_draw(cx - rx, cy - ry, cx + rx, cy + ry, 0.0, COIN_PI, st_width, st_line);
	st_width = gfx_line_width(2);
	st_line = light;
	gfx_arc_draw(cx - rx * 3 / 4, cy - ry * 3 / 4, cx + rx * 3 / 4, cy + ry * 3 / 4,
		0.15, COIN_PI - 0.15, st_width, st_line);
}

/* 角色精灵预烘焙：把 ASCII 像素图按朝向/眨眼/耳朵/尾巴变体烘焙成纹理，正常游玩每帧仅两次 DrawTexturePro；
   传送下沉/升起阶段仍走原像素绘制以保证按门底边缘逐像素裁剪 */
static Texture2D s_player_body[3][2];
static Texture2D s_player_head[3][2][2];
static int s_player_sprites_ready = 0;

static void sprite_image_fill_block(Image img, int px, int py, Color c)
{
	int x, y;

	for (y = 0; y < SPRITE_SCALE; y++) {
		int iy = py + y;

		if (iy < 0 || iy >= img.height)
			continue;
		for (x = 0; x < SPRITE_SCALE; x++) {
			int ix = px + x;
			unsigned char *p;

			if (ix < 0 || ix >= img.width)
				continue;
			p = (unsigned char *)img.data + ((size_t)iy * (size_t)img.width + (size_t)ix) * 4;
			p[0] = c.r;
			p[1] = c.g;
			p[2] = c.b;
			p[3] = 255;
		}
	}
}

static Image sprite_image_alloc(int height)
{
	Image img;

	img.width = SPRITE_SIZE * SPRITE_SCALE;
	img.height = height;
	img.mipmaps = 1;
	img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
	img.data = calloc((size_t)img.width * (size_t)img.height * 4, 1);
	return img;
}

static Image bake_player_body_image(const char *const *sprite, int tail_dx)
{
	Image img = sprite_image_alloc(8 * SPRITE_SCALE);
	int y, x;

	if (img.data == NULL)
		return img;
	for (y = 17; y < SPRITE_SIZE; y++) {
		for (x = 0; x < SPRITE_SIZE; x++) {
			char ch = sprite[y][x];
			int dx = 0;

			if (ch == '.')
				continue;
			if (sprite == SPRITE_SIDE && y >= 20 && x >= 17 && tail_dx)
				dx = 1;
			sprite_image_fill_block(img, x * SPRITE_SCALE + dx,
				(y - 17) * SPRITE_SCALE, sprite_color(ch));
		}
	}
	if (sprite == SPRITE_SIDE && tail_dx)
		sprite_image_fill_block(img, 17 * SPRITE_SCALE,
			20 * SPRITE_SCALE - 17 * SPRITE_SCALE, sprite_color('O'));
	return img;
}

static Image bake_player_head_image(const char *const *sprite, int ear_dx, int blink)
{
	Image img = sprite_image_alloc(18 * SPRITE_SCALE);
	int y, x;

	if (img.data == NULL)
		return img;
	for (y = 0; y < 18; y++) {
		for (x = 0; x < SPRITE_SIZE; x++) {
			char ch = sprite[y][x];
			int dx = 0;

			if (ch == '.')
				continue;
			if (blink) {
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
				dx = ear_dx;
			sprite_image_fill_block(img, x * SPRITE_SCALE + dx,
				y * SPRITE_SCALE, sprite_color(ch));
		}
	}
	return img;
}

static void ensure_player_sprites(void)
{
	const char *const *sprites[3];
	int s, tail, ear, blink;

	if (s_player_sprites_ready)
		return;
	sprites[0] = SPRITE_FRONT;
	sprites[1] = SPRITE_BACK;
	sprites[2] = SPRITE_SIDE;
	for (s = 0; s < 3; s++) {
		for (tail = 0; tail < 2; tail++) {
			Image body = bake_player_body_image(sprites[s], tail);

			if (body.data != NULL) {
				s_player_body[s][tail] = LoadTextureFromImage(body);
				SetTextureFilter(s_player_body[s][tail], TEXTURE_FILTER_POINT);
				UnloadImage(body);
			}
		}
		for (ear = 0; ear < 2; ear++) {
			for (blink = 0; blink < 2; blink++) {
				Image head = bake_player_head_image(sprites[s], ear, blink);

				if (head.data != NULL) {
					s_player_head[s][ear][blink] = LoadTextureFromImage(head);
					SetTextureFilter(s_player_head[s][ear][blink], TEXTURE_FILTER_POINT);
					UnloadImage(head);
				}
			}
		}
	}
	s_player_sprites_ready = 1;
}

static void draw_player_pixel_path(const char *const *sprite, int mirror,
	int x0, int y0, int head_dy, int ear_dx, int tail_dx, int blinking)
{
	Color st_fill = { 0, 0, 0, 255 };

	int y, x;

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
	if (sprite == SPRITE_SIDE && tail_dx) {
		int base_px = x0 + (mirror ? (SPRITE_SIZE - 1 - 17) : 17) * SPRITE_SCALE;
		int gap_x = mirror ? base_px + SPRITE_SCALE - 1 : base_px;

		if (!portal_sprite_hidden(y0 + 20 * SPRITE_SCALE)) {
			st_fill = sprite_color('O');
			gfx_box_fill(gap_x, y0 + 20 * SPRITE_SCALE, gap_x,
				y0 + 22 * SPRITE_SCALE + SPRITE_SCALE - 1, st_fill);
		}
	}
	for (x = 0; x < SPRITE_SIZE; x++)
		draw_sprite_pixel(x0, y0, mirror, x, 17, sprite[17][x], 0, 0);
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
}

/* 把 25x25 的角色像素图按 4 倍放大绘制到网格上：
   身体与阴影固定，头部独立做待机呼吸与移动点头；附带眨眼、耳朵抖动、侧面尾巴摆动与阴影呼吸 */
static void draw_player(const GameState *state)
{
	Color st_fill = { 0, 0, 0, 255 };

	const char *const *sprite;
	int mirror = 0;
	unsigned long now = anim_time_now(state);
	unsigned long vnow = visual_time_now(state);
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
	pcx = (int)(pwx + 0.5);
	base_pcy = (int)(pwy + 0.5);
	portal_player_pose(state, now, &portal_dy, &portal_clip, &clip_cy);
	pcy = base_pcy + (int)(portal_dy + 0.5);
	x0 = pcx - CELL_SIZE / 2;
	y0 = pcy - CELL_SIZE / 2;

	if (anim) {
		double phase = (double)(vnow % 2000) / 2000.0;
		unsigned long ear_phase = (vnow + 900) % 2800;
		unsigned long move_elapsed;

		breath = sin(2.0 * COIN_PI * phase);
		head_dy = (int)(breath * 2.0 + (breath >= 0 ? 0.5 : -0.5));
		shadow_w = 36 + (int)(breath * 2.0 + (breath >= 0 ? 0.5 : -0.5));
		shadow_h = 9 + (int)(breath + (breath >= 0 ? 0.5 : -0.5));

		if (ear_phase < 90 || (ear_phase >= 150 && ear_phase < 240))
			ear_dx = 1;
		if (breath > 0.25)
			tail_dx = 1;
		if (((vnow + 1700) % 4200) < 120)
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
			st_fill = COL_GROUND_SHADOW;
			gfx_oval_fill(pcx - sw, base_pcy + 39 - sh, pcx + sw, base_pcy + 39 + sh, st_fill);
		}
	} else {
		st_fill = COL_GROUND_SHADOW;
		gfx_oval_fill(pcx - shadow_w, pcy + 39 - shadow_h,
			pcx + shadow_w, pcy + 39 + shadow_h, st_fill);
	}

	s_portal_clip_mode = portal_clip;
	s_portal_clip_cy = clip_cy;

	{
		int sprite_kind;

		if (state->facing == FACE_UP) {
			sprite = SPRITE_BACK;
			sprite_kind = 1;
		} else if (state->facing == FACE_LEFT || state->facing == FACE_RIGHT) {
			sprite = SPRITE_SIDE;
			mirror = (state->facing == FACE_RIGHT);
			sprite_kind = 2;
		} else {
			sprite = SPRITE_FRONT;
			sprite_kind = 0;
		}

		ensure_player_sprites();
		if (!portal_clip && s_player_sprites_ready &&
			s_player_body[sprite_kind][tail_dx].id != 0 &&
			s_player_head[sprite_kind][ear_dx ? 1 : 0][blinking ? 1 : 0].id != 0) {
			Texture2D body = s_player_body[sprite_kind][tail_dx ? 1 : 0];
			Texture2D head = s_player_head[sprite_kind][ear_dx ? 1 : 0][blinking ? 1 : 0];
			Rectangle body_src = { mirror ? (float)body.width : 0.0f, 0.0f,
				mirror ? -(float)body.width : (float)body.width, (float)body.height };
			Rectangle body_dst = { (float)x0, (float)(y0 + 17 * SPRITE_SCALE),
				(float)body.width, (float)body.height };
			Rectangle head_src = { mirror ? (float)head.width : 0.0f, 0.0f,
				mirror ? -(float)head.width : (float)head.width, (float)head.height };
			Rectangle head_dst = { (float)x0, (float)(y0 + head_dy),
				(float)head.width, (float)head.height };

			DrawTexturePro(body, body_src, body_dst, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
			DrawTexturePro(head, head_src, head_dst, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
		} else {
			draw_player_pixel_path(sprite, mirror, x0, y0, head_dy, ear_dx, tail_dx, blinking);
		}
	}
	(void)y;
	(void)x;
	s_portal_clip_mode = 0;
}

/* ===== 超出步数上限的藤蔓吞噬失败动画：地面裂纹、藤蔓生长缠绕与收拢包裹，全部按 4px 像素块程序化绘制 ===== */
static double fail_clamp01(double v)
{
	if (v < 0.0)
		return 0.0;
	if (v > 1.0)
		return 1.0;
	return v;
}

static double fail_smoothstep(double t)
{
	t = fail_clamp01(t);
	return t * t * (3.0 - 2.0 * t);
}

static void fail_px(double x, double y, Color col)
{
	int px = (int)floor(x / 4.0) * 4;
	int py = (int)floor(y / 4.0) * 4;

	gfx_box_fill(px, py, px + 3, py + 3, col);
}

static void fail_vine_node(double x, double y, int half, Color outer, Color inner)
{
	int px = (int)floor(x / 4.0) * 4;
	int py = (int)floor(y / 4.0) * 4;

	if (half >= 1) {
		/* 粗藤：16px 暗边包裹 8px 绿色茎干，轮廓更清晰 */
		gfx_box_fill(px - 8, py - 8, px + 7, py + 7, outer);
		gfx_box_fill(px - 4, py - 4, px + 3, py + 3, inner);
	} else {
		/* 细藤尖端：8px 暗边包裹 4px 绿色茎干 */
		gfx_box_fill(px - 4, py - 4, px + 3, py + 3, outer);
		gfx_box_fill(px, py, px + 3, py + 3, inner);
	}
}

static void draw_fail_cracks(double wx, double wy, double elapsed)
{
	int i, j;
	int radial = 10;

	for (i = 0; i < radial; i++) {
		double ang = (double)i * (2.0 * COIN_PI / radial) + 0.37;
		int steps = 3 + (i % 3);

		for (j = 1; j <= steps; j++) {
			double grow_t = (elapsed - (double)j * 26.0) / 170.0;
			double rx, ry, x, y;

			if (grow_t <= 0.0)
				continue;
			grow_t = fail_clamp01(grow_t);
			rx = (24.0 + (double)j * 11.0) * grow_t;
			ry = (8.0 + (double)j * 3.0) * grow_t;
			x = wx + cos(ang) * rx;
			y = wy + 38.0 + sin(ang) * ry;
			fail_px(x, y, COL_VINE_SHADOW);
			if (j == 1)
				fail_px(x + 2.0, y - 2.0, COL_VINE_DARK);
		}
	}
}

static void draw_fail_cocoon(double wx, double wy, double wrap, double elapsed)
{
	double rx = 20.0 + 32.0 * wrap;
	double ry = 10.0 + 48.0 * wrap;
	double cy = wy + 20.0 - 26.0 * wrap;
	int gx, gy;

	(void)elapsed;
	for (gy = -68; gy <= 68; gy += 4)
		for (gx = -60; gx <= 60; gx += 4) {
			double nx = (double)gx / rx;
			double ny = (double)gy / ry;
			double d = nx * nx + ny * ny;
			int band = (gy + 68) / 4 % 4;
			Color col;
			int qx, qy;

			if (d > 1.0)
				continue;
			if (d > 0.84)
				col = (band == 0) ? COL_VINE_MID : COL_VINE_DARK;
			else if (d > 0.55)
				col = (band <= 1) ? COL_VINE_BODY : COL_VINE_DARK;
			else
				col = (band == 0) ? COL_VINE_MID : COL_VINE_SHADOW;
			qx = (int)floor((wx + (double)gx) / 4.0) * 4;
			qy = (int)floor((cy + (double)gy) / 4.0) * 4;
			gfx_box_fill(qx, qy, qx + 3, qy + 3, col);
		}
}

static void fail_vine_point(double wx, double wy, int k, double s, double wrap,
	double *out_x, double *out_y)
{
	double base_ang = (double)k * (2.0 * COIN_PI / 6.0) + 0.35;
	double twist = ((k % 2) == 0 ? 1.0 : -1.0) * (2.7 + (double)(k % 3) * 0.45);
	double rad0 = 40.0 + (double)(k % 2) * 5.0;
	double rad = rad0 * (1.0 - 0.42 * s) * (1.0 - 0.32 * wrap);
	double ang = base_ang + twist * s;
	double height = 96.0 + (double)(k % 3) * 16.0;

	*out_x = wx + cos(ang) * rad;
	*out_y = wy + 36.0 - height * s + sin(ang) * rad * 0.20 * (1.0 - s);
}

static void draw_fail_vines(const GameState *state)
{
	unsigned long now = platform_now_ms();
	double elapsed;
	double wx, wy;
	double wrap;
	int k, s_i, li;

	if (state->phase == PHASE_FAILED) {
		elapsed = (double)FAIL_ANIM_MS;
	} else {
		elapsed = (state->fail_anim_start == 0 || now < state->fail_anim_start)
			? 0.0 : (double)(now - state->fail_anim_start);
	}
	if (elapsed > (double)FAIL_ANIM_MS)
		elapsed = (double)FAIL_ANIM_MS;

	player_render_center(state, now, &wx, &wy);
	wrap = fail_smoothstep((elapsed - 820.0) / 560.0);

	draw_fail_cracks(wx, wy, elapsed);

	/* 飞溅尘土：藤蔓破土初期的少量悬浮像素 */
	if (elapsed < 560.0) {
		for (k = 0; k < 6; k++) {
			double ang = (double)k * 1.05 + 0.2;
			double d = 28.0 + elapsed * 0.09 + (double)(k % 3) * 7.0;
			double x = wx + cos(ang) * d;
			double y = wy + 38.0 - fabs(sin(ang)) * (18.0 + elapsed * 0.05) -
				(double)(k % 2) * 6.0;

			if (((int)(elapsed / 45.0) + k) % 2 == 0)
				fail_px(x, y, (k % 3 == 0) ? COL_VINE_LIGHT : COL_VINE_MID);
		}
	}

	if (wrap > 0.0)
		draw_fail_cocoon(wx, wy, wrap, elapsed);

	for (k = 0; k < 6; k++) {
		double delay = (double)k * 55.0;
		double dur = 520.0 + (double)(k % 2) * 90.0;
		double grow = fail_clamp01((elapsed - delay) / dur);
		double ge;

		if (grow <= 0.0)
			continue;
		ge = 1.0 - (1.0 - grow) * (1.0 - grow);

		for (s_i = 0; s_i <= 40; s_i++) {
			double s = ge * (double)s_i / 40.0;
			double x, y;
			int half;

			fail_vine_point(wx, wy, k, s, wrap, &x, &y);
			half = (s < 0.45) ? 1 : 0;
			fail_vine_node(x, y, half, COL_VINE_DARK, COL_VINE_MID);
			if ((s_i % 12 == 4) && s > 0.14)
				fail_px(x - 4.0, y - 4.0, COL_VINE_LIGHT);
		}

		/* 沿藤蔓在固定节点交替伸出叶片 */
		for (li = 0; li < 3; li++) {
			double ls = 0.28 + (double)li * 0.24;
			double x, y, sgn;

			if (ge <= ls + 0.04)
				continue;
			fail_vine_point(wx, wy, k, ls, wrap, &x, &y);
			sgn = (((k + li) % 2) == 0) ? 1.0 : -1.0;
			fail_px(x + sgn * 8.0, y - 2.0, COL_VINE_LIGHT);
			fail_px(x + sgn * 12.0, y - 6.0, COL_VINE_HI);
		}

		/* 生长中的尖端高亮 */
		if (ge < 1.0) {
			double x, y;

			fail_vine_point(wx, wy, k, ge, wrap, &x, &y);
			fail_px(x, y - 4.0, COL_VINE_HI);
		}
	}
}

/* 统一提示框：A 雾蓝灰底色、圆角与细边框 */
static void draw_round_box(int left, int top, int right, int bottom, int radius,
	Color bg, Color border)
{
	Color st_fill = { 0, 0, 0, 255 };
	Color st_line = { 0, 0, 0, 255 };
	int st_width = 1;

	st_fill = bg;
	st_line = border;
	st_width = gfx_line_width(1);
	gfx_round_box_fill(left, top, right, bottom, radius * 2, radius * 2, st_fill);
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

#define HUD_ICON_NONE 0
#define HUD_ICON_COIN 1
#define HUD_ICON_KEY  2

static int hud_bubble_width(const char *label, const char *value, int icon)
{
	int label_w, value_w, content;

	ui_font(18, FW_NORMAL);
	label_w = gfx_text_width(label);
	ui_font(22, FW_BOLD);
	value_w = gfx_text_width(value);

	content = label_w + HUD_ITEM_GAP + value_w;
	if (icon != HUD_ICON_NONE)
		content += HUD_COIN_RADIUS * 2 + HUD_COIN_GAP;

	if (content + HUD_PAD_X * 2 < HUD_MIN_WIDTH)
		return HUD_MIN_WIDTH;
	return content + HUD_PAD_X * 2;
}

static void draw_hud_bubble(int top, int width, const char *label,
	const char *value, int icon, Color value_color)
{
	Color st_tcolor = { 255, 255, 255, 255 };

	int right = WIN_W - HUD_MARGIN_RIGHT;
	int left = right - width;
	int cy = top + HUD_HEIGHT / 2;
	int label_w, label_h, value_w, value_h;
	int x;

	draw_round_box(left, top, right, top + HUD_HEIGHT - 1, HUD_CORNER,
		COL_UI_BG, COL_UI_BORDER);

	ui_font(18, FW_NORMAL);
	label_w = gfx_text_width(label);
	label_h = gfx_text_height(label);
	ui_font(22, FW_BOLD);
	value_w = gfx_text_width(value);
	value_h = gfx_text_height(value);

	x = left + HUD_PAD_X;

	ui_font(18, FW_NORMAL);
	st_tcolor = COL_TEXT_DIM;
	gfx_text_out(x, cy - label_h / 2, label, st_tcolor);
	x += label_w + HUD_ITEM_GAP;

	if (icon == HUD_ICON_COIN) {
		draw_coin(x + HUD_COIN_RADIUS, cy, HUD_COIN_RADIUS);
		x += HUD_COIN_RADIUS * 2 + HUD_COIN_GAP;
	} else if (icon == HUD_ICON_KEY) {
		draw_key_icon(x + HUD_COIN_RADIUS, cy, HUD_COIN_RADIUS, 1.0);
		x += HUD_COIN_RADIUS * 2 + HUD_COIN_GAP;
	}

	ui_font(22, FW_BOLD);
	st_tcolor = value_color;
	gfx_text_out(x, cy - value_h / 2, value, st_tcolor);
}

static void draw_hud(const GameState *state)
{
	char buf[64];
	int top = HUD_MARGIN_TOP;
	int w;
	int limit = 0;
	Color steps_color = COL_TEXT;

	if (state->current_level >= 0 && state->current_level < state->level_count)
		limit = state->levels[state->current_level].step_limit;
	if (limit > 0) {
		snprintf(buf, sizeof(buf), "%d / %d", state->steps, limit);
		if (state->steps >= limit)
			steps_color = COL_WARN;
	} else {
		snprintf(buf, sizeof(buf), "%d", state->steps);
	}
	w = hud_bubble_width("步数", buf, HUD_ICON_NONE);
	draw_hud_bubble(top, w, "步数", buf, HUD_ICON_NONE, steps_color);
	top += HUD_HEIGHT + HUD_GAP;

	snprintf(buf, sizeof(buf), "%d / %d",
		state->coins_collected, state->map.coin_total);
	w = hud_bubble_width("金币收集", buf, HUD_ICON_COIN);
	draw_hud_bubble(top, w, "金币收集", buf, HUD_ICON_COIN, COL_TEXT);
	top += HUD_HEIGHT + HUD_GAP;

	snprintf(buf, sizeof(buf), "(%d, %d)", state->player_col, state->player_row);
	w = hud_bubble_width("当前坐标", buf, HUD_ICON_NONE);
	draw_hud_bubble(top, w, "当前坐标", buf, HUD_ICON_NONE, COL_TEXT);

	/* 仅含石钥或符文石门的地图显示第 4 个“石钥”气泡 */
	if (map_has_key_door(&state->map)) {
		top += HUD_HEIGHT + HUD_GAP;
		snprintf(buf, sizeof(buf), "%d / %d",
			state->keys_held, state->map.key_total);
		w = hud_bubble_width("石钥", buf, HUD_ICON_KEY);
		draw_hud_bubble(top, w, "石钥", buf, HUD_ICON_KEY, COL_TEXT);
	}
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
	Color st_fill = { 0, 0, 0, 255 };
	Color st_line = { 0, 0, 0, 255 };

	int hover = state->play_menu_hover;
	int i;

	draw_round_box(PLAY_MENU_X, PLAY_MENU_Y,
		PLAY_MENU_X + PLAY_MENU_SIZE - 1, PLAY_MENU_Y + PLAY_MENU_SIZE - 1,
		12, hover ? COL_RGB(36, 86, 120) : COL_UI_BG,
		hover ? COL_ACCENT : COL_UI_BORDER);

	st_fill = hover ? COL_RGB(240, 250, 255) : COL_TEXT_DIM;
	st_line = hover ? COL_RGB(240, 250, 255) : COL_TEXT_DIM;
	for (i = 0; i < 3; i++) {
		int top = PLAY_MENU_Y + 12 + i * 10;

		gfx_round_box_fill(PLAY_MENU_X + 13, top, PLAY_MENU_X + 35, top + 3, 4, 4, st_fill);
	}
}

/* 站在道具格上时提示拾取；尝试拾取而背包已满时短暂提示 */
static void draw_prompt(const GameState *state)
{
	Color st_tcolor = { 255, 255, 255, 255 };

	const char *text = NULL;
	int full = 0;
	int pcx = WIN_W / 2;
	int pcy = WIN_H / 2;
	int tw, th, bx, by;

	if (platform_now_ms() < state->notice_until) {
		text = "背包已满";
		full = 1;
	} else if (platform_now_ms() < state->door_notice_until) {
		text = "需要拾取石钥才能开锁";
	} else if (tile_to_item(state->map.tiles[state->player_row][state->player_col]) != ITEM_NONE) {
		text = "按 F 拾取道具";
	}

	if (text == NULL)
		return;

	ui_font(18, FW_BOLD);
	tw = gfx_text_width(text);
	th = gfx_text_height(text);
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
	st_tcolor = full ? COL_WARN : COL_TEXT;
	gfx_text_out(bx + 10, by + 5, text, st_tcolor);
}

/* 屏幕底部居中操作提示条：常驻提示按 R 快速重开本关，背包有道具时同行追加按住 Tab 打开背包 */
#define BOTTOM_HINT_BOTTOM 24

typedef struct {
	const char *pre;
	const char *key;
	const char *post;
} KeyHint;

static int backpack_has_item(const GameState *state)
{
	int i;

	for (i = 0; i < BACKPACK_SLOTS; i++) {
		if (state->backpack[i] != ITEM_NONE)
			return 1;
	}
	return 0;
}

static int key_hint_width(const KeyHint *h, int *pre_w, int *key_w, int *post_w)
{
	ui_font(18, FW_BOLD);
	*pre_w = gfx_text_width(h->pre);
	*key_w = gfx_text_width(h->key);
	*post_w = gfx_text_width(h->post);
	return *pre_w + 8 + (*key_w + 14) + 8 + *post_w;
}

static void draw_key_hint(const KeyHint *h, int *x, int cy, int pre_w, int key_w, int post_w)
{
	Color st_tcolor = { 255, 255, 255, 255 };
	int pre_h = gfx_text_height(h->pre);
	int key_h = gfx_text_height(h->key);
	int post_h = gfx_text_height(h->post);
	int key_box_w = key_w + 14;
	int key_box_h = key_h + 6;

	st_tcolor = COL_TEXT_DIM;
	gfx_text_out(*x, cy - pre_h / 2, h->pre, st_tcolor);
	*x += pre_w + 8;

	draw_round_box(*x, cy - key_box_h / 2, *x + key_box_w - 1,
		cy - key_box_h / 2 + key_box_h - 1, 6, COL_RGB(36, 48, 66), COL_ACCENT);
	st_tcolor = COL_ACCENT;
	gfx_text_out(*x + (key_box_w - key_w) / 2, cy - key_h / 2, h->key, st_tcolor);
	*x += key_box_w + 8;

	st_tcolor = COL_TEXT;
	gfx_text_out(*x, cy - post_h / 2, h->post, st_tcolor);
	*x += post_w;
}

static void draw_bottom_hints(const GameState *state)
{
	Color st_tcolor = { 255, 255, 255, 255 };
	KeyHint tab_hint = { "按住", "Tab", "打开背包" };
	KeyHint restart_hint = { "按", "R", "快速重开本关" };
	int show_tab = backpack_has_item(state);
	int tab_pre_w = 0, tab_key_w = 0, tab_post_w = 0;
	int r_pre_w, r_key_w, r_post_w;
	int tab_w = 0, r_w, sep_w = 0;
	int pre_h, key_h, post_h, key_box_h;
	int box_w, box_h, bx, by;
	int x, cy;

	if (state->backpack_open || state->portal_targeting ||
		state->gray_trans != GRAY_TRANS_NONE || ring_anim_closing_active(state))
		return;

	ui_font(18, FW_BOLD);
	r_w = key_hint_width(&restart_hint, &r_pre_w, &r_key_w, &r_post_w);
	if (show_tab) {
		tab_w = key_hint_width(&tab_hint, &tab_pre_w, &tab_key_w, &tab_post_w);
		sep_w = gfx_text_width("·") + 20;
	}
	pre_h = gfx_text_height("按住");
	key_h = gfx_text_height("Tab");
	post_h = gfx_text_height("打开背包");
	key_box_h = key_h + 6;
	box_w = (show_tab ? tab_w + sep_w : 0) + r_w + 28;
	box_h = (key_box_h > pre_h ? key_box_h : pre_h) + 16;
	if (box_h < post_h + 16)
		box_h = post_h + 16;
	bx = WIN_W / 2 - box_w / 2;
	by = WIN_H - BOTTOM_HINT_BOTTOM - box_h;

	draw_round_box(bx, by, bx + box_w - 1, by + box_h - 1, 8,
		COL_UI_BG, COL_UI_BORDER);

	cy = by + box_h / 2;
	x = bx + 14;
	if (show_tab) {
		draw_key_hint(&tab_hint, &x, cy, tab_pre_w, tab_key_w, tab_post_w);
		x += 10;
		st_tcolor = COL_TEXT_DIM;
		gfx_text_out(x, cy - gfx_text_height("·") / 2, "·", st_tcolor);
		x += gfx_text_width("·") + 10;
	}
	draw_key_hint(&restart_hint, &x, cy, r_pre_w, r_key_w, r_post_w);
}

/* 传送门选点状态：高亮 5x5 内合法落点与当前悬停格 */
static void draw_portal_overlay(const GameState *state)
{
	Color st_fill = { 0, 0, 0, 255 };
	Color st_line = { 0, 0, 0, 255 };
	int st_width = 1;
	Color st_tcolor = { 255, 255, 255, 255 };

	const char *tip = "选择传送位置：左键确认，右键取消";
	int dr, dc;
	int tw, th, bx, by;

	/* 高亮格属于玩法世界空间，使用世界相机直接按世界坐标绘制 */
	BeginMode2D(gfx_world_draw_camera());
	for (dr = -2; dr <= 2; dr++)
		for (dc = -2; dc <= 2; dc++) {
			int c = state->player_col + dc;
			int r = state->player_row + dr;
			int x, y;

			if (!portal_target_valid(state, c, r))
				continue;

			x = c * CELL_SIZE;
			y = r * CELL_SIZE;
			if (c == state->portal_hover_col && r == state->portal_hover_row) {
				st_width = gfx_line_width(5);
				st_line = COL_ACCENT;
				gfx_box_stroke(x + 8, y + 8, x + CELL_SIZE - 9, y + CELL_SIZE - 9, st_width, st_line);
				st_fill = COL_ACCENT;
				gfx_box_fill(x + 8, y + 8, x + 17, y + 17, st_fill);
				gfx_box_fill(x + CELL_SIZE - 18, y + 8, x + CELL_SIZE - 9, y + 17, st_fill);
				gfx_box_fill(x + 8, y + CELL_SIZE - 18, x + 17, y + CELL_SIZE - 9, st_fill);
				gfx_box_fill(x + CELL_SIZE - 18, y + CELL_SIZE - 18,
					x + CELL_SIZE - 9, y + CELL_SIZE - 9, st_fill);
			} else {
				st_width = gfx_line_width(2);
				st_line = COL_RGB(70, 150, 190);
				gfx_box_stroke(x + 10, y + 10, x + CELL_SIZE - 11, y + CELL_SIZE - 11, st_width, st_line);
			}
		}
	EndMode2D();
	BeginMode2D(gfx_viewport_camera());

	ui_font(22, FW_BOLD);
	tw = gfx_text_width(tip);
	th = gfx_text_height(tip);
	bx = WIN_W / 2 - tw / 2 - 18;
	by = 14;
	draw_round_box(bx, by, bx + tw + 36, by + th + 16, 10, COL_UI_BG, COL_ACCENT);
	st_line = COL_ACCENT;
	st_width = gfx_line_width(2);
	gfx_round_box_stroke(bx, by, bx + tw + 36, by + th + 16, 20, 20, st_width, st_line);
	st_tcolor = COL_TEXT;
	gfx_text_out(bx + 18, by + 8, tip, st_tcolor);
}

/* 屏幕中心固定的 6 槽圆环背包，内容保持彩色；整体按动画进度从中心放大 / 缩回 */
static void draw_backpack_ring(const GameState *state)
{
	Color st_fill = { 0, 0, 0, 255 };
	Color st_line = { 0, 0, 0, 255 };
	int st_width = 1;
	Color st_tcolor = { 255, 255, 255, 255 };

	const char *tip = "左键使用 · 右键丢弃 · 松开 Tab 关闭";
	double p = ring_anim_progress(state);
	unsigned long now = visual_time_now(state);
	int pcx = WIN_W / 2;
	int pcy = WIN_H / 2;
	int ring_r;
	int i;
	int tw, th, bx, by;

	if (p <= 0.0)
		return;

	ring_r = (int)(RING_RADIUS * p + 0.5);
	if (ring_r >= 1) {
		st_width = gfx_line_width(3);
		st_line = COL_RGB(78, 86, 108);
		gfx_disc_stroke(pcx, pcy, ring_r, st_width, st_line);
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

		st_fill = COL_RGB(10, 11, 15);
		gfx_box_fill(sx - half + shx, sy - half + shy, sx + half + shx, sy + half + shy, st_fill);

		st_fill = selected ? COL_RGB(40, 74, 96) : COL_RGB(28, 31, 40);
		gfx_box_fill(sx - half, sy - half, sx + half, sy + half, st_fill);
		st_line = selected ? COL_ACCENT : COL_RGB(70, 76, 94);
		st_width = gfx_line_width(selected ? 3 : 1);
		gfx_box_stroke(sx - half, sy - half, sx + half, sy + half, st_width, st_line);

		if (state->backpack[i] != ITEM_NONE) {
			int ir = (int)(14.0 * p + 0.5);
			unsigned long item_now = now;

			if (state->backpack[i] == ITEM_LAMP)
				item_now += (unsigned long)((i * 5) % 16) *
					(LAMP_FLAME_MS / 16);
			if (ir >= 2)
				draw_item_icon(sx, sy, state->backpack[i], ir, item_now);
		} else {
			int dot = (int)(5.0 * p + 0.5);

			if (dot >= 1) {
				st_line = COL_RGB(62, 68, 84);
				st_width = gfx_line_width(1);
				gfx_disc_stroke(sx, sy, dot, st_width, st_line);
			}
		}
	}

	if (!state->backpack_open)
		return;

	ui_font(18, FW_NORMAL);
	tw = gfx_text_width(tip);
	th = gfx_text_height(tip);
	bx = WIN_W / 2 - tw / 2 - 14;
	by = WIN_H - th - 26;
	draw_round_box(bx, by, bx + tw + 28, by + th + 12, 8, COL_UI_BG, COL_UI_BORDER);
	st_tcolor = COL_TEXT;
	gfx_text_out(bx + 14, by + 6, tip, st_tcolor);
}

static void get_cursor_client(int *mx, int *my)
{
	Vector2 mp = GetMousePosition();

	screen_to_logical((int)mp.x, (int)mp.y, mx, my);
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
		int clen = 0;
		int cp = GetCodepointNext(p, &clen);
		char ch[5];

		(void)cp;
		if (clen <= 0 || clen > 4)
			break;
		if (cur_len + clen >= (int)sizeof(cur))
			break;
		memcpy(ch, p, (size_t)clen);
		ch[clen] = '\0';
		memcpy(cur + cur_len, ch, (size_t)clen);
		cur_len += clen;
		cur[cur_len] = '\0';

		if (gfx_text_width(cur) > max_width && cur_len > clen) {
			cur_len -= clen;
			cur[cur_len] = '\0';
			strcpy(lines[count], cur);
			count++;
			if (count >= max_lines)
				break;
			memcpy(cur, ch, (size_t)clen);
			cur_len = clen;
			cur[cur_len] = '\0';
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
	Color st_tcolor = { 255, 255, 255, 255 };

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
	title_h = gfx_text_height(title);
	ui_font(18, FW_NORMAL);
	line_h = gfx_text_height("国");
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
	st_tcolor = COL_TITLE;
	gfx_text_out(x + pad, ty, title, st_tcolor);
	ty += title_h + gap_title_body;

	ui_font(18, FW_NORMAL);
	st_tcolor = COL_TEXT;
	for (i = 0; i < line_count; i++) {
		gfx_text_out(x + pad, ty, lines[i], st_tcolor);
		ty += line_h;
		if (i + 1 < line_count)
			ty += line_gap;
	}
	if (extra_count > 0) {
		ty += gap_extra;
		for (i = 0; i < extra_count; i++) {
			gfx_text_out(x + pad, ty, extra_lines[i], st_tcolor);
			ty += line_h;
			if (i + 1 < extra_count)
				ty += line_gap;
		}
	}
}

/* 把以屏幕中心为圆心、当前半径内的画面转为黑白，圆周外围叠一圈像素黑边，黑边外保持彩色；
   灰度区与黑边均按 4×4 像素块采样，边缘呈像素阶梯。由全屏着色器实现，避免逐帧读回像素 */
#define GRAY_BLOCK TILE_PX
#define GRAY_EDGE_RING (TILE_PX * 2)

static RenderTexture2D s_scene_rt = { 0 };
static Shader s_gray_shader = { 0 };
static int s_gray_radius_loc = -1;
static int s_gray_res_loc = -1;
static int s_gray_shader_state = 0;

static const char *GRAY_SHADER_VS =
	"#version 330\n"
	"in vec3 vertexPosition;\n"
	"in vec2 vertexTexCoord;\n"
	"in vec4 vertexColor;\n"
	"uniform mat4 mvp;\n"
	"out vec2 fragTexCoord;\n"
	"out vec4 fragColor;\n"
	"void main() {\n"
	"    fragTexCoord = vertexTexCoord;\n"
	"    fragColor = vertexColor;\n"
	"    gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
	"}\n";

static const char *GRAY_SHADER_FS =
	"#version 330\n"
	"in vec2 fragTexCoord;\n"
	"in vec4 fragColor;\n"
	"uniform sampler2D texture0;\n"
	"uniform vec4 colDiffuse;\n"
	"uniform float radius;\n"
	"uniform vec2 resolution;\n"
	"out vec4 finalColor;\n"
	"void main() {\n"
	"    vec4 c = texture(texture0, fragTexCoord) * colDiffuse * fragColor;\n"
	"    vec2 block = floor(fragTexCoord * resolution / 4.0) * 4.0 + 2.0;\n"
	"    float d = length(block - resolution * 0.5);\n"
	"    if (d <= radius) {\n"
	"        float g = dot(c.rgb, vec3(0.299, 0.587, 0.114));\n"
	"        c.rgb = vec3(g);\n"
	"    } else if (d <= radius + 8.0) {\n"
	"        c.rgb = vec3(0.0);\n"
	"    }\n"
	"    finalColor = c;\n"
	"}\n";

static void gfx_ensure_scene_rt(void)
{
	gfx_ensure_frame_rt();
	if (s_scene_rt.id != 0 &&
		(s_scene_rt.texture.width != s_view_w || s_scene_rt.texture.height != s_view_h)) {
		UnloadRenderTexture(s_scene_rt);
		s_scene_rt.id = 0;
	}
	if (s_scene_rt.id == 0) {
		s_scene_rt = LoadRenderTexture(s_view_w, s_view_h);
		if (s_scene_rt.id != 0)
			SetTextureFilter(s_scene_rt.texture, TEXTURE_FILTER_POINT);
	}
}

static int gfx_ensure_gray_shader(void)
{
	if (s_gray_shader_state == 1)
		return 1;
	if (s_gray_shader_state == -1)
		return 0;
	s_gray_shader = LoadShaderFromMemory(GRAY_SHADER_VS, GRAY_SHADER_FS);
	if (!IsShaderValid(s_gray_shader)) {
		s_gray_shader_state = -1;
		return 0;
	}
	s_gray_radius_loc = GetShaderLocation(s_gray_shader, "radius");
	s_gray_res_loc = GetShaderLocation(s_gray_shader, "resolution");
	{
		Vector2 res = { (float)WIN_W, (float)WIN_H };

		SetShaderValue(s_gray_shader, s_gray_res_loc, &res, SHADER_UNIFORM_VEC2);
	}
	s_gray_shader_state = 1;
	return 1;
}

/* 把已绘制到离屏场景纹理的内容贴回屏幕；灰度过渡期间由着色器按像素块去色并叠加黑环 */
static void gfx_draw_scene_to_screen(double radius)
{
	Rectangle src;
	Rectangle dst;

	if (s_scene_rt.id == 0)
		return;
	src = (Rectangle){ 0.0f, 0.0f, (float)s_scene_rt.texture.width,
		-(float)s_scene_rt.texture.height };
	dst = (Rectangle){ 0.0f, 0.0f, (float)WIN_W, (float)WIN_H };
	if (radius > 0.01 && gfx_ensure_gray_shader()) {
		float r = (float)radius;

		SetShaderValue(s_gray_shader, s_gray_radius_loc, &r, SHADER_UNIFORM_FLOAT);
		BeginShaderMode(s_gray_shader);
		DrawTexturePro(s_scene_rt.texture, src, dst, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
		EndShaderMode();
	} else {
		DrawTexturePro(s_scene_rt.texture, src, dst, (Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
	}
}

/* 以半透明黑色压暗整个窗口，做结算框的底衬 */
static void dim_screen(int left, int top, int right, int bottom)
{
	if (right <= left || bottom <= top)
		return;
	DrawRectangle(left, top, right - left, bottom - top, (Color){ 0, 0, 0, 130 });
}

/* 迷雾地图：以玩家中心与地图上的雾灯亮区取并集，并叠加雾灯触发的临时清雾时间轴。
   遮罩按 4×4 像素块采样并对柔边做有序抖动阶梯量化，与地图像素网格保持一致 */
#define COL_FOG COL_RGB(14, 20, 32)
#define FOG_EDGE_FEATHER 60.0
#define FOG_BLOCK TILE_PX
#define FOG_BW (WIN_W / FOG_BLOCK)
#define FOG_BH (WIN_H / FOG_BLOCK)
#define FOG_LEVELS 2

static unsigned char s_fog_vis[FOG_BW * FOG_BH];

/* 4×4 Bayer 有序抖动矩阵，用于在像素块之间形成阶梯状的像素风柔边 */
static const int s_fog_bayer[4][4] = {
	{ 0, 8, 2, 10 },
	{ 12, 4, 14, 6 },
	{ 3, 11, 1, 9 },
	{ 15, 7, 13, 5 }
};

/* 迷雾叠加层：按 4×4 像素块生成缩小纹理，点采样放大后叠加到场景 */
static unsigned char s_fog_rgba[FOG_BW * FOG_BH * 4];
static Texture2D s_fog_tex = { 0 };

/* 把一个圆形亮区按 4×4 像素块采样并入可见度缓冲，同一像素块取最大可见度；
   以块中心距离计算柔边，使圆周在像素网格上呈阶梯状 */
static void fog_add_circle_blocks(int cx, int cy, double radius, double feather)
{
	double outer = radius + feather;
	double outer2 = outer * outer;
	double radius2 = radius * radius;
	int reach = (int)ceil(outer) + 1;
	int bx0 = (cx - reach) / FOG_BLOCK;
	int bx1 = (cx + reach) / FOG_BLOCK;
	int by0 = (cy - reach) / FOG_BLOCK;
	int by1 = (cy + reach) / FOG_BLOCK;
	int bx, by;

	if (bx0 < 0)
		bx0 = 0;
	if (by0 < 0)
		by0 = 0;
	if (bx1 >= FOG_BW)
		bx1 = FOG_BW - 1;
	if (by1 >= FOG_BH)
		by1 = FOG_BH - 1;
	if (bx0 > bx1 || by0 > by1)
		return;

	for (by = by0; by <= by1; by++) {
		double dy = by * FOG_BLOCK + FOG_BLOCK * 0.5 - cy;
		double dy2 = dy * dy;
		unsigned char *row = s_fog_vis + by * FOG_BW;

		for (bx = bx0; bx <= bx1; bx++) {
			double dx = bx * FOG_BLOCK + FOG_BLOCK * 0.5 - cx;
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
			if (v > row[bx])
				row[bx] = v;
		}
	}
}

/* 把可见度按阶梯量化并用 Bayer 抖动分散到像素块上，形成像素风柔边 */
static int fog_quantize_block(int bx, int by, unsigned char vis)
{
	double norm = (double)vis / 255.0;
	double dither = ((double)s_fog_bayer[by & 3][bx & 3] + 0.5) / 16.0 - 0.5;
	int level = (int)floor(norm * FOG_LEVELS + dither + 0.5);

	if (level < 0)
		level = 0;
	if (level > FOG_LEVELS)
		level = FOG_LEVELS;
	return level * 255 / FOG_LEVELS;
}

/* 迷雾 GPU 路径：在片元着色器中按 4×4 像素块计算圆并集、有序抖动与阶梯量化 */
#define FOG_MAX_CIRCLES 64
static Shader s_fog_shader = { 0 };
static int s_fog_shader_state = 0;
static int s_fog_res_loc = -1;
static int s_fog_scale_loc = -1;
static int s_fog_count_loc = -1;
static int s_fog_circles_loc = -1;
static int s_fog_color_loc = -1;

static const char *FOG_SHADER_VS =
	"#version 330\n"
	"in vec3 vertexPosition;\n"
	"in vec2 vertexTexCoord;\n"
	"in vec4 vertexColor;\n"
	"uniform mat4 mvp;\n"
	"out vec2 fragTexCoord;\n"
	"out vec4 fragColor;\n"
	"void main() {\n"
	"    fragTexCoord = vertexTexCoord;\n"
	"    fragColor = vertexColor;\n"
	"    gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
	"}\n";

static const char *FOG_SHADER_FS =
	"#version 330\n"
	"in vec2 fragTexCoord;\n"
	"in vec4 fragColor;\n"
	"uniform vec2 resolution;\n"
	"uniform float viewScale;\n"
	"uniform int circleCount;\n"
	"uniform vec4 circles[64];\n"
	"uniform vec3 fogColor;\n"
	"out vec4 finalColor;\n"
	"const float bayer[16] = float[16](\n"
	"    0.0, 8.0, 2.0, 10.0,\n"
	"    12.0, 4.0, 14.0, 6.0,\n"
	"    3.0, 11.0, 1.0, 9.0,\n"
	"    15.0, 7.0, 13.0, 5.0);\n"
	"void main() {\n"
	"    vec2 logical = vec2(gl_FragCoord.x, resolution.y - gl_FragCoord.y) / viewScale;\n"
	"    vec2 block = floor(logical / 4.0);\n"
	"    vec2 center = block * 4.0 + 2.0;\n"
	"    float vis = 0.0;\n"
	"    for (int i = 0; i < 64; i++) {\n"
	"        if (i >= circleCount) break;\n"
	"        vec4 c = circles[i];\n"
	"        float d = distance(center, c.xy);\n"
	"        if (d < c.z + c.w) {\n"
	"            float v;\n"
	"            if (d <= c.z) {\n"
	"                v = 1.0;\n"
	"            } else {\n"
	"                float t = (d - c.z) / c.w;\n"
	"                float eased = t * t * (3.0 - 2.0 * t);\n"
	"                v = 1.0 - eased;\n"
	"            }\n"
	"            if (v > vis) vis = v;\n"
	"        }\n"
	"    }\n"
	"    vis = floor(vis * 255.0 + 0.5) / 255.0;\n"
	"    int bi = int(mod(block.y, 4.0)) * 4 + int(mod(block.x, 4.0));\n"
	"    float dither = ((bayer[bi] + 0.5) / 16.0) - 0.5;\n"
	"    float level = floor(vis * 2.0 + dither + 0.5);\n"
	"    if (level < 0.0) level = 0.0;\n"
	"    if (level > 2.0) level = 2.0;\n"
	"    float qv = floor(level * 255.0 / 2.0);\n"
	"    finalColor = vec4(fogColor, (255.0 - qv) / 255.0);\n"
	"}\n";

static int gfx_ensure_fog_shader(void)
{
	if (s_fog_shader_state == 1)
		return 1;
	if (s_fog_shader_state == -1)
		return 0;
	s_fog_shader = LoadShaderFromMemory(FOG_SHADER_VS, FOG_SHADER_FS);
	if (!IsShaderValid(s_fog_shader)) {
		s_fog_shader_state = -1;
		return 0;
	}
	s_fog_res_loc = GetShaderLocation(s_fog_shader, "resolution");
	s_fog_scale_loc = GetShaderLocation(s_fog_shader, "viewScale");
	s_fog_count_loc = GetShaderLocation(s_fog_shader, "circleCount");
	s_fog_circles_loc = GetShaderLocation(s_fog_shader, "circles");
	s_fog_color_loc = GetShaderLocation(s_fog_shader, "fogColor");
	s_fog_shader_state = 1;
	return 1;
}

static void fog_push_circle(Vector4 *circles, int *count, double cx, double cy,
	double radius, double feather)
{
	int n = *count;

	if (n >= FOG_MAX_CIRCLES)
		return;
	/* 只提交与逻辑视口相交的圆，避免远处雾灯占用 uniform 数组 */
	if (cx + radius + feather < 0.0 || cx - radius - feather > (double)WIN_W ||
		cy + radius + feather < 0.0 || cy - radius - feather > (double)WIN_H)
		return;
	circles[n].x = (float)cx;
	circles[n].y = (float)cy;
	circles[n].z = (float)radius;
	circles[n].w = (float)feather;
	*count = n + 1;
}

static void apply_fog_mask_gpu(const GameState *state)
{
	unsigned long now = anim_time_now(state);
	double clear_radius = -1.0;
	double pwx, pwy;
	Vector4 circles[FOG_MAX_CIRCLES];
	int count = 0;
	int r, c;
	Vector2 res = { (float)s_view_w, (float)s_view_h };
	float scale_val = s_render_scale;
	float fog_col[3];

	memset(circles, 0, sizeof(circles));
	if (state->fog_clear_phase != FOG_CLEAR_NONE)
		clear_radius = fog_clear_radius_at(state, now);
	if (clear_radius >= FOG_CLEAR_MAX_RADIUS)
		return;

	player_render_center(state, now, &pwx, &pwy);
	{
		Vector2 ps = world_to_screen_point(pwx, pwy);

		pwx = (double)((int)(ps.x + 0.5));
		pwy = (double)((int)(ps.y + 0.5));
	}
	fog_push_circle(circles, &count, pwx, pwy, (double)FOG_VIEW_RADIUS, FOG_EDGE_FEATHER);
	for (r = 0; r < state->map.rows; r++)
		for (c = 0; c < state->map.cols; c++) {
			if (state->map.tiles[r][c] == TILE_LAMP) {
				Vector2 lp = world_to_screen_point(
					(double)(c * CELL_SIZE + CELL_SIZE / 2),
					(double)(r * CELL_SIZE + CELL_SIZE / 2));

				fog_push_circle(circles, &count,
					(double)((int)(lp.x + 0.5)), (double)((int)(lp.y + 0.5)),
					(double)FOG_LAMP_RADIUS, FOG_LAMP_FEATHER);
			}
		}
	if (clear_radius > 0.0)
		fog_push_circle(circles, &count, pwx, pwy, clear_radius, FOG_EDGE_FEATHER);

	fog_col[0] = (float)COL_FOG.r / 255.0f;
	fog_col[1] = (float)COL_FOG.g / 255.0f;
	fog_col[2] = (float)COL_FOG.b / 255.0f;
	SetShaderValue(s_fog_shader, s_fog_res_loc, &res, SHADER_UNIFORM_VEC2);
	SetShaderValue(s_fog_shader, s_fog_scale_loc, &scale_val, SHADER_UNIFORM_FLOAT);
	SetShaderValue(s_fog_shader, s_fog_count_loc, &count, SHADER_UNIFORM_INT);
	SetShaderValueV(s_fog_shader, s_fog_circles_loc, circles,
		SHADER_UNIFORM_VEC4, FOG_MAX_CIRCLES);
	SetShaderValue(s_fog_shader, s_fog_color_loc, fog_col, SHADER_UNIFORM_VEC3);
	BeginShaderMode(s_fog_shader);
	DrawRectangle(0, 0, WIN_W, WIN_H, WHITE);
	EndShaderMode();
}

static void apply_fog_mask_cpu(const GameState *state)
{
	unsigned long now = anim_time_now(state);
	int fr = (int)COL_FOG.r;
	int fg = (int)COL_FOG.g;
	int fb = (int)COL_FOG.b;
	double clear_radius = -1.0;
	double pwx, pwy;
	int pcx, pcy;
	int r, c, bx, by;

	/* 临时清雾：按当前阶段（扩散 / 全清保持 / 收缩）计算清雾圆半径 */
	if (state->fog_clear_phase != FOG_CLEAR_NONE)
		clear_radius = fog_clear_radius_at(state, now);

	/* 全清阶段或扩散完成：直接保持原画面 */
	if (clear_radius >= FOG_CLEAR_MAX_RADIUS)
		return;

	memset(s_fog_vis, 0, sizeof(s_fog_vis));
	/* 视野圆跟随玩家的插值屏幕位置，移动中不会与角色错位 */
	player_render_center(state, now, &pwx, &pwy);
	{
		Vector2 ps = world_to_screen_point(pwx, pwy);

		pcx = (int)(ps.x + 0.5);
		pcy = (int)(ps.y + 0.5);
	}
	fog_add_circle_blocks(pcx, pcy, (double)FOG_VIEW_RADIUS, FOG_EDGE_FEATHER);
	for (r = 0; r < state->map.rows; r++)
		for (c = 0; c < state->map.cols; c++) {
			if (state->map.tiles[r][c] == TILE_LAMP) {
				Vector2 lp = world_to_screen_point(
					(double)(c * CELL_SIZE + CELL_SIZE / 2),
					(double)(r * CELL_SIZE + CELL_SIZE / 2));
				int cx = (int)(lp.x + 0.5);
				int cy = (int)(lp.y + 0.5);

				fog_add_circle_blocks(cx, cy, (double)FOG_LAMP_RADIUS, FOG_LAMP_FEATHER);
			}
		}
	if (clear_radius > 0.0)
		fog_add_circle_blocks(pcx, pcy, clear_radius, FOG_EDGE_FEATHER);

	/* 每块 4×4 像素生成一个纹理像素，点采样放大后形成像素块状迷雾边界 */
	for (by = 0; by < FOG_BH; by++)
		for (bx = 0; bx < FOG_BW; bx++) {
			int qv = fog_quantize_block(bx, by, s_fog_vis[by * FOG_BW + bx]);
			int idx = (by * FOG_BW + bx) * 4;

			s_fog_rgba[idx + 0] = (unsigned char)fr;
			s_fog_rgba[idx + 1] = (unsigned char)fg;
			s_fog_rgba[idx + 2] = (unsigned char)fb;
			s_fog_rgba[idx + 3] = (unsigned char)(255 - qv);
		}
	if (s_fog_tex.id == 0) {
		Image img;

		img.data = s_fog_rgba;
		img.width = FOG_BW;
		img.height = FOG_BH;
		img.mipmaps = 1;
		img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
		s_fog_tex = LoadTextureFromImage(img);
		SetTextureFilter(s_fog_tex, TEXTURE_FILTER_POINT);
	} else {
		UpdateTexture(s_fog_tex, s_fog_rgba);
	}
	if (s_fog_tex.id != 0)
		DrawTexturePro(s_fog_tex,
			(Rectangle){ 0.0f, 0.0f, (float)FOG_BW, (float)FOG_BH },
			(Rectangle){ 0.0f, 0.0f, (float)WIN_W, (float)WIN_H },
			(Vector2){ 0.0f, 0.0f }, 0.0f, WHITE);
}

static void apply_fog_mask(const GameState *state)
{
	if (gfx_ensure_fog_shader())
		apply_fog_mask_gpu(state);
	else
		apply_fog_mask_cpu(state);
}

/* ===== 像素风菜单 UI：4px 网格的切角、硬阴影、双层描边与苔藓点缀 ===== */
#define COL_UI_SHADOW     COL_RGB(8, 10, 14)
#define COL_UI_HI         COL_RGB(74, 88, 110)
#define COL_UI_SEL_BG     COL_RGB(28, 72, 102)
#define COL_UI_SEL_HI     COL_RGB(132, 220, 255)
#define COL_UI_DIS_BG     COL_RGB(26, 30, 38)
#define COL_UI_DIS_BORDER COL_RGB(48, 54, 66)
#define COL_UI_DIS_HI     COL_RGB(42, 48, 60)

/* 像素切角矩形：四角按 4px 网格切出两级台阶 */
static void px_shape(int x, int y, int w, int h, Color col)
{
	if (w < 16 || h < 16)
		return;
	gfx_box_fill(x + 8, y, x + w - 9, y + h - 1, col);
	gfx_box_fill(x + 4, y + 4, x + w - 5, y + h - 5, col);
	gfx_box_fill(x, y + 8, x + w - 1, y + h - 9, col);
}

/* 像素苔藓簇：在给定矩形内按确定性散落若干 4px 苔藓块 */
static void px_moss_cluster(int x0, int y0, int w, int h, int count, unsigned int seed)
{
	Color st_fill = { 0, 0, 0, 255 };

	int cols = w / TILE_PX;
	int rows = h / TILE_PX;
	int i;

	if (cols <= 0 || rows <= 0)
		return;
	for (i = 0; i < count; i++) {
		unsigned int hs = tile_hash(i, (int)seed, seed * 7 + 13);
		int cx = (int)(hs % (unsigned int)cols);
		int cy = (int)((hs >> 8) % (unsigned int)rows);
		unsigned int hc = tile_hash(cx, cy, seed + 91);
		Color col;

		if (hc % 5 == 0)
			col = COL_MOSS_LIGHT;
		else if (hc % 2 == 0)
			col = COL_MOSS_MID;
		else
			col = COL_MOSS_DARK;
		st_fill = col;
		gfx_box_fill(x0 + cx * TILE_PX, y0 + cy * TILE_PX,
			x0 + cx * TILE_PX + TILE_PX - 1, y0 + cy * TILE_PX + TILE_PX - 1, st_fill);
	}
}

/* 四角像素括号，用于选中态强调 */
static void px_corner_brackets(int x, int y, int w, int h, int inset, Color col)
{
	Color st_fill = { 0, 0, 0, 255 };

	int l = x + inset;
	int r = x + w - inset - 1;
	int t = y + inset;
	int b = y + h - inset - 1;

	st_fill = col;
	gfx_box_fill(l, t, l + 11, t + 3, st_fill);
	gfx_box_fill(l, t, l + 3, t + 11, st_fill);
	gfx_box_fill(r - 11, t, r, t + 3, st_fill);
	gfx_box_fill(r - 3, t, r, t + 11, st_fill);
	gfx_box_fill(l, b - 3, l + 11, b, st_fill);
	gfx_box_fill(l, b - 11, l + 3, b, st_fill);
	gfx_box_fill(r - 11, b - 3, r, b, st_fill);
	gfx_box_fill(r - 3, b - 11, r, b, st_fill);
}

/* 像素面板：硬阴影、双层描边、顶部阶梯强调条与角落苔藓 */
static void px_panel(int x, int y, int w, int h, Color bg, Color border,
	Color accent, Color hi, int moss)
{
	Color st_fill = { 0, 0, 0, 255 };

	px_shape(x + 6, y + 6, w, h, COL_UI_SHADOW);
	px_shape(x, y, w, h, border);
	px_shape(x + 4, y + 4, w - 8, h - 8, bg);

	/* 内层上沿与左沿高光，模拟受光石面 */
	st_fill = hi;
	gfx_box_fill(x + 8, y + 4, x + w - 9, y + 7, st_fill);
	gfx_box_fill(x + 4, y + 8, x + 7, y + h - 9, st_fill);

	/* 顶部强调条：两端各缩进一级，与切角呼应 */
	st_fill = accent;
	gfx_box_fill(x + 12, y, x + w - 13, y + 3, st_fill);
	gfx_box_fill(x + 8, y + 4, x + 11, y + 7, st_fill);
	gfx_box_fill(x + w - 12, y + 4, x + w - 9, y + 7, st_fill);

	if (moss) {
		px_moss_cluster(x + 8, y + h - 24, 64, 16, 5,
			(unsigned int)(x * 31 + y * 17 + 3));
		px_moss_cluster(x + w - 72, y + 8, 64, 16, 4,
			(unsigned int)(x * 13 + y * 29 + 7));
	}
}

/* 像素箭头：指向左/右的阶梯尖角，用于选中按钮两侧 */
static void px_chevron(int x, int cy, int dir, Color col)
{
	Color st_fill = { 0, 0, 0, 255 };

	int i;

	st_fill = col;
	for (i = 0; i < 3; i++) {
		int bx = (dir < 0) ? x + i * 4 : x + (2 - i) * 4;
		int hgt = 4 + i * 8;

		gfx_box_fill(bx, cy - hgt / 2, bx + 3, cy + hgt / 2 - 1, st_fill);
	}
}

static void draw_button(int x, int y, int w, int h, const char *label, int selected, int enabled)
{
	Color st_fill = { 0, 0, 0, 255 };
	Color st_tcolor = { 255, 255, 255, 255 };

	Color bg, border, hi, bar, fg;

	if (!enabled) {
		bg = COL_UI_DIS_BG;
		border = COL_UI_DIS_BORDER;
		hi = COL_UI_DIS_HI;
		bar = COL_RGB(56, 64, 78);
		fg = COL_RGB(86, 94, 110);
	} else if (selected) {
		bg = COL_UI_SEL_BG;
		border = COL_ACCENT;
		hi = COL_UI_SEL_HI;
		bar = COL_RGB(150, 232, 255);
		fg = COL_RGB(244, 252, 255);
	} else {
		bg = COL_RGB(38, 44, 58);
		border = COL_RGB(70, 84, 108);
		hi = COL_UI_HI;
		bar = COL_RGB(92, 108, 134);
		fg = COL_RGB(186, 194, 210);
	}

	if (enabled)
		px_shape(x + 6, y + 6, w, h, COL_UI_SHADOW);
	else
		px_shape(x + 4, y + 4, w, h, COL_RGB(12, 14, 18));

	px_shape(x, y, w, h, border);
	px_shape(x + 4, y + 4, w - 8, h - 8, bg);

	st_fill = hi;
	gfx_box_fill(x + 8, y + 4, x + w - 9, y + 7, st_fill);
	gfx_box_fill(x + 4, y + 8, x + 7, y + h - 9, st_fill);

	st_fill = bar;
	gfx_box_fill(x + 12, y, x + w - 13, y + 3, st_fill);
	gfx_box_fill(x + 8, y + 4, x + 11, y + 7, st_fill);
	gfx_box_fill(x + w - 12, y + 4, x + w - 9, y + 7, st_fill);

	ui_font(24, FW_BOLD);
	{
		int tx = x + (w - gfx_text_width(label)) / 2;
		int ty = y + (h - gfx_text_height(label)) / 2;

		if (enabled) {
			st_tcolor = COL_RGB(8, 12, 18);
			gfx_text_out(tx + 2, ty + 2, label, st_tcolor);
		}
		st_tcolor = fg;
		gfx_text_out(tx, ty, label, st_tcolor);
	}

	if (enabled && selected) {
		int cy = y + h / 2;

		px_chevron(x + 16, cy, -1, COL_RGB(190, 240, 255));
		px_chevron(x + w - 28, cy, 1, COL_RGB(190, 240, 255));
	}
}

/* 像素星形图标：9×9 位图按 cell 像素放大，点亮为金色、未点亮为暗灰蓝 */
static void draw_star_icon(int cx, int cy, int cell, int filled)
{
	static const char *const star[9] = {
		"....H....",
		"...HHH...",
		"...XXX...",
		"HHXXXXXXX",
		".XXXXXXX.",
		"..XXXXX..",
		"..XXXXX..",
		".XXX.XXX.",
		".XX...XX."
	};
	int ox = cx - 9 * cell / 2;
	int oy = cy - 9 * cell / 2;
	int r, c;

	for (r = 0; r < 9; r++)
		for (c = 0; c < 9; c++) {
			char ch = star[r][c];
			Color col;

			if (ch == '.')
				continue;
			if (filled)
				col = (ch == 'H') ? COL_COIN_HI : COL_COIN;
			else
				col = (ch == 'H') ? COL_RGB(78, 88, 106) : COL_RGB(54, 62, 78);
			gfx_box_fill(ox + c * cell, oy + r * cell,
				ox + c * cell + cell - 1, oy + r * cell + cell - 1, col);
		}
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

/* ===== 开屏像素遗迹插画：320×180 逻辑像素（4px 一格），启动时生成一次并缓存 ===== */
#define SPLASH_LW          (WIN_W / TILE_PX)
#define SPLASH_LH          (WIN_H / TILE_PX)
#define SPLASH_ARCH_CX     (SPLASH_LW / 2)
#define SPLASH_ARCH_SPRING 70
#define SPLASH_ARCH_OUT_RX 96
#define SPLASH_ARCH_OUT_RY 60
#define SPLASH_ARCH_IN_RX  80
#define SPLASH_ARCH_IN_RY  44
#define SPLASH_FLOOR_Y     110
#define SPLASH_GLOW_MAX    96

/* 开屏场景装饰的逻辑坐标（金币、传送门、吸铁石），静态背景与动态层共用 */
#define SPLASH_COIN_LX     46
#define SPLASH_COIN_LY     84
#define SPLASH_PORTAL_LX   274
#define SPLASH_PORTAL_LY   84
#define SPLASH_MAGNET_LX   274
#define SPLASH_MAGNET_LY   134

static Texture2D s_splash_bg = { 0 };
static int s_splash_bg_ready = 0;
static int s_splash_glow_n = 0;
static int s_splash_glow_x[SPLASH_GLOW_MAX];
static int s_splash_glow_y[SPLASH_GLOW_MAX];

/* 在背景工作图像内按逻辑像素（4x4）填充矩形 */
static void bg_px(int lx, int ly, int lw, int lh, Color col)
{
	Color st_fill = { 0, 0, 0, 255 };

	if (lw <= 0 || lh <= 0)
		return;
	st_fill = col;
	gfx_box_fill(lx * TILE_PX, ly * TILE_PX,
		(lx + lw) * TILE_PX - 1, (ly + lh) * TILE_PX - 1, st_fill);
}

static void bg_glow_add(int lx, int ly)
{
	if (s_splash_glow_n >= SPLASH_GLOW_MAX)
		return;
	if (lx < 0 || ly < 0 || lx >= SPLASH_LW || ly >= SPLASH_LH)
		return;
	s_splash_glow_x[s_splash_glow_n] = lx;
	s_splash_glow_y[s_splash_glow_n] = ly;
	s_splash_glow_n++;
}

static int bg_abs(int v)
{
	return v < 0 ? -v : v;
}

/* 遗迹拱门外轮廓：上段为半椭圆拱券，下段为两根立柱 */
static int arch_outer_in(int x, int y)
{
	if (y < SPLASH_ARCH_SPRING) {
		double dx = (double)(x - SPLASH_ARCH_CX) / SPLASH_ARCH_OUT_RX;
		double dy = (double)(y - SPLASH_ARCH_SPRING) / SPLASH_ARCH_OUT_RY;

		return dx * dx + dy * dy <= 1.0;
	}
	if (y >= SPLASH_FLOOR_Y)
		return 0;
	return bg_abs(x - SPLASH_ARCH_CX) <= SPLASH_ARCH_OUT_RX;
}

/* 拱门内侧开口 */
static int arch_inner_in(int x, int y)
{
	if (y < SPLASH_ARCH_SPRING) {
		double dx = (double)(x - SPLASH_ARCH_CX) / SPLASH_ARCH_IN_RX;
		double dy = (double)(y - SPLASH_ARCH_SPRING) / SPLASH_ARCH_IN_RY;

		return dx * dx + dy * dy <= 1.0;
	}
	if (y >= SPLASH_FLOOR_Y)
		return 0;
	return bg_abs(x - SPLASH_ARCH_CX) <= SPLASH_ARCH_IN_RX;
}

/* 背景石砖墙：深色错缝砖块，四周与顶部渐暗形成暗角 */
static void splash_build_wall(void)
{
	int row, bx, ly;
	int brick_h = 8;
	int brick_w = 18;

	bg_px(0, 0, SPLASH_LW, SPLASH_FLOOR_Y, COL_RGB(14, 19, 25));
	for (row = 0; row * brick_h < SPLASH_FLOOR_Y; row++) {
		int y0 = row * brick_h;
		int bh = brick_h;
		int off = (row % 2) ? brick_w / 2 : 0;

		if (y0 + bh > SPLASH_FLOOR_Y)
			bh = SPLASH_FLOOR_Y - y0;
		for (bx = -off; bx < SPLASH_LW; bx += brick_w) {
			int x0 = bx + 1;
			int bw = brick_w - 1;
			unsigned int h = tile_hash(bx / brick_w, row, 313);
			double edge = fabs((double)(x0 + bw / 2) - (double)SPLASH_ARCH_CX) /
				(double)SPLASH_ARCH_CX;
			double dark = 0.24 + 0.44 * edge + 0.20 * (1.0 - (double)y0 / SPLASH_FLOOR_Y);
			Color base = mix_color(COL_WALL_TOP, COL_WALL_TOP_LO,
				0.35 + 0.12 * (double)(h % 4));
			Color col;

			if (dark > 0.85)
				dark = 0.85;
			col = mix_color(base, COL_RGB(12, 17, 23), dark);
			bg_px(x0, y0 + 1, bw, bh - 1, col);
			bg_px(x0, y0 + 1, bw, 1, mix_color(col, COL_WALL_TOP_HI, 0.28));
			bg_px(x0, y0 + 1, 1, bh - 1, mix_color(col, COL_WALL_TOP_HI, 0.16));
			bg_px(x0, y0 + bh - 1, bw, 1, mix_color(col, COL_RGB(10, 14, 19), 0.55));
		}
	}

	/* 墙脚基座带：一条受光棱线与下方暗影，衔接石砖地面 */
	for (ly = SPLASH_FLOOR_Y - 8; ly < SPLASH_FLOOR_Y; ly++) {
		Color base = (ly == SPLASH_FLOOR_Y - 8) ?
			COL_RGB(56, 68, 74) : COL_RGB(40, 50, 58);

		bg_px(0, ly, SPLASH_LW, 1, base);
	}
	bg_px(0, SPLASH_FLOOR_Y - 7, SPLASH_LW, 1, COL_RGB(26, 33, 40));
	bg_px(0, SPLASH_FLOOR_Y - 1, SPLASH_LW, 1, COL_RGB(16, 21, 27));
}

/* 遗迹拱门：深色石室背景、楔形券石拱券、石柱、拱心石符文、苔藓与垂挂藤蔓 */
static void splash_build_arch(void)
{
	int x, y, i;

	/* 拱门内部：深色石室，竖向微亮与极淡砖缝，保证标题对比度 */
	for (y = 0; y < SPLASH_FLOOR_Y; y++)
		for (x = 0; x < SPLASH_LW; x++) {
			double t;
			Color deep;

			if (!arch_inner_in(x, y))
				continue;
			t = (double)(y - 20) / (double)(SPLASH_FLOOR_Y - 20);
			if (t < 0.0)
				t = 0.0;
			if (t > 1.0)
				t = 1.0;
			deep = mix_color(COL_RGB(10, 14, 22), COL_RGB(20, 28, 38), t);
			if (y % 8 == 0 || (x + (y / 8) * 7) % 18 == 0)
				deep = mix_color(deep, COL_RGB(6, 9, 14), 0.5);
			bg_px(x, y, 1, 1, deep);
		}

	/* 拱券与立柱：券石按角度分段，明暗、砖缝与受光棱线体现体积 */
	for (y = 8; y < SPLASH_FLOOR_Y; y++)
		for (x = SPLASH_ARCH_CX - SPLASH_ARCH_OUT_RX - 2;
			x <= SPLASH_ARCH_CX + SPLASH_ARCH_OUT_RX + 2; x++) {
			Color col;
			unsigned int h;

			if (!arch_outer_in(x, y) || arch_inner_in(x, y))
				continue;
			if (y < SPLASH_ARCH_SPRING) {
				double dx = (double)(x - SPLASH_ARCH_CX) / SPLASH_ARCH_OUT_RX;
				double dy = (double)(SPLASH_ARCH_SPRING - y) / SPLASH_ARCH_OUT_RY;
				double eo = dx * dx + dy * dy;
				double idx = (double)(x - SPLASH_ARCH_CX) / SPLASH_ARCH_IN_RX;
				double idy = (double)(SPLASH_ARCH_SPRING - y) / SPLASH_ARCH_IN_RY;
				double ei = idx * idx + idy * idy;
				double t = (ei - 1.0) / (ei - eo);
				double ang = atan2(dy, dx);
				double segf = ang / (COIN_PI / 12.0);
				int seg = (int)segf;
				double frac = segf - seg;

				h = tile_hash(seg, 3, 419);
				col = mix_color(COL_WALL_TOP,
					(h % 3 == 0) ? COL_WALL_TOP_LO : COL_WALL_TOP_HI,
					0.18 + 0.16 * (double)(h % 4));
				col = mix_color(col, COL_RGB(16, 22, 28), 0.18 + 0.22 * (1.0 - t));
				if (t < 0.16)
					col = mix_color(col, COL_WALL_TOP_HI, 0.55);
				if (t > 0.86)
					col = mix_color(col, COL_RGB(10, 14, 18), 0.45);
				if (frac < 0.14 || frac > 0.86)
					col = mix_color(col, COL_WALL_MORTAR, 0.75);
			} else {
				int course = (y - SPLASH_ARCH_SPRING) / 10;
				int cy = SPLASH_ARCH_SPRING + course * 10;
				int seam_y = (y == cy);
				int left_side = x < SPLASH_ARCH_CX;
				int inner_edge = left_side ?
					(x == SPLASH_ARCH_CX - SPLASH_ARCH_IN_RX) :
					(x == SPLASH_ARCH_CX + SPLASH_ARCH_IN_RX);
				int outer_edge = left_side ?
					(x == SPLASH_ARCH_CX - SPLASH_ARCH_OUT_RX) :
					(x == SPLASH_ARCH_CX + SPLASH_ARCH_OUT_RX);

				h = tile_hash(course, left_side, 431);
				col = mix_color(COL_WALL_TOP,
					(h % 2) ? COL_WALL_TOP_LO : COL_WALL_TOP_HI,
					0.15 + 0.14 * (double)(h % 3));
				if (y < SPLASH_ARCH_SPRING + 4)
					col = mix_color(col, COL_WALL_TOP_HI, 0.35);
				if (y >= SPLASH_FLOOR_Y - 6)
					col = mix_color(col, COL_WALL_TOP_LO, 0.35);
				if (seam_y)
					col = mix_color(col, COL_WALL_MORTAR, 0.75);
				if (inner_edge)
					col = mix_color(col, COL_WALL_TOP_HI, 0.45);
				if (outer_edge)
					col = mix_color(col, COL_WALL_EDGE, 0.65);
			}
			bg_px(x, y, 1, 1, col);
		}

	/* 外沿暗色描边，使拱门轮廓从砖墙中跳出 */
	for (y = 6; y < SPLASH_FLOOR_Y; y++)
		for (x = SPLASH_ARCH_CX - SPLASH_ARCH_OUT_RX - 2;
			x <= SPLASH_ARCH_CX + SPLASH_ARCH_OUT_RX + 2; x++) {
			if (!arch_outer_in(x, y))
				continue;
			if (!arch_outer_in(x - 1, y) || !arch_outer_in(x + 1, y) ||
				!arch_outer_in(x, y - 1) || !arch_outer_in(x, y + 1))
				bg_px(x, y, 1, 1, COL_WALL_EDGE);
		}

	/* 内侧开口边缘的环境暗影，让洞口更有纵深 */
	for (y = 6; y < SPLASH_FLOOR_Y; y++)
		for (x = SPLASH_ARCH_CX - SPLASH_ARCH_IN_RX - 1;
			x <= SPLASH_ARCH_CX + SPLASH_ARCH_IN_RX + 1; x++) {
			if (!arch_inner_in(x, y))
				continue;
			if (!arch_inner_in(x - 1, y) || !arch_inner_in(x + 1, y) ||
				!arch_inner_in(x, y - 1))
				bg_px(x, y, 1, 1, COL_RGB(20, 27, 36));
		}

	/* 拱顶拱心石：上宽下窄的梯形楔石，嵌一枚发光苔藓菱形符文 */
	{
		int ky;
		int ky0 = 6;
		int ky1 = 27;

		for (ky = ky0; ky <= ky1; ky++) {
			double t = (double)(ky - ky0) / (double)(ky1 - ky0);
			int half = 10 - (int)(t * 4.0 + 0.5);
			int xl = SPLASH_ARCH_CX - half;
			int xr = SPLASH_ARCH_CX + half;
			Color col = mix_color(COL_WALL_TOP, COL_WALL_TOP_HI, 0.34);

			bg_px(xl - 1, ky, xr - xl + 3, 1, COL_WALL_EDGE);
			col = mix_color(col, COL_RGB(14, 19, 24), 0.08 + 0.32 * t);
			if (ky == ky0)
				col = COL_WALL_TOP_HI;
			bg_px(xl, ky, xr - xl + 1, 1, col);
			bg_px(xl, ky, 1, 1, mix_color(col, COL_WALL_TOP_HI, 0.55));
			bg_px(xr, ky, 1, 1, mix_color(col, COL_WALL_TOP_LO, 0.60));
		}
		/* 菱形符文与中心微光点 */
		bg_px(SPLASH_ARCH_CX, 13, 1, 1, COL_MOSS_LIGHT);
		bg_px(SPLASH_ARCH_CX - 1, 14, 3, 1, COL_MOSS_MID);
		bg_px(SPLASH_ARCH_CX - 2, 15, 5, 1, COL_MOSS_DARK);
		bg_px(SPLASH_ARCH_CX - 1, 16, 3, 1, COL_MOSS_MID);
		bg_px(SPLASH_ARCH_CX, 17, 1, 1, COL_MOSS_LIGHT);
		bg_px(SPLASH_ARCH_CX, 15, 1, 1, COL_MOSS_GLOW);
		bg_glow_add(SPLASH_ARCH_CX, 13);
		bg_glow_add(SPLASH_ARCH_CX, 15);
		bg_glow_add(SPLASH_ARCH_CX, 17);
	}

	/* 拱券与立柱上的苔藓斑块 */
	for (i = 0; i < 18; i++) {
		unsigned int h = tile_hash(i, 5, 443);
		int mx = SPLASH_ARCH_CX - SPLASH_ARCH_OUT_RX + 6 + (int)(h % 172);
		int my;
		int rad = 2 + (int)((h >> 5) % 2);

		if (i % 3 == 0) {
			my = SPLASH_ARCH_SPRING + 12 + (int)((h >> 9) % 32);
			if (mx > SPLASH_ARCH_CX - SPLASH_ARCH_IN_RX + 4 &&
				mx < SPLASH_ARCH_CX + SPLASH_ARCH_IN_RX - 4)
				mx = (mx < SPLASH_ARCH_CX) ?
					SPLASH_ARCH_CX - SPLASH_ARCH_OUT_RX + 4 + (int)(h % 10) :
					SPLASH_ARCH_CX + SPLASH_ARCH_IN_RX + 3 + (int)(h % 10);
		} else {
			double dx = (double)(mx - SPLASH_ARCH_CX) / SPLASH_ARCH_OUT_RX;
			double yoff = sqrt(1.0 - dx * dx) * SPLASH_ARCH_OUT_RY;

			my = SPLASH_ARCH_SPRING - (int)yoff + (int)((h >> 9) % 8) - 2;
		}
		if (arch_outer_in(mx, my) && !arch_inner_in(mx, my))
			tile_moss_blob(mx, my, rad, 457 + (unsigned int)i * 13,
				0, 0, SPLASH_LW, SPLASH_LH);
		if (i % 4 == 0)
			bg_glow_add(mx, my);
	}

	/* 两侧墙顶垂挂藤蔓，避开中央拱门区域 */
	for (i = 0; i < 9; i++) {
		unsigned int h = tile_hash(i, 11, 467);
		int vx = 10 + (int)(h % 280);
		int len = 8 + (int)((h >> 8) % 26);
		int j;

		if (vx > SPLASH_ARCH_CX - SPLASH_ARCH_OUT_RX + 6 &&
			vx < SPLASH_ARCH_CX + SPLASH_ARCH_OUT_RX - 6)
			continue;
		for (j = 0; j < len; j++) {
			int xx = vx + (int)(sin((double)j * 0.45 + (double)i) * 2.0);

			bg_px(xx, j, 1, 1, j < 3 ? COL_MOSS_MID : COL_MOSS_DARK);
			if (j > 4 && ((h >> (j & 15)) & 1))
				bg_px(xx + 1, j, 1, 1, COL_MOSS_DARK);
		}
		bg_px(vx + (int)(sin((double)len * 0.45 + (double)i) * 2.0),
			len, 2, 1, COL_MOSS_MID);
		bg_px(vx, len, 1, 1, COL_MOSS_LIGHT);
	}
}

/* 石砖地面：错缝石板、倒角接缝、裂纹与靠墙浓密苔藓，四周与底部渐暗衬托按钮 */
static void splash_build_floor(void)
{
	int y = SPLASH_FLOOR_Y;
	int row = 0;
	int row_h[6] = { 10, 11, 12, 12, 13, 12 };

	while (y < SPLASH_LH && row < 6) {
		int rh = row_h[row];
		int off = (row % 2) ? 13 : 0;
		int bx = -off;

		if (y + rh > SPLASH_LH)
			rh = SPLASH_LH - y;
		while (bx < SPLASH_LW) {
			unsigned int h = tile_hash(bx / 8, row, 487);
			int w = 20 + (int)(h % 9);
			int x0 = bx + 1;
			int sw = w - 1;
			double edge = fabs((double)(bx + w / 2) - (double)SPLASH_ARCH_CX) /
				(double)SPLASH_ARCH_CX;
			double depth = (double)(y - SPLASH_FLOOR_Y) /
				(double)(SPLASH_LH - SPLASH_FLOOR_Y);
			double dark = 0.10 + 0.40 * edge + 0.26 * depth;
			Color base = mix_color(COL_FLOOR_A, COL_FLOOR_B,
				0.15 + 0.14 * (double)(h % 5));
			Color col;

			if (dark > 0.78)
				dark = 0.78;
			col = mix_color(base, COL_RGB(12, 16, 20), dark);
			bg_px(x0, y, sw, rh, col);
			bg_px(x0, y, sw, 1, mix_color(col, COL_STONE_HI, 0.34));
			bg_px(x0, y, 1, rh, mix_color(col, COL_STONE_HI, 0.22));
			bg_px(x0, y + rh - 1, sw, 1, mix_color(col, COL_STONE_SEAM, 0.70));
			bg_px(x0 + sw - 1, y, 1, rh, mix_color(col, COL_STONE_SEAM, 0.60));

			if (h % 4 == 0 && sw > 16) {
				tile_crack(x0 + 4 + (int)((h >> 4) % 10), y + 2,
					3 + (int)((h >> 8) % 3), 491 + (unsigned int)row * 17,
					x0 + 1, y + 1, x0 + sw - 1, y + rh - 1);
			}
			if ((y < SPLASH_FLOOR_Y + 18 || edge > 0.55) && h % 2 == 0) {
				int mx = x0 + 3 + (int)((h >> 6) % (sw > 10 ? sw - 6 : 4));
				int my = y + 2 + (int)((h >> 12) % (rh > 6 ? rh - 4 : 3));
				int mr = 2 + (int)((h >> 16) % 2);

				tile_moss_blob(mx, my, mr,
					503 + (unsigned int)row * 19 + (unsigned int)(h % 7) * 11,
					x0 + 1, y + 1, x0 + sw - 1, y + rh - 1);
				if (h % 6 == 0)
					bg_glow_add(mx, my);
			}
			bx += w;
		}
		y += rh;
		row++;
	}
}

/* 像素金币：外圈暗金、币面金色、左上方高光与像素美元符号 */
static void bg_draw_coin(int cx, int cy, int r)
{
	static const char *const glyph[7] = {
		"..XXX..",
		".XX.XX.",
		".XX....",
		"..XXX..",
		"...XX..",
		".XX.XX.",
		"..XXX.."
	};
	int x, y, gy2;

	for (y = -r; y <= r; y++)
		for (x = -r; x <= r; x++) {
			int d2 = x * x + y * y;
			int rr = (r - 1) * (r - 1);
			int ri = (r - 3) * (r - 3);
			Color col;

			if (d2 > r * r)
				continue;
			if (d2 > rr)
				col = COL_COIN_LO;
			else if (d2 > ri)
				col = (x + y < -r / 2) ? COL_COIN_HI : COL_COIN;
			else if (x + y < -r / 2)
				col = COL_COIN_HI;
			else if (x + y > r)
				col = COL_COIN_BACK;
			else
				col = COL_COIN;
			bg_px(cx + x, cy + y, 1, 1, col);
		}

	/* 竖线穿过 S 形像素符号 */
	for (y = -6; y <= 6; y++)
		bg_px(cx, cy + y, 1, 1, COL_COIN_TEXT);
	for (gy2 = 0; gy2 < 7; gy2++)
		for (x = 0; x < 7; x++)
			if (glyph[gy2][x] == 'X')
				bg_px(cx - 3 + x, cy - 4 + gy2, 1, 1, COL_COIN_TEXT);
}

/* 像素传送门：多层同心旋涡、环绕光点与左上高光弧 */
static void bg_draw_portal(int cx, int cy, int r)
{
	int x, y, k;

	for (y = -r; y <= r; y++)
		for (x = -r; x <= r; x++) {
			double d = sqrt((double)(x * x + y * y)) / (double)r;
			Color col;

			if (d > 1.0)
				continue;
			if (d > 0.88)
				col = COL_ITEM_PORTAL_DARK;
			else if (d > 0.72)
				col = COL_ITEM_PORTAL_MID;
			else if (d > 0.56)
				col = COL_ITEM_PORTAL;
			else if (d > 0.40)
				col = COL_ITEM_PORTAL_DARK;
			else if (d > 0.26)
				col = COL_ITEM_PORTAL_MID;
			else if (d > 0.14)
				col = COL_ITEM_PORTAL_LIGHT;
			else
				col = COL_RGB(236, 252, 255);
			bg_px(cx + x, cy + y, 1, 1, col);
		}
	for (k = 0; k < 4; k++) {
		double ang = COIN_PI / 4.0 + k * COIN_PI / 2.0;
		int dx = (int)(cos(ang) * (double)r * 0.66);
		int dy = (int)(sin(ang) * (double)r * 0.66);

		bg_px(cx + dx, cy + dy, 2, 2, COL_ITEM_PORTAL_LIGHT);
	}
	for (k = 0; k < 6; k++) {
		double ang = COIN_PI * 1.05 + k * 0.09;
		int dx = (int)(cos(ang) * (double)r * 0.80);
		int dy = (int)(sin(ang) * (double)r * 0.80);

		bg_px(cx + dx, cy + dy, 1, 1, COL_ITEM_PORTAL_LIGHT);
	}
}

static double seg_dist(double px, double py, double ax, double ay, double bx, double by)
{
	double dx = bx - ax;
	double dy = by - ay;
	double len2 = dx * dx + dy * dy;
	double t = len2 > 0.0 ? ((px - ax) * dx + (py - ay) * dy) / len2 : 0.0;

	if (t < 0.0)
		t = 0.0;
	if (t > 1.0)
		t = 1.0;
	dx = px - (ax + t * dx);
	dy = py - (ay + t * dy);
	return sqrt(dx * dx + dy * dy);
}

/* 像素吸铁石：U 形红色磁体、银白磁极、深色描边与高光 */
static void bg_draw_magnet(int cx, int cy, int r)
{
	int hx = r * 3 / 5;
	int t = r * 2 / 5;
	int top = -r;
	int bot = r / 3;
	int half = t / 2;
	int x, y;

	for (y = top - half - 2; y <= bot + half + 2; y++)
		for (x = -hx - half - 2; x <= hx + half + 2; x++) {
			double d1 = seg_dist((double)x, (double)y, -hx, top, -hx, bot);
			double d2 = seg_dist((double)x, (double)y, hx, top, hx, bot);
			double d3 = seg_dist((double)x, (double)y, -hx, bot, hx, bot);
			double d = d1 < d2 ? d1 : d2;
			Color col;

			if (d3 < d)
				d = d3;
			if (d > half + 1.0)
				continue;
			if (d > half - 0.2) {
				col = COL_ITEM_MAGNET_DARK;
			} else if (y <= top + t - 1) {
				col = COL_ITEM_MAGNET_TIP;
			} else if (x < -hx && d > half - 1.4 && y < bot) {
				col = COL_ITEM_MAGNET_HI;
			} else {
				col = COL_ITEM_MAGNET;
			}
			bg_px(cx + x, cy + y, 1, 1, col);
		}
	for (x = -hx - half + 2; x <= -hx + half - 2; x++)
		bg_px(cx + x, cy + top + 1, 1, 1, COL_RGB(255, 255, 255));
	for (x = hx - half + 2; x <= hx + half - 2; x++)
		bg_px(cx + x, cy + top + 1, 1, 1, COL_RGB(255, 255, 255));
}

static void ensure_splash_bg(void)
{
	Color st_fill = { 0, 0, 0, 255 };

	RenderTexture2D scratch;
	Image img;

	if (s_splash_bg_ready)
		return;

	s_splash_glow_n = 0;
	scratch = LoadRenderTexture(WIN_W, WIN_H);
	if (scratch.id == 0)
		return;
	BeginTextureMode(scratch);
	ClearBackground(BLACK);

	splash_build_wall();
	splash_build_arch();
	splash_build_floor();

	/* 装饰：主角、吸铁石阴影、金币与传送门融入遗迹场景 */
	st_fill = COL_GROUND_SHADOW;
	gfx_oval_fill(140, 604, 220, 620, st_fill);
	draw_sprite_static(130, 505, SPRITE_FRONT, 0);
	st_fill = COL_GROUND_SHADOW;
	gfx_oval_fill(1046, 582, 1146, 600, st_fill);

	bg_draw_coin(SPLASH_COIN_LX, SPLASH_COIN_LY, 11);
	bg_draw_portal(SPLASH_PORTAL_LX, SPLASH_PORTAL_LY, 12);
	bg_draw_magnet(SPLASH_MAGNET_LX, SPLASH_MAGNET_LY, 11);

	bg_glow_add(SPLASH_COIN_LX - 5, SPLASH_COIN_LY + 4);
	bg_glow_add(SPLASH_COIN_LX + 5, SPLASH_COIN_LY - 5);
	bg_glow_add(SPLASH_PORTAL_LX - 5, SPLASH_PORTAL_LY + 5);
	bg_glow_add(SPLASH_PORTAL_LX + 5, SPLASH_PORTAL_LY - 5);

	EndTextureMode();
	img = LoadImageFromTexture(scratch.texture);
	ImageFlipVertical(&img);
	s_splash_bg = LoadTextureFromImage(img);
	UnloadImage(img);
	UnloadRenderTexture(scratch);
	s_splash_bg_ready = 1;
}

/* 开屏动态层：苔藓微光、全屏漂浮孢子、传送门旋涡光点与金币闪光 */
static void draw_splash_motion(unsigned long now)
{
	Color st_fill = { 0, 0, 0, 255 };

	double sec = (double)(now % 1000000) / 1000.0;
	int i;

	for (i = 0; i < s_splash_glow_n; i++) {
		unsigned int h = tile_hash(s_splash_glow_x[i], s_splash_glow_y[i], 421);
		double pulse = 0.5 + 0.5 * sin((double)(now % 2600) / 2600.0 * 2.0 * COIN_PI +
			(double)(h % 100) * 0.0628);
		Color col = mix_color(COL_MOSS_DARK, COL_MOSS_GLOW, 0.15 + 0.6 * pulse);
		int x = s_splash_glow_x[i] * TILE_PX;
		int y = s_splash_glow_y[i] * TILE_PX;

		st_fill = col;
		gfx_box_fill(x, y, x + TILE_PX - 1, y + TILE_PX - 1, st_fill);
	}

	for (i = 0; i < 26; i++) {
		unsigned int hs = tile_hash(i, 7, 523);
		double speed = 5.0 + (double)(hs % 9);
		double px = (double)(hs % 1000) / 1000.0 * (double)WIN_W + sec * speed;
		double py = (double)((hs >> 10) % 1000) / 1000.0 * (double)WIN_H -
			sec * (speed * 0.35);
		double sway = sin(sec * 0.8 + (double)i * 1.7) * 8.0;
		double tw = 0.5 + 0.5 * sin(sec * 1.5 + (double)i * 2.3);
		int x, y;

		px = fmod(px + sway, (double)WIN_W);
		if (px < 0.0)
			px += WIN_W;
		py = fmod(py, (double)WIN_H);
		if (py < 0.0)
			py += WIN_H;
		x = (int)px / TILE_PX * TILE_PX;
		y = (int)py / TILE_PX * TILE_PX;
		st_fill = mix_color(COL_MOSS_DARK, COL_MOSS_GLOW, 0.16 + 0.34 * tw);
		if (i % 5 == 0)
			gfx_box_fill(x, y, x + 7, y + 7, st_fill);
		else
			gfx_box_fill(x, y, x + 3, y + 3, st_fill);
	}

	for (i = 0; i < 4; i++) {
		double ang = sec * 0.9 + i * COIN_PI / 2.0;
		int gx = SPLASH_PORTAL_LX * TILE_PX + (int)(cos(ang) * 42.0);
		int gy = SPLASH_PORTAL_LY * TILE_PX + (int)(sin(ang) * 42.0);

		gx = gx / TILE_PX * TILE_PX;
		gy = gy / TILE_PX * TILE_PX;
		st_fill = COL_ITEM_PORTAL_LIGHT;
		gfx_box_fill(gx, gy, gx + 3, gy + 3, st_fill);
	}

	{
		double tw = 0.5 + 0.5 * sin(sec * 2.4);

		if (tw > 0.55) {
			int gx = SPLASH_COIN_LX * TILE_PX - 32;
			int gy = SPLASH_COIN_LY * TILE_PX - 32;

			st_fill = mix_color(COL_COIN, COL_RGB(255, 255, 255), 0.4 + 0.5 * tw);
			gfx_box_fill(gx, gy, gx + 7, gy + 7, st_fill);
		}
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
	*y = 444 + index * (SPLASH_BTN_H + SPLASH_BTN_GAP);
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
	Color st_fill = { 0, 0, 0, 255 };
	Color st_tcolor = { 255, 255, 255, 255 };

	int i;
	int btn_x, btn_y, btn_w, btn_h;
	int cx = WIN_W / 2;

	ensure_splash_bg();
	if (s_splash_bg.id != 0)
		DrawTexture(s_splash_bg, 0, 0, WHITE);
	draw_splash_motion(platform_now_ms());

	/* 主标题：像素硬阴影 + 亮色文字，叠在拱门深色石室前 */
	ui_font(72, FW_BOLD);
	st_tcolor = COL_RGB(8, 12, 18);
	text_center(cx + 4, 110, "探路者：最短路径", st_tcolor);
	st_tcolor = COL_TITLE;
	text_center(cx, 106, "探路者：最短路径", st_tcolor);

	/* 像素强调条：中段亮青、两端阶梯收窄并点缀苔藓绿像素 */
	st_fill = COL_ACCENT;
	gfx_box_fill(cx - 132, 204, cx + 132, 207, st_fill);
	st_fill = COL_RGB(150, 232, 255);
	gfx_box_fill(cx - 116, 204, cx + 116, 207, st_fill);
	st_fill = COL_ACCENT;
	gfx_box_fill(cx - 144, 208, cx - 132, 211, st_fill);
	gfx_box_fill(cx + 133, 208, cx + 144, 211, st_fill);
	st_fill = COL_MOSS_GLOW;
	gfx_box_fill(cx - 156, 208, cx - 148, 211, st_fill);
	gfx_box_fill(cx + 149, 208, cx + 156, 211, st_fill);

	ui_font(24, FW_NORMAL);
	st_tcolor = COL_RGB(8, 12, 18);
	text_center(cx + 2, 234, "收集金币与道具，找到通往终点的最短路径", st_tcolor);
	st_tcolor = COL_RGB(168, 180, 200);
	text_center(cx, 232, "收集金币与道具，找到通往终点的最短路径", st_tcolor);

	for (i = 0; i < 2; i++) {
		splash_button_rect(i, &btn_x, &btn_y, &btn_w, &btn_h);
		draw_button(btn_x, btn_y, btn_w, btn_h,
			i == SPLASH_START ? "开始游戏" : "退出游戏",
			state->splash_choice == i, 1);
	}
}

/* 关卡选择布局：4 列 × 2 行紧凑卡片视口，超出后垂直滚动；底部固定返回按钮 */
#define LEVEL_CARD_W     250
#define LEVEL_CARD_H     168
#define LEVEL_CARD_GAP_X 20
#define LEVEL_CARD_GAP_Y 18
#define LEVEL_VIEW_TOP   120
#define LEVEL_SCROLL_W   12
#define LEVEL_SCROLL_X   (WIN_W / 2 + (LEVEL_CARD_COLS * LEVEL_CARD_W + \
	(LEVEL_CARD_COLS - 1) * LEVEL_CARD_GAP_X) / 2 + 18)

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

/* 像素挂锁：4px 网格的锁梁与锁体，锁芯空洞透出深色 */
static void draw_lock_icon(int cx, int cy, Color color)
{
	Color st_fill = { 0, 0, 0, 255 };

	static const char *const rows[10] = {
		"...XXXXX...",
		"..XX...XX..",
		"..X.....X..",
		"..X.....X..",
		"XXXXXXXXXXX",
		"XXXXXXXXXXX",
		"XXXX...XXXX",
		"XXXX...XXXX",
		"XXXXX.XXXXX",
		"XXXXXXXXXXX"
	};
	int x, y;
	int x0 = cx - 22;
	int y0 = cy - 20;

	for (y = 0; y < 10; y++)
		for (x = 0; x < 11; x++) {
			Color col;

			if (rows[y][x] == 'X')
				col = color;
			else if (y >= 6 && x >= 4 && x <= 6)
				col = COL_RGB(24, 28, 38);
			else
				continue;
			st_fill = col;
			gfx_box_fill(x0 + x * 4, y0 + y * 4,
				x0 + x * 4 + 3, y0 + y * 4 + 3, st_fill);
		}
}

static void draw_level_card(const GameState *state, int index)
{
	Color st_fill = { 0, 0, 0, 255 };
	Color st_tcolor = { 255, 255, 255, 255 };

	CardRect rc;
	const LevelInfo *lv = &state->levels[index];
	int selected = (state->select_choice == index);
	int cx;
	char buf[64];
	Color bg, border, accent, hi;

	level_card_rect(state, index, &rc);
	cx = rc.x + rc.w / 2;

	if (!lv->unlocked) {
		bg = COL_RGB(24, 28, 38);
		border = COL_RGB(46, 54, 68);
		accent = COL_RGB(60, 68, 84);
		hi = COL_RGB(38, 44, 56);
	} else if (selected) {
		bg = COL_RGB(32, 54, 72);
		border = COL_ACCENT;
		accent = COL_ACCENT;
		hi = COL_RGB(120, 210, 250);
	} else {
		bg = COL_UI_BG;
		border = COL_UI_BORDER;
		accent = lv->cleared ? COL_END : COL_ACCENT;
		hi = COL_RGB(72, 86, 108);
	}

	px_shape(rc.x + 6, rc.y + 6, rc.w, rc.h, COL_UI_SHADOW);
	px_shape(rc.x, rc.y, rc.w, rc.h, border);
	px_shape(rc.x + 4, rc.y + 4, rc.w - 8, rc.h - 8, bg);

	st_fill = hi;
	gfx_box_fill(rc.x + 8, rc.y + 4, rc.x + rc.w - 9, rc.y + 7, st_fill);
	gfx_box_fill(rc.x + 4, rc.y + 8, rc.x + 7, rc.y + rc.h - 9, st_fill);

	st_fill = accent;
	gfx_box_fill(rc.x + 12, rc.y, rc.x + rc.w - 13, rc.y + 3, st_fill);
	gfx_box_fill(rc.x + 8, rc.y + 4, rc.x + 11, rc.y + 7, st_fill);
	gfx_box_fill(rc.x + rc.w - 12, rc.y + 4, rc.x + rc.w - 9, rc.y + 7, st_fill);

	if (selected && lv->unlocked)
		px_corner_brackets(rc.x, rc.y, rc.w, rc.h, 12, COL_RGB(190, 240, 255));

	/* 角落苔藓点缀：已通关卡片更茂盛，未解锁卡片稀疏 */
	if (lv->cleared) {
		px_moss_cluster(rc.x + 8, rc.y + rc.h - 20, 40, 12, 3,
			(unsigned int)(index * 37 + 11));
		px_moss_cluster(rc.x + rc.w - 48, rc.y + rc.h - 20, 40, 12, 3,
			(unsigned int)(index * 53 + 29));
	} else if (!lv->unlocked) {
		px_moss_cluster(rc.x + 8, rc.y + rc.h - 20, 40, 12, 3,
			(unsigned int)(index * 41 + 7));
	}

	snprintf(buf, sizeof(buf), "第 %d 关", lv->id);
	ui_font(17, FW_NORMAL);
	st_tcolor = lv->unlocked ? COL_TEXT_DIM : COL_RGB(84, 92, 108);
	text_center(cx, rc.y + 20, buf, st_tcolor);

	if (!lv->unlocked) {
		draw_lock_icon(cx, rc.y + 76, COL_RGB(96, 104, 122));
		ui_font(17, FW_NORMAL);
		st_tcolor = COL_RGB(100, 108, 126);
		text_center(cx, rc.y + rc.h - 28, "通关上一关后解锁", st_tcolor);
		return;
	}

	ui_font(24, FW_BOLD);
	st_tcolor = COL_RGB(8, 12, 18);
	text_center(cx + 2, rc.y + 46, lv->name, st_tcolor);
	st_tcolor = COL_TITLE;
	text_center(cx, rc.y + 44, lv->name, st_tcolor);

	if (lv->cleared) {
		int stars = lv->best_stars;
		int si;

		if (stars < 1)
			stars = 1;
		if (stars > 3)
			stars = 3;
		for (si = 0; si < 3; si++)
			draw_star_icon(cx + (si - 1) * 28, rc.y + 86, 2, si < stars);

		ui_font(17, FW_NORMAL);
		st_tcolor = COL_TEXT_DIM;
		snprintf(buf, sizeof(buf), "限步 %d · 目标 %d",
			lv->step_limit, lv->target_steps);
		text_center(cx, rc.y + 102, buf, st_tcolor);

		ui_font(17, FW_NORMAL);
		st_tcolor = COL_TEXT;
		snprintf(buf, sizeof(buf), "最佳 %d 步 · %d 金币",
			lv->best_steps, lv->best_coins);
		text_center(cx, rc.y + 130, buf, st_tcolor);
	} else {
		ui_font(20, FW_NORMAL);
		st_tcolor = COL_ACCENT;
		text_center(cx, rc.y + 86, "可进入", st_tcolor);

		ui_font(17, FW_NORMAL);
		st_tcolor = COL_TEXT_DIM;
		snprintf(buf, sizeof(buf), "限步 %d · 目标 %d",
			lv->step_limit, lv->target_steps);
		text_center(cx, rc.y + 114, buf, st_tcolor);
		text_center(cx, rc.y + 140, "按 Enter 或点击进入", st_tcolor);
	}
}

static void draw_level_select(const GameState *state)
{
	Color st_fill = { 0, 0, 0, 255 };
	Color st_tcolor = { 255, 255, 255, 255 };

	int i;
	int cleared = 0;
	int bx, by, bw, bh;
	int start, end;
	int max_scroll;
	char buf[96];

	/* 压暗的遗迹插画作背景，与开屏界面统一 */
	ensure_splash_bg();
	if (s_splash_bg.id != 0)
		DrawTexture(s_splash_bg, 0, 0, WHITE);
	dim_screen(0, 0, WIN_W, WIN_H);

	for (i = 0; i < state->level_count; i++)
		if (state->levels[i].cleared)
			cleared++;

	ui_font(44, FW_BOLD);
	st_tcolor = COL_RGB(8, 12, 18);
	text_center(WIN_W / 2 + 3, 27, "选择关卡", st_tcolor);
	st_tcolor = COL_TITLE;
	text_center(WIN_W / 2, 24, "选择关卡", st_tcolor);

	snprintf(buf, sizeof(buf), "已通关 %d / %d", cleared, state->level_count);
	ui_font(22, FW_NORMAL);
	st_tcolor = COL_RGB(8, 12, 18);
	text_center(WIN_W / 2 + 2, 86, buf, st_tcolor);
	st_tcolor = COL_RGB(168, 180, 200);
	text_center(WIN_W / 2, 84, buf, st_tcolor);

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
		/* 像素风滚动条：切角轨道与带高光条的滑块 */
		st_fill = COL_RGB(34, 42, 56);
		gfx_box_fill(sm.x, sm.y, sm.x + sm.w - 1, sm.y + sm.h - 1, st_fill);
		st_fill = COL_RGB(14, 18, 26);
		gfx_box_fill(sm.x + 4, sm.y + 4, sm.x + sm.w - 5, sm.y + sm.h - 5, st_fill);
		{
			Color tc = state->select_scroll_drag ? COL_ACCENT : COL_RGB(88, 108, 138);
			Color th = state->select_scroll_drag ? COL_RGB(190, 240, 255) : COL_RGB(132, 156, 190);

			st_fill = tc;
			gfx_box_fill(sm.x, sm.thumb_y, sm.x + sm.w - 1,
				sm.thumb_y + sm.thumb_h - 1, st_fill);
			st_fill = th;
			gfx_box_fill(sm.x + 4, sm.thumb_y + 4, sm.x + sm.w - 5,
				sm.thumb_y + sm.thumb_h - 5, st_fill);
		}

		snprintf(buf, sizeof(buf), "当前显示：第 %d-%d 关（共 %d 关）",
			state->levels[start].id, state->levels[end - 1].id,
			state->level_count);
		ui_font(18, FW_NORMAL);
		st_tcolor = COL_TEXT_DIM;
		text_center(WIN_W / 2, LEVEL_VIEW_TOP + level_view_h() + 18, buf, st_tcolor);
	}

	level_back_rect(&bx, &by, &bw, &bh);
	draw_button(bx, by, bw, bh, "返回主菜单",
		state->select_choice == state->level_count, 1);
}

/* 局内菜单布局与命中检测：七行竖排，音量行与静音行为设置项 */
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

#define PAUSE_VOL_SEG_W   24
#define PAUSE_VOL_SEG_H   16
#define PAUSE_VOL_SEG_GAP 6

static const char *const PAUSE_LABELS[PAUSE_COUNT] = {
	"继续游戏",
	"音量",
	"静音",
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
	pl->h = 584;
	pl->left = WIN_W / 2 - pl->w / 2;
	pl->top = WIN_H / 2 - pl->h / 2;
	pl->btn_w = 340;
	pl->btn_h = 54;
	pl->btn_x = WIN_W / 2 - pl->btn_w / 2;
	for (i = 0; i < PAUSE_COUNT; i++)
		pl->btn_y[i] = pl->top + 104 + i * (pl->btn_h + gap);
}

/* 音量行内 5 段音量条的绘制区域，绘制与鼠标命中检测共用 */
static void pause_volume_bar_rect(const PauseLayout *pl, int *bx, int *by)
{
	*bx = pl->btn_x + 112;
	*by = pl->btn_y[PAUSE_VOLUME] + (pl->btn_h - PAUSE_VOL_SEG_H) / 2;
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

int pause_volume_hit_segment(int mx, int my)
{
	PauseLayout pl;
	int bx, by;
	int i;

	pause_layout(&pl);
	pause_volume_bar_rect(&pl, &bx, &by);
	for (i = 0; i < AUDIO_VOLUME_LEVELS; i++) {
		int sx = bx + i * (PAUSE_VOL_SEG_W + PAUSE_VOL_SEG_GAP);

		if (mx >= sx && mx < sx + PAUSE_VOL_SEG_W &&
			my >= by - 4 && my < by + PAUSE_VOL_SEG_H + 4)
			return i;
	}
	return -1;
}

/* 局内菜单设置行底框：与 draw_button 保持一致的像素风状态配色 */
static void draw_pause_setting_frame(int x, int y, int w, int h, int selected,
	Color *fg, Color *bar)
{
	Color st_fill = { 0, 0, 0, 255 };
	Color bg, border, hi;

	if (selected) {
		bg = COL_UI_SEL_BG;
		border = COL_ACCENT;
		hi = COL_UI_SEL_HI;
		*bar = COL_RGB(150, 232, 255);
		*fg = COL_RGB(244, 252, 255);
	} else {
		bg = COL_RGB(38, 44, 58);
		border = COL_RGB(70, 84, 108);
		hi = COL_UI_HI;
		*bar = COL_RGB(92, 108, 134);
		*fg = COL_RGB(186, 194, 210);
	}

	px_shape(x + 6, y + 6, w, h, COL_UI_SHADOW);
	px_shape(x, y, w, h, border);
	px_shape(x + 4, y + 4, w - 8, h - 8, bg);

	st_fill = hi;
	gfx_box_fill(x + 8, y + 4, x + w - 9, y + 7, st_fill);
	gfx_box_fill(x + 4, y + 8, x + 7, y + h - 9, st_fill);

	st_fill = selected ? COL_RGB(150, 232, 255) : COL_RGB(92, 108, 134);
	gfx_box_fill(x + 12, y, x + w - 13, y + 3, st_fill);
	gfx_box_fill(x + 8, y + 4, x + 11, y + 7, st_fill);
	gfx_box_fill(x + w - 12, y + 4, x + w - 9, y + 7, st_fill);
}

static void draw_pause_volume_row(const PauseLayout *pl, int selected)
{
	Color st_tcolor = { 255, 255, 255, 255 };
	Color fg, bar;
	char pct[16];
	int x = pl->btn_x;
	int y = pl->btn_y[PAUSE_VOLUME];
	int w = pl->btn_w;
	int h = pl->btn_h;
	int bx, by;
	int i;
	int idx = audio_volume_index();
	int label_h, pct_w, pct_h, ty;

	draw_pause_setting_frame(x, y, w, h, selected, &fg, &bar);

	ui_font(24, FW_BOLD);
	label_h = gfx_text_height("音量");
	ty = y + (h - label_h) / 2;
	st_tcolor = COL_RGB(8, 12, 18);
	gfx_text_out(x + 30, ty + 2, "音量", st_tcolor);
	st_tcolor = fg;
	gfx_text_out(x + 28, ty, "音量", st_tcolor);

	pause_volume_bar_rect(pl, &bx, &by);
	for (i = 0; i < AUDIO_VOLUME_LEVELS; i++) {
		int sx = bx + i * (PAUSE_VOL_SEG_W + PAUSE_VOL_SEG_GAP);
		int filled = (i <= idx);
		Color seg_border = filled
			? (selected ? COL_RGB(190, 240, 255) : COL_ACCENT)
			: COL_RGB(70, 84, 108);
		Color seg_fill = filled
			? (selected ? COL_RGB(150, 232, 255) : bar)
			: COL_RGB(22, 27, 36);

		gfx_box_fill(sx, by, sx + PAUSE_VOL_SEG_W - 1,
			by + PAUSE_VOL_SEG_H - 1, seg_border);
		gfx_box_fill(sx + 2, by + 2, sx + PAUSE_VOL_SEG_W - 3,
			by + PAUSE_VOL_SEG_H - 3, seg_fill);
	}

	snprintf(pct, sizeof(pct), "%d%%", audio_volume_percent());
	ui_font(20, FW_BOLD);
	pct_w = gfx_text_width(pct);
	pct_h = gfx_text_height(pct);
	ty = y + (h - pct_h) / 2;
	st_tcolor = COL_RGB(8, 12, 18);
	gfx_text_out(x + w - 20 - pct_w + 2, ty + 2, pct, st_tcolor);
	st_tcolor = fg;
	gfx_text_out(x + w - 20 - pct_w, ty, pct, st_tcolor);
}

static void draw_pause_mute_row(const PauseLayout *pl, int selected)
{
	Color st_tcolor = { 255, 255, 255, 255 };
	Color fg, bar;
	const char *state_text = audio_is_muted() ? "开启" : "关闭";
	int x = pl->btn_x;
	int y = pl->btn_y[PAUSE_MUTE];
	int w = pl->btn_w;
	int h = pl->btn_h;
	int label_h, state_w, state_h, ty;

	draw_pause_setting_frame(x, y, w, h, selected, &fg, &bar);

	ui_font(24, FW_BOLD);
	label_h = gfx_text_height("静音");
	ty = y + (h - label_h) / 2;
	st_tcolor = COL_RGB(8, 12, 18);
	gfx_text_out(x + 30, ty + 2, "静音", st_tcolor);
	st_tcolor = fg;
	gfx_text_out(x + 28, ty, "静音", st_tcolor);

	ui_font(22, FW_BOLD);
	state_w = gfx_text_width(state_text);
	state_h = gfx_text_height(state_text);
	ty = y + (h - state_h) / 2;
	st_tcolor = COL_RGB(8, 12, 18);
	gfx_text_out(x + w - 24 - state_w + 2, ty + 2, state_text, st_tcolor);
	st_tcolor = audio_is_muted() ? COL_WARN : (selected ? COL_RGB(190, 240, 255) : COL_TEXT_DIM);
	gfx_text_out(x + w - 24 - state_w, ty, state_text, st_tcolor);
}

static void draw_pause_menu(const GameState *state)
{
	Color st_tcolor = { 255, 255, 255, 255 };

	PauseLayout pl;
	int i;

	dim_screen(0, 0, WIN_W, WIN_H);
	pause_layout(&pl);

	px_panel(pl.left, pl.top, pl.w, pl.h, COL_UI_BG, COL_UI_BORDER,
		COL_ACCENT, COL_UI_HI, 1);

	ui_font(32, FW_BOLD);
	st_tcolor = COL_RGB(8, 12, 18);
	text_center(WIN_W / 2 + 2, pl.top + 38, "游戏菜单", st_tcolor);
	st_tcolor = COL_TITLE;
	text_center(WIN_W / 2, pl.top + 36, "游戏菜单", st_tcolor);

	for (i = 0; i < PAUSE_COUNT; i++) {
		if (i == PAUSE_VOLUME)
			draw_pause_volume_row(&pl, state->pause_choice == i);
		else if (i == PAUSE_MUTE)
			draw_pause_mute_row(&pl, state->pause_choice == i);
		else
			draw_button(pl.btn_x, pl.btn_y[i], pl.btn_w, pl.btn_h,
				PAUSE_LABELS[i], state->pause_choice == i, 1);
	}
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
	dl->h = 404;
	dl->left = cx - dl->w / 2;
	dl->top = cy - dl->h / 2;
	dl->btn_w = 250;
	dl->btn_h = 56;
	for (i = 0; i < CHOICE_COUNT; i++) {
		dl->btn_x[i] = dl->left + (dl->w - (dl->btn_w * 2 + gap_x)) / 2 +
			(i % 2) * (dl->btn_w + gap_x);
		dl->btn_y[i] = dl->top + 228 + (i / 2) * (dl->btn_h + gap_y);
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
	Color st_tcolor = { 255, 255, 255, 255 };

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

	px_panel(dl.left, dl.top, dl.w, dl.h, COL_UI_BG, COL_UI_BORDER,
		COL_END, COL_UI_HI, 1);

	ui_font(34, FW_BOLD);
	st_tcolor = COL_RGB(8, 12, 18);
	text_center(cx + 2, dl.top + 36, "恭喜你到达终点！", st_tcolor);
	st_tcolor = COL_TEXT;
	text_center(cx, dl.top + 34, "恭喜你到达终点！", st_tcolor);

	if (state->current_level >= 0 && state->current_level < state->level_count) {
		const LevelInfo *lv = &state->levels[state->current_level];

		snprintf(buf, sizeof(buf), "第 %d 关 · %s", lv->id, lv->name);
		ui_font(22, FW_NORMAL);
		st_tcolor = COL_ACCENT;
		text_center(cx, dl.top + 92, buf, st_tcolor);

		if (lv->step_limit > 0)
			snprintf(buf, sizeof(buf), "步数：%d / %d", state->steps, lv->step_limit);
		else
			snprintf(buf, sizeof(buf), "步数：%d", state->steps);
	} else {
		snprintf(buf, sizeof(buf), "步数：%d", state->steps);
	}

	/* 本局三星评级：金色点亮当前获得星数，其余保持暗色轮廓 */
	{
		int stars = state->run_stars;
		int si;

		if (stars < 1)
			stars = 1;
		if (stars > 3)
			stars = 3;
		for (si = 0; si < 3; si++)
			draw_star_icon(cx + (si - 1) * 44, dl.top + 142, 3, si < stars);
	}

	snprintf(buf2, sizeof(buf2), "金币：%d / %d",
		state->coins_collected, state->map.coin_total);
	ui_font(24, FW_NORMAL);
	st_tcolor = COL_TEXT;
	w1 = gfx_text_width(buf);
	w2 = gfx_text_width(buf2);
	x = cx - (w1 + text_gap + w2) / 2;
	gfx_text_out(x, dl.top + 174, buf, st_tcolor);
	gfx_text_out(x + w1 + text_gap, dl.top + 174, buf2, st_tcolor);

	for (i = 0; i < CHOICE_COUNT; i++)
		draw_button(dl.btn_x[i], dl.btn_y[i], dl.btn_w, dl.btn_h, labels[i],
			state->choice == i, dialog_choice_enabled(state, i));
}

/* 失败结算框布局：单行三按钮，绘制与鼠标命中检测共用 */
typedef struct {
	int left;
	int top;
	int w;
	int h;
	int btn_x[FAIL_CHOICE_COUNT];
	int btn_y;
	int btn_w;
	int btn_h;
} FailLayout;

static void fail_dialog_layout(FailLayout *fl)
{
	int cx = WIN_W / 2;
	int cy = WIN_H / 2;
	int gap_x = 16;
	int i;
	int total;

	fl->w = 680;
	fl->h = 344;
	fl->left = cx - fl->w / 2;
	fl->top = cy - fl->h / 2;
	fl->btn_w = 196;
	fl->btn_h = 56;
	fl->btn_y = fl->top + 244;
	total = FAIL_CHOICE_COUNT * fl->btn_w + (FAIL_CHOICE_COUNT - 1) * gap_x;
	for (i = 0; i < FAIL_CHOICE_COUNT; i++)
		fl->btn_x[i] = fl->left + (fl->w - total) / 2 + i * (fl->btn_w + gap_x);
}

int fail_dialog_hit_button(int mx, int my)
{
	FailLayout fl;
	int i;

	fail_dialog_layout(&fl);
	for (i = 0; i < FAIL_CHOICE_COUNT; i++) {
		if (mx >= fl.btn_x[i] && mx <= fl.btn_x[i] + fl.btn_w &&
			my >= fl.btn_y && my <= fl.btn_y + fl.btn_h)
			return i;
	}
	return -1;
}

static void draw_failed(const GameState *state)
{
	Color st_tcolor = { 255, 255, 255, 255 };

	static const char *const labels[FAIL_CHOICE_COUNT] = {
		"重新开始本关", "返回关卡选择", "退出游戏"
	};
	char buf[64];
	char buf2[64];
	int x;
	int w1, w2;
	int text_gap = 44;
	int cx = WIN_W / 2;
	int i;
	FailLayout fl;

	fail_dialog_layout(&fl);

	dim_screen(0, 0, WIN_W, WIN_H);

	px_panel(fl.left, fl.top, fl.w, fl.h, COL_UI_BG, COL_UI_BORDER,
		COL_WARN, COL_UI_HI, 1);

	ui_font(34, FW_BOLD);
	st_tcolor = COL_RGB(8, 12, 18);
	text_center(cx + 2, fl.top + 40, "挑战失败", st_tcolor);
	st_tcolor = COL_WARN;
	text_center(cx, fl.top + 38, "挑战失败", st_tcolor);

	if (state->current_level >= 0 && state->current_level < state->level_count) {
		const LevelInfo *lv = &state->levels[state->current_level];

		snprintf(buf, sizeof(buf), "第 %d 关 · %s", lv->id, lv->name);
		ui_font(22, FW_NORMAL);
		st_tcolor = COL_ACCENT;
		text_center(cx, fl.top + 94, buf, st_tcolor);

		snprintf(buf, sizeof(buf), "步数：%d / %d", state->steps, lv->step_limit);
	} else {
		snprintf(buf, sizeof(buf), "步数：%d", state->steps);
	}

	ui_font(20, FW_NORMAL);
	st_tcolor = COL_TEXT_DIM;
	text_center(cx, fl.top + 136,
		state->fail_reason == FAIL_REASON_THORN
			? "踩中荆棘陷阱" : "步数已达上限，无法继续前进",
		st_tcolor);

	snprintf(buf2, sizeof(buf2), "金币：%d / %d",
		state->coins_collected, state->map.coin_total);
	ui_font(24, FW_NORMAL);
	st_tcolor = COL_TEXT;
	w1 = gfx_text_width(buf);
	w2 = gfx_text_width(buf2);
	x = cx - (w1 + text_gap + w2) / 2;
	gfx_text_out(x, fl.top + 172, buf, st_tcolor);
	gfx_text_out(x + w1 + text_gap, fl.top + 172, buf2, st_tcolor);

	for (i = 0; i < FAIL_CHOICE_COUNT; i++)
		draw_button(fl.btn_x[i], fl.btn_y, fl.btn_w, fl.btn_h, labels[i],
			state->choice == i, 1);
}

static void draw_fatal(const GameState *state)
{
	Color st_tcolor = { 255, 255, 255, 255 };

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

	px_panel(left, top, box_w, box_h, COL_UI_BG, COL_WARN, COL_WARN, COL_UI_HI, 1);

	ui_font(40, FW_BOLD);
	st_tcolor = COL_RGB(8, 12, 18);
	text_center(WIN_W / 2 + 3, top + 61, msg, st_tcolor);
	st_tcolor = COL_WARN;
	text_center(WIN_W / 2, top + 58, msg, st_tcolor);

	ui_font(22, FW_NORMAL);
	st_tcolor = COL_TEXT;
	text_center(WIN_W / 2, top + 136, hint, st_tcolor);
}

/* ===== 进关开场动画：遗迹石门幕布全屏覆盖后向两侧展开 ===== */
#define INTRO_SLAB_MID (WIN_W / 2)

static Color intro_alpha(Color c, double a)
{
	if (a <= 0.0) {
		c.a = 0;
		return c;
	}
	if (a >= 1.0)
		return c;
	c.a = (unsigned char)((double)c.a * a + 0.5);
	return c;
}

static Color intro_mix(Color a, Color b, double t)
{
	Color out;

	if (t <= 0.0)
		return a;
	if (t >= 1.0)
		return b;
	out.r = (unsigned char)((double)a.r + ((double)b.r - (double)a.r) * t + 0.5);
	out.g = (unsigned char)((double)a.g + ((double)b.g - (double)a.g) * t + 0.5);
	out.b = (unsigned char)((double)a.b + ((double)b.b - (double)a.b) * t + 0.5);
	out.a = 255;
	return out;
}

/* 按左右两扇石门分别裁剪并按展开位移绘制设计坐标矩形 */
static void intro_side_rect(int side, int slide, int x0, int y0, int x1, int y1, Color col)
{
	int min_x = side ? INTRO_SLAB_MID : 0;
	int max_x = side ? WIN_W - 1 : INTRO_SLAB_MID - 1;

	if (x0 < min_x)
		x0 = min_x;
	if (x1 > max_x)
		x1 = max_x;
	if (x0 > x1)
		return;
	if (side) {
		x0 += slide;
		x1 += slide;
	} else {
		x0 -= slide;
		x1 -= slide;
	}
	if (x1 < 0 || x0 >= WIN_W)
		return;
	if (x0 < 0)
		x0 = 0;
	if (x1 >= WIN_W)
		x1 = WIN_W - 1;
	if (y0 < 0)
		y0 = 0;
	if (y1 >= WIN_H)
		y1 = WIN_H - 1;
	if (y0 > y1)
		return;
	gfx_box_fill(x0, y0, x1, y1, col);
}

static void intro_design_rect(int slide, int x0, int y0, int x1, int y1, Color col)
{
	intro_side_rect(0, slide, x0, y0, x1, y1, col);
	intro_side_rect(1, slide, x0, y0, x1, y1, col);
}

/* 石门上的确定性苔藓簇 */
static void intro_draw_moss(int slide, int x0, int y0, int w, int h, int count, unsigned int seed)
{
	int cols = w / TILE_PX;
	int rows = h / TILE_PX;
	int i;

	if (cols <= 0 || rows <= 0)
		return;
	for (i = 0; i < count; i++) {
		unsigned int hs = tile_hash(i, (int)seed, seed * 7 + 13);
		int cx = (int)(hs % (unsigned int)cols);
		int cy = (int)((hs >> 8) % (unsigned int)rows);
		unsigned int hc = tile_hash(cx, cy, seed + 91);
		Color col = (hc % 5 == 0) ? COL_MOSS_LIGHT :
			((hc % 2 == 0) ? COL_MOSS_MID : COL_MOSS_DARK);
		int px = x0 + cx * TILE_PX;
		int py = y0 + cy * TILE_PX;

		intro_design_rect(slide, px, py, px + TILE_PX - 1, py + TILE_PX - 1, col);
	}
}

/* 门顶垂下的像素藤蔓：茎干按 4px 网格轻微弯曲并带交错叶片 */
static void intro_draw_vine(int slide, int x, int length)
{
	int y;

	for (y = 16; y <= length; y += TILE_PX) {
		int sway = (int)(sin((double)y * 0.045 + (double)x * 0.7) * 8.0);
		int vx = ((x + sway + 2) / TILE_PX) * TILE_PX;
		Color col = (y + TILE_PX > length) ? COL_VINE_LIGHT : COL_VINE_BODY;

		intro_design_rect(slide, vx, y, vx + TILE_PX - 1, y + TILE_PX - 1, col);
		if ((y / TILE_PX) % 7 == 3) {
			intro_design_rect(slide, vx - 4, y, vx - 1, y + 3, COL_VINE_MID);
			intro_design_rect(slide, vx + 4, y + 8, vx + 7, y + 11, COL_MOSS_LIGHT);
		}
	}
}

/* 中央符文封印：合拢时仅微亮，闭合停留后渐亮并轻微脉动，展开时随两扇门分开 */
static void intro_draw_seal(int slide, double elapsed, int cx, int cy)
{
	double glow_t, pulse, glow;
	Color carve = COL_RGB(58, 76, 84);
	Color rune_col, core_col;
	int dx, dy;

	if (elapsed < (double)INTRO_CLOSE_MS) {
		glow_t = 0.15 + 0.08 * (elapsed / (double)INTRO_CLOSE_MS);
	} else if (elapsed < (double)(INTRO_CLOSE_MS + INTRO_HOLD_MS)) {
		glow_t = (elapsed - (double)INTRO_CLOSE_MS) / 180.0;
		if (glow_t > 1.0)
			glow_t = 1.0;
		glow_t = 0.23 + 0.77 * glow_t;
	} else {
		glow_t = 1.0;
	}
	pulse = 0.82 + 0.18 * sin(elapsed * 0.018);
	glow = glow_t * pulse;
	if (glow > 1.0)
		glow = 1.0;
	rune_col = intro_mix(carve, COL_ACCENT, glow);
	core_col = intro_mix(rune_col, COL_TITLE, glow * 0.55);

	for (dy = -132; dy <= 128; dy += TILE_PX)
		for (dx = -132; dx <= 128; dx += TILE_PX) {
			double ox = (double)dx + 2.0;
			double oy = (double)dy + 2.0;
			double dist = sqrt(ox * ox + oy * oy);
			double ang = atan2(oy, ox);
			double d1 = fabs(ox) + fabs(oy);
			int draw = 0;
			int core = 0;

			if (dist >= 120.0 && dist <= 129.0) {
				draw = sin(ang * 12.0) > -0.55;
			} else if (dist >= 94.0 && dist <= 100.0) {
				draw = cos(ang * 8.0 + elapsed * 0.004) > -0.8;
			} else if (dist >= 102.0 && dist <= 116.0) {
				draw = fabs(sin(ang * 4.0)) > 0.985;
			} else if (d1 >= 44.0 && d1 <= 56.0) {
				draw = 1;
			} else if (d1 <= 18.0) {
				draw = 1;
				core = 1;
			}
			if (draw)
				intro_design_rect(slide, cx + dx, cy + dy,
					cx + dx + TILE_PX - 1, cy + dy + TILE_PX - 1,
					core ? core_col : rune_col);
		}
}

static void intro_draw_door(int slide, double elapsed)
{
	Color frame_hi = COL_RGB(72, 86, 92);
	Color edge_hi = COL_RGB(88, 104, 110);
	int y, bx;

	/* 底层石缝 */
	intro_design_rect(slide, 0, 0, WIN_W - 1, WIN_H - 1, COL_WALL_EDGE);

	/* 错缝石砖与少量风化凹坑、苔藓斑块 */
	for (y = 0; y < WIN_H; y += 48) {
		int stagger = ((y / 48) % 2) ? 48 : 0;

		for (bx = -96 + stagger; bx < WIN_W; bx += 96) {
			int x0 = bx + 4;
			int y0 = y + 4;
			int x1 = bx + 92;
			int y1 = y + 44;
			unsigned int h;
			Color face;

			if (x1 < 0 || x0 >= WIN_W)
				continue;
			h = tile_hash(bx / 4 + 37, y / 4, 913);
			face = (h % 6 == 0) ? COL_WALL_FACE_LO :
				((h % 9 == 0) ? COL_RGB(50, 62, 68) : COL_WALL_FACE);
			intro_design_rect(slide, x0, y0, x1, y1, face);
			intro_design_rect(slide, x0, y0, x1, y0 + 3, COL_WALL_FACE_HI);
			intro_design_rect(slide, x0, y0, x0 + 3, y1, COL_RGB(78, 94, 98));
			intro_design_rect(slide, x0, y1 - 3, x1, y1, COL_WALL_FACE_LO);
			intro_design_rect(slide, x1 - 3, y0 + 4, x1, y1, COL_RGB(26, 34, 38));
			if (h % 7 == 0) {
				int px = x0 + 16 + (int)((h >> 4) % 48u);
				int py = y0 + 12 + (int)((h >> 9) % 16u);

				intro_design_rect(slide, px, py, px + 3, py + 3, COL_WALL_MORTAR);
			}
			if (h % 13 == 0) {
				int px = x0 + 8 + (int)((h >> 7) % 40u);
				int py = y1 - 16 + (int)((h >> 11) % 8u);

				intro_design_rect(slide, px, py, px + 3, py + 3, COL_MOSS_DARK);
			}
		}
	}

	/* 顶部、底部与左右边框压边 */
	intro_design_rect(slide, 0, 0, WIN_W - 1, 15, COL_WALL_EDGE);
	intro_design_rect(slide, 0, 16, WIN_W - 1, 19, frame_hi);
	intro_design_rect(slide, 0, 20, WIN_W - 1, 23, COL_WALL_FACE_LO);
	intro_design_rect(slide, 0, WIN_H - 24, WIN_W - 1, WIN_H - 21, COL_WALL_FACE_LO);
	intro_design_rect(slide, 0, WIN_H - 20, WIN_W - 1, WIN_H - 17, frame_hi);
	intro_design_rect(slide, 0, WIN_H - 16, WIN_W - 1, WIN_H - 1, COL_WALL_EDGE);
	intro_design_rect(slide, 0, 0, 11, WIN_H - 1, COL_WALL_EDGE);
	intro_design_rect(slide, 12, 24, 15, WIN_H - 25, frame_hi);
	intro_design_rect(slide, WIN_W - 16, 24, WIN_W - 13, WIN_H - 25, frame_hi);
	intro_design_rect(slide, WIN_W - 12, 0, WIN_W - 1, WIN_H - 1, COL_WALL_EDGE);

	/* 中央门缝两侧斜面高光 */
	intro_design_rect(slide, 628, 24, 631, WIN_H - 25, COL_RGB(60, 74, 80));
	intro_design_rect(slide, 632, 24, 635, WIN_H - 25, edge_hi);
	intro_design_rect(slide, 636, 24, 639, WIN_H - 25, COL_WALL_EDGE);
	intro_design_rect(slide, 640, 24, 643, WIN_H - 25, COL_WALL_EDGE);
	intro_design_rect(slide, 644, 24, 647, WIN_H - 25, edge_hi);
	intro_design_rect(slide, 648, 24, 651, WIN_H - 25, COL_RGB(60, 74, 80));

	/* 门缝上下的符文刻度 */
	for (y = 64; y < WIN_H - 48; y += 96) {
		if (y > 150 && y < 470)
			continue;
		intro_design_rect(slide, 620, y, 623, y + 3, COL_ACCENT);
		intro_design_rect(slide, 624, y + 4, 627, y + 7, COL_ACCENT);
		intro_design_rect(slide, 652, y, 655, y + 3, COL_ACCENT);
		intro_design_rect(slide, 656, y + 4, 659, y + 7, COL_ACCENT);
	}

	/* 边缘苔藓与垂藤 */
	intro_draw_moss(slide, 16, 688, 220, 32, 90, 11);
	intro_draw_moss(slide, 1052, 688, 212, 32, 88, 17);
	intro_draw_moss(slide, 20, 24, 150, 44, 52, 23);
	intro_draw_moss(slide, 1112, 24, 150, 44, 52, 29);
	intro_draw_moss(slide, 572, 676, 136, 44, 60, 37);
	intro_draw_moss(slide, 560, 24, 160, 36, 40, 41);
	intro_draw_vine(slide, 52, 136);
	intro_draw_vine(slide, 124, 92);
	intro_draw_vine(slide, 1156, 96);
	intro_draw_vine(slide, 1228, 144);

	intro_draw_seal(slide, elapsed, INTRO_SLAB_MID, 296);
}

static void draw_intro_title(const GameState *state, double alpha)
{
	Color st_tcolor = { 255, 255, 255, 255 };
	char buf[128];
	const char *name = "";
	int level_id = 0;
	int tw, th, w, h, lx, ty;

	if (state->current_level >= 0 && state->current_level < state->level_count) {
		level_id = state->levels[state->current_level].id;
		name = state->levels[state->current_level].name;
	}
	snprintf(buf, sizeof(buf), "第 %d 关 · %s", level_id, name);
	ui_font(38, FW_BOLD);
	tw = gfx_text_width(buf);
	th = gfx_text_height(buf);
	h = 80;
	w = ((tw + 104 + 15) / 16) * 16;
	lx = ((WIN_W - w) / 2 / 4) * 4;
	ty = 468 + (h - th) / 2;

	px_shape(lx + 6, 468 + 6, w, h, intro_alpha(COL_UI_SHADOW, alpha * 0.75));
	px_shape(lx, 468, w, h, intro_alpha(COL_UI_BORDER, alpha));
	px_shape(lx + 4, 472, w - 8, h - 8, intro_alpha(COL_UI_BG, alpha * 0.94));
	gfx_box_fill(lx + 12, 468, lx + w - 13, 471, intro_alpha(COL_ACCENT, alpha));
	st_tcolor = intro_alpha(COL_RGB(6, 8, 12), alpha);
	gfx_text_out(WIN_W / 2 - tw / 2 + 3, ty + 3, buf, st_tcolor);
	st_tcolor = intro_alpha(COL_TITLE, alpha);
	gfx_text_out(WIN_W / 2 - tw / 2, ty, buf, st_tcolor);
}

static void draw_intro_skip_hint(double alpha)
{
	Color st_tcolor = { 255, 255, 255, 255 };
	const char *hint = "按任意键跳过";
	int tw, th, x, y;

	ui_font(18, FW_BOLD);
	tw = gfx_text_width(hint);
	th = gfx_text_height(hint);
	x = WIN_W / 2 - tw / 2;
	y = 664;
	gfx_box_fill(x - 12, y - 6, x + tw + 11, y + th + 5,
		intro_alpha(COL_RGB(8, 12, 18), alpha * 0.68));
	st_tcolor = intro_alpha(COL_RGB(8, 12, 18), alpha * 0.9);
	gfx_text_out(x + 2, y + 2, hint, st_tcolor);
	st_tcolor = intro_alpha(COL_TEXT, alpha);
	gfx_text_out(x, y, hint, st_tcolor);
}

static void draw_level_intro(const GameState *state)
{
	unsigned long now = platform_now_ms();
	double elapsed = (state->intro_start == 0 || now < state->intro_start)
		? 0.0 : (double)(now - state->intro_start);
	double close_end = (double)INTRO_CLOSE_MS;
	double hold_end = (double)(INTRO_CLOSE_MS + INTRO_HOLD_MS);
	double title_a, hint_a;
	int slide = 0;

	if (elapsed > (double)INTRO_TOTAL_MS)
		elapsed = (double)INTRO_TOTAL_MS;

	if (elapsed < close_end) {
		double t = elapsed / close_end;
		double eased = t * t * (3.0 - 2.0 * t);

		/* 合拢途中两扇石门之间露出原屏幕内容，保持原样不加压暗遮罩 */
		slide = (int)((1.0 - eased) * (double)(WIN_W / 2) + 0.5);
		slide = (slide / TILE_PX) * TILE_PX;
	} else if (elapsed > hold_end) {
		double t = (elapsed - hold_end) / (double)INTRO_OPEN_MS;
		double eased;

		if (t < 0.0)
			t = 0.0;
		if (t > 1.0)
			t = 1.0;
		eased = t * t * (3.0 - 2.0 * t);
		slide = (int)(eased * (double)(WIN_W / 2) + 0.5);
		slide = (slide / TILE_PX) * TILE_PX;
	} else {
		slide = 0;
	}

	intro_draw_door(slide, elapsed);

	if (elapsed < close_end) {
		title_a = 0.0;
		hint_a = 0.0;
	} else if (elapsed <= hold_end) {
		title_a = (elapsed - close_end) / 90.0;
		hint_a = (elapsed - close_end) / 120.0;
	} else {
		title_a = 1.0 - (elapsed - hold_end) / 160.0;
		hint_a = 1.0 - (elapsed - hold_end) / 240.0;
	}
	if (title_a < 0.0)
		title_a = 0.0;
	if (title_a > 1.0)
		title_a = 1.0;
	if (title_a > 0.01)
		draw_intro_title(state, title_a);

	if (hint_a < 0.0)
		hint_a = 0.0;
	if (hint_a > 1.0)
		hint_a = 1.0;
	if (hint_a > 0.01)
		draw_intro_skip_hint(hint_a);
}

static void draw_gameplay_base(const GameState *state, int portal_active)
{
	/* 地图与迷雾分离：世界层在玩法 Camera2D 下按世界坐标绘制，迷雾保持在逻辑屏幕空间叠加 */
	BeginMode2D(gfx_world_draw_camera());
	draw_map(state);
	EndMode2D();
	BeginMode2D(gfx_viewport_camera());
	if (state->current_level >= 0 && state->current_level < state->level_count &&
		state->levels[state->current_level].map_type == MAP_TYPE_FOG)
		apply_fog_mask(state);
	BeginMode2D(gfx_world_draw_camera());
	draw_magnet_coins(state);
	draw_door_unlock_anim(state);
	if (!portal_active)
		draw_player(state);
	if (state->phase == PHASE_FAILING || state->phase == PHASE_FAILED)
		draw_fail_vines(state);
	EndMode2D();
	BeginMode2D(gfx_viewport_camera());
	if (state->phase == PHASE_PLAYING && !portal_active) {
		draw_prompt(state);
		draw_bottom_hints(state);
	}
	draw_hud(state);
	if (state->phase == PHASE_PLAYING)
		draw_play_menu_button(state);
}

/* 圆环、道具介绍、传送选点与结算/暂停层始终绘制在灰度层之上 */
static void draw_gameplay_overlays(const GameState *state, int portal_active)
{
	if (state->phase == PHASE_PLAYING) {
		if (portal_active) {
			unsigned long now = platform_now_ms();
			double scale = portal_anim_scale(state, now);
			int scx = state->portal_src_col * CELL_SIZE + CELL_SIZE / 2;
			int scy = state->portal_src_row * CELL_SIZE + CELL_SIZE / 2 +
				PORTAL_GROUND_Y_OFFSET;
			int dcx = state->portal_dst_col * CELL_SIZE + CELL_SIZE / 2;
			int dcy = state->portal_dst_row * CELL_SIZE + CELL_SIZE / 2 +
				PORTAL_GROUND_Y_OFFSET;

			/* 传送门与角色属于世界空间，使用玩法相机直接按世界坐标绘制在灰度层之上 */
			BeginMode2D(gfx_world_draw_camera());
			draw_portal_floor(dcx, dcy, scale, 1, now);
			draw_portal_floor(scx, scy, scale, 0, now);
			/* 角色始终位于门体前沿高光弧之上，下沉与升起仅按门底边缘裁剪 */
			draw_portal_front_rim(dcx, dcy, scale, 1);
			draw_portal_front_rim(scx, scy, scale, 0);
			draw_player(state);
			EndMode2D();
			BeginMode2D(gfx_viewport_camera());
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
	else if (state->phase == PHASE_FAILED)
		draw_failed(state);
	else if (state->phase == PHASE_PAUSED)
		draw_pause_menu(state);
}

/* 全局音量/静音提示条：屏幕顶部居中，持续由音频模块按真实时间控制 */
static void draw_audio_toast(void)
{
	Color st_tcolor = { 255, 255, 255, 255 };
	const char *text;
	int tw, th, bx, by;

	if (!audio_toast_active())
		return;
	text = audio_toast_text();
	ui_font(20, FW_BOLD);
	tw = gfx_text_width(text);
	th = gfx_text_height(text);
	bx = WIN_W / 2 - tw / 2 - 14;
	by = 16;
	draw_round_box(bx, by, bx + tw + 28, by + th + 12, 10, COL_UI_BG, COL_ACCENT);
	st_tcolor = COL_RGB(8, 12, 18);
	gfx_text_out(bx + 16, by + 8, text, st_tcolor);
	st_tcolor = COL_TITLE;
	gfx_text_out(bx + 14, by + 6, text, st_tcolor);
}

void render_init(void)
{
	gfx_ensure_frame_rt();
	ensure_splash_bg();
	ensure_tiles_ready();
}

void render_frame(const GameState *state)
{
	double gray_radius = 0.0;
	int portal_active = (state->portal_anim != PORTAL_ANIM_NONE);
	Camera2D view_cam;

	gfx_ensure_frame_rt();
	view_cam = gfx_viewport_camera();

	if (state->screen == SCREEN_SPLASH) {
		BeginTextureMode(s_frame_rt);
		ClearBackground(BLACK);
		BeginMode2D(view_cam);
		draw_splash(state);
		draw_audio_toast();
		EndMode2D();
		EndTextureMode();
	} else if (state->screen == SCREEN_LEVEL_SELECT) {
		BeginTextureMode(s_frame_rt);
		ClearBackground(BLACK);
		BeginMode2D(view_cam);
		draw_level_select(state);
		if (state->intro_stage != INTRO_STAGE_NONE)
			draw_level_intro(state);
		draw_audio_toast();
		EndMode2D();
		EndTextureMode();
	} else if (state->phase == PHASE_FATAL) {
		BeginTextureMode(s_frame_rt);
		ClearBackground(BLACK);
		BeginMode2D(view_cam);
		draw_fatal(state);
		draw_audio_toast();
		EndMode2D();
		EndTextureMode();
	} else {
		s_world_cam = game_world_camera(state);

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

		if (gray_radius > 0.5) {
			/* 灰度过渡：基础画面先画到原生分辨率离屏纹理，再经着色器去色后写入视口画布 */
			gfx_ensure_scene_rt();
			BeginTextureMode(s_scene_rt);
			ClearBackground(BLACK);
			BeginMode2D(view_cam);
			draw_gameplay_base(state, portal_active);
			EndMode2D();
			EndTextureMode();
			BeginTextureMode(s_frame_rt);
			ClearBackground(BLACK);
			BeginMode2D(view_cam);
			gfx_draw_scene_to_screen(gray_radius);
			draw_gameplay_overlays(state, portal_active);
			if (state->intro_stage != INTRO_STAGE_NONE)
				draw_level_intro(state);
			draw_audio_toast();
			EndMode2D();
			EndTextureMode();
		} else {
			BeginTextureMode(s_frame_rt);
			ClearBackground(BLACK);
			BeginMode2D(view_cam);
			draw_gameplay_base(state, portal_active);
			draw_gameplay_overlays(state, portal_active);
			if (state->intro_stage != INTRO_STAGE_NONE)
				draw_level_intro(state);
			draw_audio_toast();
			EndMode2D();
			EndTextureMode();
		}
	}

	BeginDrawing();
	ClearBackground(BLACK);
	gfx_present_frame();
	EndDrawing();
}

void render_shutdown(void)
{
	gfx_release_font_styles();

	{
		int s, tail, ear, blink;

		for (s = 0; s < 3; s++) {
			for (tail = 0; tail < 2; tail++) {
				if (s_player_body[s][tail].id != 0) {
					UnloadTexture(s_player_body[s][tail]);
					s_player_body[s][tail].id = 0;
				}
			}
			for (ear = 0; ear < 2; ear++)
				for (blink = 0; blink < 2; blink++) {
					if (s_player_head[s][ear][blink].id != 0) {
						UnloadTexture(s_player_head[s][ear][blink]);
						s_player_head[s][ear][blink].id = 0;
					}
				}
		}
		s_player_sprites_ready = 0;
	}

	if (s_tile_atlas.id != 0) {
		UnloadTexture(s_tile_atlas);
		s_tile_atlas.id = 0;
	}
	s_tiles_ready = 0;
	if (s_splash_bg.id != 0) {
		UnloadTexture(s_splash_bg);
		s_splash_bg.id = 0;
	}
	s_splash_bg_ready = 0;
	if (s_fog_tex.id != 0) {
		UnloadTexture(s_fog_tex);
		s_fog_tex.id = 0;
	}
	if (s_fog_shader.id != 0) {
		UnloadShader(s_fog_shader);
		s_fog_shader.id = 0;
	}
	s_fog_shader_state = 0;
	if (s_gray_shader.id != 0) {
		UnloadShader(s_gray_shader);
		s_gray_shader.id = 0;
	}
	s_gray_shader_state = 0;
	if (s_scene_rt.id != 0) {
		UnloadRenderTexture(s_scene_rt);
		s_scene_rt.id = 0;
	}
	if (s_frame_rt.id != 0) {
		UnloadRenderTexture(s_frame_rt);
		s_frame_rt.id = 0;
	}
}
