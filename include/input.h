#ifndef INPUT_H
#define INPUT_H

#include "game.h"

/* 处理本帧所有键盘消息 */
void input_handle(GameState *state);

/* 复位到初始游玩状态 */
void game_reset(GameState *state);

#endif
