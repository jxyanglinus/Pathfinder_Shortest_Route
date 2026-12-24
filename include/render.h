#ifndef RENDER_H
#define RENDER_H

#include "game.h"

/* 初始化渲染所需的离屏画布与预生成贴图，必须在首帧绘制前调用 */
void render_init(void);

/* 释放渲染资源与字体缓存，在退出主循环后调用 */
void render_shutdown(void);

/* 绘制一帧完整画面，按当前界面与阶段决定内容 */
void render_frame(const GameState *state);

/* 将窗口实际鼠标坐标换算为固定 1280×720 逻辑坐标，黑边区域结果为逻辑视口外 */
void screen_to_logical(int sx, int sy, int *lx, int *ly);

/* 开屏界面按钮命中检测，返回 SPLASH_START / SPLASH_EXIT，未命中返回 -1 */
int splash_hit_button(int mx, int my);

/* 关卡选择命中检测，返回关卡下标或 level_count（返回主菜单），未命中返回 -1 */
int level_select_hit(const GameState *state, int mx, int my);

/* 关卡选择滚动条命中检测：0 未命中，1 滑块上方轨道，2 滑块，3 滑块下方轨道 */
int level_select_scrollbar_hit(const GameState *state, int mx, int my);

/* 按下滚动条滑块时鼠标在滑块内的纵向偏移 */
int level_select_scrollbar_grab(const GameState *state, int my);

/* 按滚动条滑块纵向位置换算应滚动到的行 */
int level_select_scrollbar_row(const GameState *state, int my, int grab);

/* 局内菜单行命中检测，返回 PAUSE_*，未命中返回 -1 */
int pause_hit_button(int mx, int my);

/* 局内菜单音量条命中检测，返回 0~4 档位，未命中返回 -1 */
int pause_volume_hit_segment(int mx, int my);

/* 左上角菜单图标命中检测，命中返回 1，否则返回 0 */
int play_menu_hit(int mx, int my);

/* 结算框按钮命中检测，返回 CHOICE_*，未命中或禁用项返回 -1 */
int dialog_hit_button(const GameState *state, int mx, int my);

/* 失败结算框按钮命中检测，返回 FAIL_CHOICE_*，未命中返回 -1 */
int fail_dialog_hit_button(int mx, int my);

/* 判断鼠标坐标落在圆环背包哪个槽位上（圆心固定为屏幕中心），未命中返回 -1 */
int backpack_hit_slot(int mx, int my);

#endif
