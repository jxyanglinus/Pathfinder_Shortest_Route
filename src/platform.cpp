#include <windows.h>
#include <imm.h>

#include "platform.h"

typedef BOOL(WINAPI *PFN_SET_DPI_AWARE)(void);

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
	/* 窗口图标改由 raylib SetWindowIcon 设置，这里只保留输入法上下文处理 */
	ImmAssociateContext((HWND)hwnd, NULL);
}

int platform_is_foreground(void *hwnd)
{
	return GetForegroundWindow() == (HWND)hwnd;
}

/* 默认以无边框全屏启动：保存初始窗口位置，之后 F11 / Alt+Enter 可还原为窗口模式 */
void platform_start_fullscreen(void *hwnd)
{
	if (!s_fullscreen_active)
		platform_toggle_fullscreen(hwnd);
}

/* 无边框全屏切换：通过 Win32 窗口尺寸变化触发 raylib 的帧缓冲与视口更新 */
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
