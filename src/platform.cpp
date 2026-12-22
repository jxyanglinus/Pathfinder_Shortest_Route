#include <windows.h>
#include <imm.h>

#include "platform.h"

typedef BOOL(WINAPI *PFN_SET_DPI_AWARE)(void);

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
