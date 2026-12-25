#include <raylib.h>
#include <stdio.h>

#include "game.h"
#include "map.h"
#include "input.h"
#include "render.h"
#include "platform.h"
#include "audio.h"

/* 鼠标交互事件：由 raylib 每帧输入轮询转换为 UI 可消费的离散事件 */
typedef enum {
	UI_MOUSE_MOVE = 0,
	UI_MOUSE_LBUTTON_DOWN,
	UI_MOUSE_LBUTTON_UP,
	UI_MOUSE_RBUTTON_DOWN,
	UI_MOUSE_RBUTTON_UP,
	UI_MOUSE_WHEEL
} UiMouseEventType;

typedef struct {
	UiMouseEventType type;
	int x;
	int y;
	int wheel;
} UiMouseEvent;

/* 记录上一帧鼠标位置，仅在移动时派发悬停事件，避免静止鼠标覆盖键盘选中 */
static int s_mouse_prev_x = -100000;
static int s_mouse_prev_y = -100000;

/* 记录鼠标左键按下时命中的按钮，用于抬起时判断是否仍在同一按钮上 */
static int s_mouse_pressed = -1;

/* 左上角菜单图标：左键按下时是否命中 */
static int s_menu_pressed = -1;

/* 圆环背包：左右键按下时命中的槽位，用于抬起时判断是否仍在同一槽位 */
static int s_slot_pressed = -1;
static int s_discard_pressed = -1;

/* 传送门选点：左键按下时命中的目标格 */
static int s_target_pressed_col = -1;
static int s_target_pressed_row = -1;

/* 传送门选点期间锁住 Tab，避免选点结束后因 Tab 仍按住而立刻重新打开背包 */
static int s_tab_locked = 0;

/* 普通移动交替播放两种脚步；菜单音量条左键按下时命中的档位 */
static int s_step_toggle = 0;
static int s_pause_volume_pressed = -1;

static int poll_key_edge(int key, int foreground)
{
	int alt_down = (key == KEY_ENTER) &&
		(IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT));

	return foreground && !alt_down && IsKeyPressed(key);
}

/* 全局音量/静音快捷键：所有界面与失败动画/结算期间均可使用 */
static void handle_audio_shortcuts(int foreground)
{
	if (poll_key_edge('M', foreground)) {
		audio_toggle_mute();
		audio_play(SOUND_UI_CONFIRM);
	}
	if (poll_key_edge(KEY_MINUS, foreground)) {
		if (audio_volume_step(-1))
			audio_play(SOUND_UI_MOVE);
		else
			audio_play(SOUND_UI_DENY);
	}
	if (poll_key_edge(KEY_EQUAL, foreground)) {
		if (audio_volume_step(1))
			audio_play(SOUND_UI_MOVE);
		else
			audio_play(SOUND_UI_DENY);
	}
}

static void get_mouse_pos(int *mx, int *my)
{
	Vector2 mp = GetMousePosition();

	screen_to_logical((int)mp.x, (int)mp.y, mx, my);
}

static void reset_pointer_state(void)
{
	s_mouse_pressed = -1;
	s_menu_pressed = -1;
	s_slot_pressed = -1;
	s_discard_pressed = -1;
	s_target_pressed_col = -1;
	s_target_pressed_row = -1;
	s_pause_volume_pressed = -1;
}

static void start_gray_open(GameState *state, double from)
{
	state->gray_trans = GRAY_TRANS_OPENING;
	state->gray_trans_from = from;
	state->gray_trans_start = platform_now_ms();
	audio_play(SOUND_TRANSITION);
}

static void start_gray_close(GameState *state, double from)
{
	state->gray_trans = GRAY_TRANS_CLOSING;
	state->gray_trans_from = from;
	state->gray_trans_start = platform_now_ms();
	audio_play(SOUND_TRANSITION);
}

static void start_ring_open(GameState *state, double from)
{
	state->ring_anim = RING_ANIM_OPENING;
	state->ring_anim_from = from;
	state->ring_anim_start = platform_now_ms();
}

static void start_ring_close(GameState *state, double from)
{
	state->ring_anim = RING_ANIM_CLOSING;
	state->ring_anim_from = from;
	state->ring_anim_start = platform_now_ms();
}

static void clear_ring_anim(GameState *state)
{
	state->ring_anim = RING_ANIM_NONE;
	state->ring_anim_start = 0;
	state->ring_anim_from = 0.0;
}

static void clear_portal_anim(GameState *state)
{
	state->portal_anim = PORTAL_ANIM_NONE;
	state->portal_anim_start = 0;
	state->portal_src_col = 0;
	state->portal_src_row = 0;
	state->portal_dst_col = 0;
	state->portal_dst_row = 0;
}

static void ring_anim_advance(GameState *state)
{
	unsigned long elapsed;

	if (state->ring_anim == RING_ANIM_OPENING) {
		elapsed = (unsigned long)(platform_now_ms() - state->ring_anim_start);
		if (elapsed >= (unsigned long)RING_OPEN_MS)
			clear_ring_anim(state);
	} else if (state->ring_anim == RING_ANIM_CLOSING) {
		elapsed = (unsigned long)(platform_now_ms() - state->ring_anim_start);
		if (elapsed >= (unsigned long)RING_CLOSE_MS)
			clear_ring_anim(state);
	}
}

static void reset_level_state(GameState *state)
{
	int r, c;
	int i;

	for (r = 0; r < state->map.rows; r++)
		for (c = 0; c < state->map.cols; c++)
			state->map.tiles[r][c] = state->map.original[r][c];

	state->player_col = state->map.start_col;
	state->player_row = state->map.start_row;
	state->facing = FACE_DOWN;
	state->steps = 0;
	state->coins_collected = 0;
	state->choice = CHOICE_RESTART;
	state->run_stars = 0;
	state->fail_reason = FAIL_REASON_STEP_LIMIT;
	state->fail_anim_start = 0;
	state->keys_held = 0;
	state->push_start = 0;
	state->push_active = 0;
	state->push_from_col = 0;
	state->push_from_row = 0;
	state->push_to_col = 0;
	state->push_to_row = 0;
	state->push_destroyed = 0;
	state->door_anim_active = 0;
	state->door_anim_start = 0;
	state->door_anim_col = 0;
	state->door_anim_row = 0;
	state->door_notice_until = 0;
	state->door_bump_active = 0;
	state->door_bump_start = 0;
	state->door_bump_col = 0;
	state->door_bump_row = 0;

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
	clear_ring_anim(state);
	clear_portal_anim(state);
	state->move_anim_start = 0;
	state->move_active = 0;
	state->move_from_x = 0.0;
	state->move_from_y = 0.0;
	state->move_start = 0;
	state->cam_x = state->player_col * CELL_SIZE + CELL_SIZE / 2.0;
	state->cam_y = state->player_row * CELL_SIZE + CELL_SIZE / 2.0;
	state->cam_tick = platform_now_ms();
	state->magnet_fly_count = 0;
	state->magnet_fly_start = 0;
	state->play_menu_hover = 0;
	state->fog_clear_phase = FOG_CLEAR_NONE;
	state->fog_clear_phase_start = 0;
	state->fog_clear_open_ms = FOG_CLEAR_OPEN_MS;
	state->fog_clear_hold_ms = FOG_CLEAR_HOLD_MS;
	state->fog_clear_from_radius = (double)FOG_VIEW_RADIUS;
	state->pause_choice = PAUSE_RESUME;
	state->pause_tick = 0;

	reset_pointer_state();
	s_tab_locked = 0;
}

/* 开始进关开场过渡：先播放石门合拢动画并保留当前屏幕内容，闭合后再应用待执行的新关卡或重置 */
static void begin_intro_transition(GameState *state, int action, int level_index)
{
	if (state->intro_stage != INTRO_STAGE_NONE)
		return;
	state->intro_stage = INTRO_STAGE_CLOSING;
	state->intro_start = platform_now_ms();
	state->intro_pending_action = action;
	state->intro_pending_level = level_index;
	/* 清空触发进关的按键队列，避免下一帧被开场动画当作跳过输入 */
	while (GetKeyPressed() != 0)
		;
}

void game_reset(GameState *state)
{
	begin_intro_transition(state, INTRO_PENDING_RESET, state->current_level);
}

/* 结束进关开场动画，解锁游玩阶段并把镜头计时对齐当前时刻 */
static void finish_level_intro(GameState *state)
{
	if (state->intro_stage == INTRO_STAGE_NONE)
		return;
	state->intro_stage = INTRO_STAGE_NONE;
	state->intro_pending_action = INTRO_PENDING_NONE;
	state->phase = PHASE_PLAYING;
	state->cam_tick = platform_now_ms();
	state->play_menu_hover = 0;
}

/* 开场动画跳过检测：任意键或鼠标左右键点击均可跳过，全局音量快捷键仅调整音量不跳过 */
static int intro_skip_pressed(int foreground)
{
	int skip = 0;
	int key;

	if (!foreground)
		return 0;
	while ((key = GetKeyPressed()) != 0) {
		if (key != 'M' && key != KEY_MINUS && key != KEY_EQUAL)
			skip = 1;
	}
	if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
		skip = 1;
	return skip;
}

static int default_select_choice(const GameState *state)
{
	int i;

	for (i = 0; i < state->level_count; i++) {
		if (state->levels[i].unlocked && !state->levels[i].cleared)
			return i;
	}
	for (i = 0; i < state->level_count; i++) {
		if (state->levels[i].unlocked)
			return i;
	}
	return 0;
}

