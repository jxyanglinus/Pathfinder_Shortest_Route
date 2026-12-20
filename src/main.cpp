#include <graphics.h>
#include <windows.h>
#include <mmsystem.h>
#include <imm.h>

#include "game.h"
#include "map.h"
#include "render.h"
#include "input.h"
#include "resource.h"

/* 按物理像素渲染，避免系统 DPI 缩放把画面拉伸导致文字与线条发虚。
   该函数在旧版 MinGW 的导入库里缺失，因此运行时动态获取。 */
typedef BOOL(WINAPI *PFN_SET_DPI_AWARE)(void);

static void enable_dpi_awareness(void)
{
	HMODULE user32 = GetModuleHandleA("user32.dll");
	PFN_SET_DPI_AWARE fn;

	if (user32 == NULL)
		return;

	fn = (PFN_SET_DPI_AWARE)GetProcAddress(user32, "SetProcessDPIAware");
	if (fn != NULL)
		fn();
}

int main(void)
{
	GameState state;

	enable_dpi_awareness();
	/* 禁止输入法接管本线程窗口，避免中文输入法把 WASD 拦截成拼音选字框 */
	ImmDisableIME(0);
	initgraph(WIN_W, WIN_H);
	SetWindowTextA(GetHWnd(), "探路者：最短路径");
	{
		HINSTANCE instance = GetModuleHandleA(NULL);
		HICON big_icon = (HICON)LoadImageA(instance, MAKEINTRESOURCEA(IDI_APP_ICON),
			IMAGE_ICON, GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON),
			LR_DEFAULTCOLOR);
		HICON small_icon = (HICON)LoadImageA(instance, MAKEINTRESOURCEA(IDI_APP_ICON),
			IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON),
			LR_DEFAULTCOLOR);

		if (big_icon != NULL)
			SendMessageA(GetHWnd(), WM_SETICON, ICON_BIG, (LPARAM)big_icon);
		if (small_icon != NULL)
			SendMessageA(GetHWnd(), WM_SETICON, ICON_SMALL, (LPARAM)small_icon);
	}
	/* 双保险：解除已附着到窗口的输入法上下文 */
	ImmAssociateContext(GetHWnd(), NULL);

	ZeroMemory(&state, sizeof(state));
	state.level_list_status = levels_load(state.levels, &state.level_count);
	if (state.level_list_status == LEVEL_LIST_OK) {
		save_load(state.levels, state.level_count);
		levels_refresh_unlocks(state.levels, state.level_count);
		state.screen = SCREEN_SPLASH;
		state.phase = PHASE_PLAYING;
		state.splash_choice = SPLASH_START;
	} else {
		state.screen = SCREEN_GAME;
		state.phase = PHASE_FATAL;
		state.fatal_from_select = 0;
	}

	/* 以 60 帧为固定节奏并提高系统定时器精度，避免 Sleep 量化造成卡顿 */
	timeBeginPeriod(1);
	BeginBatchDraw();
	{
		LARGE_INTEGER freq, next, now;

		QueryPerformanceFrequency(&freq);
		QueryPerformanceCounter(&next);
		while (IsWindow(GetHWnd()) && !state.quit) {
			input_handle(&state);
			render_frame(&state);
			FlushBatchDraw();

			next.QuadPart += freq.QuadPart / 60;
			QueryPerformanceCounter(&now);
			if (now.QuadPart < next.QuadPart) {
				double remain_ms = (double)(next.QuadPart - now.QuadPart) * 1000.0 /
					(double)freq.QuadPart;

				if (remain_ms >= 1.0)
					Sleep((DWORD)remain_ms);
				/* 补齐最后不足 1ms 的等待，保持帧间隔稳定 */
				while (QueryPerformanceCounter(&now), now.QuadPart < next.QuadPart) {
				}
			} else {
				next.QuadPart = now.QuadPart;
			}
		}
	}
	EndBatchDraw();
	timeEndPeriod(1);
	closegraph();
	return 0;
}
