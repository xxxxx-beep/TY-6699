/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file widget_spectrum.h
 * @brief 主屏频谱区:一条 256 点 FFT 的实时频谱。
 *
 * 数据来自模型层的 ui_spectrum_src(音频中断收 IQ、主循环做 FFT),这里只负责
 * 把 256 个电平画成填充轮廓,叠上滤波器通带、kHz/10 dB 网格和调谐线。瀑布图是下一步。
 */

#ifndef __WIDGET_SPECTRUM_H
#define __WIDGET_SPECTRUM_H

#include "lvgl.h"

#include "ui_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 在建主屏时调用,占住频谱区。 */
void UiSpectrum_View_Create(lv_obj_t* parent);

/** @brief 每轮主循环调用:有新的一帧,或通带/调谐线/解码条变了,就重画。 */
void UiSpectrum_View_Update(const ui_model_t* model);

/** @brief 主屏被删掉时调用,清掉静态指针。 */
void UiSpectrum_View_Forget(void);

#ifdef __cplusplus
}
#endif

#endif /* __WIDGET_SPECTRUM_H */