static int last_unlocked_index(const GameState *state)
{
	int i;
	int last = 0;

	for (i = 0; i < state->level_count; i++) {
		if (state->levels[i].unlocked)
			last = i;
	}
	return last;
}

static int select_max_scroll(const GameState *state)
{
	int total_rows = (state->level_count + LEVEL_CARD_COLS - 1) / LEVEL_CARD_COLS;
	int max_scroll = total_rows - LEVEL_VISIBLE_ROWS;

	return max_scroll > 0 ? max_scroll : 0;
}

static void select_clamp_scroll(GameState *state)
{
	int max_scroll = select_max_scroll(state);

	if (state->select_scroll_row < 0)
		state->select_scroll_row = 0;
	if (state->select_scroll_row > max_scroll)
		state->select_scroll_row = max_scroll;
}

static void select_ensure_visible(GameState *state, int index)
{
	int row;

	if (index < 0 || index >= state->level_count)
		return;
	row = index / LEVEL_CARD_COLS;
	if (row < state->select_scroll_row)
		state->select_scroll_row = row;
	else if (row >= state->select_scroll_row + LEVEL_VISIBLE_ROWS)
		state->select_scroll_row = row - LEVEL_VISIBLE_ROWS + 1;
	select_clamp_scroll(state);
}

static void select_scroll_by(GameState *state, int delta)
{
	state->select_scroll_row += delta;
	select_clamp_scroll(state);
}

static void clear_session_flags(GameState *state)
{
	state->backpack_open = 0;
	state->selected_slot = -1;
	state->portal_targeting = 0;
	state->portal_pending_slot = -1;
	state->portal_hover_col = -1;
	state->portal_hover_row = -1;
	state->gray_trans = GRAY_TRANS_NONE;
	state->gray_trans_start = 0;
	state->gray_trans_from = 0.0;
	clear_ring_anim(state);
	clear_portal_anim(state);
	s_tab_locked = 0;
}

static void switch_screen(GameState *state, AppScreen screen)
{
	state->screen = screen;
	reset_pointer_state();
	clear_session_flags(state);
	state->select_scroll_drag = 0;
	state->select_scroll_grab = 0;
}

static void go_splash(GameState *state)
{
	switch_screen(state, SCREEN_SPLASH);
	state->phase = PHASE_PLAYING;
	state->splash_choice = SPLASH_START;
}

/* preserve=1 时保留上次选中与滚动位置（从局内返回），否则定位到默认推荐关卡 */
static void go_level_select(GameState *state, int preserve)
{
	switch_screen(state, SCREEN_LEVEL_SELECT);
	state->phase = PHASE_PLAYING;
	if (!preserve) {
		int row;

		state->select_choice = default_select_choice(state);
		row = state->select_choice / LEVEL_CARD_COLS;
		state->select_scroll_row = row - LEVEL_VISIBLE_ROWS / 2;
		if (state->select_scroll_row < 0)
			state->select_scroll_row = 0;
		select_clamp_scroll(state);
	} else {
		select_clamp_scroll(state);
		if (state->select_choice >= 0 && state->select_choice < state->level_count)
			select_ensure_visible(state, state->select_choice);
	}
}

/* 石门完全闭合（或被跳过）时应用待执行的新关卡或重置，随后展开露出新关卡画面 */
static void apply_pending_intro_transition(GameState *state)
{
	if (state->intro_pending_action == INTRO_PENDING_ENTER_LEVEL) {
		int index = state->intro_pending_level;

		if (index >= 0 && index < state->level_count) {
			state->current_level = index;
			switch_screen(state, SCREEN_GAME);
			state->map = state->intro_pending_map;
			state->map_status = state->intro_pending_map_status;
			state->fatal_from_select = 0;
			reset_level_state(state);
			state->phase = PHASE_INTRO;
		}
	} else if (state->intro_pending_action == INTRO_PENDING_RESET) {
		reset_level_state(state);
		state->phase = PHASE_INTRO;
	}
	state->intro_pending_action = INTRO_PENDING_NONE;
}

static void enter_level(GameState *state, int index)
{
	if (index < 0 || index >= state->level_count)
		return;

	/* 先预加载地图校验，加载失败直接进入异常页，不播放开场动画 */
	state->intro_pending_map_status = map_load(&state->intro_pending_map,
		state->levels[index].map_path, state->levels[index].map_type);
	if (state->intro_pending_map_status != MAP_OK) {
		state->current_level = index;
		switch_screen(state, SCREEN_GAME);
		state->map_status = state->intro_pending_map_status;
		state->fatal_from_select = 1;
		state->phase = PHASE_FATAL;
		audio_play(SOUND_ERROR);
		return;
	}

	begin_intro_transition(state, INTRO_PENDING_ENTER_LEVEL, index);
	audio_play(SOUND_LEVEL_START);
}

/* 到达终点：更新解锁与最佳成绩并立即写回存档 */
static void on_level_cleared(GameState *state)
{
	LevelInfo *lv;
	int next_exists;
	int stars;

	state->phase = PHASE_CLEARED;
	state->backpack_open = 0;
	state->selected_slot = -1;
	state->portal_targeting = 0;
	state->portal_pending_slot = -1;
	clear_ring_anim(state);
	clear_portal_anim(state);
	reset_pointer_state();

	stars = 1;
	if (state->current_level >= 0 && state->current_level < state->level_count) {
		lv = &state->levels[state->current_level];
		stars = level_stars_for(state->steps, state->coins_collected,
			state->map.coin_total, lv->target_steps);
		state->run_stars = stars;
		if (!lv->cleared) {
			lv->cleared = 1;
			lv->best_steps = state->steps;
			lv->best_coins = state->coins_collected;
			lv->best_stars = stars;
		} else {
			if (state->steps < lv->best_steps)
				lv->best_steps = state->steps;
			if (state->coins_collected > lv->best_coins)
				lv->best_coins = state->coins_collected;
			if (stars > lv->best_stars)
				lv->best_stars = stars;
		}
		levels_refresh_unlocks(state->levels, state->level_count);
		save_write(state->levels, state->level_count);
	} else {
		state->run_stars = stars;
	}

	next_exists = state->current_level + 1 < state->level_count;
	state->choice = next_exists ? CHOICE_NEXT : CHOICE_RESTART;
	audio_play(SOUND_CLEAR);
	audio_set_duck(0.35f, 1200);
}

/* 失败（步数超限或踩中荆棘）：锁定交互并播放藤蔓吞噬动画，结束后进入失败结算 */
static void start_level_failed(GameState *state, int reason)
{
	unsigned long now = platform_now_ms();

	state->phase = PHASE_FAILING;
	state->fail_reason = reason;
	state->fail_anim_start = now;
	state->push_start = 0;
	state->push_active = 0;
	state->push_from_col = 0;
	state->push_from_row = 0;
	state->push_to_col = 0;
	state->push_to_row = 0;
	state->push_destroyed = 0;
	state->door_anim_active = 0;
	state->door_anim_start = 0;
	state->door_notice_until = 0;
	state->door_bump_active = 0;
	state->door_bump_start = 0;
	state->backpack_open = 0;
	state->selected_slot = -1;
	state->portal_targeting = 0;
	state->portal_pending_slot = -1;
	state->portal_hover_col = -1;
	state->portal_hover_row = -1;
	state->play_menu_hover = 0;
	state->move_active = 0;
	state->move_start = 0;
	state->move_anim_start = 0;
	state->gray_trans = GRAY_TRANS_NONE;
	state->gray_trans_start = 0;
	state->gray_trans_from = 0.0;
	clear_ring_anim(state);
	clear_portal_anim(state);
	state->cam_x = state->player_col * CELL_SIZE + CELL_SIZE / 2.0;
	state->cam_y = state->player_row * CELL_SIZE + CELL_SIZE / 2.0;
	state->cam_tick = now;
	reset_pointer_state();
	s_tab_locked = 0;
	if (reason == FAIL_REASON_THORN)
		audio_play(SOUND_FAIL_THORN);
	else
		audio_play(SOUND_FAIL_STEP_LIMIT);
	audio_set_duck(0.35f, 1200);
}

static void finish_fail_anim(GameState *state)
{
	state->phase = PHASE_FAILED;
	state->choice = FAIL_CHOICE_RESTART;
}

