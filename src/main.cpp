#include <raylib.h>
#include <string.h>

#include "game.h"
#include "map.h"
#include "render.h"
#include "input.h"
#include "platform.h"

static void handle_window_shortcuts(void)
{
	int alt_down;

	if (!platform_is_foreground(GetWindowHandle()))
		return;
	alt_down = IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT);
	if (IsKeyPressed(KEY_F11) || (alt_down && IsKeyPressed(KEY_ENTER)))
		platform_toggle_fullscreen(GetWindowHandle());
}

int main(void)
{
	GameState state;

	platform_enable_dpi_awareness();
	/* 禁止输入法接管本线程窗口，避免中文输入法把 WASD 拦截成拼音选字框 */
	platform_disable_ime();

	SetConfigFlags(FLAG_WINDOW_RESIZABLE);
	InitWindow(WIN_W, WIN_H, "探路者：最短路径");
	SetWindowMinSize(640, 360);
	/* 关闭 raylib 默认的 Esc 退出行为，Esc 留给局内菜单与传送取消 */
	SetExitKey(KEY_NULL);
	SetTargetFPS(0);

	platform_init_window_integration(GetWindowHandle());
	render_init();

	memset(&state, 0, sizeof(state));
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
	platform_set_timer_precision(1);
	{
		long long freq = platform_hires_freq();
		long long next = platform_hires_ticks();
		long long now;

		while (!WindowShouldClose() && !state.quit) {
			handle_window_shortcuts();
			input_handle(&state);
			render_frame(&state);

			next += freq / 60;
			now = platform_hires_ticks();
			if (now < next) {
				double remain_ms = (double)(next - now) * 1000.0 / (double)freq;

				if (remain_ms >= 1.0)
					platform_sleep_ms((int)remain_ms);
				/* 补齐最后不足 1ms 的等待，保持帧间隔稳定 */
				while (platform_hires_ticks() < next) {
				}
			} else {
				next = now;
			}
		}
	}
	platform_set_timer_precision(0);
	CloseWindow();
	return 0;
}
