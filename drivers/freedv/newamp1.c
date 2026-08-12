/*---------------------------------------------------------------------------*\

  FILE........: newamp1.c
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

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "defines.h"
#include "phase.h"
#include "quantise.h"
#include "mbest.h"
#include "newamp1.h"

#define NEWAMP1_VQ_MBEST_DEPTH 5  /* mbest 搜索每一级保留的候选数量 */

/**
 * @brief 通用二阶抛物线插值器。
 *
 * 最初使用样条插值，但抛物线插值要简单得多，而且这里也不需要
 * 很高的精度。给定点的向量 xp 和 yp，求点 x 处的插值 y。
 *
 * @param[out] y  输出的插值
 * @param[in]  xp 已知点的横坐标
 * @param[in]  yp 已知点的纵坐标
 * @param[in]  np 已知点的个数（至少为 3）
 * @param[in]  x  待插值点的横坐标
 * @param[in]  n  待插值点的个数
 * @return void
 */
void interp_para(float y[], float xp[], float yp[], int np, float x[], int n)
{
    assert(np >= 3);

    int k,i;
    float xi, x1, y1, x2, y2, x3, y3, a, b;

    k = 0;
    for (i=0; i<n; i++) {
        xi = x[i];

        /* k 是 xp 中构造抛物线所用 3 个起始点的索引 */

        while ((xp[k+1] < xi) && (k < (np-3)))
            k++;
    
        x1 = xp[k]; y1 = yp[k]; x2 = xp[k+1]; y2 = yp[k+1]; x3 = xp[k+2]; y3 = yp[k+2];

        //printf("k: %d np: %d i: %d xi: %f x1: %f y1: %f\n", k, np, i, xi, x1, y1);

        a = ((y3-y2)/(x3-x2)-(y2-y1)/(x2-x1))/(x3-x1);
        b = ((y3-y2)/(x3-x2)*(x2-x1)+(y2-y1)/(x2-x1)*(x3-x2))/(x3-x1);
  
        y[i] = a*(xi-x2)*(xi-x2) + b*(xi-x2) + y2;
    }
}


/**
 * @brief 频率轴的非线性采样（Hz 转 Mel 刻度）。
 *
 * 降低频率轴上的"速率"是矢量量化（VQ）之前的第一步。
 *
 * @param[in] fHz 频率，单位 Hz
 * @return 对应的 Mel 刻度值
 */
float ftomel(float fHz) {
    float mel = floorf(2595.0*log10f(1.0 + fHz/700.0)+0.5);
    return mel;
}

/**
 * @brief 在 Mel 刻度上均匀生成 K 个采样频率点。
 *
 * @param[out] rate_K_sample_freqs_kHz 输出的速率 K 采样频率（kHz）
 * @param[in]  K                       采样频率点数量
 * @param[in]  mel_start               起始 Mel 刻度值
 * @param[in]  mel_end                 终止 Mel 刻度值
 * @return void
 */
