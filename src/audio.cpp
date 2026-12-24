#include <raylib.h>

#include <stdio.h>
#include <string.h>

#include "audio.h"
#include "platform.h"

/* 总线与声部增益：与 dev-details/archive/audio-system-spec.md 保持一致 */
#define SFX_BUS_GAIN    0.85f
#define MUSIC_BUS_GAIN  1.15f
#define MUSIC_FADE_MS   500.0f
#define MUSIC_MENU_DUCK 0.50f
#define MUSIC_DUCK_RATE 3.2f
#define MENU_DUCK_RATE  2.4f

static const float VOLUME_LEVELS[AUDIO_VOLUME_LEVELS] = {
	0.20f, 0.40f, 0.60f, 0.80f, 1.00f
};

typedef struct {
	const char *file;
	float gain;
	int cooldown_ms;
} SoundSpec;

static const SoundSpec SOUND_SPECS[SOUND_COUNT] = {
	{ "sfx_ui_move.wav", 0.50f, 40 },
	{ "sfx_ui_confirm.wav", 0.65f, 60 },
	{ "sfx_ui_back.wav", 0.55f, 60 },
	{ "sfx_ui_deny.wav", 0.50f, 200 },
	{ "sfx_level_start.wav", 0.60f, 150 },
	{ "sfx_menu_toggle.wav", 0.50f, 100 },
	{ "sfx_step_1.wav", 0.32f, 70 },
	{ "sfx_step_2.wav", 0.32f, 70 },
	{ "sfx_wall_bump.wav", 0.32f, 180 },
	{ "sfx_coin.wav", 0.58f, 35 },
	{ "sfx_magnet_pull.wav", 0.52f, 250 },
	{ "sfx_backpack_open.wav", 0.45f, 120 },
	{ "sfx_backpack_close.wav", 0.42f, 120 },
	{ "sfx_item_pickup.wav", 0.58f, 120 },
	{ "sfx_item_drop.wav", 0.50f, 120 },
	{ "sfx_magnet_use.wav", 0.58f, 250 },
	{ "sfx_lamp_use.wav", 0.58f, 300 },
	{ "sfx_portal_charge.wav", 0.58f, 250 },
	{ "sfx_portal_enter.wav", 0.55f, 300 },
	{ "sfx_portal_arrive.wav", 0.55f, 300 },
	{ "sfx_portal_cancel.wav", 0.42f, 120 },
	{ "sfx_transition.wav", 0.42f, 500 },
	{ "sfx_key_pickup.wav", 0.72f, 120 },
	{ "sfx_door_unlock.wav", 0.72f, 150 },
	{ "sfx_door_bump.wav", 0.52f, 250 },
	{ "sfx_boulder_push.wav", 0.56f, 120 },
	{ "sfx_boulder_break.wav", 0.70f, 150 },
	{ "sfx_fail_thorn.wav", 0.80f, 0 },
	{ "sfx_fail_step_limit.wav", 0.74f, 0 },
	{ "sfx_clear.wav", 0.78f, 0 },
	{ "sfx_restart.wav", 0.52f, 150 },
	{ "sfx_error.wav", 0.62f, 0 }
};

static Sound s_sounds[SOUND_COUNT];
static int s_sound_loaded[SOUND_COUNT];
static int s_last_play_valid[SOUND_COUNT];
static unsigned long s_last_play_ms[SOUND_COUNT];

static Music s_music;
static int s_music_loaded;

static int s_available;
static int s_device_opened;
static int s_volume_index = AUDIO_VOLUME_DEFAULT_INDEX;
static int s_muted;

static int s_menu_open;
static float s_menu_factor = 1.0f;
static float s_duck_factor = 1.0f;
static float s_duck_target = 1.0f;
static unsigned long s_duck_until_ms;
static float s_music_fade = 1.0f;

static char s_toast_text[64];
static unsigned long s_toast_until_ms;

static int s_coin_burst_left;
static unsigned long s_coin_burst_next_ms;

static float clampf(float v, float lo, float hi)
{
	if (v < lo)
		return lo;
	if (v > hi)
		return hi;
	return v;
}

static float approach(float cur, float target, float step)
{
	if (cur < target)
		return (cur + step > target) ? target : cur + step;
	if (cur > target)
		return (cur - step < target) ? target : cur - step;
	return cur;
}

static float master_gain(void)
{
	if (s_muted)
		return 0.0f;
	return VOLUME_LEVELS[s_volume_index];
}

static void apply_sound_volumes(void)
{
	float master = master_gain();
	int i;

	for (i = 0; i < SOUND_COUNT; i++) {
		if (!s_sound_loaded[i])
			continue;
		SetSoundVolume(s_sounds[i], SOUND_SPECS[i].gain * SFX_BUS_GAIN * master);
	}
}

static void build_settings_path(char *path, size_t size)
{
	const char *dir = GetApplicationDirectory();

	if (dir == NULL)
		dir = "";
	snprintf(path, size, "%ssettings.txt", dir);
	path[size - 1] = '\0';
}

