/*
  Copyright (C) 2018 James C. Ahlstrom

  版权所有。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  本程序的分发是希望它对您有用，但没有任何担保；
  甚至没有对适销性或特定用途适用性的默示担保。
  有关更多详细信息，请参阅 GNU 通用公共许可证。

  您应当已随本程序收到一份 GNU 宽通用公共许可证的副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <complex.h>

#include "filter.h"
#include "filter_coef.h"
#include "debug_alloc.h"

#include "fdv_arm_math.h"

#define cmplx(value) (COSF(value) + SINF(value) * I)

/*
 * 这是一个滤波器函数库。这些函数从 Quisk 移植而来，并被转换为单精度实现。
 */

/*---------------------------------------------------------------------------*\

  FUNCTIONS...: quisk_filt_cfInit
  AUTHOR......: Jim Ahlstrom
  DATE CREATED: 27 August 2015
  MODIFIED: 4 June 2018

  初始化一个具有复数样本、实数或复数系数的 FIR 滤波器。

\*---------------------------------------------------------------------------*/

/**
 * @brief 初始化一个具有复数样本、实数或复数系数的 FIR 滤波器
 * @param filter 待初始化的 FIR 滤波器结构体
 * @param coefs 实数滤波器系数数组
 * @param taps 滤波器抽头数
 */

void quisk_filt_cfInit(struct quisk_cfFilter * filter, float * coefs, int taps) {
    // 使用 coefs 和 taps 准备一个新的滤波器。样本为复数，
    // 系数可以是实数或复数。
    filter->dCoefs = coefs;
    filter->cpxCoefs = NULL;
    filter->cSamples = (complex float *)MALLOC(taps * sizeof(complex float));
    memset(filter->cSamples, 0, taps * sizeof(complex float));
    filter->ptcSamp = filter->cSamples;
    filter->nTaps = taps;
    filter->cBuf = NULL;
    filter->nBuf = 0;
    filter->decim_index = 0;
}

/*---------------------------------------------------------------------------*\

  FUNCTIONS...: quisk_filt_destroy
  AUTHOR......: Jim Ahlstrom
  DATE CREATED: 27 August 2015
  MODIFIED: 4 June 2018

  销毁 FIR 滤波器并释放全部资源。

\*---------------------------------------------------------------------------*/

/**
 * @brief 销毁 FIR 滤波器并释放其占用的全部资源
 * @param filter 待销毁的 FIR 滤波器结构体
 */

void quisk_filt_destroy(struct quisk_cfFilter * filter) {
    if (filter->cSamples) {
        FREE(filter->cSamples);
        filter->cSamples = NULL;
    }

    if (filter->cBuf) {
        FREE(filter->cBuf);
        filter->cBuf = NULL;
    }

    if (filter->cpxCoefs) {
        FREE(filter->cpxCoefs);
        filter->cpxCoefs = NULL;
    }
}

/*---------------------------------------------------------------------------*\

  FUNCTIONS...: quisk_cfInterpDecim
  AUTHOR......: Jim Ahlstrom
  DATE CREATED: 27 August 2015
  MODIFIED: 4 June 2018

  取长度为 count 的样本数组 cSamples，先将采样率乘以 interp，
  再将采样率除以 decim。返回新的样本个数。每一组特定的
  interp 和 decim 都需要一个定制的、使用实数系数的低通 FIR 滤波器。

\*---------------------------------------------------------------------------*/

/**
 * @brief 对复数样本先按 interp 插值、再按 decim 抽取，实现采样率转换
 * @param cSamples 输入/输出复数样本数组（结果原地写回）
 * @param count 输入样本个数
 * @param filter FIR 滤波器结构体（实数系数）
 * @param interp 插值倍数
 * @param decim 抽取倍数
 * @return 转换后的新样本个数
 */

int quisk_cfInterpDecim(complex float * cSamples, int count, struct quisk_cfFilter * filter, int interp, int decim) {
    // 先按 interp 插值，再按 decim 抽取。
    // 这里使用滤波器的实数（float）系数（而非复数系数）。样本为复数。
    int i, k, nOut;
    float * ptCoef;
    complex float * ptSample;
    complex float csample;

    if (count > filter->nBuf) {    // 增大样本缓冲区的尺寸
        filter->nBuf = count * 2;

        if (filter->cBuf)
            FREE(filter->cBuf);

        filter->cBuf = (complex float *)MALLOC(filter->nBuf * sizeof(complex float));
    }

    memcpy(filter->cBuf, cSamples, count * sizeof(complex float));
    nOut = 0;

    for (i = 0; i < count; i++) {
        // 样本从左到右存入缓冲区；滤波时样本从右到左使用。
        *filter->ptcSamp = filter->cBuf[i];

        while (filter->decim_index < interp) {
            ptSample = filter->ptcSamp;
            ptCoef = filter->dCoefs + filter->decim_index;
            csample = 0;

            for (k = 0; k < filter->nTaps / interp; k++, ptCoef += interp) {
                csample += *ptSample * *ptCoef;

                if (--ptSample < filter->cSamples)
                    ptSample = filter->cSamples + filter->nTaps - 1;
            }

            cSamples[nOut] = csample * interp;
            nOut++;
            filter->decim_index += decim;
        }

        if (++filter->ptcSamp >= filter->cSamples + filter->nTaps)
            filter->ptcSamp = filter->cSamples;

        filter->decim_index = filter->decim_index - interp;
    }

    return nOut;
}

