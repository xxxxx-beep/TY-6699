/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file widget_status.h
 * @brief 主屏状态徽章行(UI_Y_STATUS):模式、频段、VFO、SPLIT、LOCK、滤波器。
 */

#ifndef __WIDGET_STATUS_H
#define __WIDGET_STATUS_H

#include "lvgl.h"
#include "ui_model.h"

#ifdef __cplusplus
extern "C" {
#endif

void UiStatus_Create(lv_obj_t* parent);
void UiStatus_Update(const ui_model_t* model);

/** @brief 父屏幕被删掉之后调用:忘掉已经不存在的对象(不删除任何对象)。 */
void UiStatus_Forget(void);

#ifdef __cplusplus
}
#endif

#endif /* __WIDGET_STATUS_H */
