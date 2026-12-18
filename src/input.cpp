#include <graphics.h>
#include <windows.h>
#include <stdio.h>

#include "game.h"
#include "input.h"
#include "render.h"

/* 记录上一帧各键是否按下，用于在轮询中检测“刚按下”的边沿 */
static unsigned char s_key_prev[256];

/* 记录鼠标左键按下时命中的按钮，用于抬起时判断是否仍在同一按钮上 */
static int s_mouse_pressed = -1;

static int poll_key_edge(int vk, int foreground)
{
	int raw = (GetAsyncKeyState(vk) & 0x8000) != 0;
	int edge = raw && !s_key_prev[vk] && foreground;

	s_key_prev[vk] = (unsigned char)(raw ? 1 : 0);
	return edge;
}

void game_reset(GameState *state)
{
	int r, c;

	for (r = 0; r < ROWS; r++)
		for (c = 0; c < COLS; c++)
			state->map.tiles[r][c] = state->map.original[r][c];

	state->player_col = state->map.start_col;
	state->player_row = state->map.start_row;
	state->facing = FACE_DOWN;
	state->steps = 0;
	state->coins_collected = 0;
	state->choice = CHOICE_RESTART;
	state->phase = PHASE_PLAYING;
}

static void try_move(GameState *state, int dc, int dr)
{
	int nc = state->player_col + dc;
	int nr = state->player_row + dr;

	if (nc < 0 || nc >= COLS || nr < 0 || nr >= ROWS)
		return;

	if (state->map.tiles[nr][nc] == TILE_WALL)
		return;

	state->player_col = nc;
	state->player_row = nr;
	state->steps++;

	if (state->map.tiles[nr][nc] == TILE_COIN) {
		state->map.tiles[nr][nc] = TILE_EMPTY;
		state->coins_collected++;
	}

	if (state->map.tiles[nr][nc] == TILE_END) {
		state->choice = CHOICE_RESTART;
		state->phase = PHASE_CLEARED;
	}
}

static void handle_playing(GameState *state, int vk)
{
	switch (vk) {
	case 'W':
	case VK_UP:
		state->facing = FACE_UP;
		try_move(state, 0, -1);
		break;
	case 'S':
	case VK_DOWN:
		state->facing = FACE_DOWN;
		try_move(state, 0, 1);
		break;
	case 'A':
	case VK_LEFT:
		state->facing = FACE_LEFT;
		try_move(state, -1, 0);
		break;
	case 'D':
	case VK_RIGHT:
		state->facing = FACE_RIGHT;
		try_move(state, 1, 0);
		break;
	default:
		break;
	}
}

static void confirm_choice(GameState *state)
{
	if (state->choice == CHOICE_EXIT)
		state->quit = 1;
	else
		game_reset(state);
}

static void handle_cleared(GameState *state, int vk)
{
	switch (vk) {
	case VK_LEFT:
	case VK_UP:
	case 'A':
	case 'W':
		state->choice = CHOICE_EXIT;
		break;
	case VK_RIGHT:
	case VK_DOWN:
	case 'D':
	case 'S':
		state->choice = CHOICE_RESTART;
		break;
	case VK_RETURN:
		confirm_choice(state);
		break;
	default:
		break;
	}
}

/* 结算框的鼠标交互：悬停即选中，左键按下并在同一按钮上抬起时触发 */
static void handle_mouse(GameState *state, const ExMessage *msg)
{
	int hit;

	if (state->phase != PHASE_CLEARED) {
		s_mouse_pressed = -1;
		return;
	}

	if (msg->message == WM_MOUSEMOVE) {
		hit = dialog_hit_button(msg->x, msg->y);
		if (hit >= 0)
			state->choice = hit;
	} else if (msg->message == WM_LBUTTONDOWN) {
		hit = dialog_hit_button(msg->x, msg->y);
		s_mouse_pressed = hit;
		if (hit >= 0)
			state->choice = hit;
	} else if (msg->message == WM_LBUTTONUP) {
		hit = dialog_hit_button(msg->x, msg->y);
		if (s_mouse_pressed >= 0 && hit == s_mouse_pressed) {
			state->choice = hit;
			confirm_choice(state);
		}
		s_mouse_pressed = -1;
	}
}

void input_handle(GameState *state)
{
	static const int play_keys[8] = {
		'W', VK_UP, 'S', VK_DOWN, 'A', VK_LEFT, 'D', VK_RIGHT
	};
	static const int clear_keys[9] = {
		VK_LEFT, VK_UP, 'A', 'W',
		VK_RIGHT, VK_DOWN, 'D', 'S',
		VK_RETURN
	};
	ExMessage msg;
	int foreground;
	int i;

	/* 抽取消息，保证 EasyX 窗口的消息队列正常流转，同时处理结算框的鼠标交互 */
	while (peekmessage(&msg, EX_MOUSE | EX_KEY))
		handle_mouse(state, &msg);

	if (state->phase != PHASE_CLEARED)
		s_mouse_pressed = -1;

	foreground = (GetForegroundWindow() == GetHWnd());

	if (state->phase == PHASE_PLAYING) {
		for (i = 0; i < 8; i++) {
			if (poll_key_edge(play_keys[i], foreground))
				handle_playing(state, play_keys[i]);
		}
	} else if (state->phase == PHASE_CLEARED) {
		for (i = 0; i < 9; i++) {
			if (poll_key_edge(clear_keys[i], foreground))
				handle_cleared(state, clear_keys[i]);
		}
	} else if (state->phase == PHASE_FATAL) {
		if (poll_key_edge(VK_RETURN, foreground))
			state->quit = 1;
	}
}
