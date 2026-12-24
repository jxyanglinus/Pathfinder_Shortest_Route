#include <raylib.h>
#include <stdio.h>
#include <string.h>

#include "game.h"
#include "map.h"
#include "render.h"
#include "input.h"
#include "platform.h"
#include "audio.h"

static void handle_window_shortcuts(void)
{
	int alt_down;

	if (!platform_is_foreground(GetWindowHandle()))
		return;
	alt_down = IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT);
	if (IsKeyPressed(KEY_F11) || (alt_down && IsKeyPressed(KEY_ENTER)))
		platform_toggle_fullscreen(GetWindowHandle());
}

static void load_window_icon(void)
{
	char path[1024];
	const char *dir = GetApplicationDirectory();
	Image icon;

	if (dir == NULL)
		return;
	snprintf(path, sizeof(path), "%sapp_icon.png", dir);
	path[sizeof(path) - 1] = '\0';
	icon = LoadImage(path);
	if (icon.data != NULL) {
		SetWindowIcon(icon);
		UnloadImage(icon);
	}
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
	SetTargetFPS(60);
	load_window_icon();

	platform_init_window_integration(GetWindowHandle());
	/* 默认无边框全屏启动，并立即同步窗口尺寸供视口画布按显示器分辨率创建 */
	platform_start_fullscreen(GetWindowHandle());
	PollInputEvents();
	/* 资源初始化前先清黑并呈现一帧，避免全屏扩展后未绘制的 1280×720 白色窗口区域露出 */
	BeginDrawing();
	ClearBackground(BLACK);
	EndDrawing();
	audio_init();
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

	/* 由 raylib 的 SetTargetFPS/EndDrawing 统一控制约 60 帧节拍 */
	while (!WindowShouldClose() && !state.quit) {
		handle_window_shortcuts();
		input_handle(&state);
		audio_set_menu_open(state.screen == SCREEN_GAME && state.phase == PHASE_PAUSED);
		audio_update(GetFrameTime());
		render_frame(&state);
	}
	audio_shutdown();
	render_shutdown();
	CloseWindow();
	return 0;
}
