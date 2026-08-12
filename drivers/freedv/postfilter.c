/*---------------------------------------------------------------------------*\

  文件........: postfilter.c
  作者........: David Rowe
  创建日期....: 2009年9月13日

  后滤波器，用于改善高背景噪声下语音的音质。与混合激励模型不同，
  处理背景噪声无需传输任何比特。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2009 David Rowe

  All rights reserved.

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU Lesser General Public License version 2.1, as
  published by the Free Software Foundation.  This program is
  distributed in the hope that it will be useful, but WITHOUT ANY
  WARRANTY; without even the implied warranty of MERCHANTABILITY or
  FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public
  License for more details.

  You should have received a copy of the GNU Lesser General Public License
  along with this program; if not, see <http://www.gnu.org/licenses/>.
*/

#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#include "defines.h"
#include "comp.h"
#include "dump.h"
#include "sine.h"
#include "postfilter.h"

/*---------------------------------------------------------------------------*\

                                宏定义

\*---------------------------------------------------------------------------*/

#define BG_THRESH 40.0     /* 仅将低电平信号纳入bg_est估计 */
#define BG_BETA    0.1     /* 平均滤波器常数                       */
#define BG_MARGIN  6.0     /* 高于背景噪声此值的谐波会被随机化。
			      有助于降低mmt1背景噪声的尖峰（脉冲性），
                              但语音可能会稍微粗糙一些。
			   */

/*---------------------------------------------------------------------------*\

  postfilter()

  后滤波器旨在帮助处理被背景噪声污染的语音。零相位模型倾向于
  使带有背景噪声的语音听起来有"咔嗒"声。在高背景噪声水平下，
  频谱中低电平的共振峰间部分将包含噪声而非语音谐波，因此将它们
  建模为浊音（即连续的、非随机的相位轨迹）是不准确的。

  某些编解码器（如MBE）具有混合浊音模型，将频谱划分为浊音和
  清音区域。需要每帧数比特（5-12比特）来传输频率选择性浊音
  信息。混合激励还需要准确的浊音估计（参数估计器在异常条件下
  总会偶尔失效）。

  在我们的方案中，我们使用后滤波器方法，不需要传输额外的比特。
  解码器在清音帧期间测量背景噪声的平均电平。如果某个谐波低于
  此电平，则通过随机化其相位将其变为清音。

  这个想法还处于实验阶段。一些可能出现的问题：

  1/ 如果有人说"啊——"，背景估计器会不会跟踪上升到语音电平？
     这将是一件坏事。

  2/ 如果背景噪声突然从源语音中消失，估计值会快速下降吗？
     如果噪声突然再次出现怎么办？

  3/ 具有非平坦频谱的背景噪声。当前算法只是将频谱作为整体考虑，
     但可以将其划分为多个频段，每个频段有自己的估计器。

  4/ 男性和女性在相同背景噪声水平下的表现是否相同。检查性能
     是否一致。改变基音频率会影响每个频段的宽度，可能影响
     背景能量估计。

  5/ 不确定在长时段浊音语音期间会发生什么，例如"嘶——"

\*---------------------------------------------------------------------------*/

/**
 * @brief 对语音模型应用后滤波以减少背景噪声影响
 * @param model 指向语音模型结构的指针（包含谐波幅度和相位信息）
 * @param bg_est 指向背景噪声估计值的指针（单位：dB）
 */
void postfilter(
  MODEL *model,
  float *bg_est
)
{
  int   m, uv;
  float e, thresh;

  /* 计算整个频谱的平均能量 */

  e = 1E-12;
  for(m=1; m<=model->L; m++)
      e += model->A[m]*model->A[m];

  assert(e > 0.0);
  e = 10.0*log10f(e/model->L);

  /* 如果低于阈值，则更新背景估计。阈值的作用是防止
     在高电平语音期间更新估计。 */

  if ((e < BG_THRESH) && !model->voiced)
      *bg_est =  *bg_est*(1.0 - BG_BETA) + e*BG_BETA;

  /* 现在在浊音帧期间调整相位，使任何低于背景估计的
     谐波变为清音。
  */

  uv = 0;
  thresh = POW10F((*bg_est + BG_MARGIN)/20.0);
  if (model->voiced)
      for(m=1; m<=model->L; m++)
	  if (model->A[m] < thresh) {
	      model->phi[m] = (TWO_PI/CODEC2_RAND_MAX)*(float)codec2_rand();
	      uv++;
	  }

#ifdef DUMP
  dump_bg(e, *bg_est, 100.0*uv/model->L);
#endif

}