static int over_step_limit(const GameState *state)
{
	const LevelInfo *lv;

	if (state->current_level < 0 || state->current_level >= state->level_count)
		return 0;
	lv = &state->levels[state->current_level];
	return lv->step_limit > 0 && state->steps >= lv->step_limit;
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

/* 移动到达当前逻辑格后的效果：踏入终点优先结算，自动拾取石钥，踩中荆棘陷阱失败，收集金币 */
static void finish_arrival_effects(GameState *state)
{
	int c = state->player_col;
	int r = state->player_row;
	char tile = state->map.tiles[r][c];

	if (tile == TILE_END) {
		on_level_cleared(state);
		return;
	}
	if (tile == TILE_KEY) {
		state->map.tiles[r][c] = TILE_EMPTY;
		state->keys_held++;
		audio_play(SOUND_KEY_PICKUP);
	}
	if (tile == TILE_THORN) {
		start_level_failed(state, FAIL_REASON_THORN);
		return;
	}
	if (tile == TILE_COIN) {
		audio_play(SOUND_COIN);
		collect_coin_at(state, c, r);
	}
}

/* 普通移动：逻辑位置立即更新，渲染位置在 MOVE_ANIM_MS 内滑动到目标格；
   移动中可连续输入，开始下一格前先结算上一格的到达效果 */
static void try_move(GameState *state, int dc, int dr)
{
	int nc = state->player_col + dc;
	int nr = state->player_row + dr;
	unsigned long now;
	double from_x, from_y;
	char target;
	int push_boulder = 0;

	if (state->phase != PHASE_PLAYING)
		return;
	if (nc < 0 || nc >= state->map.cols || nr < 0 || nr >= state->map.rows) {
		audio_play(SOUND_WALL_BUMP);
		return;
	}

	target = state->map.tiles[nr][nc];
	if (target == TILE_WALL) {
		audio_play(SOUND_WALL_BUMP);
		return;
	}

	now = platform_now_ms();
	player_render_center(state, now, &from_x, &from_y);

	if (state->move_active) {
		finish_arrival_effects(state);
		if (state->phase != PHASE_PLAYING) {
			state->move_active = 0;
			state->move_start = 0;
			state->cam_x = state->player_col * CELL_SIZE + CELL_SIZE / 2.0;
			state->cam_y = state->player_row * CELL_SIZE + CELL_SIZE / 2.0;
			state->cam_tick = now;
			return;
		}
	}

	/* 先判定本次操作是否为有效移动：推不动石墩或无石钥撞门都不计步、不触发失败 */
	if (target == TILE_BOULDER) {
		int bc = nc + dc;
		int br = nr + dr;
		char dest;

		if (bc < 0 || bc >= state->map.cols || br < 0 || br >= state->map.rows) {
			audio_play(SOUND_WALL_BUMP);
			return;
		}
		dest = state->map.tiles[br][bc];
		if (dest != TILE_EMPTY && dest != TILE_THORN) {
			audio_play(SOUND_WALL_BUMP);
			return;
		}
		push_boulder = 1;
	} else if (target == TILE_DOOR) {
		if (state->keys_held <= 0) {
			unsigned long bump_now = platform_now_ms();

			/* 无石钥撞门：原地不动并提示需要拾取石钥开锁，同时让石门短暂抖动红闪 */
			state->door_notice_until = bump_now + 1500;
			state->door_bump_active = 1;
			state->door_bump_start = bump_now;
			state->door_bump_col = nc;
			state->door_bump_row = nr;
			audio_play(SOUND_DOOR_BUMP);
			return;
		}
	}

	/* 步数已达上限时，再走一步有效移动即判定失败，不移动、不推墩、不消耗石钥 */
	if (over_step_limit(state)) {
		start_level_failed(state, FAIL_REASON_STEP_LIMIT);
		return;
	}

	if (push_boulder) {
		int bc = nc + dc;
		int br = nr + dr;
		int crushed = (state->map.tiles[br][bc] == TILE_THORN);

		/* 石墩沿同方向移动或与荆棘同归于尽，玩家走入石墩原格 */
		state->map.tiles[nr][nc] = TILE_EMPTY;
		if (crushed) {
			state->map.tiles[br][bc] = TILE_EMPTY;
		} else {
			state->map.tiles[br][bc] = TILE_BOULDER;
		}
		state->push_active = 1;
		state->push_start = now;
		state->push_from_col = nc;
		state->push_from_row = nr;
		state->push_to_col = bc;
		state->push_to_row = br;
		state->push_destroyed = crushed;
		audio_play(crushed ? SOUND_BOULDER_BREAK : SOUND_BOULDER_PUSH);
	} else if (target == TILE_DOOR) {
		/* 持石钥走入符文石门：消耗 1 把石钥并开启该格，播放开门动画 */
		state->keys_held--;
		state->map.tiles[nr][nc] = TILE_EMPTY;
		state->door_notice_until = 0;
		state->door_bump_active = 0;
		state->door_bump_start = 0;
		state->door_anim_active = 1;
		state->door_anim_start = now;
		state->door_anim_col = nc;
		state->door_anim_row = nr;
		audio_play(SOUND_DOOR_UNLOCK);
	}

	if (!push_boulder && target != TILE_DOOR) {
		audio_play(s_step_toggle ? SOUND_STEP_2 : SOUND_STEP_1);
		s_step_toggle = !s_step_toggle;
	}
	state->player_col = nc;
	state->player_row = nr;
	state->steps++;
	state->move_anim_start = now;
	state->move_active = 1;
	state->move_from_x = from_x;
	state->move_from_y = from_y;
	state->move_start = now;
}

/* 推进移动动画与镜头缓动：到达后触发金币/终点效果；暂停期间不调用 */
static void update_movement(GameState *state, unsigned long now)
{
	double px, py;
	double dt, alpha;
	double dx, dy, dist;

	/* 推动动画与压毁碎屑结束后清理推动状态 */
	if (state->push_active && state->push_start != 0 && now >= state->push_start) {
		unsigned long total = (unsigned long)MOVE_ANIM_MS +
			(state->push_destroyed ? 200UL : 0UL);

		if (now - state->push_start >= total) {
			state->push_active = 0;
			state->push_start = 0;
		}
	}

	/* 符文石门开启动画结束后清理状态 */
	if (state->door_anim_active && state->door_anim_start != 0 &&
		now >= state->door_anim_start &&
		now - state->door_anim_start >= (unsigned long)DOOR_UNLOCK_MS) {
		state->door_anim_active = 0;
		state->door_anim_start = 0;
	}

	/* 无钥撞门抖动/红闪结束后清理状态 */
	if (state->door_bump_active && state->door_bump_start != 0 &&
		now >= state->door_bump_start &&
		now - state->door_bump_start >= (unsigned long)DOOR_BUMP_MS) {
		state->door_bump_active = 0;
		state->door_bump_start = 0;
	}

	if (state->move_active && state->move_start != 0 &&
		now >= state->move_start &&
		now - state->move_start >= (unsigned long)MOVE_ANIM_MS) {
		state->move_active = 0;
		state->move_start = 0;
		finish_arrival_effects(state);
		if (state->phase != PHASE_PLAYING) {
			state->cam_x = state->player_col * CELL_SIZE + CELL_SIZE / 2.0;
			state->cam_y = state->player_row * CELL_SIZE + CELL_SIZE / 2.0;
			state->cam_tick = now;
			return;
		}
	}

	player_render_center(state, now, &px, &py);
	if (state->cam_tick == 0) {
		state->cam_x = px;
		state->cam_y = py;
		state->cam_tick = now;
		return;
	}

	dt = (double)(now - state->cam_tick);
	if (dt <= 0.0)
		return;
	if (dt > 100.0)
		dt = 100.0;
	state->cam_tick = now;

	alpha = 1.0 - exp(-dt / CAM_FOLLOW_TAU_MS);
	state->cam_x += (px - state->cam_x) * alpha;
	state->cam_y += (py - state->cam_y) * alpha;

	/* 连续快速移动时限制镜头最大滞后，避免主角偏离屏幕中心过远 */
	dx = px - state->cam_x;
	dy = py - state->cam_y;
	dist = sqrt(dx * dx + dy * dy);
	if (dist > CAM_MAX_LAG) {
		state->cam_x = px - dx / dist * CAM_MAX_LAG;
		state->cam_y = py - dy / dist * CAM_MAX_LAG;
	}
}

/* 传送动画结束：落点计步、收集金币，踏入终点则结算 */
static void finish_portal_arrival(GameState *state, unsigned long now)
{
	int c = state->portal_dst_col;
	int r = state->portal_dst_row;

	state->portal_anim = PORTAL_ANIM_NONE;
	state->player_col = c;
	state->player_row = r;
	state->steps++;
	state->move_active = 0;
	state->move_start = 0;
	state->move_anim_start = now;
	state->cam_x = c * CELL_SIZE + CELL_SIZE / 2.0;
	state->cam_y = r * CELL_SIZE + CELL_SIZE / 2.0;
	state->cam_tick = now;
	finish_arrival_effects(state);
}

/* 推进传送动画阶段与镜头：展开 / 下沉阶段镜头停在起点，升起阶段平滑移到终点，消失阶段停在终点 */
static void update_portal_anim(GameState *state, unsigned long now)
{
	if (state->portal_anim == PORTAL_ANIM_NONE)
		return;

	/* 动画期间灰度同步收起，完成后清理状态 */
	if (state->gray_trans == GRAY_TRANS_CLOSING && !gray_transition_closing(state)) {
		state->gray_trans = GRAY_TRANS_NONE;
		state->gray_trans_from = 0.0;
	}

	for (;;) {
		unsigned long elapsed = now >= state->portal_anim_start
			? now - state->portal_anim_start : 0;
		int dur;

		if (state->portal_anim == PORTAL_ANIM_OPENING)
			dur = PORTAL_OPEN_MS;
		else if (state->portal_anim == PORTAL_ANIM_SINKING)
			dur = PORTAL_SINK_MS;
		else if (state->portal_anim == PORTAL_ANIM_RISING)
			dur = PORTAL_RISE_MS;
		else
			dur = PORTAL_CLOSE_MS;

		if (elapsed < (unsigned long)dur)
			break;

		state->portal_anim_start += (unsigned long)dur;
		if (state->portal_anim == PORTAL_ANIM_OPENING) {
			state->portal_anim = PORTAL_ANIM_SINKING;
			audio_play(SOUND_PORTAL_ENTER);
		} else if (state->portal_anim == PORTAL_ANIM_SINKING) {
			state->portal_anim = PORTAL_ANIM_RISING;
			state->player_col = state->portal_dst_col;
			state->player_row = state->portal_dst_row;
			audio_play(SOUND_PORTAL_ARRIVE);
		} else if (state->portal_anim == PORTAL_ANIM_RISING) {
			state->portal_anim = PORTAL_ANIM_CLOSING;
		} else {
			finish_portal_arrival(state, now);
			return;
		}
	}

	if (state->portal_anim == PORTAL_ANIM_RISING) {
		unsigned long elapsed = now - state->portal_anim_start;
		double t = (double)elapsed / (double)PORTAL_RISE_MS;
		double e;
		double sx = state->portal_src_col * CELL_SIZE + CELL_SIZE / 2.0;
		double sy = state->portal_src_row * CELL_SIZE + CELL_SIZE / 2.0;
		double dx = state->portal_dst_col * CELL_SIZE + CELL_SIZE / 2.0;
		double dy = state->portal_dst_row * CELL_SIZE + CELL_SIZE / 2.0;

		if (t < 0.0)
			t = 0.0;
		if (t > 1.0)
			t = 1.0;
		e = t * t * (3.0 - 2.0 * t);
		state->cam_x = sx + (dx - sx) * e;
		state->cam_y = sy + (dy - sy) * e;
		state->cam_tick = now;
	} else if (state->portal_anim == PORTAL_ANIM_OPENING ||
		state->portal_anim == PORTAL_ANIM_SINKING) {
		state->cam_x = state->portal_src_col * CELL_SIZE + CELL_SIZE / 2.0;
		state->cam_y = state->portal_src_row * CELL_SIZE + CELL_SIZE / 2.0;
		state->cam_tick = now;
	} else if (state->portal_anim == PORTAL_ANIM_CLOSING) {
		state->cam_x = state->portal_dst_col * CELL_SIZE + CELL_SIZE / 2.0;
		state->cam_y = state->portal_dst_row * CELL_SIZE + CELL_SIZE / 2.0;
		state->cam_tick = now;
	}
}

static void try_pickup(GameState *state)
{
	int item = tile_to_item(state->map.tiles[state->player_row][state->player_col]);
	int slot;

	if (state->phase != PHASE_PLAYING)
		return;
	if (item == ITEM_NONE)
		return;

	slot = find_empty_slot(state);
	if (slot < 0) {
		state->notice_until = platform_now_ms() + 1500;
		audio_play(SOUND_UI_DENY);
		return;
	}

	state->backpack[slot] = item;
	state->map.tiles[state->player_row][state->player_col] = TILE_EMPTY;
	state->notice_until = 0;
	audio_play(SOUND_ITEM_PICKUP);
}

static void use_magnet(GameState *state)
{
	int side = 5 + state->magnet_uses;
	int half_low = side / 2;
	int half_high = side - 1 - half_low;
	unsigned long now = platform_now_ms();
	int dr, dc;

	state->magnet_fly_count = 0;
	for (dr = -half_low; dr <= half_high; dr++)
		for (dc = -half_low; dc <= half_high; dc++) {
			int c = state->player_col + dc;
			int r = state->player_row + dr;
			double dist;

			if (c < 0 || c >= state->map.cols || r < 0 || r >= state->map.rows)
				continue;
			if (state->map.tiles[r][c] != TILE_COIN)
				continue;

			/* 记录飞行金币：距离越远飞行时间越长，随后由渲染层播放吸附动画 */
			if (state->magnet_fly_count < MAGNET_FLY_MAX) {
				int i = state->magnet_fly_count;
				int dur;

				dist = sqrt((double)(dc * dc + dr * dr)) * CELL_SIZE;
				dur = 240 + (int)(dist * 0.5);
				if (dur > 480)
					dur = 480;
				state->magnet_fly_col[i] = c;
				state->magnet_fly_row[i] = r;
				state->magnet_fly_dur[i] = dur;
				state->magnet_fly_count++;
			}
			collect_coin_at(state, c, r);
		}

	if (state->magnet_fly_count > 0) {
		state->magnet_fly_start = now;
		audio_play(SOUND_MAGNET_PULL);
		audio_play_coin_burst(state->magnet_fly_count);
	} else {
		state->magnet_fly_start = 0;
	}
	state->magnet_uses++;
}

static void use_slot_item(GameState *state, int slot)
{
	int item = state->backpack[slot];

	if (item == ITEM_NONE) {
		audio_play(SOUND_UI_DENY);
		return;
	}

	if (item == ITEM_MAGNET) {
		double ring_from = ring_anim_progress(state);

		audio_play(SOUND_MAGNET_USE);
		use_magnet(state);
		state->backpack[slot] = ITEM_NONE;
		/* 立即恢复正常彩色并播放圆环收回动画，完整展示金币被吸附的过程 */
		state->backpack_open = 0;
		start_ring_close(state, ring_from);
		state->selected_slot = -1;
		state->gray_trans = GRAY_TRANS_NONE;
		state->gray_trans_start = 0;
		state->gray_trans_from = 0.0;
		s_tab_locked = 1;
		s_slot_pressed = -1;
		s_discard_pressed = -1;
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
		clear_ring_anim(state);
		s_tab_locked = 1;
		s_slot_pressed = -1;
		s_discard_pressed = -1;
	} else if (item == ITEM_LAMP) {
		unsigned long now = platform_now_ms();
		double cur_radius;
		double ring_from = ring_anim_progress(state);

		audio_play(SOUND_LAMP_USE);
		state->backpack[slot] = ITEM_NONE;
		/* 立即恢复正常彩色并播放圆环收回动画，完整展示迷雾退散 */
		state->backpack_open = 0;
		start_ring_close(state, ring_from);
		state->selected_slot = -1;
		state->gray_trans = GRAY_TRANS_NONE;
		state->gray_trans_start = 0;
		state->gray_trans_from = 0.0;
		s_tab_locked = 1;
		s_slot_pressed = -1;
		s_discard_pressed = -1;

		fog_clear_advance(state, now);

		if (state->fog_clear_phase == FOG_CLEAR_HOLDING) {
			/* 已处于全清：直接刷新为全清 8 秒，无需扩散过渡 */
			state->fog_clear_phase_start = now;
			state->fog_clear_hold_ms = FOG_CLEAR_REFRESH_HOLD_MS;
		} else {
			/* 未开始、扩散中或收缩中：从当前清雾半径按首次退散速度继续向外扩散 */
			int was_none = (state->fog_clear_phase == FOG_CLEAR_NONE);

			if (state->fog_clear_phase == FOG_CLEAR_OPENING ||
				state->fog_clear_phase == FOG_CLEAR_CLOSING) {
				cur_radius = fog_clear_radius_at(state, now);
				if (cur_radius < (double)FOG_VIEW_RADIUS)
					cur_radius = (double)FOG_VIEW_RADIUS;
				if (cur_radius > FOG_CLEAR_MAX_RADIUS)
					cur_radius = FOG_CLEAR_MAX_RADIUS;
			} else {
				cur_radius = (double)FOG_VIEW_RADIUS;
			}
			state->fog_clear_from_radius = cur_radius;
			state->fog_clear_open_ms = fog_clear_open_ms_for(cur_radius);
			state->fog_clear_phase = FOG_CLEAR_OPENING;
			state->fog_clear_phase_start = now;
			/* 首次使用保持 6 秒；清雾期间再次使用刷新为保持 8 秒 */
			state->fog_clear_hold_ms = was_none
				? FOG_CLEAR_HOLD_MS : FOG_CLEAR_REFRESH_HOLD_MS;
		}
	}
}

/* 丢弃到玩家当前所站空地；不在空地时静默忽略 */
static void discard_slot_item(GameState *state, int slot)
{
	int item = state->backpack[slot];

	if (item == ITEM_NONE) {
		audio_play(SOUND_UI_DENY);
		return;
	}

	if (state->map.tiles[state->player_row][state->player_col] != TILE_EMPTY) {
		audio_play(SOUND_UI_DENY);
		return;
	}

	state->map.tiles[state->player_row][state->player_col] = item_to_tile(item);
	state->backpack[slot] = ITEM_NONE;
	audio_play(SOUND_ITEM_DROP);
}

static void do_portal(GameState *state, int c, int r)
{
	unsigned long now = platform_now_ms();

	/* 传送落点计 1 步，步数已达上限时同样视为再走一步而失败 */
	if (over_step_limit(state)) {
		start_level_failed(state, FAIL_REASON_STEP_LIMIT);
		return;
	}

	/* 确认落点后进入传送过场：蓝色入口在起点、红色出口在终点同时展开 */
	audio_play(SOUND_PORTAL_CHARGE);
	state->portal_src_col = state->player_col;
	state->portal_src_row = state->player_row;
	state->portal_dst_col = c;
	state->portal_dst_row = r;
	state->portal_anim = PORTAL_ANIM_OPENING;
	state->portal_anim_start = now;
	state->move_active = 0;
	state->move_start = 0;
	state->cam_x = state->player_col * CELL_SIZE + CELL_SIZE / 2.0;
	state->cam_y = state->player_row * CELL_SIZE + CELL_SIZE / 2.0;
	state->cam_tick = now;

	state->portal_targeting = 0;
	state->portal_pending_slot = -1;
	state->portal_hover_col = -1;
	state->portal_hover_row = -1;
	state->backpack_open = 0;
	state->selected_slot = -1;
	clear_ring_anim(state);
	s_target_pressed_col = -1;
	s_target_pressed_row = -1;
	/* 动画开始时同步收起灰度恢复彩色 */
	start_gray_close(state, GRAY_MAX_RADIUS);
}

static void cancel_portal(GameState *state)
{
	int slot = state->portal_pending_slot;

	audio_play(SOUND_PORTAL_CANCEL);
	if (slot >= 0 && slot < BACKPACK_SLOTS && state->backpack[slot] == ITEM_NONE)
		state->backpack[slot] = ITEM_PORTAL;

	state->portal_targeting = 0;
	state->portal_pending_slot = -1;
	state->portal_hover_col = -1;
	state->portal_hover_row = -1;
	s_target_pressed_col = -1;
	s_target_pressed_row = -1;

	/* 取消选点：仍按住 Tab 时回到圆环并保持全屏黑白，否则从全屏收缩恢复彩色 */
	if (IsKeyDown(KEY_TAB)) {
		state->backpack_open = 1;
		start_ring_open(state, 0.0);
		state->gray_trans = GRAY_TRANS_NONE;
		state->gray_trans_from = 0.0;
	} else {
		state->backpack_open = 0;
		clear_ring_anim(state);
		start_gray_close(state, GRAY_MAX_RADIUS);
	}
}

static void handle_playing(GameState *state, int vk)
{
	switch (vk) {
	case 'W':
	case KEY_UP:
		state->facing = FACE_UP;
		try_move(state, 0, -1);
		break;
	case 'S':
	case KEY_DOWN:
		state->facing = FACE_DOWN;
		try_move(state, 0, 1);
		break;
	case 'A':
	case KEY_LEFT:
		state->facing = FACE_LEFT;
		try_move(state, -1, 0);
		break;
	case 'D':
	case KEY_RIGHT:
		state->facing = FACE_RIGHT;
		try_move(state, 1, 0);
		break;
	default:
		break;
	}
}

static void open_pause(GameState *state)
{
	state->phase = PHASE_PAUSED;
	state->pause_choice = PAUSE_RESUME;
	state->pause_tick = platform_now_ms();
	state->backpack_open = 0;
	state->selected_slot = -1;
	state->play_menu_hover = 0;
	clear_ring_anim(state);
	clear_portal_anim(state);
	s_mouse_pressed = -1;
	s_menu_pressed = -1;
	s_slot_pressed = -1;
	s_discard_pressed = -1;
	s_pause_volume_pressed = -1;
	audio_play(SOUND_MENU_TOGGLE);
}

static int choice_enabled(const GameState *state, int c)
{
	if (c == CHOICE_NEXT)
		return state->current_level + 1 < state->level_count;
	return c >= 0 && c < CHOICE_COUNT;
}

static int first_enabled_in_row(const GameState *state, int row)
{
	int c;

	for (c = 0; c < 2; c++) {
		int idx = row * 2 + c;

		if (choice_enabled(state, idx))
			return idx;
	}
	return (row == 0) ? CHOICE_RESTART : CHOICE_LEVEL_SELECT;
}

static void move_cleared_choice(GameState *state, int dc, int dr)
{
	int cur = state->choice;
	int row, col, nr, nc, cand;

	if (cur < 0 || cur >= CHOICE_COUNT)
		cur = CHOICE_RESTART;

	row = cur / 2;
	col = cur % 2;
	nr = row + dr;
	nc = col + dc;
	if (nr < 0)
		nr = 0;
	if (nr > 1)
		nr = 1;
	if (nc < 0)
		nc = 0;
	if (nc > 1)
		nc = 1;

	cand = nr * 2 + nc;
	if (choice_enabled(state, cand))
		state->choice = cand;
	else if (dr != 0)
		state->choice = first_enabled_in_row(state, nr);
}

static void confirm_cleared_choice(GameState *state)
{
	switch (state->choice) {
	case CHOICE_NEXT:
		if (state->current_level + 1 < state->level_count)
			enter_level(state, state->current_level + 1);
		break;
	case CHOICE_RESTART:
		audio_play(SOUND_RESTART);
		game_reset(state);
		break;
	case CHOICE_LEVEL_SELECT:
		audio_play(SOUND_UI_CONFIRM);
		go_level_select(state, 1);
		break;
	case CHOICE_EXIT:
		audio_play(SOUND_UI_CONFIRM);
		state->quit = 1;
		break;
	default:
		break;
	}
}

static void confirm_failed_choice(GameState *state)
{
	switch (state->choice) {
	case FAIL_CHOICE_RESTART:
		audio_play(SOUND_RESTART);
		game_reset(state);
		break;
	case FAIL_CHOICE_LEVEL_SELECT:
		audio_play(SOUND_UI_CONFIRM);
		go_level_select(state, 1);
		break;
	case FAIL_CHOICE_EXIT:
		audio_play(SOUND_UI_CONFIRM);
		state->quit = 1;
		break;
	default:
		break;
	}
}

/* 从局内菜单恢复游玩：补偿暂停期间流逝的时间，使移动、镜头、清雾与动效从暂停时刻接续 */
static void resume_play_from_pause(GameState *state)
{
	unsigned long now = platform_now_ms();
	unsigned long paused = now - state->pause_tick;

	if (state->fog_clear_phase != FOG_CLEAR_NONE)
		state->fog_clear_phase_start += paused;
	if (state->move_active && state->move_start != 0)
		state->move_start += paused;
	if (state->move_anim_start != 0)
		state->move_anim_start += paused;
	if (state->push_active && state->push_start != 0)
		state->push_start += paused;
	if (state->door_anim_active && state->door_anim_start != 0)
		state->door_anim_start += paused;
	if (state->door_bump_active && state->door_bump_start != 0)
		state->door_bump_start += paused;
	if (state->magnet_fly_count > 0 && state->magnet_fly_start != 0)
		state->magnet_fly_start += paused;
	state->cam_tick = now;
	state->phase = PHASE_PLAYING;
	audio_play(SOUND_MENU_TOGGLE);
}

static void confirm_pause_choice(GameState *state)
{
	switch (state->pause_choice) {
	case PAUSE_RESUME:
		resume_play_from_pause(state);
		break;
	case PAUSE_VOLUME:
		/* 音量行由左右键或鼠标音量条调整，Enter 不触发动作 */
		break;
	case PAUSE_MUTE:
		audio_toggle_mute();
		audio_play(SOUND_UI_CONFIRM);
		break;
	case PAUSE_RESTART:
		audio_play(SOUND_RESTART);
		game_reset(state);
		break;
	case PAUSE_LEVEL_SELECT:
		audio_play(SOUND_UI_CONFIRM);
		go_level_select(state, 1);
		break;
	case PAUSE_SPLASH:
		audio_play(SOUND_UI_CONFIRM);
		go_splash(state);
		break;
	case PAUSE_EXIT:
		audio_play(SOUND_UI_CONFIRM);
		state->quit = 1;
		break;
	default:
		break;
	}
}

/* 开屏界面的鼠标交互：悬停即选中，左键按下并在同一按钮上抬起时触发 */
static void handle_splash_mouse(GameState *state, const UiMouseEvent *msg)
{
	int hit;

	if (msg->type != UI_MOUSE_MOVE && msg->type != UI_MOUSE_LBUTTON_DOWN &&
		msg->type != UI_MOUSE_LBUTTON_UP)
		return;

	hit = splash_hit_button(msg->x, msg->y);
	if (msg->type == UI_MOUSE_MOVE) {
		if (hit >= 0 && state->splash_choice != hit) {
			state->splash_choice = hit;
			audio_play(SOUND_UI_MOVE);
		}
	} else if (msg->type == UI_MOUSE_LBUTTON_DOWN) {
		s_mouse_pressed = hit;
		if (hit >= 0 && state->splash_choice != hit) {
			state->splash_choice = hit;
			audio_play(SOUND_UI_MOVE);
		}
	} else {
		if (s_mouse_pressed >= 0 && hit == s_mouse_pressed) {
			state->splash_choice = hit;
			audio_play(SOUND_UI_CONFIRM);
			if (hit == SPLASH_START)
				go_level_select(state, 0);
			else
				state->quit = 1;
		}
		s_mouse_pressed = -1;
	}
}

static int select_choice_usable(const GameState *state, int hit)
{
	if (hit < 0)
		return 0;
	if (hit == state->level_count)
		return 1;
	return hit < state->level_count && state->levels[hit].unlocked;
}

/* 关卡选择的鼠标交互：悬停已解锁卡片或返回按钮即选中，点击触发；支持滚轮与滚动条拖动 */
static void handle_select_mouse(GameState *state, const UiMouseEvent *msg)
{
	int hit;

	if (msg->type == UI_MOUSE_WHEEL) {
		int old_scroll = state->select_scroll_row;

		if (state->select_scroll_drag)
			return;
		if (msg->wheel > 0)
			select_scroll_by(state, -1);
		else if (msg->wheel < 0)
			select_scroll_by(state, 1);
		if (state->select_scroll_row != old_scroll)
			audio_play(SOUND_UI_MOVE);
		return;
	}

	if (msg->type != UI_MOUSE_MOVE && msg->type != UI_MOUSE_LBUTTON_DOWN &&
		msg->type != UI_MOUSE_LBUTTON_UP)
		return;

	if (state->select_scroll_drag) {
		if (msg->type == UI_MOUSE_MOVE) {
			state->select_scroll_row = level_select_scrollbar_row(state,
				msg->y, state->select_scroll_grab);
			select_clamp_scroll(state);
		} else if (msg->type == UI_MOUSE_LBUTTON_UP) {
			state->select_scroll_drag = 0;
		}
		s_mouse_pressed = -1;
		return;
	}

	if (msg->type == UI_MOUSE_LBUTTON_DOWN) {
		int sb = level_select_scrollbar_hit(state, msg->x, msg->y);

		if (sb == 2) {
			state->select_scroll_drag = 1;
			state->select_scroll_grab = level_select_scrollbar_grab(state, msg->y);
			s_mouse_pressed = -1;
			return;
		}
		if (sb == 1 || sb == 3) {
			select_scroll_by(state,
				sb == 1 ? -LEVEL_VISIBLE_ROWS : LEVEL_VISIBLE_ROWS);
			s_mouse_pressed = -1;
			return;
		}
	}

	hit = level_select_hit(state, msg->x, msg->y);
	if (msg->type == UI_MOUSE_MOVE) {
		if (select_choice_usable(state, hit) && state->select_choice != hit) {
			state->select_choice = hit;
			audio_play(SOUND_UI_MOVE);
		}
	} else if (msg->type == UI_MOUSE_LBUTTON_DOWN) {
		s_mouse_pressed = hit;
		if (select_choice_usable(state, hit) && state->select_choice != hit) {
			state->select_choice = hit;
			audio_play(SOUND_UI_MOVE);
		}
	} else {
		if (s_mouse_pressed >= 0 && hit == s_mouse_pressed) {
			if (select_choice_usable(state, hit)) {
				state->select_choice = hit;
				if (hit == state->level_count) {
					audio_play(SOUND_UI_BACK);
					go_splash(state);
				} else {
					enter_level(state, hit);
				}
			} else if (hit >= 0 && hit < state->level_count) {
				audio_play(SOUND_UI_DENY);
			}
		}
		s_mouse_pressed = -1;
	}
}

/* 局内菜单的鼠标交互：悬停即选中，左键按下并在同一按钮上抬起时触发 */
static void handle_pause_mouse(GameState *state, const UiMouseEvent *msg)
{
	int hit;

	if (state->phase != PHASE_PAUSED) {
		s_mouse_pressed = -1;
		return;
	}
	if (msg->type != UI_MOUSE_MOVE && msg->type != UI_MOUSE_LBUTTON_DOWN &&
		msg->type != UI_MOUSE_LBUTTON_UP)
		return;

	hit = pause_hit_button(msg->x, msg->y);
	if (msg->type == UI_MOUSE_MOVE) {
		if (hit >= 0 && state->pause_choice != hit) {
			state->pause_choice = hit;
			audio_play(SOUND_UI_MOVE);
		}
	} else if (msg->type == UI_MOUSE_LBUTTON_DOWN) {
		s_mouse_pressed = hit;
		if (hit >= 0 && state->pause_choice != hit) {
			state->pause_choice = hit;
			audio_play(SOUND_UI_MOVE);
		}
		if (hit == PAUSE_VOLUME)
			s_pause_volume_pressed = pause_volume_hit_segment(msg->x, msg->y);
		else
			s_pause_volume_pressed = -1;
	} else {
		if (s_mouse_pressed >= 0 && hit == s_mouse_pressed) {
			state->pause_choice = hit;
			if (hit == PAUSE_VOLUME) {
				int seg = pause_volume_hit_segment(msg->x, msg->y);

				if (seg >= 0 && seg == s_pause_volume_pressed) {
					if (audio_volume_set(seg))
						audio_play(SOUND_UI_MOVE);
					else
						audio_play(SOUND_UI_DENY);
				}
			} else {
				confirm_pause_choice(state);
			}
		}
		s_mouse_pressed = -1;
		s_pause_volume_pressed = -1;
	}
}

/* 结算框的鼠标交互：悬停即选中，左键按下并在同一按钮上抬起时触发 */
static void handle_mouse(GameState *state, const UiMouseEvent *msg)
{
	int hit;

	if (state->phase != PHASE_CLEARED) {
		s_mouse_pressed = -1;
		return;
	}
	if (msg->type != UI_MOUSE_MOVE && msg->type != UI_MOUSE_LBUTTON_DOWN &&
		msg->type != UI_MOUSE_LBUTTON_UP)
		return;

	hit = dialog_hit_button(state, msg->x, msg->y);
	if (msg->type == UI_MOUSE_MOVE) {
		if (hit >= 0 && state->choice != hit) {
			state->choice = hit;
			audio_play(SOUND_UI_MOVE);
		}
	} else if (msg->type == UI_MOUSE_LBUTTON_DOWN) {
		s_mouse_pressed = hit;
		if (hit >= 0 && state->choice != hit) {
			state->choice = hit;
			audio_play(SOUND_UI_MOVE);
		}
	} else {
		if (s_mouse_pressed >= 0 && hit == s_mouse_pressed) {
			state->choice = hit;
			confirm_cleared_choice(state);
		}
		s_mouse_pressed = -1;
	}
}

/* 失败结算框的鼠标交互：悬停即选中，左键按下并在同一按钮上抬起时触发 */
static void handle_failed_mouse(GameState *state, const UiMouseEvent *msg)
{
	int hit;

	if (state->phase != PHASE_FAILED) {
		s_mouse_pressed = -1;
		return;
	}
	if (msg->type != UI_MOUSE_MOVE && msg->type != UI_MOUSE_LBUTTON_DOWN &&
		msg->type != UI_MOUSE_LBUTTON_UP)
		return;

	hit = fail_dialog_hit_button(msg->x, msg->y);
	if (msg->type == UI_MOUSE_MOVE) {
		if (hit >= 0 && state->choice != hit) {
			state->choice = hit;
			audio_play(SOUND_UI_MOVE);
		}
	} else if (msg->type == UI_MOUSE_LBUTTON_DOWN) {
		s_mouse_pressed = hit;
		if (hit >= 0 && state->choice != hit) {
			state->choice = hit;
			audio_play(SOUND_UI_MOVE);
		}
	} else {
		if (s_mouse_pressed >= 0 && hit == s_mouse_pressed) {
			state->choice = hit;
			confirm_failed_choice(state);
		}
		s_mouse_pressed = -1;
	}
}

/* 游玩阶段的鼠标交互：圆环背包的悬停/使用/丢弃，以及传送门选点 */
static void handle_play_mouse(GameState *state, const UiMouseEvent *msg)
{
	int slot;

	if (state->portal_anim != PORTAL_ANIM_NONE) {
		s_menu_pressed = -1;
		s_slot_pressed = -1;
		s_discard_pressed = -1;
		s_target_pressed_col = -1;
		s_target_pressed_row = -1;
		return;
	}

	if (state->portal_targeting) {
		Vector2 world = logical_screen_to_world(state, msg->x, msg->y);
		int map_x = (int)floorf(world.x);
		int map_y = (int)floorf(world.y);
		int in_map = (map_x >= 0 && map_x < map_pixel_w(&state->map) &&
			map_y >= 0 && map_y < map_pixel_h(&state->map));
		int c = in_map ? map_x / CELL_SIZE : -1;
		int r = in_map ? map_y / CELL_SIZE : -1;

		if (msg->type == UI_MOUSE_LBUTTON_DOWN) {
			if (in_map && portal_target_valid(state, c, r)) {
				s_target_pressed_col = c;
				s_target_pressed_row = r;
			} else {
				s_target_pressed_col = -1;
				s_target_pressed_row = -1;
			}
		} else if (msg->type == UI_MOUSE_LBUTTON_UP) {
			if (s_target_pressed_col >= 0 && in_map &&
				c == s_target_pressed_col && r == s_target_pressed_row &&
				portal_target_valid(state, c, r))
				do_portal(state, c, r);
			s_target_pressed_col = -1;
			s_target_pressed_row = -1;
		} else if (msg->type == UI_MOUSE_RBUTTON_DOWN) {
			cancel_portal(state);
		}
		return;
	}

	if (!state->backpack_open) {
		int can_menu = (state->gray_trans == GRAY_TRANS_NONE);

		if (can_menu && (msg->type == UI_MOUSE_LBUTTON_DOWN ||
			msg->type == UI_MOUSE_LBUTTON_UP)) {
			int hit = play_menu_hit(msg->x, msg->y);

			if (msg->type == UI_MOUSE_LBUTTON_DOWN) {
				s_menu_pressed = hit;
			} else {
				if (s_menu_pressed && hit)
					open_pause(state);
				s_menu_pressed = -1;
			}
		} else if (!can_menu) {
			s_menu_pressed = -1;
		}
		s_slot_pressed = -1;
		s_discard_pressed = -1;
		return;
	}

	s_menu_pressed = -1;
	slot = backpack_hit_slot(msg->x, msg->y);

	if (msg->type == UI_MOUSE_LBUTTON_DOWN) {
		s_slot_pressed = slot;
		if (slot >= 0)
			state->selected_slot = slot;
	} else if (msg->type == UI_MOUSE_LBUTTON_UP) {
		if (s_slot_pressed >= 0 && slot == s_slot_pressed)
			use_slot_item(state, slot);
		s_slot_pressed = -1;
	} else if (msg->type == UI_MOUSE_RBUTTON_DOWN) {
		s_discard_pressed = slot;
	} else if (msg->type == UI_MOUSE_RBUTTON_UP) {
		if (s_discard_pressed >= 0 && slot == s_discard_pressed)
			discard_slot_item(state, slot);
		s_discard_pressed = -1;
	}
}

static void handle_splash_keys(GameState *state, int foreground)
{
	int up = poll_key_edge('W', foreground) | poll_key_edge(KEY_UP, foreground);
	int down = poll_key_edge('S', foreground) | poll_key_edge(KEY_DOWN, foreground);
	int enter = poll_key_edge(KEY_ENTER, foreground);

	(void)poll_key_edge(KEY_ESCAPE, foreground);
	/* 菜单界面下无需额外同步游玩按键状态，raylib 按键边沿按帧自然失效 */

	if (up || down) {
		int old_choice = state->splash_choice;

		state->splash_choice = (state->splash_choice == SPLASH_START) ? SPLASH_EXIT : SPLASH_START;
		if (state->splash_choice != old_choice)
			audio_play(SOUND_UI_MOVE);
	}
	if (enter) {
		audio_play(SOUND_UI_CONFIRM);
		if (state->splash_choice == SPLASH_START)
			go_level_select(state, 0);
		else
			state->quit = 1;
	}
}

static void handle_select_keys(GameState *state, int foreground)
{
	int left = poll_key_edge('A', foreground) | poll_key_edge(KEY_LEFT, foreground);
	int right = poll_key_edge('D', foreground) | poll_key_edge(KEY_RIGHT, foreground);
	int up = poll_key_edge('W', foreground) | poll_key_edge(KEY_UP, foreground);
	int down = poll_key_edge('S', foreground) | poll_key_edge(KEY_DOWN, foreground);
	int page_up = poll_key_edge(KEY_PAGE_UP, foreground);
	int page_down = poll_key_edge(KEY_PAGE_DOWN, foreground);
	int home = poll_key_edge(KEY_HOME, foreground);
	int end = poll_key_edge(KEY_END, foreground);
	int enter = poll_key_edge(KEY_ENTER, foreground);
	int esc = poll_key_edge(KEY_ESCAPE, foreground);
	int cur = state->select_choice;
	int old_choice = state->select_choice;
	int n = state->level_count;
	int i;

	/* 菜单界面下无需额外同步游玩按键状态，raylib 按键边沿按帧自然失效 */

	if (esc) {
		audio_play(SOUND_UI_BACK);
		go_splash(state);
		return;
	}

	if (left || right) {
		int dir = right ? 1 : -1;

		if (cur >= 0 && cur < n) {
			for (i = cur + dir; i >= 0 && i < n; i += dir) {
				if (state->levels[i].unlocked) {
					state->select_choice = i;
					select_ensure_visible(state, i);
					break;
				}
			}
		}
		cur = state->select_choice;
	}

	if (down) {
		if (cur < n) {
			if (cur + LEVEL_CARD_COLS < n &&
				state->levels[cur + LEVEL_CARD_COLS].unlocked) {
				state->select_choice = cur + LEVEL_CARD_COLS;
				select_ensure_visible(state, state->select_choice);
			} else {
				state->select_choice = n;
			}
		}
	} else if (up) {
		if (cur == n) {
			state->select_choice = default_select_choice(state);
			select_ensure_visible(state, state->select_choice);
		} else if (cur >= LEVEL_CARD_COLS &&
			state->levels[cur - LEVEL_CARD_COLS].unlocked) {
			state->select_choice = cur - LEVEL_CARD_COLS;
			select_ensure_visible(state, state->select_choice);
		}
	}

	if (page_down || page_up) {
		cur = state->select_choice;
		if (cur >= 0 && cur < n) {
			int last = last_unlocked_index(state);
			int target = cur + (page_down ? 1 : -1) *
				LEVEL_VISIBLE_ROWS * LEVEL_CARD_COLS;

			if (target < 0)
				target = 0;
			if (target > last)
				target = last;
			state->select_choice = target;
			select_ensure_visible(state, target);
		}
	}

	if (home) {
		state->select_choice = 0;
		select_ensure_visible(state, 0);
	} else if (end) {
		state->select_choice = last_unlocked_index(state);
		select_ensure_visible(state, state->select_choice);
	}

	if (state->select_choice != old_choice)
		audio_play(SOUND_UI_MOVE);

	if (enter) {
		cur = state->select_choice;
		if (cur == n) {
			audio_play(SOUND_UI_BACK);
			go_splash(state);
		} else if (cur >= 0 && cur < n && state->levels[cur].unlocked) {
			enter_level(state, cur);
		} else if (cur >= 0 && cur < n) {
			audio_play(SOUND_UI_DENY);
		}
	}
}

static void handle_pause_keys(GameState *state, int foreground)
{
	int up = poll_key_edge('W', foreground) | poll_key_edge(KEY_UP, foreground);
	int down = poll_key_edge('S', foreground) | poll_key_edge(KEY_DOWN, foreground);
	int left = poll_key_edge('A', foreground) | poll_key_edge(KEY_LEFT, foreground);
	int right = poll_key_edge('D', foreground) | poll_key_edge(KEY_RIGHT, foreground);
	int enter = poll_key_edge(KEY_ENTER, foreground);
	int esc = poll_key_edge(KEY_ESCAPE, foreground);
	int old_choice = state->pause_choice;

	/* 菜单界面下无需额外同步游玩按键状态，raylib 按键边沿按帧自然失效 */

	if (up && state->pause_choice > 0)
		state->pause_choice--;
	if (down && state->pause_choice < PAUSE_COUNT - 1)
		state->pause_choice++;
	if (state->pause_choice != old_choice)
		audio_play(SOUND_UI_MOVE);
	if (state->pause_choice == PAUSE_VOLUME && (left || right)) {
		if (audio_volume_step(right ? 1 : -1))
			audio_play(SOUND_UI_MOVE);
		else
			audio_play(SOUND_UI_DENY);
	}
	if (esc) {
		resume_play_from_pause(state);
		return;
	}
	if (enter)
		confirm_pause_choice(state);
}

static void handle_cleared_keys(GameState *state, int foreground)
{
	int left = poll_key_edge('A', foreground) | poll_key_edge(KEY_LEFT, foreground);
	int right = poll_key_edge('D', foreground) | poll_key_edge(KEY_RIGHT, foreground);
	int up = poll_key_edge('W', foreground) | poll_key_edge(KEY_UP, foreground);
	int down = poll_key_edge('S', foreground) | poll_key_edge(KEY_DOWN, foreground);
	int enter = poll_key_edge(KEY_ENTER, foreground);
	int restart = poll_key_edge('R', foreground);
	int old_choice = state->choice;

	/* 结算框不响应 Esc 关闭，仅轮询以保持按键状态同步 */
	(void)poll_key_edge(KEY_ESCAPE, foreground);
	/* 菜单界面下无需额外同步游玩按键状态，raylib 按键边沿按帧自然失效 */

	/* 结算框按 R 直接重新开始本关 */
	if (restart) {
		audio_play(SOUND_RESTART);
		game_reset(state);
		return;
	}

	if (left)
		move_cleared_choice(state, -1, 0);
	if (right)
		move_cleared_choice(state, 1, 0);
	if (up)
		move_cleared_choice(state, 0, -1);
	if (down)
		move_cleared_choice(state, 0, 1);
	if (state->choice != old_choice)
		audio_play(SOUND_UI_MOVE);
	if (enter)
		confirm_cleared_choice(state);
}

static void handle_failed_keys(GameState *state, int foreground)
{
	int left = poll_key_edge('A', foreground) | poll_key_edge(KEY_LEFT, foreground);
	int right = poll_key_edge('D', foreground) | poll_key_edge(KEY_RIGHT, foreground);
	int enter = poll_key_edge(KEY_ENTER, foreground);
	int restart = poll_key_edge('R', foreground);
	int cur = state->choice;
	int old_choice = state->choice;

	/* 失败结算框不响应 Esc 关闭，仅轮询以保持按键状态同步 */
	(void)poll_key_edge(KEY_ESCAPE, foreground);

	/* 失败结算框按 R 直接重新开始本关 */
	if (restart) {
		audio_play(SOUND_RESTART);
		game_reset(state);
		return;
	}

	if (cur < 0 || cur >= FAIL_CHOICE_COUNT)
		cur = FAIL_CHOICE_RESTART;
	if (left && cur > 0)
		state->choice = cur - 1;
	else if (right && cur < FAIL_CHOICE_COUNT - 1)
		state->choice = cur + 1;
	if (state->choice != old_choice)
		audio_play(SOUND_UI_MOVE);
	if (enter)
		confirm_failed_choice(state);
}

/* 推进待机与环境动效的视觉时钟：局内菜单暂停期间不累加，恢复后从冻结相位继续 */
static void update_visual_clock(GameState *state, unsigned long now)
{
	if (state->visual_tick == 0) {
		state->visual_tick = now;
		return;
	}
	if (state->phase != PHASE_PAUSED)
		state->visual_clock += now - state->visual_tick;
	state->visual_tick = now;
}

static void dispatch_mouse_event(GameState *state, const UiMouseEvent *ev)
{
	if (state->screen == SCREEN_SPLASH)
		handle_splash_mouse(state, ev);
	else if (state->screen == SCREEN_LEVEL_SELECT)
		handle_select_mouse(state, ev);
	else if (state->phase == PHASE_CLEARED)
		handle_mouse(state, ev);
	else if (state->phase == PHASE_FAILED)
		handle_failed_mouse(state, ev);
	else if (state->phase == PHASE_PAUSED)
		handle_pause_mouse(state, ev);
	else if (state->phase == PHASE_PLAYING)
		handle_play_mouse(state, ev);
}

void input_handle(GameState *state)
{
	UiMouseEvent ev;
	int foreground;
	unsigned long now = platform_now_ms();
	int mx, my;

	update_visual_clock(state, now);
	foreground = platform_is_foreground(GetWindowHandle());
	handle_audio_shortcuts(foreground);

	/* 进关开场过渡：合拢期间保持原屏幕内容，闭合后切换关卡/重置并展开；全程锁定输入仅允许跳过 */
	if (state->intro_stage != INTRO_STAGE_NONE) {
		unsigned long elapsed = now >= state->intro_start ? now - state->intro_start : 0;
		int skip = intro_skip_pressed(foreground);

		if (state->intro_stage == INTRO_STAGE_CLOSING) {
			if (elapsed >= (unsigned long)INTRO_CLOSE_MS || skip) {
				apply_pending_intro_transition(state);
				state->intro_stage = INTRO_STAGE_REVEAL;
				if (skip || elapsed >= (unsigned long)INTRO_TOTAL_MS)
					finish_level_intro(state);
			}
		} else if (elapsed >= (unsigned long)INTRO_TOTAL_MS || skip) {
			finish_level_intro(state);
		}
		return;
	}

	/* 推进清雾阶段与移动动画；局内菜单暂停期间冻结计时 */
	if (state->screen == SCREEN_GAME && state->phase != PHASE_PAUSED) {
		fog_clear_advance(state, now);
		ring_anim_advance(state);
		if (state->phase == PHASE_PLAYING) {
			if (state->portal_anim != PORTAL_ANIM_NONE)
				update_portal_anim(state, now);
			else
				update_movement(state, now);
		} else if (state->phase == PHASE_FAILING) {
			if (now >= state->fail_anim_start &&
				now - state->fail_anim_start >= (unsigned long)FAIL_ANIM_MS)
				finish_fail_anim(state);
		}
	}

	/* 每帧从 raylib 输入轮询转换为 UI 鼠标事件：移动、左/右键按下抬起与滚轮 */
	get_mouse_pos(&mx, &my);
	if (mx != s_mouse_prev_x || my != s_mouse_prev_y) {
		ev.type = UI_MOUSE_MOVE;
		ev.x = mx;
		ev.y = my;
		ev.wheel = 0;
		dispatch_mouse_event(state, &ev);
		s_mouse_prev_x = mx;
		s_mouse_prev_y = my;
	}
	ev.x = mx;
	ev.y = my;
	ev.wheel = 0;
	if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
		ev.type = UI_MOUSE_LBUTTON_DOWN;
		dispatch_mouse_event(state, &ev);
	}
	if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
		ev.type = UI_MOUSE_LBUTTON_UP;
		dispatch_mouse_event(state, &ev);
	}
	if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
		ev.type = UI_MOUSE_RBUTTON_DOWN;
		dispatch_mouse_event(state, &ev);
	}
	if (IsMouseButtonReleased(MOUSE_BUTTON_RIGHT)) {
		ev.type = UI_MOUSE_RBUTTON_UP;
		dispatch_mouse_event(state, &ev);
	}
	{
		float wheel = GetMouseWheelMove();

		if (wheel > 0.0f || wheel < 0.0f) {
			ev.type = UI_MOUSE_WHEEL;
			ev.wheel = (wheel > 0.0f) ? 1 : -1;
			dispatch_mouse_event(state, &ev);
		}
	}

	if (state->screen == SCREEN_GAME &&
		state->phase != PHASE_CLEARED && state->phase != PHASE_PAUSED &&
		state->phase != PHASE_FAILED)
		s_mouse_pressed = -1;

	if (state->screen == SCREEN_SPLASH) {
		handle_splash_keys(state, foreground);
	} else if (state->screen == SCREEN_LEVEL_SELECT) {
		handle_select_keys(state, foreground);
	} else if (state->phase == PHASE_PLAYING) {
		static const int play_keys[8] = {
			'W', KEY_UP, 'S', KEY_DOWN, 'A', KEY_LEFT, 'D', KEY_RIGHT
		};
		int tab_down = foreground && IsKeyDown(KEY_TAB);
		int esc_edge = poll_key_edge(KEY_ESCAPE, foreground);
		int closing;
		int i;
		int mx, my;

		/* 传送过场期间锁定全部游玩交互，仅同步按键状态 */
		if (state->portal_anim != PORTAL_ANIM_NONE) {
			/* 菜单界面下无需额外同步游玩按键状态，raylib 按键边沿按帧自然失效 */
			(void)poll_key_edge(KEY_ESCAPE, foreground);
			if (!tab_down)
				s_tab_locked = 0;
			state->selected_slot = -1;
			state->play_menu_hover = 0;
			return;
		}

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
				double ring_from = ring_anim_progress(state);

				start_gray_open(state, gray_transition_radius(state));
				start_ring_open(state, ring_from);
				state->backpack_open = 1;
				audio_play(SOUND_BACKPACK_OPEN);
				closing = 0;
			}
		} else if (tab_down) {
			if (!s_tab_locked && !state->backpack_open) {
				double from = (state->gray_trans == GRAY_TRANS_OPENING)
					? gray_transition_radius(state) : GRAY_RING_RADIUS;
				double ring_from = ring_anim_progress(state);

				start_gray_open(state, from);
				start_ring_open(state, ring_from);
				state->backpack_open = 1;
				audio_play(SOUND_BACKPACK_OPEN);
			}
		} else {
			s_tab_locked = 0;
			if (state->backpack_open) {
				double from = (state->gray_trans == GRAY_TRANS_OPENING)
					? gray_transition_radius(state) : GRAY_MAX_RADIUS;
				double ring_from = ring_anim_progress(state);

				state->backpack_open = 0;
				state->selected_slot = -1;
				s_slot_pressed = -1;
				s_discard_pressed = -1;
				start_ring_close(state, ring_from);
				start_gray_close(state, from);
				audio_play(SOUND_BACKPACK_CLOSE);
				closing = 1;
			}
		}

		/* 圆环背包打开或黑白过渡进行中不打开局内菜单；传送选点的 Esc 由下方分支取消选点 */
		if (!state->portal_targeting && esc_edge && !state->backpack_open &&
			!closing && state->gray_trans == GRAY_TRANS_NONE) {
			open_pause(state);
			return;
		}

		get_mouse_pos(&mx, &my);

		if (state->portal_targeting) {
			Vector2 world = logical_screen_to_world(state, mx, my);
			int map_x = (int)floorf(world.x);
			int map_y = (int)floorf(world.y);

			state->backpack_open = 0;
			state->selected_slot = -1;
			state->play_menu_hover = 0;
			if (map_x >= 0 && map_x < map_pixel_w(&state->map) &&
				map_y >= 0 && map_y < map_pixel_h(&state->map)) {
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

			if (esc_edge)
				cancel_portal(state);
		} else if (state->backpack_open) {
			state->selected_slot = backpack_hit_slot(mx, my);
			state->play_menu_hover = 0;
		} else {
			state->selected_slot = -1;
			state->play_menu_hover = (!closing && !gray_transition_closing(state) &&
				state->gray_trans == GRAY_TRANS_NONE && play_menu_hit(mx, my)) ? 1 : 0;
			if (!closing && !gray_transition_closing(state)) {
				/* 游玩中按 R 立即重开本关，不弹菜单、不写存档 */
				if (poll_key_edge('R', foreground)) {
					audio_play(SOUND_RESTART);
					game_reset(state);
					return;
				}
				for (i = 0; i < 8; i++) {
					if (poll_key_edge(play_keys[i], foreground))
						handle_playing(state, play_keys[i]);
				}
				if (poll_key_edge('F', foreground))
					try_pickup(state);
			}
		}
	} else if (state->phase == PHASE_CLEARED) {
		handle_cleared_keys(state, foreground);
	} else if (state->phase == PHASE_FAILING) {
		int restart = poll_key_edge('R', foreground);
		int skip = poll_key_edge(KEY_ENTER, foreground) |
			poll_key_edge(KEY_SPACE, foreground) |
			IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

		if (restart) {
			audio_play(SOUND_RESTART);
			game_reset(state);
		} else if (skip) {
			audio_play(SOUND_UI_CONFIRM);
			finish_fail_anim(state);
		}
	} else if (state->phase == PHASE_FAILED) {
		handle_failed_keys(state, foreground);
	} else if (state->phase == PHASE_PAUSED) {
		handle_pause_keys(state, foreground);
	} else if (state->phase == PHASE_FATAL) {
		if (poll_key_edge(KEY_ENTER, foreground)) {
			audio_play(SOUND_UI_CONFIRM);
			if (state->fatal_from_select)
				go_level_select(state, 1);
			else
				state->quit = 1;
		}
	}
}
