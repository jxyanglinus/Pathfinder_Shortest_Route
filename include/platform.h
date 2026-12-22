#ifndef PLATFORM_H
#define PLATFORM_H

#ifdef __cplusplus
extern "C" {
#endif

/* 与 Windows 平台相关的少量集成：DPI、输入法、前台判断 */
void platform_enable_dpi_awareness(void);
void platform_disable_ime(void);
void platform_init_window_integration(void *hwnd);
unsigned long platform_now_ms(void);
int platform_is_foreground(void *hwnd);

#ifdef __cplusplus
}
#endif

#endif
