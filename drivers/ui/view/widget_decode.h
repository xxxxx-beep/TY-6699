/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file widget_decode.h
 * @brief 解码文本条:CW 解码(带 WPM)、RTTY、BPSK 解出的字符,贴在频谱区底边。
 *
 * 只在模型说 decode_on 时显示;关掉时整条隐藏,下面的频谱占位露出来。
 */

#ifndef __WIDGET_DECODE_H
#define __WIDGET_DECODE_H

#include "lvgl.h"
#include "ui_model.h"

#ifdef __cplusplus
extern "C" {
#endif

void UiDecode_Create(lv_obj_t* parent);
void UiDecode_Update(const ui_model_t* model);

/** @brief 父屏幕被删掉之后调用:忘掉已经不存在的对象(不删除任何对象)。 */
void UiDecode_Forget(void);

#ifdef __cplusplus
}
#endif

#endif /* __WIDGET_DECODE_H */
