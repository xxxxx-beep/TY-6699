/*---------------------------------------------------------------------------*\

  FILE........: fm.c
  AUTHOR......: David Rowe
  DATE CREATED: February 2015

  实现模拟 FM 调制与解调的函数，另参见 octave/fm.m。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2015 David Rowe

  版权所有。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  本程序的分发是希望它对您有用，但没有任何担保；
  甚至没有对适销性或特定用途适用性的默示担保。
  有关更多详细信息，请参阅 GNU 通用公共许可证。

  您应当已随本程序收到一份 GNU 宽通用公共许可证的副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

/*---------------------------------------------------------------------------*\

                               宏定义

\*---------------------------------------------------------------------------*/

#define FILT_MEM 200

/*---------------------------------------------------------------------------*\

                               头文件

\*---------------------------------------------------------------------------*/

#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "codec2_fm.h"
#include "fm_fir_coeff.h"
#include "comp_prim.h"

/*---------------------------------------------------------------------------*\

                               函数

\*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*\

  FUNCTION....: fm_create
  AUTHOR......: David Rowe
  DATE CREATED: 24 Feb 2015

  创建并初始化一个"调制解调器"实例。成功时返回指向调制解调器
  状态结构的指针，失败时返回 NULL。一组状态即可满足
  全双工调制解调器的需要。

\*---------------------------------------------------------------------------*/

/**
 * @brief 创建并初始化一个 FM 调制解调器实例
 * @param nsam 每批处理的样本数
 * @return 指向 FM 状态结构的指针；内存分配失败时返回 NULL
 */

struct FM *fm_create(int nsam)
{
    struct FM *fm;

    fm = (struct FM*)malloc(sizeof(struct FM));
    if (fm == NULL)
	return NULL;
    fm->rx_bb = (COMP*)malloc(sizeof(COMP)*(FILT_MEM+nsam));
    assert(fm->rx_bb != NULL);

    fm->rx_bb_filt_prev.real = 0.0;
    fm->rx_bb_filt_prev.imag = 0.0;
    fm->lo_phase.real = 1.0;
    fm->lo_phase.imag = 0.0;

    fm->tx_phase = 0;

    fm->rx_dem_mem = (float*)malloc(sizeof(float)*(FILT_MEM+nsam));
    assert(fm->rx_dem_mem != NULL);

    fm->nsam = nsam;

    return fm;
}


/**
 * @brief 销毁 FM 调制解调器实例并释放其占用的全部内存
 * @param fm_states 待销毁的 FM 状态结构指针
 */
void fm_destroy(struct FM *fm_states)
{
    free(fm_states->rx_bb);
    free(fm_states->rx_dem_mem);
    free(fm_states);
}

/*---------------------------------------------------------------------------*\

  FUNCTION....: fm_demod
  AUTHOR......: David Rowe
  DATE CREATED: 24 Feb 2015

  将 FM 信号解调为基带音频。

\*---------------------------------------------------------------------------*/

/**
 * @brief 将 FM 信号解调为基带音频
 * @param fm_states FM 状态结构（须已设置 Fs/fc/fd/nsam 等参数）
 * @param rx_out 输出基带音频样本数组（长度 nsam）
 * @param rx 输入 FM 信号样本数组（长度 nsam）
 */

void fm_demod(struct FM *fm_states, float rx_out[], float rx[])
{
  float  Fs = fm_states->Fs;
  float  fc = fm_states->fc;
  float  wc = 2*M_PI*fc/Fs;
  float  fd = fm_states->fd;
  float  wd = 2*M_PI*fd/Fs;
  COMP  *rx_bb = fm_states->rx_bb + FILT_MEM;
  COMP   wc_rect, rx_bb_filt, rx_bb_diff;
  float  rx_dem;
  /*
  float acc;
  */
  float *rx_dem_mem = fm_states->rx_dem_mem + FILT_MEM;
  int    nsam = fm_states->nsam;
  float  mag;
  int    i,k;

  wc_rect.real = cosf(wc); wc_rect.imag = -sinf(wc);

  for(i=0; i<nsam; i++) {

      /* 下变频到复数基带 */

      fm_states->lo_phase = cmult(fm_states->lo_phase, wc_rect);
      rx_bb[i] = fcmult(rx[i], fm_states->lo_phase);

      /* 输入 FIR 滤波 */

      rx_bb_filt.real = 0.0; rx_bb_filt.imag = 0.0;

      for(k=0; k<FILT_MEM/2; k++) {
          rx_bb_filt.real += rx_bb[i-k].real * bin[k+FILT_MEM/4];
          rx_bb_filt.imag += rx_bb[i-k].imag * bin[k+FILT_MEM/4];
      }

      //rx_bb_filt = rx_bb[i];
      //printf("%f %f %f\n", rx[i], wc_rect.real, wc_rect.imag);
      //printf("%f %f %f\n", rx[i], fm_states->lo_phase.real, fm_states->lo_phase.imag);
      //printf("%f %f %f\n", rx[i], rx_bb[i].real, rx_bb[i].imag);
      //printf("%f %f\n", rx_bb_filt.real, rx_bb_filt.imag);
      /*
         先在复数域内做差分，再求相角，这样可将信号置于
         实轴的正半侧，有助于 atan2() 正确工作。
      */

      rx_bb_diff = cmult(rx_bb_filt, cconj(fm_states->rx_bb_filt_prev));
      fm_states->rx_bb_filt_prev = rx_bb_filt;

      rx_dem = atan2f(rx_bb_diff.imag, rx_bb_diff.real);

      /* 限制最大相位跳变，以消除低信噪比下的噪声杂音 */

      if (rx_dem > wd)
          rx_dem = wd;
      if (rx_dem < -wd)
          rx_dem = -wd;

      rx_dem *= (1/wd);
      //printf("%f %f\n", rx_bb_diff.real, rx_bb_diff.imag);
      rx_dem_mem[i] = rx_dem;
      /*
      acc = 0;
        for(k=0; k<FILT_MEM; k++) {
          acc += rx_dem_mem[i-k] * bout[k];
      }
      */
      rx_out[i] = rx_dem;
  }

  /* 更新滤波器历史存储区 */

  rx_bb      -= FILT_MEM;
  rx_dem_mem -= FILT_MEM;
  for(i=0; i<FILT_MEM; i++) {
      rx_bb[i] = rx_bb[i+nsam];
      rx_dem_mem[i] = rx_dem_mem[i+nsam];
  }

  /* 对数字振荡器归一化，因为其幅度会随时间漂移 */

  mag = cabsolute(fm_states->lo_phase);
  fm_states->lo_phase.real /= mag;
  fm_states->lo_phase.imag /= mag;

}

