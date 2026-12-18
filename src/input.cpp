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

/* 圆环背包：左右键按下时命中的槽位，用于抬起时判断是否仍在同一槽位 */
static int s_slot_pressed = -1;
static int s_discard_pressed = -1;

/* 传送门选点：左键按下时命中的目标格 */
static int s_target_pressed_col = -1;
static int s_target_pressed_row = -1;

/* 传送门选点期间锁住 Tab，避免选点结束后因 Tab 仍按住而立刻重新打开背包 */
static int s_tab_locked = 0;

static int poll_key_edge(int vk, int foreground)
{
	int raw = (GetAsyncKeyState(vk) & 0x8000) != 0;
	int edge = raw && !s_key_prev[vk] && foreground;

	s_key_prev[vk] = (unsigned char)(raw ? 1 : 0);
	return edge;
}

static void get_mouse_pos(int *mx, int *my)
{
	POINT pt;

	pt.x = 0;
	pt.y = 0;
	GetCursorPos(&pt);
	ScreenToClient(GetHWnd(), &pt);
	*mx = (int)pt.x;
	*my = (int)pt.y;
}

static void start_gray_open(GameState *state, double from)
{
	state->gray_trans = GRAY_TRANS_OPENING;
	state->gray_trans_from = from;
	state->gray_trans_start = GetTickCount();
}

static void start_gray_close(GameState *state, double from)
{
	state->gray_trans = GRAY_TRANS_CLOSING;
	state->gray_trans_from = from;
	state->gray_trans_start = GetTickCount();
}

void game_reset(GameState *state)
{
	int r, c;
	int i;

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

	for (i = 0; i < BACKPACK_SLOTS; i++)
		state->backpack[i] = ITEM_NONE;
	state->magnet_uses = 0;
	state->selected_slot = -1;
	state->backpack_open = 0;
	state->portal_targeting = 0;
	state->portal_pending_slot = -1;
	state->portal_hover_col = -1;
	state->portal_hover_row = -1;
	state->notice_until = 0;
	state->gray_trans = GRAY_TRANS_NONE;
	state->gray_trans_start = 0;
	state->gray_trans_from = 0.0;
	state->move_anim_start = 0;

	s_mouse_pressed = -1;
	s_slot_pressed = -1;
	s_discard_pressed = -1;
	s_target_pressed_col = -1;
	s_target_pressed_row = -1;
	s_tab_locked = 0;
}

static int find_empty_slot(const GameState *state)
{
	int i;

	for (i = 0; i < BACKPACK_SLOTS; i++)
		if (state->backpack[i] == ITEM_NONE)
			return i;

	return -1;
}

static void collect_coin_at(GameState *state, int c, int r)
{
	if (state->map.tiles[r][c] == TILE_COIN) {
		state->map.tiles[r][c] = TILE_EMPTY;
		state->coins_collected++;
	}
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
	state->move_anim_start = GetTickCount();

	collect_coin_at(state, nc, nr);

	if (state->map.tiles[nr][nc] == TILE_END) {
		state->choice = CHOICE_RESTART;
		state->phase = PHASE_CLEARED;
		state->backpack_open = 0;
		state->selected_slot = -1;
	}
}

static void try_pickup(GameState *state)
{
	int item = tile_to_item(state->map.tiles[state->player_row][state->player_col]);
	int slot;

	if (item == ITEM_NONE)
		return;

	slot = find_empty_slot(state);
	if (slot < 0) {
		state->notice_until = GetTickCount() + 1500;
		return;
	}

	state->backpack[slot] = item;
	state->map.tiles[state->player_row][state->player_col] = TILE_EMPTY;
	state->notice_until = 0;
}

static void use_magnet(GameState *state)
{
	int side = 5 + state->magnet_uses;
	int half_low = side / 2;
	int half_high = side - 1 - half_low;
	int dr, dc;

	for (dr = -half_low; dr <= half_high; dr++)
		for (dc = -half_low; dc <= half_high; dc++) {
			int c = state->player_col + dc;
			int r = state->player_row + dr;

			if (c < 0 || c >= COLS || r < 0 || r >= ROWS)
				continue;
			collect_coin_at(state, c, r);
		}

	state->magnet_uses++;
}

