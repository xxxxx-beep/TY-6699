/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file lv_port.h
 * @brief LVGL 移植层的对外接口(显示 / 时基 / 内存)。
 */

#ifndef __LV_PORT_H
#define __LV_PORT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** 初始化 LVGL 内核(内存池、时基回调、DWT 计数器),不创建任何显示。 */
void UiLvgl_Init(void);
/** 反初始化 LVGL,释放库内状态。 */
void UiLvgl_Deinit(void);

/**
 * @brief P0 体积测量用的冒烟测试:lv_init() 之后立即 lv_deinit(),不画任何像素。
 *
 * 只有在 -DUHSDR_LVGL_P0=1 时才真正调用 LVGL;否则本函数是空函数,不引用
 * LVGL 的任何符号,--gc-sections 会把整个库从镜像里剔除。
 */
void UiLvgl_P0SmokeTest(void);

/** 创建 320x240 的 LVGL 显示,绑定绘制缓冲与簡约 flush 回调(P1 起)。 */
void UiLvgl_DisplayInit(void);

/**
 * @brief 主循环里调用,推进 LVGL 的定时器与刷新。
 *
 * 内部按 LV_DEF_REFR_PERIOD 限流,没有脏区域时几乎不花时间。
 * 未启用 LVGL 时是空函数。
 */
void UiLvgl_TaskHandler(void);

/** P1 测试画面:8 色竖条 + 文字 + 移动方块,跑约 2 秒后返回。 */
void UiLvgl_P1TestScreen(void);

/** 最近一次 flush 的耗时(CPU 周期数)与历史最大值,供测试画面显示。 */
extern volatile uint32_t UiLvgl_LastFlushCycles;
extern volatile uint32_t UiLvgl_MaxFlushCycles;

#ifdef __cplusplus
}
#endif

#endif /* __LV_PORT_H */
