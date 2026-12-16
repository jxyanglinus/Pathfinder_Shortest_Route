#include <graphics.h>
#include <windows.h>
#include <stdio.h>

#include "game.h"
#include "input.h"

/* 键盘按下集合，保证按住不放也只走一格 */
static unsigned char s_key_down[256];

void game_reset(GameState *state)
{
	state->player_col = state->map.start_col;
	state->player_row = state->map.start_row;
	state->facing = FACE_DOWN;
	state->steps = 0;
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

	if (state->map.tiles[nr][nc] == TILE_END) {
		state->choice = CHOICE_RESTART;
		state->phase = PHASE_CLEARED;
	}
}

static void handle_playing(GameState *state, BYTE vk)
{
	switch (vk) {
	case 'W':
		state->facing = FACE_UP;
		try_move(state, 0, -1);
		break;
	case 'S':
		state->facing = FACE_DOWN;
		try_move(state, 0, 1);
		break;
	case 'A':
		state->facing = FACE_LEFT;
		try_move(state, -1, 0);
		break;
	case 'D':
		state->facing = FACE_RIGHT;
		try_move(state, 1, 0);
		break;
	default:
		break;
	}
}

static void handle_cleared(GameState *state, BYTE vk)
{
	switch (vk) {
	case VK_LEFT:
		state->choice = CHOICE_EXIT;
		break;
	case VK_RIGHT:
		state->choice = CHOICE_RESTART;
		break;
	case VK_RETURN:
		if (state->choice == CHOICE_EXIT)
			state->quit = 1;
		else
			game_reset(state);
		break;
	default:
		break;
	}
}

void input_handle(GameState *state)
{
	ExMessage msg;

	while (peekmessage(&msg, EX_KEY)) {
		if (msg.message == WM_KEYUP) {
			s_key_down[msg.vkcode] = 0;
			continue;
		}
		if (msg.message != WM_KEYDOWN)
			continue;
		if (s_key_down[msg.vkcode])
			continue;

		s_key_down[msg.vkcode] = 1;

		if (state->phase == PHASE_PLAYING)
			handle_playing(state, msg.vkcode);
		else if (state->phase == PHASE_CLEARED)
			handle_cleared(state, msg.vkcode);
		else if (msg.vkcode == VK_RETURN)
			state->quit = 1;
	}
}