static void audio_show_toast(const char *text)
{
	snprintf(s_toast_text, sizeof(s_toast_text), "%s", text);
	s_toast_text[sizeof(s_toast_text) - 1] = '\0';
	s_toast_until_ms = platform_now_ms() + (unsigned long)AUDIO_TOAST_MS;
}

static void show_volume_toast(void)
{
	char buf[64];

	if (s_muted)
		snprintf(buf, sizeof(buf), "音量 %d%%（静音中）", audio_volume_percent());
	else
		snprintf(buf, sizeof(buf), "音量 %d%%", audio_volume_percent());
	audio_show_toast(buf);
}

static void settings_load(void)
{
	char path[1024];
	char *text;
	char *line;

	s_volume_index = AUDIO_VOLUME_DEFAULT_INDEX;
	s_muted = 0;
	build_settings_path(path, sizeof(path));
	text = LoadFileText(path);
	if (text == NULL)
		return;
	line = text;
	while (line != NULL && *line != '\0') {
		char *next = strchr(line, '\n');
		int value;

		if (next != NULL) {
			*next = '\0';
			next++;
		}
		/* 逐行解析，未知字段与损坏内容宽松忽略 */
		while (*line == ' ' || *line == '\t' || *line == '\r' || *line == '\xEF' ||
			*line == '\xBB' || *line == '\xBF')
			line++;
		if (sscanf(line, "volume=%d", &value) == 1) {
			if (value < 0)
				value = 0;
			if (value > AUDIO_VOLUME_LEVELS - 1)
				value = AUDIO_VOLUME_LEVELS - 1;
			s_volume_index = value;
		} else if (sscanf(line, "muted=%d", &value) == 1) {
			s_muted = value ? 1 : 0;
		}
		line = next;
	}
	UnloadFileText(text);
}

static void settings_save(void)
{
	char path[1024];
	char buf[64];

	build_settings_path(path, sizeof(path));
	snprintf(buf, sizeof(buf), "volume=%d\nmuted=%d\n", s_volume_index, s_muted ? 1 : 0);
	/* 写入失败静默忽略，不影响当前会话内已生效的音量状态 */
	(void)SaveFileText(path, buf);
}

static int load_sound_file(SoundId id)
{
	char path[1024];
	const char *dir = GetApplicationDirectory();
	Wave wave;

	if (dir == NULL)
		dir = "";
	snprintf(path, sizeof(path), "%saudio/sfx/%s", dir, SOUND_SPECS[id].file);
	path[sizeof(path) - 1] = '\0';
	wave = LoadWave(path);
	if (wave.data == NULL)
		return 0;
	s_sounds[id] = LoadSoundFromWave(wave);
	UnloadWave(wave);
	if (s_sounds[id].frameCount == 0 || s_sounds[id].stream.buffer == NULL)
		return 0;
	return 1;
}

static void load_music_file(void)
{
	char path[1024];
	const char *dir = GetApplicationDirectory();

	if (dir == NULL)
		dir = "";
	snprintf(path, sizeof(path), "%saudio/bgm/bgm_ambient.wav", dir);
	path[sizeof(path) - 1] = '\0';
	s_music = LoadMusicStream(path);
	if (s_music.frameCount == 0 || s_music.stream.buffer == NULL || s_music.ctxData == NULL)
		return;
	s_music.looping = 1;
	s_music_loaded = 1;
}

void audio_init(void)
{
	int i;

	memset(s_sounds, 0, sizeof(s_sounds));
	memset(s_sound_loaded, 0, sizeof(s_sound_loaded));
	memset(s_last_play_valid, 0, sizeof(s_last_play_valid));
	memset(s_last_play_ms, 0, sizeof(s_last_play_ms));
	memset(&s_music, 0, sizeof(s_music));
	s_music_loaded = 0;
	s_available = 0;
	s_device_opened = 0;
	s_menu_open = 0;
	s_menu_factor = 1.0f;
	s_duck_factor = 1.0f;
	s_duck_target = 1.0f;
	s_duck_until_ms = 0;
	s_music_fade = 0.0f;
	s_toast_text[0] = '\0';
	s_toast_until_ms = 0;
	s_coin_burst_left = 0;
	s_coin_burst_next_ms = 0;

	settings_load();

	InitAudioDevice();
	if (!IsAudioDeviceReady())
		return;
	s_device_opened = 1;
	s_available = 1;

	for (i = 0; i < SOUND_COUNT; i++)
		s_sound_loaded[i] = load_sound_file((SoundId)i);
	load_music_file();
	apply_sound_volumes();

	if (s_music_loaded) {
		PlayMusicStream(s_music);
		SetMusicVolume(s_music, 0.0f);
	}
}

void audio_shutdown(void)
{
	int i;

	if (s_available) {
		for (i = 0; i < SOUND_COUNT; i++) {
			if (s_sound_loaded[i]) {
				UnloadSound(s_sounds[i]);
				s_sound_loaded[i] = 0;
			}
		}
		if (s_music_loaded) {
			UnloadMusicStream(s_music);
			s_music_loaded = 0;
		}
	}
	if (s_device_opened) {
		CloseAudioDevice();
		s_device_opened = 0;
	}
	s_available = 0;
	s_coin_burst_left = 0;
}

