#include <windows.h>
#include <mmsystem.h>
#include <imm.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "platform.h"
#include "resource.h"

typedef BOOL(WINAPI *PFN_SET_DPI_AWARE)(void);

typedef struct PlatformFont {
	HFONT hfont;
	HDC dc;
	int line_height;
} PlatformFont;

static HDC s_glyph_dc = NULL;
static HBITMAP s_glyph_bmp = NULL;
static void *s_glyph_bits = NULL;
static int s_glyph_dc_w = 0;
static int s_glyph_dc_h = 0;
static int s_fullscreen_active = 0;
static LONG_PTR s_fullscreen_style = 0;
static WINDOWPLACEMENT s_fullscreen_placement;

void platform_enable_dpi_awareness(void)
{
	HMODULE user32 = GetModuleHandleA("user32.dll");
	PFN_SET_DPI_AWARE fn;

	if (user32 == NULL)
		return;

	fn = (PFN_SET_DPI_AWARE)GetProcAddress(user32, "SetProcessDPIAware");
	if (fn != NULL)
		fn();
}

void platform_disable_ime(void)
{
	ImmDisableIME(0);
}

void platform_init_window_integration(void *hwnd)
{
	HINSTANCE instance = GetModuleHandleA(NULL);
	HICON big_icon = (HICON)LoadImageA(instance, MAKEINTRESOURCEA(IDI_APP_ICON),
		IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON),
		LR_DEFAULTCOLOR);
	HICON small_icon = (HICON)LoadImageA(instance, MAKEINTRESOURCEA(IDI_APP_ICON),
		IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON),
		LR_DEFAULTCOLOR);

	if (big_icon != NULL)
		SendMessageA((HWND)hwnd, WM_SETICON, ICON_BIG, (LPARAM)big_icon);
	if (small_icon != NULL)
		SendMessageA((HWND)hwnd, WM_SETICON, ICON_SMALL, (LPARAM)small_icon);
	ImmAssociateContext((HWND)hwnd, NULL);
}

void platform_set_timer_precision(int enable)
{
	if (enable)
		timeBeginPeriod(1);
	else
		timeEndPeriod(1);
}

unsigned long platform_now_ms(void)
{
	return (unsigned long)GetTickCount();
}

int platform_is_foreground(void *hwnd)
{
	return GetForegroundWindow() == (HWND)hwnd;
}

long long platform_hires_freq(void)
{
	LARGE_INTEGER freq;

	QueryPerformanceFrequency(&freq);
	return (long long)freq.QuadPart;
}

long long platform_hires_ticks(void)
{
	LARGE_INTEGER now;

	QueryPerformanceCounter(&now);
	return (long long)now.QuadPart;
}

void platform_sleep_ms(int ms)
{
	if (ms > 0)
		Sleep((DWORD)ms);
}

