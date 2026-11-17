/**
 * @file screen_cb.h
 * @brief CB 模式整屏(原型)。只读 ui_cb_view_t 快照,不碰任何全局状态。
 */

#ifndef __SCREEN_CB_H
#define __SCREEN_CB_H

#include "lvgl.h"
#include "cb_view.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 建 CB 屏(不切换过去),返回屏对象。重复调用返回同一块屏。 */
lv_obj_t* UiScreenCb_Create(void);

/** @brief 按快照刷新;值没变的控件不置脏。 */
void UiScreenCb_Update(const ui_cb_view_t* v);

/** @brief 删掉 CB 屏(调用前先切到别的屏)。 */
void UiScreenCb_Destroy(void);

/**
 * @brief 模式切换过场卡片(画在 lv_layer_top 上,哪块屏都能盖)。
 * @param mode   切换到的模式
 * @param detail 第二行,如 "CEPT 40  CH 19  FM" / "20m  USB  14.074"
 */
void UiModeCard_Show(ui_app_mode_t mode, const char* detail);
void UiModeCard_Hide(void);

#ifdef __cplusplus
}
#endif

#endif /* __SCREEN_CB_H */
