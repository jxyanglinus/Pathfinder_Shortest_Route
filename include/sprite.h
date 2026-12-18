#ifndef SPRITE_H
#define SPRITE_H

/* 角色像素画布为 25x25 逻辑像素，每个逻辑像素在屏幕上画成 4x4，正好铺满一个 100x100 网格。
   花括号内每个字符是一种颜色，'.' 表示透明。
   O 描边  F 毛色  L 亮毛  D 暗毛  W 口鼻  E 眼睛  K 眼睛高光  P 鼻头与耳内与腮红
   R 围巾  r 围巾高亮  B 背包  b 背包高亮  N 背包扣  H 金属扣高光 */

#define SPRITE_SIZE 25
#define SPRITE_SCALE 4

/* 正面（朝下）：三角形尖耳底边齐平于头顶、杏眼带高光、粉鼻与腮红、红围巾 */
static const char *const SPRITE_FRONT[SPRITE_SIZE] = {
	".........................",
	".........................",
	".........................",
	".........................",
	"........O.......O........",
	".......OLO.....OLO.......",
	"......OLFFO...OLFFO......",
	".....OFPPPFO.OFPPPFO.....",
	".....OLLLLLFFFFFFFFO.....",
	".....OLLLFFFFFFFDDDO.....",
	".....OFFFFFFFFFFFFDO.....",
	".....OFFWEKFFFKEWFFO.....",
	".....OFFEEFFFFFEEFFO.....",
	".....OFFEEFFFFFEEFFO.....",
	".....OFPFFWWWWWFFPFO.....",
	".....OFFFFWPPPWFFFFO.....",
	".....ODFFFWPPPWFFFDO.....",
	"......ORRrrRRRRRRRO......",
	"........OBOOOOOBO........",
	"........OBLLFFDBO........",
	"........OBLLFFDBO........",
	"........OBLLFFDBO........",
	"........OWWWOWWWO........",
	".........................",
	"........................."
};

/* 背面（朝上）：看不到脸，背包占满背部，红围巾横过颈部 */
static const char *const SPRITE_BACK[SPRITE_SIZE] = {
	".........................",
	".........................",
	".........................",
	".........................",
	"........O.......O........",
	".......OLO.....OLO.......",
	"......OLFFO...OLFFO......",
	".....OFPPPFO.OFPPPFO.....",
	".....OLLLLLFFFFFFFFO.....",
	".....OLLLFFFFFFFDDDO.....",
	".....OFFFFFFFFFFFFDO.....",
	".....OLLFFFFFFFFFDDO.....",
	".....OLLFFFFFFFFFDDO.....",
	".....OLFFFFFFFFFFDDO.....",
	".....OLFFFFFFFFFFDDO.....",
	".....OFFFFFFFFFFFFDO.....",
	".....OFFFFFFFFFFFFDO.....",
	"......ORRrrRRRRRRRO......",
	".......OOOOOOOOOOO.......",
	".......OBBNNHNNBBO.......",
	".......OBBbbbbbBBO.......",
	".......OBNNNHNNNBO.......",
	"........OWWWBWWWO........",
	".........................",
	"........................."
};

/* 侧面（朝左）：短口鼻、背包在身后、卷尾贴体侧，朝右时水平镜像此图 */
static const char *const SPRITE_SIDE[SPRITE_SIZE] = {
	".........................",
	".........................",
	".........................",
	".........................",
	"..............O..........",
	".............OLO.........",
	"............OLFFO........",
	"...........OFPPPFO.......",
	".....OLLLLLFFFFFFFFO.....",
	".....OLLLFFFFFFFDDDO.....",
	".....OFFFFFFFFFFFFDO.....",
	".....OFFFKEFFFFFFFFO.....",
	"..OWWWWFFEEFFFFFFFDO.....",
	"..OPPWWFFEEFFFFFFFDO.....",
	"..OWWWWFFFFFFFFFFFDO.....",
	".....OLLFFFFFFFFFDDO.....",
	".....OFFFFFFFFFFFFDO.....",
	"......ORRrrRRRRRRRO......",
	"........OOOOOBBBB........",
	"........OLLFFBNNB........",
	"........OLLFFBBBOFFDO....",
	"........OLLFFFFFOFFDO....",
	"........OWWWOOOOOOOOO....",
	".........................",
	"........................."
};

#endif
