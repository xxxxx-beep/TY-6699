/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file screen_main.h
 * @brief LVGL 主屏。
 *
 * P2.2 阶段只有顶部那条 E4 选项条,其余区域先空着 —— 频率、表头、频谱
 * 会在后续步骤里一块块接上来。先建屏是因为选项条必须有个家。
 */

#ifndef __SCREEN_MAIN_H
#define __SCREEN_MAIN_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 建立主屏并切过去(顺手拆掉开机画面,把内存还给 LVGL 的池子)。
 *
 * 重复调用不会重建,只会整屏重画一次 —— 菜单、按键测试这些还在用旧渲染器
 * 的画面退出时靠它恢复。
 */
void UiScreenMain_Create(void);

/**
 * @brief 每轮主循环调用:从模型快照里取数,更新屏上的控件。
 */
void UiScreenMain_Task(void);

/** 主屏是否已经建立。 */
bool UiScreenMain_IsCreated(void);

#ifdef __cplusplus
}
#endif

#endif /* __SCREEN_MAIN_H */
