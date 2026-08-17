/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
#ifndef __WATERFALL_COLOURS_H
#define __WATERFALL_COLOURS_H

#include <stdint.h>

// 瀑布图显示用的颜色调色板
//
// 借助以下工具生成：http://www.perbang.dk/rgbgradient/ （使用 "gradient maker"）
//
// 注意事项：
//
//  - 瀑布图调色板范围从 [0] = 最弱信号 到 [63] = 最强信号
//
//	- 最后一个条目 [64]（第 65 个）始终保留给垂直描线颜色。
//    它作为占位符包含在表中，但其值始终会被覆盖。
//
//  - LCD 使用 16 位 (5,6,5) RGB 调色板，其中蓝色 5 位、绿色 6 位、红色 5 位，
//    由下面的 "RGB" 宏生成
//
#define RGB(red,green,blue)(uint16_t)(((red>>3)<<11)|((green>>2)<<5)|(blue>> 3))
//
//
// 瀑布图灰度配色：弱 = 暗，最强 = 白
//
extern const uint16_t waterfall_grey[];

// 该调色板将弱信号表示为"冷"色（蓝），强信号表示为"热"色（红）
//
extern const uint16_t waterfall_cold_hot[];

//
// 瀑布图蓝色配色：弱 = 暗，最强 = 白
//
extern const uint16_t waterfall_blue[];

extern const uint16_t waterfall_rainbow[];

#endif
