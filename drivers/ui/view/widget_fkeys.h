/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file widget_fkeys.h
 * @brief 底栏:F1..F5 五格,和面板下方的实体按键一一对齐(每格 64 px)。
 *
 * 主屏和菜单屏各有一条,所以做成实例(ui_fkeys_t);主屏那条另有
 * UiFkeys_Create / UiFkeys_Update 两个便捷入口,直接吃模型快照。
 */

#ifndef __WIDGET_FKEYS_H
#define __WIDGET_FKEYS_H

#include "lvgl.h"
#include "ui_model.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    lv_obj_t* cell[UI_MODEL_FBUTTON_COUNT];
    lv_obj_t* label[UI_MODEL_FBUTTON_COUNT];
    lv_obj_t* accent[UI_MODEL_FBUTTON_COUNT];
} ui_fkeys_t;

/** @brief 在 parent 的 UI_Y_FKEYS 处建一条底栏。 */
void UiFkeys_Init(ui_fkeys_t* k, lv_obj_t* parent);

/** @brief 设置第 i 格的文字与状态;没变就不置脏。text 为 NULL 表示空格。 */
void UiFkeys_SetKey(ui_fkeys_t* k, uint8_t i, const char* text, ui_fbtn_state_t st);

/** 主屏那条。 */
void UiFkeys_Create(lv_obj_t* parent);
void UiFkeys_Update(const ui_model_t* model);

/** @brief 主屏被删掉之后调用:忘掉已经不存在的对象(不删除任何对象)。 */
void UiFkeys_Forget(void);

#ifdef __cplusplus
}
#endif

#endif /* __WIDGET_FKEYS_H */
