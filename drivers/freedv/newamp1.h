/*---------------------------------------------------------------------------*\

  FILE........: newamp1.h
  AUTHOR......: David Rowe
  DATE CREATED: Jan 2017

  正弦编码器的量化函数，采用 "newamp1" 算法：将可变速率 L 的幅度
  {Am} 重采样为固定速率 K，然后进行矢量量化（VQ）。

\*---------------------------------------------------------------------------*/

/*
  Copyright David Rowe 2017

  版权所有。

  本程序是自由软件；您可以按照自由软件基金会发布的 GNU 宽通用
  公共许可证 2.1 版的条款重新分发和/或修改它。本程序的分发是
  希望它有用，但不附带任何担保；甚至不附带适销性或特定用途
  适用性的默示担保。详情请参阅 GNU 通用公共许可证。

  您应已随本程序收到一份 GNU 宽通用公共许可证的副本；
  如果没有，请参见 <http://www.gnu.org/licenses/>。
*/

#ifndef __NEWAMP1__
#define __NEWAMP1__

#define NEWAMP1_N_INDEXES    4  /* 打包的索引数：vq1、vq2、能量、Wo */
#define NEWAMP1_PHASE_NFFT 128  /* 相位合成所用 FFT 的大小            */
#define NEWAMP1_K           20  /* 速率 K 向量长度                    */

#include "codec2_fft.h"
#include "comp.h"

/**
 * @brief 通用二阶抛物线插值器。
 *
 * 给定点的向量 xp 和 yp，求点 x 处的插值 y。
 *
 * @param[out] y  输出的插值
 * @param[in]  xp 已知点的横坐标
 * @param[in]  yp 已知点的纵坐标
 * @param[in]  np 已知点的个数（至少为 3）
 * @param[in]  x  待插值点的横坐标
 * @param[in]  n  待插值点的个数
 * @return void
 */
void interp_para(float y[], float xp[], float yp[], int np, float x[], int n);

/**
 * @brief 频率轴的非线性采样（Hz 转 Mel 刻度）。
 *
 * @param[in] fHz 频率，单位 Hz
 * @return 对应的 Mel 刻度值
 */
float ftomel(float fHz);

/**
 * @brief 在 Mel 刻度上均匀生成 K 个采样频率点。
 *
 * @param[out] rate_K_sample_freqs_kHz 输出的速率 K 采样频率（kHz）
 * @param[in]  K                       采样频率点数量
 * @param[in]  mel_start               起始 Mel 刻度值
 * @param[in]  mel_end                 终止 Mel 刻度值
 * @return void
 */
void mel_sample_freqs_kHz(float rate_K_sample_freqs_kHz[], int K, float mel_start, float mel_end);

/**
 * @brief 将幅度 Am 从时变速率 L=floor(pi/Wo) 重采样为固定速率 K。
 *
 * @param[in]  c2const                 Codec 2 常量结构
 * @param[in]  model                   正弦模型参数
 * @param[out] rate_K_vec              输出的固定速率 K 幅度向量（dB）
 * @param[in]  rate_K_sample_freqs_kHz 速率 K 采样频率（kHz）
 * @param[in]  K                       速率 K 向量长度
 * @return void
 */
void resample_const_rate_f(C2CONST *c2const, MODEL *model, float rate_K_vec[], float rate_K_sample_freqs_kHz[], int K);

/**
 * @brief 使用 mbest 搜索的两级速率 K newamp1 VQ 量化器。
 *
 * @param[out] indexes       输出的两级码本索引
 * @param[in]  x             待量化向量
 * @param[out] xq            量化后的向量
 * @param[in]  ndim          向量维数
 * @param[in]  mbest_entries mbest 搜索保留的候选数
 * @return 量化均方误差
 */
float rate_K_mbest_encode(int *indexes, float *x, float *xq, int ndim, int mbest_entries);

/**
 * @brief newamp1 后置滤波器，提升共振峰、抑制反共振峰。
 *
 * @param[in,out] vec             去均值后的速率 K 向量（就地滤波）
 * @param[in]     sample_freq_kHz 速率 K 采样频率（kHz）
 * @param[in]     K               向量长度
 * @param[in]     pf_gain         后置滤波器增益（dB）
 * @return void
 */
void post_filter_newamp1(float vec[], float sample_freq_kHz[], int K, float pf_gain);

/**
 * @brief 解码侧对 Wo 和清浊音进行插值，从 25Hz 恢复到 100Hz。
 *
 * @param[out] Wo_      输出的插值基频 Wo
 * @param[out] L_       输出的插值谐波数 L
 * @param[out] voicing_ 输出的插值清浊音
 * @param[in]  Wo1      左端（上一帧）基频 Wo
 * @param[in]  Wo2      右端（当前帧）基频 Wo
 * @param[in]  voicing1 左端清浊音
 * @param[in]  voicing2 右端清浊音
 * @return void
 */
