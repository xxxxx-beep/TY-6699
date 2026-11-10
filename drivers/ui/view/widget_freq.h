/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file widget_freq.h
 * @brief 主屏频率块:主频率行(含收发/功率列)+ 副行(另一个 VFO、XVTR、步进)。
 *
 * 只显示模型层算好的频率(含变频器换算与 CW 侧音偏移),不在视图里做
 * 任何换算 —— 换算规则和旧桌面共用同一份实现(UiModel_GetDisplayFrequency)。
 */

#ifndef __WIDGET_FREQ_H
#define __WIDGET_FREQ_H

#include "lvgl.h"
#include "ui_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 建频率块(UI_Y_FREQ .. UI_Y_SPECTRUM)。 */
void UiFreq_Create(lv_obj_t* parent);

/** @brief 每轮主循环调用;内容没变就什么都不做。 */
void UiFreq_Update(const ui_model_t* model);

/** @brief 父屏幕被删掉之后调用:忘掉已经不存在的对象(不删除任何对象)。 */
void UiFreq_Forget(void);

/** @brief 把 Hz 写成 "14.074.000"(每三位一个点)。菜单摘要条也用它。 */
void UiFreq_FormatHz(uint64_t hz, char* out, size_t out_len);

#ifdef __cplusplus
}
#endif

#endif /* __WIDGET_FREQ_H */
