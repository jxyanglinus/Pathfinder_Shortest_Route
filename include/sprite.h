#ifndef SPRITE_H
#define SPRITE_H

/* 角色像素画布为 25x25 逻辑像素，每个逻辑像素在屏幕上画成 2x2，正好铺满一个 50x50 网格。
   花括号内每个字符是一种颜色，'.' 表示透明。
   O 描边  F 毛色  W 口鼻  E 眼睛  P 鼻头与耳内  H 帽子  R 帽带  B 背包  N 背包扣 */

#define SPRITE_SIZE 25
#define SPRITE_SCALE 2

/* 正面（朝下）：高尖耳露出帽外、杏眼、粉鼻 */
static const char *const SPRITE_FRONT[SPRITE_SIZE] = {
	".........................",
	".........................",
	"......OFO.......OFO......",
	"......OFO.OOOOO.OFO......",
	"......OFOOHHHHHOOFO......",
	"......OFOOHHHHHOOFO......",
	".....OFPFORRRRROFPFO.....",
	".....OFPFOHHHHHOFPFO.....",
	".....OFFFFFFFFFFFFFO.....",
	".....OFFFFFFFFFFFFFO.....",
	".....OFFFFFFFFFFFFFO.....",
	".....OFFWEFFFFFEWFFO.....",
	".....OFFEEFFFFFEEFFO.....",
	".....OFFEEFFFFFEEFFO.....",
	".....OFFFFWWWWWFFFFO.....",
	".....OFFFFWPPPWFFFFO.....",
	".....OFFFFWPPPWFFFFO.....",
	"......OOOOOOOOOOOOO......",
	"........OBOOOOOBO........",
	"........OBFFFFFBO........",
	"........OBFFFFFBO........",
	"........OBFFFFFBO........",
	"........OWWWOWWWO........",
	".........................",
	"........................."
};

/* 背面（朝上）：看不到脸，背包占满背部 */
static const char *const SPRITE_BACK[SPRITE_SIZE] = {
	".........................",
	".........................",
	"......OFO.......OFO......",
	"......OFO.OOOOO.OFO......",
	"......OFOOHHHHHOOFO......",
	"......OFOOHHHHHOOFO......",
	".....OFPFORRRRROFPFO.....",
	".....OFPFOHHHHHOFPFO.....",
	".....OFFFFFFFFFFFFFO.....",
	".....OFFFFFFFFFFFFFO.....",
	".....OFFFFFFFFFFFFFO.....",
	".....OFFFFFFFFFFFFFO.....",
	".....OFFFFFFFFFFFFFO.....",
	".....OFFFFFFFFFFFFFO.....",
	".....OFFFFFFFFFFFFFO.....",
	".....OFFFFFFFFFFFFFO.....",
	".....OFFFFFFFFFFFFFO.....",
	"......OOOOOOOOOOOOO......",
	"........OOOOOOOOO........",
	"........OBBNNNBBO........",
	"........OBBBBBBBO........",
	"........OBNNNNNBO........",
	"........OWWWBWWWO........",
	".........................",
	"........................."
};

/* 侧面（朝左）：短口鼻、背包在身后、卷尾贴体侧，朝右时水平镜像此图 */
static const char *const SPRITE_SIDE[SPRITE_SIZE] = {
	".........................",
	".........................",
	"................OFO......",
	"..........OOOOO.OFO......",
	".........OHHHHHOOFO......",
	".........OHHHHHOOFO......",
	".........ORRRRROFPFO.....",
	".........OHHHHHOFPFO.....",
	".....OFFFFFFFFFFFFFO.....",
	".....OFFFFFFFFFFFFFO.....",
	".....OFFFFFFFFFFFFFO.....",
	".....OFFFEEFFFFFFFFO.....",
	"..OWWWWFFEEFFFFFFFFO.....",
	"..OPPWWFFEEFFFFFFFFO.....",
	"..OWWWWFFFFFFFFFFFFO.....",
	".....OFFFFFFFFFFFFFO.....",
	".....OFFFFFFFFFFFFFO.....",
	"......OOOOOOOOOOOOO......",
	"........OOOOOBBBB........",
	"........OFFFFBNNB........",
	"........OFFFFBBBOFFFO....",
	"........OFFFFFFFOFFFO....",
	"........OWWWOOOOOOOOO....",
	".........................",
	"........................."
};

#endif