void interp_Wo_v(float Wo_[], int L_[], int voicing_[], float Wo1, float Wo2, int voicing1, int voicing2);

/**
 * @brief 解码侧将速率 K 向量转换回速率 L。
 *
 * @param[in]     c2const                 Codec 2 常量结构
 * @param[in,out] model                   正弦模型（幅度 Am 被更新）
 * @param[in]     rate_K_vec              速率 K 幅度向量（dB）
 * @param[in]     rate_K_sample_freqs_kHz 速率 K 采样频率（kHz）
 * @param[in]     K                       速率 K 向量长度
 * @return void
 */
void resample_rate_L(C2CONST *c2const, MODEL *model, float rate_K_vec[], float rate_K_sample_freqs_kHz[], int K);

/**
 * @brief 根据幅度谱确定相位谱，用于 newamp1 相位合成。
 *
 * @param[in]     c2const Codec 2 常量结构
 * @param[out]    H       输出的各谐波复数相位
 * @param[in,out] model   正弦模型（幅度必须非零）
 * @param[in]     Nfft    FFT 点数
 * @param[in]     fwd_cfg 正向 FFT 配置
 * @param[in]     inv_cfg 逆向 FFT 配置
 * @return void
 */
void determine_phase(C2CONST *c2const, COMP H[], MODEL *model, int Nfft, codec2_fft_cfg fwd_cfg, codec2_fft_cfg inv_cfg);

/**
 * @brief newamp1 幅度 {Am} 编码器，输出 VQ 与能量量化索引。
 *
 * @param[in]  c2const                 Codec 2 常量结构
 * @param[out] indexes                 输出的量化索引（vq1、vq2、能量、Wo）
 * @param[in]  model                   正弦模型参数
 * @param[out] rate_K_vec              输出的速率 K 幅度向量（工作缓冲）
 * @param[in]  rate_K_sample_freqs_kHz 速率 K 采样频率（kHz）
 * @param[in]  K                       速率 K 向量长度
 * @param[out] mean                    输出的帧均值（等效帧能量）
 * @param[out] rate_K_vec_no_mean      输出的去均值速率 K 向量
 * @param[out] rate_K_vec_no_mean_     输出的量化后去均值速率 K 向量
 * @return void
 */
void newamp1_model_to_indexes(C2CONST *c2const,
                              int    indexes[], 
                              MODEL *model, 
                              float  rate_K_vec[], 
                              float  rate_K_sample_freqs_kHz[], 
                              int    K,
                              float *mean,
                              float  rate_K_vec_no_mean[], 
                              float  rate_K_vec_no_mean_[]
                              );

/**
 * @brief newamp1 幅度 {Am} 解码器（索引到速率 K 向量）。
 *
 * @param[out] rate_K_vec_             输出的速率 K 幅度向量
 * @param[out] rate_K_vec_no_mean_     输出的去均值速率 K 向量
 * @param[in]  rate_K_sample_freqs_kHz 速率 K 采样频率（kHz）
 * @param[in]  K                       速率 K 向量长度
 * @param[out] mean_                   输出的帧均值
 * @param[in]  indexes                 量化索引
 * @return void
 */
void newamp1_indexes_to_rate_K_vec(float  rate_K_vec_[],  
                                   float  rate_K_vec_no_mean_[],
                                   float  rate_K_sample_freqs_kHz[], 
                                   int    K,
                                   float *mean_,
                                   int    indexes[]);

/**
 * @brief 将 25Hz 的幅度向量线性插值回 100Hz。
 *
 * @param[out] interpolated_surface_ 输出的插值幅度曲面（M 帧 x K 维）
 * @param[in]  left_vec              左端（上一帧）速率 K 向量
 * @param[in]  right_vec             右端（当前帧）速率 K 向量
 * @param[in]  K                     速率 K 向量长度
 * @return void
 */
void newamp1_interpolate(float interpolated_surface_[], float left_vec[], float right_vec[], int K);

/**
 * @brief newamp1 解码器（索引到正弦模型）。
 *
 * @param[in]     c2const                 Codec 2 常量结构
 * @param[out]    model_                  输出的 M 个正弦模型
 * @param[out]    H                       输出的各帧复数相位谱
 * @param[out]    interpolated_surface_   输出的插值幅度曲面
 * @param[in,out] prev_rate_K_vec_        上一帧速率 K 向量（更新为当前帧）
 * @param[in,out] Wo_left                 上一帧 Wo（更新为当前帧）
 * @param[in,out] voicing_left            上一帧清浊音（更新为当前帧）
 * @param[in]     rate_K_sample_freqs_kHz 速率 K 采样频率（kHz）
 * @param[in]     K                       速率 K 向量长度
 * @param[in]     fwd_cfg                 正向 FFT 配置
 * @param[in]     inv_cfg                 逆向 FFT 配置
 * @param[in]     indexes                 量化索引
 * @return void
 */
void newamp1_indexes_to_model(C2CONST *c2const,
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
                              int    indexes[]);

#endif