static void use_slot_item(GameState *state, int slot)
{
	int item = state->backpack[slot];

	if (item == ITEM_NONE)
		return;

	if (item == ITEM_MAGNET) {
		use_magnet(state);
		state->backpack[slot] = ITEM_NONE;
	} else if (item == ITEM_PORTAL) {
		state->backpack[slot] = ITEM_NONE;
		state->portal_pending_slot = slot;
		state->portal_targeting = 1;
		state->portal_hover_col = -1;
		state->portal_hover_row = -1;
		state->backpack_open = 0;
		state->selected_slot = -1;
		state->gray_trans = GRAY_TRANS_NONE;
		state->gray_trans_from = 0.0;
		s_tab_locked = 1;
		s_slot_pressed = -1;
		s_discard_pressed = -1;
	}
}

/* 丢弃到玩家当前所站空地；不在空地时静默忽略 */
static void discard_slot_item(GameState *state, int slot)
{
	int item = state->backpack[slot];

	if (item == ITEM_NONE)
		return;

	if (state->map.tiles[state->player_row][state->player_col] != TILE_EMPTY)
		return;

	state->map.tiles[state->player_row][state->player_col] = item_to_tile(item);
	state->backpack[slot] = ITEM_NONE;
}

static void do_portal(GameState *state, int c, int r)
{
	state->player_col = c;
	state->player_row = r;
	state->steps++;
	state->move_anim_start = GetTickCount();

	collect_coin_at(state, c, r);

	state->portal_targeting = 0;
	state->portal_pending_slot = -1;
	state->portal_hover_col = -1;
	state->portal_hover_row = -1;
	state->backpack_open = 0;
	state->selected_slot = -1;
	s_target_pressed_col = -1;
	s_target_pressed_row = -1;
	/* 传送成功后退出道具模式，复用同心圆收缩过渡恢复彩色 */
	start_gray_close(state, GRAY_MAX_RADIUS);

	if (state->map.tiles[r][c] == TILE_END) {
		state->choice = CHOICE_RESTART;
		state->phase = PHASE_CLEARED;
	}
}