void mel_sample_freqs_kHz(float rate_K_sample_freqs_kHz[], int K, float mel_start, float mel_end)
{
    float step = (mel_end-mel_start)/(K-1);
    float mel;
    int k;

    mel = mel_start;
    for (k=0; k<K; k++) {
        rate_K_sample_freqs_kHz[k] = 0.7*(pow(10.0, (mel/2595.0)) - 1.0);
        mel += step;
    }
}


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
void resample_const_rate_f(C2CONST *c2const, MODEL *model, float rate_K_vec[], float rate_K_sample_freqs_kHz[], int K)
{
    int m;
    float AmdB[MAX_AMP+1], rate_L_sample_freqs_kHz[MAX_AMP+1], AmdB_peak;

    /* 将速率 L=pi/Wo 的幅度采样转换为固定速率 K */

    AmdB_peak = -100.0;
    for(m=1; m<=model->L; m++) {
        AmdB[m] = 20.0*log10(model->A[m]+1E-16);
        if (AmdB[m] > AmdB_peak) {
            AmdB_peak = AmdB[m];
        }
        rate_L_sample_freqs_kHz[m] = m*model->Wo*(c2const->Fs/2000.0)/M_PI;
        //printf("m: %d AmdB: %f AmdB_peak: %f  sf: %f\n", m, AmdB[m], AmdB_peak, rate_L_sample_freqs_kHz[m]);
    }
    
    /* 在峰值与峰值减 50dB 之间限幅，以降低动态范围 */

    for(m=1; m<=model->L; m++) {
        if (AmdB[m] < (AmdB_peak-50.0)) {
            AmdB[m] = AmdB_peak-50.0;
        }
    }

    interp_para(rate_K_vec, &rate_L_sample_freqs_kHz[1], &AmdB[1], model->L, rate_K_sample_freqs_kHz, K);    
}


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
float rate_K_mbest_encode(int *indexes, float *x, float *xq, int ndim, int mbest_entries)
{
  int i, j, n1, n2;
  const float *codebook1 = newamp1vq_cb[0].cb;
  const float *codebook2 = newamp1vq_cb[1].cb;
  struct MBEST *mbest_stage1, *mbest_stage2;
  float target[ndim];
  float w[ndim];
  int   index[MBEST_STAGES];
  float mse, tmp;

  /* 码本是为固定的 K 编译生成的 */

  assert(ndim == newamp1vq_cb[0].k);

  /* 权重相等；也可以认为 Mel 频率轴本身就提供了随频率变化的加权 */

  for(i=0; i<ndim; i++)
      w[i] = 1.0;

  mbest_stage1 = mbest_create(mbest_entries);
  mbest_stage2 = mbest_create(mbest_entries);
  for(i=0; i<MBEST_STAGES; i++)
      index[i] = 0;

  /* 第 1 级 */

  mbest_search(codebook1, x, w, ndim, newamp1vq_cb[0].m, mbest_stage1, index);
  MBEST_PRINT("Stage 1:", mbest_stage1);

  /* 第 2 级 */

  for (j=0; j<mbest_entries; j++) {
      index[1] = n1 = mbest_stage1->list[j].index[0];
      for(i=0; i<ndim; i++)
	  target[i] = x[i] - codebook1[ndim*n1+i];
      mbest_search(codebook2, target, w, ndim, newamp1vq_cb[1].m, mbest_stage2, index);
  }
  MBEST_PRINT("Stage 2:", mbest_stage2);

  n1 = mbest_stage2->list[0].index[1];
  n2 = mbest_stage2->list[0].index[0];
  mse = 0.0;
  for (i=0;i<ndim;i++) {
      tmp = codebook1[ndim*n1+i] + codebook2[ndim*n2+i];
      mse += (x[i]-tmp)*(x[i]-tmp);
      xq[i] = tmp;
  }

  mbest_destroy(mbest_stage1);
  mbest_destroy(mbest_stage2);

  indexes[0] = n1; indexes[1] = n2;

  return mse;
}


/**
 * @brief newamp1 后置滤波器。
 *
 * 后置滤波器对 VQ 之后的语音质量有很大影响。作用于去均值后的
 * 速率 K 向量时，它会提升共振峰、抑制反共振峰。由于它会改变
 * 幅度，我们对能量进行归一化，以防止削波或较大的电平波动。
 * pf_gain 取 1.2 到 1.5（dB）时效果较好。这是进一步研究和
 * 改善语音质量的一个好方向。
 *
 * @param[in,out] vec             去均值后的速率 K 向量（就地滤波）
 * @param[in]     sample_freq_kHz 速率 K 采样频率（kHz）
 * @param[in]     K               向量长度
 * @param[in]     pf_gain         后置滤波器增益（dB）
 * @return void
 */
