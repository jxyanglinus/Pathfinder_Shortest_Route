#ifndef MAP_H
#define MAP_H

#include "game.h"

/* 按地图类型从 maps/<relative_path> 读取关卡地图并完成格式化与校验 */
MapStatus map_load(MapData *map, const char *relative_path, MapType map_type);

/* 读取 maps/levels.txt 关卡清单，填充关卡编号、名称与地图相对路径 */
LevelListStatus levels_load(LevelInfo *levels, int *count);

/* 读取与可执行文件同级的 save.txt，把已通关记录合并到关卡列表 */
void save_load(LevelInfo *levels, int count);

/* 把已通关关卡的最佳成绩写回 save.txt */
void save_write(const LevelInfo *levels, int count);

#endif