/*---------------------------------------------------------------------------*\

  FUNCTION....: fm_mod
  AUTHOR......: Brady O'Brien
  DATE CREATED: Sept. 10 2015

  由基带调制信号调制出 FM 信号

  struct FM *fm - FM 状态结构，可从 fm_demod 复用
  float tx_in[] - 待调制的 nsam 个基带样本
  float tx_out[] - 存放调制后 FM 信号的 nsam 个样本输出数组

\*---------------------------------------------------------------------------*/

/**
 * @brief 由基带调制信号调制出实数 FM 信号
 * @param fm_states FM 状态结构（可与 fm_demod 复用）
 * @param tx_in 待调制的 nsam 个基带样本
 * @param tx_out 存放调制后 FM 信号的 nsam 个样本输出数组
 */

void fm_mod(struct FM *fm_states, float tx_in[], float tx_out[]) {
  float  Fs = fm_states->Fs;    // 采样频率
  float  fc = fm_states->fc;    // 中心频率
  float  wc = 2*M_PI*fc/Fs;     // 中心频率（弧度/样本）
  float  fd = fm_states->fd;    // 最大频偏（周期/样本）
  float  wd = 2*M_PI*fd/Fs;     // 最大频偏（弧度/样本）
  int  nsam = fm_states->nsam;  // 每批调制的样本数
  float tx_phase = fm_states->tx_phase; // 发射相位（弧度）
  float w;			// 循环过程中 VFO 相位的临时变量
  int i;

  // 遍历各样本，旋转振荡器，生成 FM 信号
  for(i=0; i<nsam; i++){
      w = wc + wd*tx_in[i];   // 计算 VFO 相位
      tx_phase += w;          // 旋转发射振荡器

      // TODO: 为语音添加预加重和预加重 AGC

      // 确保 tx_phase 保持在 0 到 2PI 之间。
      // 若 tx_phase 超过 4PI，说明 fc+fd*tx_in[i] 相对于采样率而言
      // 过大。
      if(tx_phase > 2*M_PI)
          tx_phase -= 2*M_PI;
      tx_out[i] = cosf(tx_phase);
  }
  // 将相位保存回状态结构
  fm_states->tx_phase = tx_phase;
}

/*---------------------------------------------------------------------------*\

  FUNCTION....: fm_mod
  AUTHOR......: Brady O'Brien
  DATE CREATED: Sept. 10 2015

  由基带调制信号调制出 FM 信号。输出信号位于复数域

  struct FM *fm - FM 状态结构，可从 fm_demod 复用
  float tx_in[] - 待调制的 nsam 个基带样本
  COMP tx_out[] - 存放调制后 FM 信号的 nsam 个样本输出数组

\*---------------------------------------------------------------------------*/

/**
 * @brief 由基带调制信号调制出复数（I/Q）FM 信号
 * @param fm_states FM 状态结构（可与 fm_demod 复用）
 * @param tx_in 待调制的 nsam 个基带样本
 * @param tx_out 存放调制后 FM 信号的 nsam 个复数样本输出数组
 */

void fm_mod_comp(struct FM *fm_states, float tx_in[], COMP tx_out[]){
  float  Fs = fm_states->Fs;    // 采样频率
  float  fc = fm_states->fc;    // 中心频率
  float  wc = 2*M_PI*fc/Fs;     // 中心频率（弧度/样本）
  float  fd = fm_states->fd;    // 最大频偏（周期/样本）
  float  wd = 2*M_PI*fd/Fs;     // 最大频偏（弧度/样本）
  int  nsam = fm_states->nsam;  // 每批调制的样本数
  float tx_phase = fm_states->tx_phase; // 发射相位（弧度）
  float w;			// 循环过程中 VFO 相位的临时变量
  int i;

  // 遍历各样本，旋转振荡器，生成 FM 信号
  for(i=0; i<nsam; i++){
      w = wc + wd*tx_in[i];   // 计算 VFO 相位
      tx_phase += w;          // 旋转发射振荡器
      
      // TODO: 为语音添加预加重和预加重 AGC

      // 确保 tx_phase 保持在 0 到 2PI 之间。
      // 若 tx_phase 超过 4PI，说明 fc+fd*tx_in[i] 相对于采样率而言
      // 过大。
      if(tx_phase > 2*M_PI)
          tx_phase -= 2*M_PI;

      tx_out[i].real = cosf(tx_phase);
      tx_out[i].imag = sinf(tx_phase);
  }
  // 将相位保存回状态结构
  fm_states->tx_phase = tx_phase;
}

