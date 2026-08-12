/*---------------------------------------------------------------------------*\

  文件名称: lpc.h
  作    者: David Rowe
  创建日期: 24/8/09

  用 C 语言实现的线性预测（Linear Prediction）函数。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2009-2012 David Rowe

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

#ifndef __LPC__
#define __LPC__

#define LPC_MAX_ORDER 20

/**
 * @brief 对输入语音信号进行预加重（一阶高通）处理。
 * @param Sn_pre  预加重后的输出信号数组
 * @param Sn      输入语音信号数组
 * @param mem     预加重滤波器状态（单采样延迟记忆），处理后被更新
 * @param Nsam    处理的采样点数
 */
void pre_emp(float Sn_pre[], float Sn[], float *mem, int Nsam);
/**
 * @brief 对信号进行去加重（一阶低通）处理，预加重的逆操作。
 * @param Sn_se  去加重前的输入信号数组
 * @param Sn     去加重后的输出信号数组
 * @param mem    去加重滤波器状态（单采样延迟记忆），处理后被更新
 * @param Nsam   处理的采样点数
 */
void de_emp(float Sn_se[], float Sn[], float *mem, int Nsam);
/**
 * @brief 对输入信号施加汉宁（Hanning）窗。
 * @param Sn    输入信号数组
 * @param Wn    加窗后的输出信号数组
 * @param Nsam  信号长度（采样点数）
 */
void hanning_window(float Sn[],	float Wn[], int Nsam);
/**
 * @brief 计算输入信号的自相关序列（Durbin 算法前置步骤）。
 * @param Sn    输入信号数组
 * @param Rn    输出自相关序列，长度为 order+1（R[0]…R[order]）
 * @param Nsam  输入信号采样点数
 * @param order LPC 阶数
 */
void autocorrelate(float Sn[], float Rn[], int Nsam, int order);
/**
 * @brief 使用 Levinson-Durbin 算法由自相关序列求解 LPC 系数。
 * @param R      自相关序列（输入），长度为 order+1
 * @param lpcs   输出的 LPC 系数数组，长度为 order
 * @param order  LPC 阶数
 */
void levinson_durbin(float R[],	float lpcs[], int order);
/**
 * @brief 对输入信号进行逆滤波，获得预测残差（激励）信号。
 * @param Sn     输入语音信号数组
 * @param a      LPC 系数数组（预测器系数）
 * @param Nsam   输入信号采样点数
 * @param res    输出残差（激励）信号数组
 * @param order  LPC 阶数
 */
void inverse_filter(float Sn[], float a[], int Nsam, float res[], int order);
/**
 * @brief 使用 LPC 合成滤波器由残差信号重建语音。
 * @param res    输入残差（激励）信号数组
 * @param a      LPC 系数数组（预测器系数）
 * @param Nsam   信号采样点数
 * @param order  LPC 阶数
 * @param Sn_    输出合成语音信号数组
 */
void synthesis_filter(float res[], float a[], int Nsam,	int order, float Sn_[]);
/**
 * @brief 由语音帧直接求解 LPC 系数（自相关法 + Levinson-Durbin）。
 * @param Sn     输入语音信号数组
 * @param a      输出的 LPC 系数数组，长度为 order
 * @param Nsam   输入信号采样点数
 * @param order  LPC 阶数
 * @param E      输出的预测误差能量（残差能量）
 */
void find_aks(float Sn[], float a[], int Nsam, int order, float *E);
/**
 * @brief 对 LPC 系数进行带宽扩展（加权），得到感知加权滤波器系数。
 * @param ak     输入 LPC 系数数组
 * @param gamma  带宽扩展系数（加权因子），0 < gamma < 1
 * @param order  LPC 阶数
 * @param akw    输出加权后的 LPC 系数数组
 */
void weight(float ak[],	float gamma, int order,	float akw[]);

#endif
