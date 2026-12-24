#ifndef AUDIO_H
#define AUDIO_H

/* 语义音效事件：与 resources/audio/sfx 下文件一一对应 */
typedef enum {
	SOUND_UI_MOVE = 0,
	SOUND_UI_CONFIRM,
	SOUND_UI_BACK,
	SOUND_UI_DENY,
	SOUND_LEVEL_START,
	SOUND_MENU_TOGGLE,
	SOUND_STEP_1,
	SOUND_STEP_2,
	SOUND_WALL_BUMP,
	SOUND_COIN,
	SOUND_MAGNET_PULL,
	SOUND_BACKPACK_OPEN,
	SOUND_BACKPACK_CLOSE,
	SOUND_ITEM_PICKUP,
	SOUND_ITEM_DROP,
	SOUND_MAGNET_USE,
	SOUND_LAMP_USE,
	SOUND_PORTAL_CHARGE,
	SOUND_PORTAL_ENTER,
	SOUND_PORTAL_ARRIVE,
	SOUND_PORTAL_CANCEL,
	SOUND_TRANSITION,
	SOUND_KEY_PICKUP,
	SOUND_DOOR_UNLOCK,
	SOUND_DOOR_BUMP,
	SOUND_BOULDER_PUSH,
	SOUND_BOULDER_BREAK,
	SOUND_FAIL_THORN,
	SOUND_FAIL_STEP_LIMIT,
	SOUND_CLEAR,
	SOUND_RESTART,
	SOUND_ERROR,
	SOUND_COUNT
} SoundId;

/* 音量总档数：20% / 40% / 60% / 80% / 100% */
#define AUDIO_VOLUME_LEVELS 5
#define AUDIO_VOLUME_DEFAULT_INDEX 3
#define AUDIO_TOAST_MS 1200

/* 初始化音频设备、读取设置并加载音频资源；失败时静默降级，不阻塞游戏 */
void audio_init(void);

/* 释放音频资源并关闭音频设备 */
void audio_shutdown(void);

/* 每帧推进音乐流、淡入淡出、避让恢复与音量过渡；dt 为真实秒数 */
void audio_update(float dt_seconds);

/* 按事件节流规则播放一次音效 */
void audio_play(SoundId id);

/* 吸铁石连收金币：立即播放首枚并按间隔补播若干枚，形成快速点列 */
void audio_play_coin_burst(int count);

/* 背景音乐临时避让：保持 hold_ms 后平滑恢复 */
void audio_set_duck(float factor, int hold_ms);

/* 局内菜单打开时音乐降至一半，关闭后恢复 */
void audio_set_menu_open(int open);

/* 切换全局静音；不改变当前音量档位 */
void audio_toggle_mute(void);

/* 调整音量档位并返回是否实际改变：step 用于快捷键，set 用于菜单音量条点击 */
int audio_volume_step(int delta);
int audio_volume_set(int index);

/* 只读状态查询，供渲染与输入分支使用 */
int audio_is_ready(void);
int audio_is_muted(void);
int audio_volume_index(void);
int audio_volume_percent(void);
int audio_toast_active(void);
const char *audio_toast_text(void);

#endif