void post_filter_newamp1(float vec[], float sample_freq_kHz[], int K, float pf_gain)
{
    int k;

    /*
      vec 是描述当前帧频谱的速率 K 向量。在施加后置滤波器之前
      先进行预加重：以 300Hz 为基准，每十倍频程 20dB。后置滤波
      器会影响帧能量，因此分别测量滤波前后的能量并进行归一化。
      这里同样有很大的实验空间。
    */
    
    float pre[K];
    float e_before = 0.0;
    float e_after = 0.0;
    for(k=0; k<K; k++) {
        pre[k] = 20.0*log10f(sample_freq_kHz[k]/0.3);
        vec[k] += pre[k];
        e_before += POW10F(vec[k]/10.0);
        vec[k] *= pf_gain;
        e_after += POW10F(vec[k]/10.0);
    }

    float gain = e_after/e_before;
    float gaindB = 10*log10f(gain);
  
    for(k=0; k<K; k++) {
        vec[k] -= gaindB;
        vec[k] -= pre[k];
    }
}


/**
 * @brief 解码侧对 Wo 和清浊音进行插值。
 *
 * 将信道传输所用的 25Hz 采样率恢复到 Codec 2 内部的 100Hz
 * 采样率。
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
void interp_Wo_v(float Wo_[], int L_[], int voicing_[], float Wo1, float Wo2, int voicing1, int voicing2)
{
    int i;
    int M = 4;  /* 插值率 */

    for(i=0; i<M; i++)
        voicing_[i] = 0;

    if (!voicing1 && !voicing2) {
        for(i=0; i<M; i++)
            Wo_[i] = 2.0*M_PI/100.0;
    }

    if (voicing1 && !voicing2) {
       Wo_[0] = Wo_[1] = Wo1;
       Wo_[2] = Wo_[3] = 2.0*M_PI/100.0;
       voicing_[0] = voicing_[1] = 1;
    }

    if (!voicing1 && voicing2) {
       Wo_[0] = Wo_[1] = 2.0*M_PI/100.0;
       Wo_[2] = Wo_[3] = Wo2;
       voicing_[2] = voicing_[3] = 1;
    }

    if (voicing1 && voicing2) {
        float c;
        for(i=0,c=1.0; i<M; i++,c-=1.0/M) {
            Wo_[i] = Wo1*c + Wo2*(1.0-c);
            voicing_[i] = 1;
        }
    }

    for(i=0; i<M; i++) {
        L_[i] = floorf(M_PI/Wo_[i]);
    }
}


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
void resample_rate_L(C2CONST *c2const, MODEL *model, float rate_K_vec[], float rate_K_sample_freqs_kHz[], int K)
{
   float rate_K_vec_term[K+2], rate_K_sample_freqs_kHz_term[K+2];
   float AmdB[MAX_AMP+1], rate_L_sample_freqs_kHz[MAX_AMP+1];
   int m,k;

   /* 在速率 K 向量的两端各加一个 0dB 的点作为边界 */

   rate_K_vec_term[0] = rate_K_vec_term[K+1] = 0.0;
   rate_K_sample_freqs_kHz_term[0] = 0.0;
   rate_K_sample_freqs_kHz_term[K+1] = 4.0;

   for(k=0; k<K; k++) {
       rate_K_vec_term[k+1] = rate_K_vec[k];
       rate_K_sample_freqs_kHz_term[k+1] = rate_K_sample_freqs_kHz[k];
  
       //printf("k: %d f: %f rate_K: %f\n", k, rate_K_sample_freqs_kHz[k], rate_K_vec[k]);
   }

   for(m=1; m<=model->L; m++) {
       rate_L_sample_freqs_kHz[m] = m*model->Wo*(c2const->Fs/2000.0)/M_PI;
   }

   interp_para(&AmdB[1], rate_K_sample_freqs_kHz_term, rate_K_vec_term, K+2, &rate_L_sample_freqs_kHz[1], model->L);    
   for(m=1; m<=model->L; m++) {
       model->A[m] = pow(10.0,  AmdB[m]/20.0);
       // printf("m: %d f: %f AdB: %f A: %f\n", m, rate_L_sample_freqs_kHz[m], AmdB[m], model->A[m]);
   }
}


