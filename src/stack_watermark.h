/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file stack_watermark.h
 * @brief 栈高水位测量:上电时把空闲 RAM 填成特征值,运行后看最低被覆盖到哪。
 *
 * 只用于评估余量,不参与任何功能。读数是"上电以来栈最深到过哪里",
 * 用调试器读 StackWatermark_PeakUsed 即可。
 */

#ifndef __STACK_WATERMARK_H
#define __STACK_WATERMARK_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 上电时调用一次(越早越好):把栈区填成特征值。 */
void StackWatermark_Init(void);

/** @brief 周期性调用(约 1 Hz):更新下面两个读数。 */
void StackWatermark_Scan(void);

/** @brief 上电以来栈用过的最大字节数(= _estack - 最低被写过的地址)。 */
extern volatile uint32_t StackWatermark_PeakUsed;

/** @brief 填过特征值的区域里还剩多少没被碰过(参考值)。 */
extern volatile uint32_t StackWatermark_FreeMin;

#ifdef __cplusplus
}
#endif

#endif /* __STACK_WATERMARK_H */
