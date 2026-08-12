/*---------------------------------------------------------------------------*\

  FILE........: interp.h
  AUTHOR......: David Rowe
  DATE CREATED: 9/10/09

  将 20ms 帧内插为 10ms 帧。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2009 David Rowe

  版权所有。

  本程序是自由软件；您可以按照自由软件基金会发布的 GNU 宽通用
  公共许可证 2.1 版的条款重新分发和/或修改它。本程序的分发是希望
  它能有用，但没有任何担保；甚至没有对适销性或特定用途适用性的
  默示担保。有关更多详细信息，请参阅 GNU 通用公共许可证。

  您应该已经随本程序收到了一份 GNU 宽通用公共许可证的副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#ifndef __INTERP__
#define __INTERP__

#include "kiss_fft.h"

/** @brief 在两个相隔 20ms 的帧之间对 10ms 中间帧的模型参数进行内插
 *
 * @param interp 输出：内插得到的模型参数
 * @param prev 前一帧的模型参数
 * @param next 后一帧的模型参数
 */
void interpolate(MODEL *interp, MODEL *prev, MODEL *next);
/** @brief 使用 LSP 内插确定两个相隔 20ms 的帧之间 10ms 中间帧的模型参数
 *
 * @param fft_dec_cfg FFT 逆变换配置
 * @param interp 输出：内插得到的模型参数
 * @param prev 前一帧的模型参数
 * @param next 后一帧的模型参数
 * @param prev_lsps 前一帧的 LSP
 * @param prev_e 前一帧的 LPC 能量
 * @param next_lsps 后一帧的 LSP
 * @param next_e 后一帧的 LPC 能量
 * @param ak_interp 输出：本帧内插得到的 LPC 系数
 * @param lsps_interp 输出：本帧内插得到的 LSP
 * @param Wo_min 最小基频
 */
void interpolate_lsp(kiss_fft_cfg  fft_dec_cfg,
		     MODEL *interp, MODEL *prev, MODEL *next,
		     float *prev_lsps, float  prev_e,
		     float *next_lsps, float  next_e,
		     float *ak_interp, float *lsps_interp, float Wo_min);
/** @brief 对 Wo 和 L 的中间 10ms 采样进行内插
 *
 * @param interp 输出：内插得到的模型参数
 * @param prev 前一帧的模型参数
 * @param next 后一帧的模型参数
 * @param Wo_min 最小基频
 */
void interp_Wo(MODEL *interp, MODEL *prev, MODEL *next, float Wo_min);
/** @brief 对两个 Wo 采样进行加权内插
 *
 * @param interp 输出：内插得到的模型参数
 * @param prev 前一帧的模型参数
 * @param next 后一帧的模型参数
 * @param weight 加权系数（0 到 1）
 * @param Wo_min 最小基频
 */
void interp_Wo2(MODEL *interp, MODEL *prev, MODEL *next, float weight, float Wo_min);
/** @brief 对能量的中间 10ms 采样进行内插
 *
 * @param prev 前一帧的能量
 * @param next 后一帧的能量
 * @return 内插得到的能量
 */
float interp_energy(float prev, float next);
/** @brief 对能量进行加权内插
 *
 * @param prev 前一帧的能量
 * @param next 后一帧的能量
 * @param weight 加权系数（0 到 1）
 * @return 内插得到的能量
 */
float interp_energy2(float prev, float next, float weight);
/** @brief 对 LSP 进行加权内插
 *
 * @param interp 输出：内插得到的 LSP
 * @param prev 前一帧的 LSP
 * @param next 后一帧的 LSP
 * @param weight 加权系数（0 到 1）
 * @param order LSP 阶数
 */
void interpolate_lsp_ver2(float interp[], float prev[],  float next[], float weight, int order);

#endif
