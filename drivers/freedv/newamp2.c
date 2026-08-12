/*---------------------------------------------------------------------------*\

  FILE........: newamp2.c
  AUTHOR......: Thomas Kurin and Stefan Erhardt
  INSTITUTE...:	Institute for Electronics Engineering, University of Erlangen-Nuremberg
  DATE CREATED: July 2018
  BASED ON....:	"newamp1" by David Rowe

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
#include "newamp2.h"

/**
 * @brief 输出固定的速率 K 采样频率点。
 *
 * 使用固定的频率点，使同一套代码可同时工作在 8k 和 16k 模式下。
 *
 * @param[out] rate_K_sample_freqs_kHz 输出的速率 K 采样频率（kHz）
 * @param[in]  K                       采样频率点数量
 * @return void
 */

void n2_mel_sample_freqs_kHz(float rate_K_sample_freqs_kHz[], int K)
{
	float freq[] = {0.199816, 0.252849, 0.309008, 0.368476, 0.431449, 0.498134, 0.568749, 0.643526, 0.722710, 0.806561, 0.895354, 0.989380,
					1.088948, 1.194384, 1.306034, 1.424264, 1.549463, 1.682041, 1.822432, 1.971098, 2.128525, 2.295232, 2.471763, 2.658699,
					2.856652, 3.066272, 3.288246, 3.523303, 3.772214, 4.035795, 4.314912, 4.610478, 4.923465, 5.254899, 5.605865, 5.977518,
					6.371075, 6.787827, 7.229141, 7.696465};
    int k;
	//printf("\n\n");
    for (k=0; k<K; k++) {
        rate_K_sample_freqs_kHz[k] = freq[k];
    //    printf("%f ",mel);
    //    printf("%f \n",rate_K_sample_freqs_kHz[k]);
    }
    
}


/**
 * @brief 将幅度 Am 从时变速率 L=floor(pi/Wo) 重采样为固定速率 K。
 *
 * 目前与 resample_const_rate_f() 完全相同。
 *
 * @param[in]  c2const                 Codec 2 常量结构
 * @param[in]  model                   正弦模型参数
 * @param[out] rate_K_vec              输出的固定速率 K 幅度向量（dB）
 * @param[in]  rate_K_sample_freqs_kHz 速率 K 采样频率（kHz）
 * @param[in]  K                       速率 K 向量长度
 * @return void
 */

void n2_resample_const_rate_f(C2CONST *c2const, MODEL *model, float rate_K_vec[], float rate_K_sample_freqs_kHz[], int K)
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
 * @brief 使用 mbest 搜索的单级速率 K newamp2 VQ 量化器。
 *
 * @param[out] indexes 输出的码本索引（indexes[1] 沿用 newamp1 的旧约定，与 indexes[0] 相同）
 * @param[in]  x       待量化向量
 * @param[out] xq      量化后的向量（本函数未写入）
 * @param[in]  ndim    向量维数
 * @return void
 */

void n2_rate_K_mbest_encode(int *indexes, float *x, float *xq, int ndim)
{
  int i, n1;
  const float *codebook1 = newamp2vq_cb[0].cb;
  struct MBEST *mbest_stage1;
  float w[ndim];
  int   index[1];

  /* 码本是为固定的 K 编译生成的 */

  //assert(ndim == newamp2vq_cb[0].k);

  /* 权重相等；也可以认为 Mel 频率轴本身就提供了随频率变化的加权 */

  for(i=0; i<ndim; i++)
      w[i] = 1.0;

  mbest_stage1 = mbest_create(1);
  
  index[0] = 0;

  /* 第 1 级 */

  mbest_search450(codebook1, x, w, ndim,NEWAMP2_K, newamp2vq_cb[0].m, mbest_stage1, index);
  MBEST_PRINT("Stage 1:", mbest_stage1);
  n1 = mbest_stage1->list[0].index[0];

  mbest_destroy(mbest_stage1);

  //indexes[1]：沿用 newamp1 的旧约定
  indexes[0] = n1; indexes[1] = n1;

}


