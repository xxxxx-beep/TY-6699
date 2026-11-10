/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file widget_meter.h
 * @brief 主屏电平表:一行 22 px。接收时是 S 表 + dBm 读数,发射时同一位置
 *        换成正向功率 + SWR/ALC/AUD 两条细条。
 *
 * 33 段一格一个表点,由一个对象自绘(不是 33 个小方块对象),版式见 widget_meter.c。
 *
 * 数据全部来自 ui_model_t,不自己算电平,也不读任何全局量。
 */

#ifndef __WIDGET_METER_H
#define __WIDGET_METER_H

#include "lvgl.h"
#include "ui_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 在主屏中左部建仪表块(紧贴顶部选项条下沿)。 */
void UiMeter_Create(lv_obj_t* parent);

/** @brief 每轮主循环调用;读数没变就什么都不做。 */
void UiMeter_Update(const ui_model_t* model);

/** @brief 父屏幕被删掉之后调用:忘掉已经不存在的对象(不删除任何对象)。 */
void UiMeter_Forget(void);

#ifdef __cplusplus
}
#endif

#endif /* __WIDGET_METER_H */
