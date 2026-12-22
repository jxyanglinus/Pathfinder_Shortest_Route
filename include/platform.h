#ifndef PLATFORM_H
#define PLATFORM_H

#ifdef __cplusplus
extern "C" {
#endif

/* 与 Windows 平台相关的少量集成：DPI、输入法、窗口图标、计时精度、前台判断 */
void platform_enable_dpi_awareness(void);
void platform_disable_ime(void);
void platform_init_window_integration(void *hwnd);
void platform_set_timer_precision(int enable);
unsigned long platform_now_ms(void);
int platform_is_foreground(void *hwnd);
long long platform_hires_freq(void);
long long platform_hires_ticks(void);
void platform_sleep_ms(int ms);
void platform_toggle_fullscreen(void *hwnd);

/* GDI 字形烘焙：供像素风字体图集生成字形位图，渲染仍由 raylib 完成 */
void *platform_gdi_font_create(int height, int weight);
void platform_gdi_font_destroy(void *font);
int platform_gdi_font_line_height(void *font);
int platform_gdi_glyph_render(void *font, unsigned int codepoint, int pad,
	unsigned char *rgba, int buf_w, int buf_h,
	int *cell_w, int *cell_h, int *advance);

#ifdef __cplusplus
}
#endif

#endif
