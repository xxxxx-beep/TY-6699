/*---------------------------------------------------------------------------*\

  文件........: dump.h
  作者........: David Rowe
  创建日期....: 2009 年 8 月 25 日

  将数据转储到文本文件以供 Octave 分析的例程。

\*---------------------------------------------------------------------------*/

/*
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

#ifndef __DUMP__
#define __DUMP__

#include "defines.h"
#include "comp.h"
#include "codec2_fft.h"
#include "codec2_internal.h"

/**
 * @brief 启用数据转储功能
 * @param filename_prefix 输出文件名前缀
 */
void dump_on(char filename_prefix[]);
/**
 * @brief 关闭数据转储功能
 */
void dump_off(void);

/**
 * @brief 转储时域语音信号 Sn
 * @param m_pitch 基音周期（采样数）
 * @param Sn 语音采样数组
 */
void dump_Sn(int m_pitch, float Sn[]);
/**
 * @brief 转储频域复信号 Sw
 * @param Sw 频域复信号数组
 */
void dump_Sw(COMP Sw[]);
/**
 * @brief 转储处理后的频域复信号 Sw_
 * @param Sw_ 处理后的频域复信号数组
 */
void dump_Sw_(COMP Sw_[]);
/**
 * @brief 转储误差频域复信号 Ew
 * @param Ew 误差频域复信号数组
 */
void dump_Ew(COMP Ew[]);
/**
 * @brief 转储软判决值
 * @param softdec 软判决值数组指针
 * @param n 软判决数量
 */
void dump_softdec(float *softdec, int n);

/* 振幅建模 */

/**
 * @brief 转储声道模型参数
 * @param m 声道模型指针
 */
void dump_model(MODEL *m);
/**
 * @brief 转储量化后的声道模型参数
 * @param m 量化后的声道模型指针
 */
void dump_quantised_model(MODEL *m);
/**
 * @brief 转储复功率谱 Pwn
 * @param Pw 复功率谱数组
 */
void dump_Pwn(COMP Pw[]);
/**
 * @brief 转储实功率谱 Pw
 * @param Pw 实功率谱数组
 */
void dump_Pw(float Pw[]);
/**
 * @brief 转储倒谱 Rw
 * @param Rw 倒谱数组
 */
void dump_Rw(float Rw[]);
/**
 * @brief 转储线谱对（LSP）
 * @param lsp LSP 系数数组
 */
void dump_lsp(float lsp[]);
/**
 * @brief 转储权值
 * @param w 权值数组
 * @param ndim 维度
 */
void dump_weights(float w[], int ndim);
/**
 * @brief 转储解码后的线谱对（LSP）
 * @param lsp_ 解码后的 LSP 系数数组
 */
void dump_lsp_(float lsp_[]);
/**
 * @brief 转储 Mel 倒谱系数
 * @param mel Mel 倒谱系数数组
 * @param order 阶数
 */
void dump_mel(float mel[], int order);
/**
 * @brief 转储 Mel 倒谱量化索引
 * @param mel_indexes Mel 倒谱量化索引数组
 * @param order 阶数
 */
void dump_mel_indexes(int mel_indexes[], int order);
/**
 * @brief 转储 LPC 系数 ak
 * @param ak LPC 系数数组
 * @param order 阶数
 */
void dump_ak(float ak[], int order);
/**
 * @brief 转储解码后的 LPC 系数 ak_
 * @param ak_ 解码后的 LPC 系数数组
 * @param order 阶数
 */
void dump_ak_(float ak[], int order);
/**
 * @brief 转储能量 E
 * @param E 能量值
 */
void dump_E(float E);
/**
 * @brief 转储 LPC 信噪比
 * @param snr 信噪比（dB）
 */
void dump_lpc_snr(float snr);

/* 相位建模 */

/**
 * @brief 转储信噪比（相位建模用）
 * @param snr 信噪比（dB）
 */
void dump_snr(float snr);
/**
 * @brief 转储相位
 * @param phase 相位数组
 * @param L 谐波数量
 */
void dump_phase(float phase[], int L);
/**
 * @brief 转储解码后的相位
 * @param phase 解码后的相位数组
 * @param L 谐波数量
 */
void dump_phase_(float phase[], int L);
/**
 * @brief 转储谐波相位编码索引
 * @param ind 相位编码索引数组
 * @param dim 维度
 */
void dump_hephase(int ind[], int dim);

/* NLP（非线性预测）状态 */

/**
 * @brief 转储平方后的信号 sq（NLP 用）
 * @param m_pitch 基音周期（采样数）
 * @param sq 平方信号数组
 */
void dump_sq(int m_pitch, float sq[]);
/**
 * @brief 转储倒谱解码后的复信号
 * @param Fw 解码后的复信号数组
 */
void dump_dec(COMP Fw[]);
/**
 * @brief 转储 NLP 输出的复信号 Fw
 * @param Fw NLP 输出复信号数组
 */
void dump_Fw(COMP Fw[]);
/**
 * @brief 转储基频估计误差（Hz）
 * @param e_hz 基频误差数组（Hz）
 */
void dump_e(float e_hz[]);
#if 0
/**
 * @brief 转储反射系数 Rk（未启用）
 * @param Rk 反射系数数组
 */
void dump_Rk(float Rk[]);
#endif

/* 后置滤波 */

/**
 * @brief 转储后置滤波器背景噪声参数
 * @param e 当前能量
 * @param bg_est 背景噪声估计
 * @param percent_uv 清音百分比
 */
void dump_bg(float e, float bg_est, float percent_uv);
/**
 * @brief 转储宽带后置滤波功率谱
 * @param Pwb 宽带功率谱数组
 */
void dump_Pwb(float Pwb[]);

#endif
