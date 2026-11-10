/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file widget_e4_bar.h
 * @brief 顶部横向选项条:E4 编码器的全部选项排成一条首尾相接的循环表。
 *
 * 旧界面里 E4 的选项是竖着的五行走马灯(中间一行长名字 + 上下两行短名字)。
 * 换成横条的理由:320x240 上纵向的每一像素都比横向贵,而选项本身是"一维
 * 序列",横着排更贴合编码器的操作方向,也顺便把中间那一大块留给频率和频谱。
 *
 * 条上左边是当前项,右边固定 4 格显示"当前项之后的第 1..4 项",下标取模 ——
 * 转到底直接接回开头,不会卡在末尾,也不会整条弹回。
 *
 * 数据来源只有 ui_model_t.e4,不读任何全局量。格子文字来自模型层的选项表
 * (UiModel_E4ItemShort),所以条上出现的名字和旧面板完全一致。
 */

#ifndef __WIDGET_E4_BAR_H
#define __WIDGET_E4_BAR_H

#include "lvgl.h"
#include "ui_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 在 parent 顶部铺一条选项条(0,0,320,40)。
 *
 * 容器、卡片、4 个格子一次建好;格子里装哪一项由每帧 Update() 按光标取模决定。
 */
void UiE4Bar_Create(lv_obj_t* parent);

/**
 * @brief 按最新状态刷新高亮与 4 格内容,必要时换族色。
 *
 * 每轮主循环调用。内部逐项比较,状态没变就什么都不做。
 */
void UiE4Bar_Update(const ui_e4_view_t* view);

/** @brief 父屏幕被删掉之后调用:忘掉已经不存在的对象(不删除任何对象)。 */
void UiE4Bar_Forget(void);

#ifdef __cplusplus
}
#endif

#endif /* __WIDGET_E4_BAR_H */
