/*---------------------------------------------------------------------------*\

  FILE........: codec2_fm.h
  AUTHOR......: David Rowe
  DATE CREATED: February 2015

  实现模拟 FM（调频）的函数，另请参阅 octave/fm.m。

\*---------------------------------------------------------------------------*/

/*
  版权所有 (C) 2015 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  分发本程序是希望它有用，但没有任何担保；甚至没有对
  适销性或特定用途适用性的默示担保。有关更多详细信息，
  请参阅 GNU 通用公共许可证。

  您应该已随本程序收到一份 GNU 宽通用公共许可证副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#ifndef __CODEC2_FM__
#define __CODEC2_FM__

#include "comp.h"

/** FM 调制/解调状态结构 */
struct FM {
    float  Fs;               /* 待设置: 采样率                     */
    float  fm_max;           /* 待设置: 最大调制频率               */
    float  fd;               /* 待设置: 最大频偏                   */
    float  fc;               /* 待设置: 载波频率                   */
    COMP  *rx_bb;            /* 接收基带信号缓冲区                 */
    COMP   rx_bb_filt_prev;  /* 接收基带滤波器前一状态             */
    float *rx_dem_mem;       /* 接收解调延迟线内存                 */
    float  tx_phase;         /* 发射相位累加器                     */
    int    nsam;             /* 缓冲区样本数                       */
    COMP   lo_phase;         /* 本振相位                           */
};

/**
 * @brief 创建 FM 调制/解调状态对象
 * @param nsam 内部缓冲区容纳的样本数
 * @return 指向新创建的 FM 状态结构的指针
 */
struct FM *fm_create(int nsam);

/**
 * @brief 销毁 FM 状态对象并释放资源
 * @param fm_states 由 fm_create() 创建的 FM 状态指针
 */
void fm_destroy(struct FM *fm_states);

/**
 * @brief FM 解调，将接收的实数信号解调为音频
 * @param fm FM 状态指针
 * @param rx_out 解调音频输出数组
 * @param rx 接收信号输入数组
 */
void fm_demod(struct FM *fm, float rx_out[], float rx[]);

/**
 * @brief FM 调制，将音频调制为实数 FM 信号
 * @param fm FM 状态指针
 * @param tx_in 音频输入数组
 * @param tx_out 调制后的发射信号输出数组
 */
void fm_mod(struct FM *fm, float tx_in[], float tx_out[]);

/**
 * @brief FM 调制为复数基带信号
 * @param fm_states FM 状态指针
 * @param tx_in 音频输入数组
 * @param tx_out 调制后的复数发射信号输出数组
 */
void fm_mod_comp(struct FM *fm_states, float tx_in[], COMP tx_out[]);

#endif
