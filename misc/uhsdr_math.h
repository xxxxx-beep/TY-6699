/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **               适用于基于 STM32 的 SDR 收发信机的强大固件                      **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  许可:          GNU GPLv3                                                       **
 ************************************************************************************/
#ifndef __UHSDR_MATH_H
#define __UHSDR_MATH_H

#include "uhsdr_types.h"
/**
 * @brief log10 的快速近似算法
 * @param X 需要求 log10 的数值
 * @return log10(x)
 */
float32_t Math_log10f_fast(float32_t X);
/**
 * @brief 查找缓冲区中的绝对值最大值
 * @param buffer 要搜索的 float32_t 缓冲区
 * @param size 元素个数
 * @return 缓冲区中的绝对值最大值
 */
float32_t Math_absmax(float32_t* buffer, int size);
/**
 * @brief 获取浮点数的符号
 * @param x 要测试的数值
 * @return 小于零返回 -1,等于零返回 0,大于零返回 1
 */
float32_t Math_sign_new (float32_t x);

#endif // __UHSDR_MATH_H