/**
 * @brief 解码侧将速率 K 向量转换回速率 L。
 *
 * 检测到爆破音时，4 帧中前 2 帧的幅度被置零。
 *
 * @param[in]     c2const                 Codec 2 常量结构
 * @param[in,out] model                   正弦模型（幅度 Am 被更新）
 * @param[in]     rate_K_vec              速率 K 幅度向量（dB）
 * @param[in]     rate_K_sample_freqs_kHz 速率 K 采样频率（kHz）
 * @param[in]     K                       速率 K 向量长度
 * @param[in]     plosive_flag            爆破音标志，非零时幅度置为很小的固定值
 * @return void
 */

void n2_resample_rate_L(C2CONST *c2const, MODEL *model, float rate_K_vec[], float rate_K_sample_freqs_kHz[], int K,int plosive_flag)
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
		if(plosive_flag==0){
			model->A[m] = pow(10.0,  AmdB[m]/20.0);
		}else{
			model->A[m] = 0.1;
		}
       // printf("m: %d f: %f AdB: %f A: %f\n", m, rate_L_sample_freqs_kHz[m], AmdB[m], model->A[m]);
   }
}

/**
 * @brief 伪宽带模式的后置滤波器。
 *
 * 尚需针对宽带进一步调整！
 *
 * @param[in,out] vec             去均值后的速率 K 向量（就地滤波）
 * @param[in]     sample_freq_kHz 速率 K 采样频率（kHz）
 * @param[in]     K               向量长度
 * @param[in]     pf_gain         后置滤波器增益（dB）
 * @return void
 */

void n2_post_filter_newamp2(float vec[], float sample_freq_kHz[], int K, float pf_gain)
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
 * @brief newamp2 编码器。
 *
 * 使用 mbest 搜索（单级 VQ）对按 8k 采样的幅度进行编码。
 *
 * @param[in]  c2const                 Codec 2 常量结构
 * @param[out] indexes                 输出的量化索引（vq、能量、Wo/爆破音）
 * @param[in]  model                   正弦模型参数
 * @param[out] rate_K_vec              输出的速率 K 幅度向量（工作缓冲）
 * @param[in]  rate_K_sample_freqs_kHz 速率 K 采样频率（kHz）
 * @param[in]  K                       速率 K 向量长度
 * @param[out] mean                    输出的帧均值（等效帧能量）
 * @param[out] rate_K_vec_no_mean      输出的去均值速率 K 向量
 * @param[out] rate_K_vec_no_mean_     输出的量化后去均值速率 K 向量
 * @param[in]  plosive                 爆破音检测标志，非零时 Wo 索引强制为 63
 * @return void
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
							  int    plosive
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
    {
        rate_K_vec_no_mean[k] = rate_K_vec[k] - *mean;        
	}
	//使用 NEWAMP2_16K_K+1，因为最后一个元素不是用于 VQ 的向量（也不包含在该常量中），
	//而是计算得到的平均均值
    n2_rate_K_mbest_encode(indexes, rate_K_vec_no_mean, rate_K_vec_no_mean_, NEWAMP2_16K_K+1);

    /* 对标量均值进行量化（等效于帧能量） */

    float w[1] = {1.0};
    float se;
    indexes[2] = quantise(newamp2_energy_cb[0].cb, 
                          mean, 
                          w, 
                          newamp2_energy_cb[0].k, 
                          newamp2_energy_cb[0].m, 
                          &se);

    /* 对标量 Wo 进行量化。我们借用最小的 Wo 索引来标志
       清音帧 */

    if (model->voiced) {
        int index = encode_log_Wo(c2const, model->Wo, 6);
        if (index == 0) {
            index = 1;
        }
        if (index == 63) {
            index = 62;
        }
        indexes[3] = index;
    }
    else {
        indexes[3] = 0;
    }
    if(plosive != 0){
		indexes[3] = 63;
		}
 }


/**
 * @brief newamp2 幅度 {Am} 解码器（索引到速率 K 向量）。
 *
 * 给定速率 K 的 VQ 索引和能量索引，输出速率 K 向量。与 newamp1
 * 相同，但只使用单级 VQ。
 *
 * @param[out] rate_K_vec_             输出的速率 K 幅度向量
 * @param[out] rate_K_vec_no_mean_     输出的去均值速率 K 向量
 * @param[in]  rate_K_sample_freqs_kHz 速率 K 采样频率（kHz）
 * @param[in]  K                       速率 K 向量长度
 * @param[out] mean_                   输出的帧均值
 * @param[in]  indexes                 量化索引
 * @param[in]  pf_gain                 后置滤波器增益（dB）
 * @return void
 */

