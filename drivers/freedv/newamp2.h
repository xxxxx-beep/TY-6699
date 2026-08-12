/*---------------------------------------------------------------------------*\

  文件名称：newamp2.h
  作者......: Thomas Kurin 和 Stefan Erhardt
  所属机构：埃尔朗根-纽伦堡大学电子工程研究所
  创建日期：2018年7月
  参考原型：David Rowe 的 "newamp1.h"

  正弦编码器的量化函数，采用 "newamp1" 算法，
  将可变速率 L [Am] 重采样到固定速率 K 后进行矢量量化。

\*---------------------------------------------------------------------------*/

/*
  Copyright Thomas Kurin and Stefan Erhardt 2018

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

#ifndef __NEWAMP2__
#define __NEWAMP2__

#define NEWAMP2_N_INDEXES    4  /**< 需要打包的索引数量：vq1, vq2, energy, Wo */
#define NEWAMP2_PHASE_NFFT 128  /**< 相位合成使用的 FFT 点数                 */
#define NEWAMP2_K           29  /**< 速率 K 向量长度                           */
#define NEWAMP2_16K_K       40  /**< 16k 模式下的速率 K 向量长度               */

#include "codec2_fft.h"
#include "comp.h"


/** @brief 计算 Mel 采样频率（单位：kHz）
 * @param rate_K_sample_freqs_kHz 输出：K 速率采样频率数组（单位：kHz）
 * @param K 速率 K 向量长度
 */
void n2_mel_sample_freqs_kHz(float rate_K_sample_freqs_kHz[], int K);

/** @brief 将模型振幅重采样到固定速率 K
 * @param c2const 指向编码器常量结构的指针
 * @param model 指向输入模型的指针
 * @param rate_K_vec 输出：速率 K 向量
 * @param rate_K_sample_freqs_kHz 速率 K 采样频率数组（单位：kHz）
 * @param K 速率 K 向量长度
 */
void n2_resample_const_rate_f(C2CONST *c2const, MODEL *model, float rate_K_vec[], float rate_K_sample_freqs_kHz[], int K);

/** @brief 使用 mbest 算法对速率 K 向量进行编码
 * @param indexes 输出：量化索引数组
 * @param x 输入向量
 * @param xq 输出：量化后的向量
 * @param ndim 向量维度
 */
void n2_rate_K_mbest_encode(int *indexes, float *x, float *xq, int ndim);

/** @brief 将速率 K 向量重采样回速率 L
 * @param c2const 指向编码器常量结构的指针
 * @param model 输出：重建的模型
 * @param rate_K_vec 输入：速率 K 向量
 * @param rate_K_sample_freqs_kHz 速率 K 采样频率数组（单位：kHz）
 * @param K 速率 K 向量长度
 * @param plosive_flag 爆破音标志
 */
void n2_resample_rate_L(C2CONST *c2const, MODEL *model, float rate_K_vec[], float rate_K_sample_freqs_kHz[], int K,int plosive_flag);

/** @brief 对 newamp2 向量进行后滤波处理
 * @param vec 输入/输出：待滤波的向量
 * @param sample_freq_kHz 采样频率数组（单位：kHz）
 * @param K 向量长度
 * @param pf_gain 后滤波增益
 */
void n2_post_filter_newamp2(float vec[], float sample_freq_kHz[], int K, float pf_gain);

/** @brief 在左右向量之间进行插值
 * @param interpolated_surface_ 输出：插值结果向量
 * @param left_vec 左侧向量
 * @param right_vec 右侧向量
 * @param K 向量长度
 * @param plosive_flag 爆破音标志
 */
void newamp2_interpolate(float interpolated_surface_[], float left_vec[], float right_vec[], int K,int plosive_flag);

/** @brief 将模型参数编码为量化索引
 * @param c2const 指向编码器常量结构的指针
 * @param indexes 输出：量化索引数组
 * @param model 指向输入模型的指针
 * @param rate_K_vec 输出：速率 K 向量
 * @param rate_K_sample_freqs_kHz 速率 K 采样频率数组（单位：kHz）
 * @param K 速率 K 向量长度
 * @param mean 输出：均值
 * @param rate_K_vec_no_mean 输出：去除均值后的速率 K 向量
 * @param rate_K_vec_no_mean_ 输出：去除均值后的速率 K 向量（副本）
 * @param plosiv 爆破音标志
 */
void newamp2_model_to_indexes(C2CONST *c2const,
                              int    indexes[], 
                              MODEL *model, 
                              float  rate_K_vec[], 
                              float  rate_K_sample_freqs_kHz[], 
                              int    K,
                              float *mean,
                              float  rate_K_vec_no_mean[], 
                              float  rate_K_vec_no_mean_[],
                              int	 plosiv
                              );

/** @brief 将量化索引解码为速率 K 向量
 * @param rate_K_vec_ 输出：速率 K 向量
 * @param rate_K_vec_no_mean_ 输出：去除均值后的速率 K 向量
 * @param rate_K_sample_freqs_kHz 速率 K 采样频率数组（单位：kHz）
 * @param K 速率 K 向量长度
 * @param mean_ 输出：均值
 * @param indexes 输入：量化索引数组
 * @param pf_gain 后滤波增益
 */
void newamp2_indexes_to_rate_K_vec(float  rate_K_vec_[],  
                                   float  rate_K_vec_no_mean_[],
                                   float  rate_K_sample_freqs_kHz[], 
                                   int    K,
                                   float *mean_,
                                   int    indexes[],
                                   float  pf_gain);

/** @brief 将量化索引解码为速率 K 向量（16k 模式）
 * @param rate_K_vec_ 输出：速率 K 向量
 * @param rate_K_vec_no_mean_ 输出：去除均值后的速率 K 向量
 * @param rate_K_sample_freqs_kHz 速率 K 采样频率数组（单位：kHz）
 * @param K 速率 K 向量长度
 * @param mean_ 输出：均值
 * @param indexes 输入：量化索引数组
 * @param pf_gain 后滤波增益
 */
void newamp2_16k_indexes_to_rate_K_vec(float  rate_K_vec_[],  
                                   float  rate_K_vec_no_mean_[],
                                   float  rate_K_sample_freqs_kHz[], 
                                   int    K,
                                   float *mean_,
                                   int    indexes[],
                                   float  pf_gain);

/** @brief 将量化索引解码为模型参数
 * @param c2const 指向编码器常量结构的指针
 * @param model_ 输出：重建的模型数组
 * @param H 输出：复频率响应
 * @param interpolated_surface_ 插值曲面向量
 * @param prev_rate_K_vec_ 上一帧的速率 K 向量
 * @param Wo_left 输出：左侧角频率
 * @param voicing_left 输出：左侧清浊音状态
 * @param rate_K_sample_freqs_kHz 速率 K 采样频率数组（单位：kHz）
 * @param K 速率 K 向量长度
 * @param fwd_cfg 前向 FFT 配置
 * @param inv_cfg 反向 FFT 配置
 * @param indexes 输入：量化索引数组
 * @param pf_gain 后滤波增益
 * @param flag16k 16k 模式标志
 */
void newamp2_indexes_to_model(C2CONST *c2const,
                              MODEL  model_[],
                              COMP   H[],
                              float  interpolated_surface_[],
                              float  prev_rate_K_vec_[],
                              float  *Wo_left,
                              int    *voicing_left,
                              float  rate_K_sample_freqs_kHz[], 
                              int    K,
                              codec2_fft_cfg fwd_cfg, 
                              codec2_fft_cfg inv_cfg,
                              int    indexes[],
                              float  pf_gain,
                              int flag16k);
#endif
