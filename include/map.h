#ifndef MAP_H
#define MAP_H

#include "game.h"

/* 从可执行文件旁边的 maps/map.dat 读取地图并完成格式化与校验 */
MapStatus map_load(MapData *map);

#endif
