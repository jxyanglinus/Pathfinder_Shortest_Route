#ifndef RENDER_H
#define RENDER_H

#include "game.h"

/* 绘制一帧完整画面，按当前阶段决定内容 */
void render_frame(const GameState *state);

/* 判断鼠标坐标落在结算框哪个按钮上，返回 CHOICE_EXIT / CHOICE_RESTART，未命中返回 -1 */
int dialog_hit_button(int mx, int my);

/* 判断鼠标坐标落在圆环背包哪个槽位上（圆心固定为屏幕中心），未命中返回 -1 */
int backpack_hit_slot(int mx, int my);

#endif
