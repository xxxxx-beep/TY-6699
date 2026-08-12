/*---------------------------------------------------------------------------*\

  FILE........: phase.h
  AUTHOR......: David Rowe
  DATE CREATED: 1/2/09

  相位建模相关的函数。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2009 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的 GNU 宽通用
  公共许可证 2.1 版的条款重新分发和/或修改本程序。本程序的发布
  是希望它会有用，但不作任何担保；甚至不隐含对适销性或特定用途
  适用性的担保。详情请参阅 GNU 通用公共许可证。

  您应当随本程序收到一份 GNU 宽通用公共许可证的副本；
  如果没有，请见 <http://www.gnu.org/licenses/>。
*/

#ifndef __PHASE__
#define __PHASE__

#include "codec2_fft.h"
#include "comp.h"

/**
 *  @brief 在谐波中心处对 FFT_ENC 长度的 DFT 采样阵列进行相位采样。
 *
 *  @param model         正弦模型参数
 *  @param filter_phase  输出的各谐波相位采样（复数形式）
 *  @param A             频域中的 LPC 分析滤波器响应
 *  @return void
 */
void sample_phase(MODEL *model, COMP filter_phase[], COMP A[]);

/**
 *  @brief 零阶相位合成：基于基音相位跟踪和规则化方法合成各谐波相位。
 *
 *  @param n_samp         本合成帧的采样数
 *  @param model          正弦模型参数（输入幅度、基音频率，输出相位）
 *  @param ex_phase       基波激励相位（帧间保持连续，函数内部更新）
 *  @param filter_phase   频域 L 个合成滤波器采样（复数形式）
 *  @return void
 */
void phase_synth_zero_order(int n_samp, MODEL *model, float *ex_phase, COMP filter_phase[]);

/**
 *  @brief 由对数幅度谱计算最小相位谱。
 *
 *  @param phase    输出的 Nfft/2+1 个相位采样，单位为弧度
 *  @param Gdbfk    输入的 Nfft/2+1 个正频率幅度采样，单位为 dB
 *  @param Nfft     FFT 长度
 *  @param fwd_cfg  正向 FFT 配置句柄
 *  @param inv_cfg  逆向 FFT 配置句柄
 *  @return void
 */
void mag_to_phase(float phase[], float Gdbfk[], int Nfft, codec2_fft_cfg fwd_cfg, codec2_fft_cfg inv_cfg);

#endif
