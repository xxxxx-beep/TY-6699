/*---------------------------------------------------------------------------*\

  FILE........: sine.h
  AUTHOR......: David Rowe
  DATE CREATED: 1/11/94

  正弦模型分析与合成函数的头文件。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2009 David Rowe

  版权所有。

  本程序为自由软件；您可以在自由软件基金会发布的 GNU 宽
  通用公共许可证（LGPL）2.1 版的条款下重新分发和/或修改
  本程序。本程序的发布旨在有所帮助，但无任何担保；甚至不
  包含对适销性或特定用途适用性的隐含担保。详情请参阅 GNU
  通用公共许可证。

  您应当随本程序收到一份 GNU 宽通用公共许可证的副本；
  如果没有，请参见 <http://www.gnu.org/licenses/>。
*/

#ifndef __SINE__
#define __SINE__

#include "defines.h"
#include "comp.h"
#include "codec2_fft.h"

/**
 * @brief 根据采样率和帧长创建 Codec 2 各项常量（C2CONST）集合。
 * @param Fs              采样率（8000 或 16000 Hz）
 * @param framelength_ms  帧长（秒）
 * @return 生成的 Codec 2 常量结构体
 */
C2CONST c2const_create(int Fs, float framelength_ms);

/**
 * @brief 生成时域分析窗及其 DFT（分析窗初始化）。
 * @param c2const     Codec 2 常量集合
 * @param fft_fwd_cfg FFT 前向变换配置
 * @param w           输出时域分析窗，长度为 m_pitch
 * @param W           输出分析窗的 DFT，长度为 FFT_ENC
 */
void make_analysis_window(C2CONST *c2const, codec2_fft_cfg fft_fwd_cfg, float w[], COMP W[]);

/**
 * @brief 约 -3dB 截止点为 160Hz 的高通滤波器。
 * @param x      当前输入样本
 * @param states 滤波器状态数组（状态 0 为输出记忆，状态 1 为上次输入）
 * @return 滤波后的输出样本
 */
float hpf(float x, float states[]);

/**
 * @brief 计算当前加窗时域语音帧的 DFT。
 * @param c2const     Codec 2 常量集合
 * @param fft_fwd_cfg FFT 前向变换配置
 * @param Sw          输出语音频谱，长度为 FFT_ENC
 * @param Sn          输入时域语音帧，长度为 m_pitch
 * @param w           时域分析窗，长度为 m_pitch
 */
void dft_speech(C2CONST *c2const, codec2_fft_cfg fft_fwd_cfg, COMP Sw[], float Sn[], float w[]);

/**
 * @brief 利用谐波求和法（两级粗、细搜索）细化当前基频估计。
 * @param c2const Codec 2 常量集合
 * @param model   正弦模型参数（输入当前基频，输出细化后的基频）
 * @param Sw      语音频谱
 */
void two_stage_pitch_refinement(C2CONST *c2const, MODEL *model, COMP Sw[]);

/**
 * @brief 利用语音频谱估计各次谐波的复幅度。
 * @param model     正弦模型参数（输出谐波幅度）
 * @param Sw        语音频谱
 * @param W         分析窗的 DFT
 * @param est_phase 非零时同时估计谐波相位
 */
void estimate_amplitudes(MODEL *model, COMP Sw[], COMP W[], int est_phase);

/**
 * @brief 使用 MBE 代价函数对当前基频作清浊音判决。
 * @param c2const Codec 2 常量集合
 * @param model   正弦模型参数（输出 voiced 标志）
 * @param Sw      语音频谱
 * @param W       分析窗的 DFT
 * @return 当前基频下的合成信噪比（dB）
 */
float est_voicing_mbe(C2CONST *c2const, MODEL *model, COMP Sw[], COMP W[]);

/**
 * @brief 生成梯形（Parzen）合成窗（初始化函数）。
 * @param c2const Codec 2 常量集合
 * @param Pn      输出时域 Parzen 窗，长度为 2*n_samp
 */
void make_synthesis_window(C2CONST *c2const, float Pn[]);

/**
 * @brief 根据正弦模型参数在频域合成语音，使用梯形窗重叠相加
 *        在帧间平滑插值。
 * @param n_samp       每帧样本数
 * @param fftr_inv_cfg FFT 逆变换配置
 * @param Sn_          时域合成信号缓冲区（长度为 2*n_samp）
 * @param model        本帧的正弦模型参数
 * @param Pn           时域 Parzen 窗
 * @param shift        非零时处理过渡帧（更新记忆而不是叠加）
 */
void synthesise(int n_samp, codec2_fftr_cfg fftr_inv_cfg, float Sn_[], MODEL *model, float Pn[], int shift);

#define CODEC2_RAND_MAX 32767

/**
 * @brief Codec 2 内部使用的伪随机数发生器（LCG），
 *        输出范围为 0..32767。
 * @return 伪随机数
 */
int codec2_rand(void);

#endif