void platform_toggle_fullscreen(void *hwnd)
{
	HWND w = (HWND)hwnd;

	if (w == NULL)
		return;
	if (!s_fullscreen_active) {
		MONITORINFO mi;
		HMONITOR mon = MonitorFromWindow(w, MONITOR_DEFAULTTONEAREST);

		mi.cbSize = sizeof(MONITORINFO);
		s_fullscreen_placement.length = sizeof(WINDOWPLACEMENT);
		if (!GetMonitorInfoW(mon, &mi) || !GetWindowPlacement(w, &s_fullscreen_placement))
			return;
		s_fullscreen_style = GetWindowLongPtrW(w, GWL_STYLE);
		s_fullscreen_active = 1;
		SetWindowLongPtrW(w, GWL_STYLE, (LONG_PTR)(WS_POPUP | WS_VISIBLE));
		SetWindowPos(w, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
			mi.rcMonitor.right - mi.rcMonitor.left,
			mi.rcMonitor.bottom - mi.rcMonitor.top,
			SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
		SetForegroundWindow(w);
	} else {
		s_fullscreen_active = 0;
		SetWindowLongPtrW(w, GWL_STYLE, s_fullscreen_style);
		SetWindowPlacement(w, &s_fullscreen_placement);
		SetWindowPos(w, NULL, 0, 0, 0, 0,
			SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
	}
}

static int ensure_glyph_dc(int width, int height)
{
	BITMAPINFO bmi;

	if (s_glyph_dc != NULL && s_glyph_dc_w == width && s_glyph_dc_h == height)
		return 1;
	if (s_glyph_dc != NULL) {
		if (s_glyph_bmp != NULL)
			DeleteObject(s_glyph_bmp);
		DeleteDC(s_glyph_dc);
		s_glyph_dc = NULL;
		s_glyph_bmp = NULL;
		s_glyph_bits = NULL;
	}
	s_glyph_dc = CreateCompatibleDC(NULL);
	if (s_glyph_dc == NULL)
		return 0;
	ZeroMemory(&bmi, sizeof(bmi));
	bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bmi.bmiHeader.biWidth = width;
	bmi.bmiHeader.biHeight = -height;
	bmi.bmiHeader.biPlanes = 1;
	bmi.bmiHeader.biBitCount = 32;
	bmi.bmiHeader.biCompression = BI_RGB;
	s_glyph_bmp = CreateDIBSection(s_glyph_dc, &bmi, DIB_RGB_COLORS,
		&s_glyph_bits, NULL, 0);
	if (s_glyph_bmp == NULL || s_glyph_bits == NULL) {
		if (s_glyph_bmp != NULL)
			DeleteObject(s_glyph_bmp);
		DeleteDC(s_glyph_dc);
		s_glyph_dc = NULL;
		s_glyph_bmp = NULL;
		s_glyph_bits = NULL;
		return 0;
	}
	SelectObject(s_glyph_dc, s_glyph_bmp);
	s_glyph_dc_w = width;
	s_glyph_dc_h = height;
	return 1;
}

void *platform_gdi_font_create(int height, int weight)
{
	PlatformFont *pf;
	LOGFONTW lf;
	TEXTMETRICW tm;

	pf = (PlatformFont *)calloc(1, sizeof(PlatformFont));
	if (pf == NULL)
		return NULL;
	ZeroMemory(&lf, sizeof(lf));
	lf.lfHeight = height;
	lf.lfWeight = weight;
	lf.lfCharSet = GB2312_CHARSET;
	lf.lfQuality = NONANTIALIASED_QUALITY;
	wcscpy(lf.lfFaceName, L"微软雅黑");
	pf->hfont = CreateFontIndirectW(&lf);
	pf->dc = CreateCompatibleDC(NULL);
	if (pf->dc != NULL && pf->hfont != NULL)
		SelectObject(pf->dc, pf->hfont);
	if (pf->dc != NULL && GetTextMetricsW(pf->dc, &tm))
		pf->line_height = tm.tmHeight;
	else
		pf->line_height = height;
	if (pf->line_height < 1)
		pf->line_height = 1;
	return pf;
}

void platform_gdi_font_destroy(void *font)
{
	PlatformFont *pf = (PlatformFont *)font;

	if (pf == NULL)
		return;
	if (pf->hfont != NULL)
		DeleteObject(pf->hfont);
	if (pf->dc != NULL)
		DeleteDC(pf->dc);
	free(pf);
}

int platform_gdi_font_line_height(void *font)
{
	PlatformFont *pf = (PlatformFont *)font;

	return (pf != NULL) ? pf->line_height : 0;
}

int platform_gdi_glyph_render(void *font, unsigned int codepoint, int pad,
	unsigned char *rgba, int buf_w, int buf_h,
	int *cell_w, int *cell_h, int *advance)
{
	PlatformFont *pf = (PlatformFont *)font;
	WCHAR wc;
	SIZE sz;
	int cw, ch;
	int i;

	if (pf == NULL || pf->dc == NULL || pf->hfont == NULL)
		return 0;
	if (!ensure_glyph_dc(buf_w, buf_h))
		return 0;

	ZeroMemory(s_glyph_bits, (size_t)buf_w * buf_h * 4);
	SelectObject(s_glyph_dc, pf->hfont);
	SetBkMode(s_glyph_dc, TRANSPARENT);
	SetTextColor(s_glyph_dc, RGB(255, 255, 255));
	wc = (WCHAR)(codepoint & 0xFFFF);
	GetTextExtentPoint32W(s_glyph_dc, &wc, 1, &sz);
	if (sz.cx < 1)
		sz.cx = 1;
	TextOutW(s_glyph_dc, pad, pad, &wc, 1);

	cw = sz.cx + pad * 2;
	ch = pf->line_height + pad * 2;
	if (cw > buf_w)
		cw = buf_w;
	if (ch > buf_h)
		ch = buf_h;
	{
		unsigned char *src = (unsigned char *)s_glyph_bits;

		for (i = 0; i < ch; i++) {
			int x;
			unsigned char *src_row = src + (size_t)i * buf_w * 4;
			unsigned char *dst_row = rgba + (size_t)i * cw * 4;

			for (x = 0; x < cw; x++) {
				unsigned char b = src_row[x * 4 + 0];
				unsigned char g = src_row[x * 4 + 1];
				unsigned char r = src_row[x * 4 + 2];
				unsigned char v = r > g ? r : g;

				if (b > v)
					v = b;
				dst_row[x * 4 + 0] = 255;
				dst_row[x * 4 + 1] = 255;
				dst_row[x * 4 + 2] = 255;
				dst_row[x * 4 + 3] = v;
			}
		}
	}
	*cell_w = cw;
	*cell_h = ch;
	*advance = sz.cx;
	return 1;
}
