/*---------------------------------------------------------------------------*\

  文件名称: nlp.h
  作    者: David Rowe
  创建日期: 23/3/93

  非线性基音（Non Linear Pitch，NLP）估计函数。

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

#ifndef __NLP__
#define __NLP__

#include "comp.h"

/**
 * @brief 创建并初始化 NLP（非线性基音估计）状态实例。
 * @param c2const  Codec 2 常量集合结构体指针
 * @return         新创建的 NLP 状态句柄（void*），失败返回 NULL
 */
void *nlp_create(C2CONST *c2const);
/**
 * @brief 销毁 NLP 状态实例，释放所有相关资源。
 * @param nlp_state  NLP 状态句柄（由 nlp_create 创建）
 */
void nlp_destroy(void *nlp_state);
/**
 * @brief 对输入语音帧执行非线性基音（NLP）估计，输出基音周期。
 * @param nlp_state      NLP 状态句柄
 * @param Sn             输入语音信号数组
 * @param n              帧移（Sn[] 中的新采样点数）
 * @param pitch_samples  输出估计的基音周期（采样点数表示）
 * @param Sw             Sn[] 的频域（复频谱）表示
 * @param W              频域分析窗的复频谱
 * @param prev_f0        上一帧基频 f0（Hz），用于基音跟踪记忆
 * @return               估计的基频（Hz）
 */
float nlp(void *nlp_state, float Sn[], int n, 
	  float *pitch_samples, COMP Sw[], COMP W[], float *prev_f0);

#endif
