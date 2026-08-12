/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 ******************************************************************************
 * @file    iir_7_5k.c
 * @author  K Atanassov - M0NKA 2014
 * @brief   mcHF QRP 收发信机音频 IIR 滤波器系数定义
 * @note    采用 Lattice ARMA（格型自回归滑动平均）结构
 *          ARM CMSIS-DSP 库要求系数按时间倒序排列
 * @version GNU GPLv3
 ******************************************************************************
 */

#include "filters.h"
//
// 备选滤波器，由 DD4WH 于 2016-02-18 使用 MATLAB fdatools 设计
// 24k 采样率，Lattice ARMA（格型自回归滑动平均）结构
// 8 阶 IIR 椭圆低通滤波器（LPF）
// 通带频率：7500 Hz
// 阻带衰减：60 dB
// 系数顺序与 MATLAB 输出顺序相反
//
//

#define IIR_7k5_numStages 8


/**
 * @brief IIR 椭圆低通滤波器（LPF），通带 7.5 kHz
 */
const arm_iir_lattice_instance_f32 IIR_7k5_LPF =
{
    .numStages = IIR_7k5_numStages,
    .pkCoeffs  = (float*) (const float[])
    {
        0.171676312284558,
        -0.248915944482148,
        0.554808670292421,
        -0.0804708303821426,
        0.937673773552786,
        0.255249586500978,
        0.996592749183544,
        0.364810653255913
    },

    .pvCoeffs = (float*) (const float[])
    {
        0.0631810509418012,
        0.273620653809899,
        0.462876563831051,
        0.260420336947869,
        -0.123177317150119,
        -0.0730805396001466,
        0.0163120102308616,
        0.00402985085145935,
        0.00101856811686258
    }
};


