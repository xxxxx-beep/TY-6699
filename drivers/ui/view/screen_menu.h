/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file screen_menu.h
 * @brief LVGL 菜单屏(P3):下钻分页 + 顶部收发信机摘要条。
 *
 * 只吃 ui_model_t::menu 这一页 8 行的快照;菜单树本身、光标、翻页逻辑都在
 * 模型/旧菜单代码那边。版式见 docs/ui-visual-spec.md 第 7 节。
 *
 * 由 screen_main.c 调度:model->menu.open 为 true 时它接管整屏,关掉时
 * 把屏幕删掉(内存还给 LVGL 池子),主屏整屏重画一次。
 */

#ifndef __SCREEN_MENU_H
#define __SCREEN_MENU_H

#include <stdbool.h>

#include "ui_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 菜单打开的第一步:只建空屏并切过去,不铺控件。
 *
 * 调用者随后应当先释放主屏(见 screen_main.c 的说明),再调
 * UiScreenMenu_Task() 铺控件 —— 两屏的控件同时在池子里会分配失败。
 */
void UiScreenMenu_Prepare(void);

/** @brief 菜单打开时每轮调用:第一次会建屏并切过去,之后只更新变了的部分。 */
void UiScreenMenu_Task(const ui_model_t* model);

/** @brief 删除菜单屏。调用前必须已经切回别的屏幕。 */
void UiScreenMenu_Close(void);

/** 菜单屏当前是否存在。 */
bool UiScreenMenu_IsOpen(void);

/** 换主题后按新调色板重建菜单屏(菜单没开时什么也不做)。 */
void UiScreenMenu_Restyle(void);

#ifdef __cplusplus
}
#endif

#endif /* __SCREEN_MENU_H */