/*---------------------------------------------------------------------------*\

  FUNCTIONS...: quisk_ccfInterpDecim
  AUTHOR......: Jim Ahlstrom
  DATE CREATED: 7 June 2018

  取长度为 count 的样本数组 cSamples，先将采样率乘以 interp，
  再将采样率除以 decim。返回新的样本个数。每一组特定的
  interp 和 decim 都需要一个定制的、使用复数系数的低通 FIR 滤波器。
  该滤波器可以被调谐。

  该滤波器目前未被使用。

\*---------------------------------------------------------------------------*/

/**
 * @brief 对复数样本先按 interp 插值、再按 decim 抽取（使用复数系数）
 *
 * 当前未被使用（由 #if 0 屏蔽）。
 *
 * @param cSamples 输入/输出复数样本数组（结果原地写回）
 * @param count 输入样本个数
 * @param filter FIR 滤波器结构体（复数系数）
 * @param interp 插值倍数
 * @param decim 抽取倍数
 * @return 转换后的新样本个数
 */
#if 0
int quisk_ccfInterpDecim(complex float * cSamples, int count, struct quisk_cfFilter * filter, int interp, int decim) {
    // 先按 interp 插值，再按 decim 抽取。
    // 这里使用滤波器的复数系数（而非实数系数）。样本为复数。
    int i, k, nOut;
    complex float * ptCoef;
    complex float * ptSample;
    complex float csample;

    if (count > filter->nBuf) {    // 增大样本缓冲区的尺寸
        filter->nBuf = count * 2;
        if (filter->cBuf)
            FREE(filter->cBuf);
        filter->cBuf = (complex float *)MALLOC(filter->nBuf * sizeof(complex float));
    }

    memcpy(filter->cBuf, cSamples, count * sizeof(complex float));
    nOut = 0;

    for (i = 0; i < count; i++) {
        // 样本从左到右存入缓冲区；滤波时样本从右到左使用。
        *filter->ptcSamp = filter->cBuf[i];

        while (filter->decim_index < interp) {
            ptSample = filter->ptcSamp;
            ptCoef = filter->cpxCoefs + filter->decim_index;
            csample = 0;

            for (k = 0; k < filter->nTaps / interp; k++, ptCoef += interp) {
                csample += *ptSample * *ptCoef;

                if (--ptSample < filter->cSamples)
                    ptSample = filter->cSamples + filter->nTaps - 1;
            }

            cSamples[nOut] = csample * interp;
            nOut++;
            filter->decim_index += decim;
        }

        if (++filter->ptcSamp >= filter->cSamples + filter->nTaps)
            filter->ptcSamp = filter->cSamples;

        filter->decim_index = filter->decim_index - interp;
    }

    return nOut;
}
#endif

/*---------------------------------------------------------------------------*\

  FUNCTIONS...: quisk_cfTune
  AUTHOR......: Jim Ahlstrom
  DATE CREATED: 4 June 2018

  将实数系数的低通滤波器调谐为复数系数的解析 I/Q 带通滤波器。
  "freq" 为中心频率与采样率之比。若实数系数表示一个带宽为
  1 kHz 的低通滤波器，则新的带通滤波器带宽为 2 kHz。
  该滤波器可以反复重新调谐。

\*---------------------------------------------------------------------------*/

/**
 * @brief 将实数系数低通滤波器调谐为复数系数的解析 I/Q 带通滤波器
 * @param filter 待调谐的 FIR 滤波器结构体
 * @param freq 中心频率与采样率之比（归一化中心频率）
 */

void quisk_cfTune(struct quisk_cfFilter * filter, float freq) {
    float D, tune;
    int i;

    if ( ! filter->cpxCoefs)
        filter->cpxCoefs = (complex float *)MALLOC(filter->nTaps * sizeof(complex float));

    tune = 2.0 * M_PI * freq;
    D = (filter->nTaps - 1.0) / 2.0;

    for (i = 0; i < filter->nTaps; i++) {
        float tval = tune * (i - D);
        filter->cpxCoefs[i] = cmplx(tval) * filter->dCoefs[i];
    }
}

/*---------------------------------------------------------------------------*\

  FUNCTIONS...: quisk_ccfFilter
  AUTHOR......: Jim Ahlstrom
  DATE CREATED: 4 June 2018

  使用复数系数对复数样本进行滤波。inSamples 和 outSamples 可以是
  同一个数组。循环对系数正向遍历、对样本反向遍历。因此，除非系数
  由 quisk_cfTune 生成，否则系数必须反转存放。低通滤波器系数是
  对称的，所以通常这一点没有影响。

\*---------------------------------------------------------------------------*/

/**
 * @brief 使用复数系数对复数样本进行滤波
 * @param inSamples 输入复数样本数组
 * @param outSamples 输出复数样本数组（可与输入为同一数组）
 * @param count 样本个数
 * @param filter 已调谐的 FIR 滤波器结构体（复数系数）
 */

void quisk_ccfFilter(complex float * inSamples, complex float * outSamples, int count, struct quisk_cfFilter * filter) {
    int i, k;
    complex float * ptSample;
    complex float * ptCoef;
    complex float accum;

    for (i = 0; i < count; i++) {
        *filter->ptcSamp = inSamples[i];
        accum = 0;
        ptSample = filter->ptcSamp;
        ptCoef = filter->cpxCoefs;

        for (k = 0; k < filter->nTaps; k++, ptCoef++) {
            accum += *ptSample  *  *ptCoef;

            if (--ptSample < filter->cSamples)
                ptSample = filter->cSamples + filter->nTaps - 1;
        }

        outSamples[i] = accum;

        if (++filter->ptcSamp >= filter->cSamples + filter->nTaps)
            filter->ptcSamp = filter->cSamples;
    }
}

