#include <raylib.h>

#include "platform.h"

/* 统一使用 raylib 单调时间作为游戏动画与过场时间基准 */
unsigned long platform_now_ms(void)
{
	double t = GetTime() * 1000.0;

	if (t < 0.0)
		t = 0.0;
	return (unsigned long)t;
}
