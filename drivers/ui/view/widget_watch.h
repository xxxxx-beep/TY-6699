/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file widget_watch.h
 * @brief 守听界面:整屏 3D 瀑布(透视山脉图),最前面一行就是当前频谱,
 *        左上角频率与模式,右上角滤波器与收/发。
 *
 * 只能从菜单 Spectrum Type = 3D WF 进出(见 UiDriver_IsWatchScreen)。
 * 显示期间 E4:转动调频率,短按换调谐步进,长按切到"调显示宽度"再长按切回。
 */

#ifndef __WIDGET_WATCH_H
#define __WIDGET_WATCH_H

#include "lvgl.h"

#include "ui_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 建守听界面的全部控件(整屏)。 */
void UiWatch_Create(lv_obj_t* parent);

/** @brief 每轮主循环调用:有新的一帧,或频率/通带/宽度变了,就重画。 */
void UiWatch_Update(const ui_model_t* model);

/** @brief 屏幕被删掉时调用,清掉静态指针。 */
void UiWatch_Forget(void);

#ifdef __cplusplus
}
#endif

#endif /* __WIDGET_WATCH_H */