void audio_update(float dt_seconds)
{
	unsigned long now;

	if (!s_available)
		return;
	if (dt_seconds < 0.0f)
		dt_seconds = 0.0f;
	if (dt_seconds > 0.25f)
		dt_seconds = 0.25f;

	if (s_music_loaded) {
		float target_menu = s_menu_open ? MUSIC_MENU_DUCK : 1.0f;

		UpdateMusicStream(s_music);
		s_music_fade += dt_seconds * 1000.0f / MUSIC_FADE_MS;
		if (s_music_fade > 1.0f)
			s_music_fade = 1.0f;
		s_menu_factor = approach(s_menu_factor, target_menu, dt_seconds * MENU_DUCK_RATE);
		now = platform_now_ms();
		if (s_duck_until_ms != 0 && now >= s_duck_until_ms) {
			s_duck_target = 1.0f;
			s_duck_until_ms = 0;
		}
		s_duck_factor = approach(s_duck_factor, s_duck_target, dt_seconds * MUSIC_DUCK_RATE);
		{
			float factor = s_menu_factor < s_duck_factor ? s_menu_factor : s_duck_factor;
			float volume = MUSIC_BUS_GAIN * master_gain() * factor * s_music_fade;

			SetMusicVolume(s_music, volume);
		}
	}
	if (s_coin_burst_left > 0) {
		now = platform_now_ms();
		if (now >= s_coin_burst_next_ms) {
			audio_play(SOUND_COIN);
			s_coin_burst_left--;
			s_coin_burst_next_ms = now + 55UL;
		}
	}
}

void audio_play(SoundId id)
{
	unsigned long now;
	float volume;

	if (!s_available || id < 0 || id >= SOUND_COUNT || !s_sound_loaded[id])
		return;
	now = platform_now_ms();
	if (s_last_play_valid[id] && SOUND_SPECS[id].cooldown_ms > 0 &&
		now >= s_last_play_ms[id] &&
		now - s_last_play_ms[id] < (unsigned long)SOUND_SPECS[id].cooldown_ms)
		return;
	s_last_play_valid[id] = 1;
	s_last_play_ms[id] = now;
	volume = SOUND_SPECS[id].gain * SFX_BUS_GAIN * master_gain();
	SetSoundVolume(s_sounds[id], volume);
	PlaySound(s_sounds[id]);
}

void audio_play_coin_burst(int count)
{
	if (!s_available || count <= 0)
		return;
	audio_play(SOUND_COIN);
	s_coin_burst_left = count - 1;
	if (s_coin_burst_left > 6)
		s_coin_burst_left = 6;
	s_coin_burst_next_ms = platform_now_ms() + 55UL;
}

void audio_set_duck(float factor, int hold_ms)
{
	if (factor < 0.05f)
		factor = 0.05f;
	if (factor > 1.0f)
		factor = 1.0f;
	s_duck_target = factor;
	s_duck_until_ms = platform_now_ms() + (hold_ms > 0 ? (unsigned long)hold_ms : 0UL);
}

void audio_set_menu_open(int open)
{
	s_menu_open = open ? 1 : 0;
}

void audio_toggle_mute(void)
{
	s_muted = s_muted ? 0 : 1;
	audio_show_toast(s_muted ? "已静音" : "取消静音");
	apply_sound_volumes();
	settings_save();
}

int audio_volume_step(int delta)
{
	int next = s_volume_index + delta;
	int changed;

	if (next < 0)
		next = 0;
	if (next > AUDIO_VOLUME_LEVELS - 1)
		next = AUDIO_VOLUME_LEVELS - 1;
	changed = (next != s_volume_index);
	s_volume_index = next;
	show_volume_toast();
	if (changed) {
		apply_sound_volumes();
		settings_save();
	}
	return changed;
}

int audio_volume_set(int index)
{
	int next = index;
	int changed;

	if (next < 0)
		next = 0;
	if (next > AUDIO_VOLUME_LEVELS - 1)
		next = AUDIO_VOLUME_LEVELS - 1;
	changed = (next != s_volume_index);
	s_volume_index = next;
	show_volume_toast();
	if (changed) {
		apply_sound_volumes();
		settings_save();
	}
	return changed;
}

int audio_is_ready(void)
{
	return s_available;
}

int audio_is_muted(void)
{
	return s_muted;
}

int audio_volume_index(void)
{
	return s_volume_index;
}

int audio_volume_percent(void)
{
	return (int)(VOLUME_LEVELS[s_volume_index] * 100.0f + 0.5f);
}

int audio_toast_active(void)
{
	return s_toast_text[0] != '\0' && platform_now_ms() < s_toast_until_ms;
}

const char *audio_toast_text(void)
{
	return s_toast_text;
}