void newamp2_indexes_to_rate_K_vec(float  rate_K_vec_[],  
                                   float  rate_K_vec_no_mean_[],
                                   float  rate_K_sample_freqs_kHz[], 
                                   int    K,
                                   float *mean_,
                                   int    indexes[],
                                   float  pf_gain)
{
    int   k;
    const float *codebook1 = newamp2vq_cb[0].cb;
    int n1 = indexes[0];
    
    for(k=0; k<K; k++) {
      rate_K_vec_no_mean_[k] = codebook1[(NEWAMP2_16K_K+1)*n1+k];
    }

    post_filter_newamp1(rate_K_vec_no_mean_, rate_K_sample_freqs_kHz, K, pf_gain);

    *mean_ = newamp2_energy_cb[0].cb[indexes[2]];

    for(k=0; k<K; k++) {
        rate_K_vec_[k] = rate_K_vec_no_mean_[k] + *mean_;
    }
}

/**
 * @brief newamp2 16k 模式幅度 {Am} 解码器（索引到速率 K 向量）。
 *
 * 通过查表得到对应的高频分量及其相对基础能量的能量差（=> mean2），
 * 从而扩展采样率。
 *
 * @param[out] rate_K_vec_             输出的速率 K 幅度向量
 * @param[out] rate_K_vec_no_mean_     输出的去均值速率 K 向量
 * @param[in]  rate_K_sample_freqs_kHz 速率 K 采样频率（kHz）
 * @param[in]  K                       速率 K 向量长度
 * @param[out] mean_                   输出的帧均值
 * @param[in]  indexes                 量化索引
 * @param[in]  pf_gain                 后置滤波器增益（dB）
 * @return void
 */

void newamp2_16k_indexes_to_rate_K_vec(float  rate_K_vec_[],  
                                   float  rate_K_vec_no_mean_[],
                                   float  rate_K_sample_freqs_kHz[], 
                                   int    K,
                                   float *mean_,
                                   int    indexes[],
                                   float  pf_gain)
{
    int   k;
    const float *codebook1 = newamp2vq_cb[0].cb;
    float mean2 = 0;
    int n1 = indexes[0];
    
    for(k=0; k<K; k++) {
      rate_K_vec_no_mean_[k] = codebook1[(K+1)*n1+k];
    }

    n2_post_filter_newamp2(rate_K_vec_no_mean_, rate_K_sample_freqs_kHz, K, pf_gain);

    *mean_ = newamp2_energy_cb[0].cb[indexes[2]];
    mean2 = *mean_  + codebook1[(K+1)*n1+K] -10;
    
    //高频听感保护
    if(mean2>50){
		mean2 = 50;
		}

    for(k=0; k<K; k++) {
		if(k<NEWAMP2_K){
			rate_K_vec_[k] = rate_K_vec_no_mean_[k] + *mean_;
		}
		else{
			//放大还是衰减？？
			rate_K_vec_[k] = rate_K_vec_no_mean_[k] + mean2;
			}
    }
}
/**
 * @brief 将速率 K 向量插值到 4 个 10ms 帧。
 *
 * 检测到爆破音时，前 2 帧留空（置零）。
 *
 * @param[out] interpolated_surface_ 输出的插值幅度曲面（M 帧 x K 维）
 * @param[in]  left_vec              左端（上一帧）速率 K 向量
 * @param[in]  right_vec             右端（当前帧）速率 K 向量
 * @param[in]  K                     速率 K 向量长度
 * @param[in]  plosive_flag          爆破音标志
 * @return void
 */