/**
 * @brief 根据幅度谱确定相位谱。
 *
 * 用于 newamp1 的相位合成。
 *
 * @param[in]     c2const Codec 2 常量结构
 * @param[out]    H       输出的各谐波复数相位
 * @param[in,out] model   正弦模型（幅度必须非零）
 * @param[in]     Nfft    FFT 点数
 * @param[in]     fwd_cfg 正向 FFT 配置
 * @param[in]     inv_cfg 逆向 FFT 配置
 * @return void
 */
void determine_phase(C2CONST *c2const, COMP H[], MODEL *model, int Nfft, codec2_fft_cfg fwd_cfg, codec2_fft_cfg inv_cfg)
{
    int i,m,b;
    int Ns = Nfft/2+1;
    float Gdbfk[Ns], sample_freqs_kHz[Ns], phase[Ns];
    float AmdB[MAX_AMP+1], rate_L_sample_freqs_kHz[MAX_AMP+1];

    for(m=1; m<=model->L; m++) {
        assert(model->A[m] != 0.0);
        AmdB[m] = 20.0*log10f(model->A[m]);
        rate_L_sample_freqs_kHz[m] = (float)m*model->Wo*(c2const->Fs/2000.0)/M_PI;        
    }
    
    for(i=0; i<Ns; i++) {
        sample_freqs_kHz[i] = (c2const->Fs/1000.0)*(float)i/Nfft;
    }

    interp_para(Gdbfk, &rate_L_sample_freqs_kHz[1], &AmdB[1], model->L, sample_freqs_kHz, Ns);
    mag_to_phase(phase, Gdbfk, Nfft, fwd_cfg, inv_cfg);

    for(m=1; m<=model->L; m++) {
        b = floorf(0.5+m*model->Wo*Nfft/(2.0*M_PI));
        H[m].real = cosf(phase[b]); H[m].imag = sinf(phase[b]);
    }
}


/**
 * @brief newamp1 幅度 {Am} 编码器。
 *
 * 给定速率 L 的模型参数，输出 VQ 与能量量化索引。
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
                              )
{
    int k;

    /* 将可变速率 L 转换为固定速率 K */

    resample_const_rate_f(c2const, model, rate_K_vec, rate_K_sample_freqs_kHz, K);

    /* 去除均值并进行两级 VQ */

    float sum = 0.0;
    for(k=0; k<K; k++)
        sum += rate_K_vec[k];
    *mean = sum/K;
    for(k=0; k<K; k++)
        rate_K_vec_no_mean[k] = rate_K_vec[k] - *mean;
    rate_K_mbest_encode(indexes, rate_K_vec_no_mean, rate_K_vec_no_mean_, K, NEWAMP1_VQ_MBEST_DEPTH);

    /* 对标量均值进行量化（等效于帧能量） */

    float w[1] = {1.0};
    float se;
    indexes[2] = quantise(newamp1_energy_cb[0].cb, 
                          mean, 
                          w, 
                          newamp1_energy_cb[0].k, 
                          newamp1_energy_cb[0].m, 
                          &se);

    /* 对标量 Wo 进行量化。我们借用最小的 Wo 索引来标志
       清音帧 */

    if (model->voiced) {
        int index = encode_log_Wo(c2const, model->Wo, 6);
        if (index == 0) {
            index = 1;
        }
        indexes[3] = index;
    }
    else {
        indexes[3] = 0;
    }

 }


/**
 * @brief 将 25Hz 的幅度向量线性插值回 100Hz。
 *
 * @param[out] interpolated_surface_ 输出的插值幅度曲面（M 帧 x K 维）
 * @param[in]  left_vec              左端（上一帧）速率 K 向量
 * @param[in]  right_vec             右端（当前帧）速率 K 向量
 * @param[in]  K                     速率 K 向量长度
 * @return void
 */
