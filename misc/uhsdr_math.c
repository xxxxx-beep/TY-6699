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
#include <malloc.h>
#include <string.h>
#include <assert.h>
#include "uhsdr_math.h"

/**
 * @brief log10 的快速算法
 *
 * 这是 log2() 的快速近似:
 * Y = C[0]*F*F*F + C[1]*F*F + C[2]*F + C[3] + E;
 * log10f 恰好等于 log2(x)/log2(10.0f)
 * Math_log10f_fast(x) =(log2f_approx(x)*0.3010299956639812f)
 *
 * @param X 需要求 log10 的数值
 * @return log10(x)
 */
float32_t Math_log10f_fast(float32_t X) {
    float Y, F;
    int E;
    F = frexpf(fabsf(X), &E);
    Y = 1.23149591368684f;
    Y *= F;
    Y += -4.11852516267426f;
    Y *= F;
    Y += 6.02197014179219f;
    Y *= F;
    Y += -3.13396450166353f;
    Y += E;
    return(Y * 0.3010299956639812f);
}

/**
 * @brief 查找绝对值最大值(即忽略符号的最大值)
 * @param buffer 要搜索的 float32_t 缓冲区
 * @param size 元素个数
 * @return 缓冲区中 size 个元素的实际绝对值最大值
 */
float32_t Math_absmax(float32_t* buffer, int size)
{
    float32_t min, max;
    uint32_t  pindex;

    arm_max_f32(buffer, size, &max, &pindex);      // 查找施加增益后缓冲区中音频的绝对值
    arm_min_f32(buffer, size, &min, &pindex);

    return -min>max?-min:max;
}

/**
 * @brief 获取浮点数的符号
 * @param x 要测试的数值
 * @return 小于零返回 -1,等于零返回 0,大于零返回 1
 */
float32_t Math_sign_new (float32_t x) {
    return (x < 0) ? -1.0 : ( (x > 0) ? 1.0 : 0.0);
}
