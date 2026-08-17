/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               mcHF QRP 收发信机                                 **
**                             K Atanassov - M0NKA 2014                            **
**                                                                                 **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  文件名:                                                                        **
**  描述:                                                                          **
**  最后修改:                                                                      **
**  许可:		GNU GPLv3                                                          **
************************************************************************************/

#ifndef __UI_ROTARY_H
#define __UI_ROTARY_H

#include <stdint.h>
#include "uhsdr_board.h"
// 某些编码器带有定位(detent),每次咔哒
// 会产生 x 数量的脉冲
#define USE_DETENTED_ENCODERS
#define USE_DETENTED_VALUE	4

// 量程上限和下限处的保护带
// 取决于编码器质量和去抖
// 电容
#define ENCODER_FLICKR_BAND	4

// 用于产生非线性的除数
#define ENCODER_LOG_D	1

// 音频增益公共结构体

typedef struct EncoderSelection
{
    // 电位器值
    //
    uint16_t value_old;			// 先前的值
    uint16_t value_new;			// 最新的当前值
    uint8_t	de_detent;			// 软件去定位标志
    TIM_TypeDef* tim;

} EncoderSelection;

// 仅保留以供参考:
/*
typedef struct EncoderSelection
{
    // 电位器值
    //
    ulong	value_old;			// 先前的值
    ulong	value_new;			// 最新的当前值
    uchar	de_detent;			// 软件去定位标志
    TIM_TypeDef* tim;

} EncoderSelection;
*/

/**
 * @brief 初始化频率编码器(ENCFREQ)
 */
void UiRotaryFreqEncoderInit(void);

/**
 * @brief 旧版 ENC1 初始化兼容入口；单编码器布局中不启动硬件
 */
void UiRotaryEncoderOneInit(void);
/**
 * @brief 旧版 ENC2 初始化兼容入口；单编码器布局中不启动硬件
 */
void UiRotaryEncoderTwoInit(void);
/**
 * @brief 旧版 ENC3 初始化兼容入口；单编码器布局中不启动硬件
 */
void UiRotaryEncoderThreeInit(void);
/**
 * @brief 编码器 ID 枚举,用作 encSel 数组与 encoderIO 数组的索引
 */
enum EncoderId
{
    ENC1 = 0,
    ENC2,
    ENC3,
    ENCFREQ,
    ENC_MAX // 此项必须位于最后
};

/**
 * @brief   读取指定编码器自上次读取以来的计数变化量
 * @details 从定时器计数器读取当前值,处理上溢/下溢回绕,
 *          并执行软件去定位(de-detent)处理后返回差值。
 * @param   encId 编码器索引,取值参见 enum EncoderId
 * @return  编码器计数差值;无变化或 ID 无效时返回 0
 */
int UiDriverEncoderRead(const uint32_t encId);

#endif