void newamp2_interpolate(float interpolated_surface_[], float left_vec[], float right_vec[], int K, int plosive_flag)
{
    int  i, k;
    int  M = 4;
    float c;

    /* 将 25Hz 幅度向量（线性）插值回 100Hz */

	if(plosive_flag == 0){
		for(i=0,c=1.0; i<M; i++,c-=1.0/M) {
			for(k=0; k<K; k++) {
				interpolated_surface_[i*K+k] = left_vec[k]*c + right_vec[k]*(1.0-c); 
			}
		}
	}
	else{
		for(i=0,c=1.0; i<M; i++,c-=1.0/M) {
			for(k=0; k<K; k++) {
				if(i<2){
					interpolated_surface_[i*K+k] = 0; 
				}
				else{
					//也许该加上几个 dB？
					interpolated_surface_[i*K+k] = right_vec[k]; 
				}
			}
		}
	
	}
}


/**
 * @brief newamp2 解码器（索引到正弦模型）。
 *
 * 根据标志选择按 16k 模式还是 8k 模式解码。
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
 * @param[in]     pf_gain                 后置滤波器增益（dB）
 * @param[in]     flag16k                 16k 模式标志，非零时按 16k 解码
 * @return void
 */

void newamp2_indexes_to_model(C2CONST *c2const,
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
                              int    indexes[],
                              float pf_gain,
                              int flag16k)
{
    float rate_K_vec_[K], rate_K_vec_no_mean_[K], mean_, Wo_right;
    int   voicing_right, k;
    int   M = 4;

    /* 提取最新的速率 K 向量 */

	if(flag16k == 0){
		newamp2_indexes_to_rate_K_vec(rate_K_vec_, 
									rate_K_vec_no_mean_,
									rate_K_sample_freqs_kHz, 
									K,
									&mean_,
									indexes,
									pf_gain);
	}else{
		newamp2_16k_indexes_to_rate_K_vec(rate_K_vec_, 
									rate_K_vec_no_mean_,
									rate_K_sample_freqs_kHz, 
									K,
									&mean_,
									indexes,
									pf_gain);	
	}


    /* 解码最新的 Wo、清浊音和爆破音 */
	int plosive_flag = 0;
	
	//带 Wo 的浊音帧
    if (indexes[3]>0 && indexes[3]<63) {
        Wo_right = decode_log_Wo(c2const, indexes[3], 6);
        voicing_right = 1;
    }
    //清音帧
    else if(indexes[3] == 0){
        Wo_right  = 2.0*M_PI/100.0;
        voicing_right = 0;
    }
    //indexes[3]=63（= 爆破音），按清音处理
    else {
		Wo_right  = 2.0*M_PI/100.0;
        voicing_right = 0;
        plosive_flag = 1;
	}

    /* 将 25Hz 速率 K 向量插值回 100Hz */

    float *left_vec = prev_rate_K_vec_;
    float *right_vec = rate_K_vec_;
    newamp2_interpolate(interpolated_surface_, left_vec, right_vec, K,plosive_flag);

    /* 将 25Hz 的清浊音和 Wo 插值回 100Hz */

    float aWo_[M];
    int avoicing_[M], aL_[M], i;

    interp_Wo_v(aWo_, aL_, avoicing_, *Wo_left, Wo_right, *voicing_left, voicing_right);

    /* 转换回速率 L 幅度，并为每一帧合成相位 */

    for(i=0; i<M; i++) {
        model_[i].Wo = aWo_[i];
        model_[i].L  = aL_[i];
        model_[i].voiced = avoicing_[i];
        //检测到爆破音
		if(plosive_flag>0){
			//前 2 帧被置零
			if (i<2){
				n2_resample_rate_L(c2const, &model_[i], &interpolated_surface_[K*i], rate_K_sample_freqs_kHz, K,1);
			}
			else{
				n2_resample_rate_L(c2const, &model_[i], &interpolated_surface_[K*i], rate_K_sample_freqs_kHz, K,0);
			}
		}
		//无爆破音，按标准方式重采样
		else{
			n2_resample_rate_L(c2const, &model_[i], &interpolated_surface_[K*i], rate_K_sample_freqs_kHz, K,0);
		}
		determine_phase(c2const, &H[(MAX_AMP+1)*i], &model_[i], NEWAMP2_PHASE_NFFT, fwd_cfg, inv_cfg);
    }

    /* 更新存储器，供下次使用 */

    for(k=0; k<K; k++) {
        prev_rate_K_vec_[k] = rate_K_vec_[k];
    }
    *Wo_left = Wo_right;
    *voicing_left = voicing_right;

}