static void cancel_portal(GameState *state)
{
	int slot = state->portal_pending_slot;

	if (slot >= 0 && slot < BACKPACK_SLOTS && state->backpack[slot] == ITEM_NONE)
		state->backpack[slot] = ITEM_PORTAL;

	state->portal_targeting = 0;
	state->portal_pending_slot = -1;
	state->portal_hover_col = -1;
	state->portal_hover_row = -1;
	s_target_pressed_col = -1;
	s_target_pressed_row = -1;

	/* 取消选点：仍按住 Tab 时回到圆环并保持全屏黑白，否则从全屏收缩恢复彩色 */
	if ((GetAsyncKeyState(VK_TAB) & 0x8000) != 0) {
		state->backpack_open = 1;
		state->gray_trans = GRAY_TRANS_NONE;
		state->gray_trans_from = 0.0;
	} else {
		state->backpack_open = 0;
		start_gray_close(state, GRAY_MAX_RADIUS);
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

/* 游玩阶段的鼠标交互：圆环背包的悬停/使用/丢弃，以及传送门选点 */
static void handle_play_mouse(GameState *state, const ExMessage *msg)
{
	int slot;

	if (state->portal_targeting) {
		int map_x = msg->x - camera_offset_x(state);
		int map_y = msg->y - camera_offset_y(state);
		int in_map = (map_x >= 0 && map_x < MAP_PIXEL_W &&
			map_y >= 0 && map_y < MAP_PIXEL_H);
		int c = in_map ? map_x / CELL_SIZE : -1;
		int r = in_map ? map_y / CELL_SIZE : -1;

		if (msg->message == WM_LBUTTONDOWN) {
			if (in_map && portal_target_valid(state, c, r)) {
				s_target_pressed_col = c;
				s_target_pressed_row = r;
			} else {
				s_target_pressed_col = -1;
				s_target_pressed_row = -1;
			}
		} else if (msg->message == WM_LBUTTONUP) {
			if (s_target_pressed_col >= 0 && in_map &&
				c == s_target_pressed_col && r == s_target_pressed_row &&
				portal_target_valid(state, c, r))
				do_portal(state, c, r);
			s_target_pressed_col = -1;
			s_target_pressed_row = -1;
		} else if (msg->message == WM_RBUTTONDOWN) {
			cancel_portal(state);
		}
		return;
	}

	if (!state->backpack_open) {
		s_slot_pressed = -1;
		s_discard_pressed = -1;
		return;
	}

	slot = backpack_hit_slot(msg->x, msg->y);

	if (msg->message == WM_LBUTTONDOWN) {
		s_slot_pressed = slot;
		if (slot >= 0)
			state->selected_slot = slot;
	} else if (msg->message == WM_LBUTTONUP) {
		if (s_slot_pressed >= 0 && slot == s_slot_pressed)
			use_slot_item(state, slot);
		s_slot_pressed = -1;
	} else if (msg->message == WM_RBUTTONDOWN) {
		s_discard_pressed = slot;
	} else if (msg->message == WM_RBUTTONUP) {
		if (s_discard_pressed >= 0 && slot == s_discard_pressed)
			discard_slot_item(state, slot);
		s_discard_pressed = -1;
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
	int mx, my;

	/* 抽取消息，保证 EasyX 窗口的消息队列正常流转，同时处理鼠标交互 */
	while (peekmessage(&msg, EX_MOUSE | EX_KEY)) {
		if (state->phase == PHASE_CLEARED)
			handle_mouse(state, &msg);
		else if (state->phase == PHASE_PLAYING)
			handle_play_mouse(state, &msg);
	}

	if (state->phase != PHASE_CLEARED)
		s_mouse_pressed = -1;

	foreground = (GetForegroundWindow() == GetHWnd());

	if (state->phase == PHASE_PLAYING) {
		int tab_down = foreground && (GetAsyncKeyState(VK_TAB) & 0x8000) != 0;
		int closing;

		if (state->gray_trans == GRAY_TRANS_CLOSING && !gray_transition_closing(state)) {
			state->gray_trans = GRAY_TRANS_NONE;
			state->gray_trans_from = 0.0;
		}
		closing = gray_transition_closing(state);

		if (state->portal_targeting) {
			if (!tab_down)
				s_tab_locked = 0;
		} else if (closing) {
			/* 收起过渡期间锁定移动、拾取与圆环交互；再次按 Tab 可从当前半径反向扩散 */
			if (!tab_down) {
				s_tab_locked = 0;
			} else if (!s_tab_locked) {
				start_gray_open(state, gray_transition_radius(state));
				state->backpack_open = 1;
				closing = 0;
			}
		} else if (tab_down) {
			if (!s_tab_locked && !state->backpack_open) {
				double from = (state->gray_trans == GRAY_TRANS_OPENING)
					? gray_transition_radius(state) : GRAY_RING_RADIUS;
				start_gray_open(state, from);
				state->backpack_open = 1;
			}
		} else {
			s_tab_locked = 0;
			if (state->backpack_open) {
				double from = (state->gray_trans == GRAY_TRANS_OPENING)
					? gray_transition_radius(state) : GRAY_MAX_RADIUS;
				state->backpack_open = 0;
				state->selected_slot = -1;
				s_slot_pressed = -1;
				s_discard_pressed = -1;
				start_gray_close(state, from);
				closing = 1;
			}
		}

		get_mouse_pos(&mx, &my);

		if (state->portal_targeting) {
			int map_x = mx - camera_offset_x(state);
			int map_y = my - camera_offset_y(state);

			state->backpack_open = 0;
			state->selected_slot = -1;
			if (map_x >= 0 && map_x < MAP_PIXEL_W &&
				map_y >= 0 && map_y < MAP_PIXEL_H) {
				int c = map_x / CELL_SIZE;
				int r = map_y / CELL_SIZE;

				if (portal_target_valid(state, c, r)) {
					state->portal_hover_col = c;
					state->portal_hover_row = r;
				} else {
					state->portal_hover_col = -1;
					state->portal_hover_row = -1;
				}
			} else {
				state->portal_hover_col = -1;
				state->portal_hover_row = -1;
			}

			if (poll_key_edge(VK_ESCAPE, foreground))
				cancel_portal(state);
		} else if (state->backpack_open) {
			state->selected_slot = backpack_hit_slot(mx, my);
		} else {
			state->selected_slot = -1;
			if (!closing && !gray_transition_closing(state)) {
				for (i = 0; i < 8; i++) {
					if (poll_key_edge(play_keys[i], foreground))
						handle_playing(state, play_keys[i]);
				}
				if (poll_key_edge('F', foreground))
					try_pickup(state);
			}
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