void newamp1_interpolate(float interpolated_surface_[], float left_vec[], float right_vec[], int K)
{
    int  i, k;
    int  M = 4;
    float c;

    /* 将 25Hz 幅度向量（线性）插值回 100Hz */

    for(i=0,c=1.0; i<M; i++,c-=1.0/M) {
        for(k=0; k<K; k++) {
            interpolated_surface_[i*K+k] = left_vec[k]*c + right_vec[k]*(1.0-c);
        }
    }
}


/**
 * @brief newamp1 幅度 {Am} 解码器（索引到速率 K 向量）。
 *
 * 给定速率 K 的 VQ 索引和能量索引，输出速率 K 向量。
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
                                   int    indexes[])
{
    int   k;
    const float *codebook1 = newamp1vq_cb[0].cb;
    const float *codebook2 = newamp1vq_cb[1].cb;
    int n1 = indexes[0];
    int n2 = indexes[1];
    
    for(k=0; k<K; k++) {
      rate_K_vec_no_mean_[k] = codebook1[K*n1+k] + codebook2[K*n2+k];
    }

    post_filter_newamp1(rate_K_vec_no_mean_, rate_K_sample_freqs_kHz, K, 1.5);

    *mean_ = newamp1_energy_cb[0].cb[indexes[2]];

    for(k=0; k<K; k++) {
        rate_K_vec_[k] = rate_K_vec_no_mean_[k] + *mean_;
    }
}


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
                              float *interpolated_surface_,
                              float  prev_rate_K_vec_[],
                              float  *Wo_left,
                              int    *voicing_left,
                              float  rate_K_sample_freqs_kHz[], 
                              int    K,
                              codec2_fft_cfg fwd_cfg, 
                              codec2_fft_cfg inv_cfg,
                              int    indexes[])
{
    float rate_K_vec_[K], rate_K_vec_no_mean_[K], mean_, Wo_right;
    int   voicing_right, k;
    int   M = 4;

    /* 提取最新的速率 K 向量 */

    newamp1_indexes_to_rate_K_vec(rate_K_vec_, 
                                  rate_K_vec_no_mean_,
                                  rate_K_sample_freqs_kHz, 
                                  K,
                                  &mean_,
                                  indexes);


    /* 解码最新的 Wo 和清浊音 */

    if (indexes[3]) {
        Wo_right = decode_log_Wo(c2const, indexes[3], 6);
        voicing_right = 1;
    }
    else {
        Wo_right  = 2.0*M_PI/100.0;
        voicing_right = 0;
    }

    /* 将 25Hz 速率 K 向量插值回 100Hz */

    float *left_vec = prev_rate_K_vec_;
    float *right_vec = rate_K_vec_;
    newamp1_interpolate(interpolated_surface_, left_vec, right_vec, K);

    /* 将 25Hz 的清浊音和 Wo 插值回 100Hz */

    float aWo_[M];
    int avoicing_[M], aL_[M], i;

    interp_Wo_v(aWo_, aL_, avoicing_, *Wo_left, Wo_right, *voicing_left, voicing_right);

    /* 转换回速率 L 幅度，并为每一帧合成相位 */

    for(i=0; i<M; i++) {
        model_[i].Wo = aWo_[i];
        model_[i].L  = aL_[i];
        model_[i].voiced = avoicing_[i];

        resample_rate_L(c2const, &model_[i], &interpolated_surface_[K*i], rate_K_sample_freqs_kHz, K);
        determine_phase(c2const, &H[(MAX_AMP+1)*i], &model_[i], NEWAMP1_PHASE_NFFT, fwd_cfg, inv_cfg);
    }

    /* 更新存储器，供下次使用 */

    for(k=0; k<K; k++) {
        prev_rate_K_vec_[k] = rate_K_vec_[k];
    }
    *Wo_left = Wo_right;
    *voicing_left = voicing_right;

}

