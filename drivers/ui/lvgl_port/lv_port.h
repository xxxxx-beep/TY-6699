/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file lv_port.h
 * @brief LVGL 移植层的对外接口(显示 / 时基 / 内存)。
 *
 * P0 阶段只有冒烟测试;显示 flush、tick、输入设备在 P1 之后陆续加进来。
 */

#ifndef __LV_PORT_H
#define __LV_PORT_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief P0 体积测量用的冒烟测试:lv_init() 之后立即 lv_deinit(),不画任何像素。
 *
 * 只有在 -DUHSDR_LVGL_P0=1 时才真正调用 LVGL;否则本函数是空函数,不引用
 * LVGL 的任何符号,--gc-sections 会把整个库从镜像里剔除。
 *
 * 调用点是 UiDriver_StartUpScreenInit(),因此它不会影响任何显示行为。
 */
void UiLvgl_P0SmokeTest(void);

#ifdef __cplusplus
}
#endif

#endif /* __LV_PORT_H */
