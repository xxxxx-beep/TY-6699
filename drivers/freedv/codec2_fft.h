/*
 * codec2_fft.h
 *
 *  创建时间: 17.09.2016
 *      作者: danilo
 */

#ifndef DRIVERS_FREEDV_CODEC2_FFT_H_
#define DRIVERS_FREEDV_CODEC2_FFT_H_

#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#ifdef FDV_ARM_MATH
  #include "fdv_arm_math.h"
#else
    #define USE_KISS_FFT
#endif

#include "defines.h"
#include "comp.h"


typedef COMP    codec2_fft_cpx;
#include "kiss_fftr.h"

#ifdef USE_KISS_FFT
    #include "kiss_fft.h"
    typedef kiss_fftr_cfg codec2_fftr_cfg;
    typedef kiss_fft_cfg codec2_fft_cfg;
    typedef kiss_fft_scalar codec2_fft_scalar;
#else
  typedef float32_t codec2_fft_scalar;
  typedef struct {
      arm_rfft_fast_instance_f32* instance; // ARM 实数 FFT 实例
      int inverse;                          // 非零表示逆 FFT
  } codec2_fftr_struct;

  typedef codec2_fftr_struct* codec2_fftr_cfg;

  typedef struct {
        const arm_cfft_instance_f32* instance; // ARM 复数 FFT 实例
        int inverse;                           // 非零表示逆 FFT
    } codec2_fft_struct;
  typedef codec2_fft_struct* codec2_fft_cfg;
#endif



/**
 * @brief 实数 FFT：将实数时域序列变换为频域复数序列
 * @param cfg 实数 FFT 配置句柄
 * @param in 输入实数样本数组
 * @param out 输出复数频谱数组（长度 FFT_ENC/2+1）
 */
static inline void codec2_fftr(codec2_fftr_cfg cfg, codec2_fft_scalar* in, codec2_fft_cpx* out)
{

#ifdef USE_KISS_FFT
      kiss_fftr(cfg, in, (kiss_fft_cpx*)out);
#else
    arm_rfft_fast_f32(cfg->instance,in,(float*)out,cfg->inverse);
    out->imag = 0; // 清除存放在 out[0].imag 中的 out[FFT_ENC/2]->real
#endif
}

/**
 * @brief 实数逆 FFT：将频域复数序列变换回实数时域序列
 * @param cfg 实数 FFT 配置句柄
 * @param in 输入复数频谱数组
 * @param out 输出实数样本数组
 */
static inline void codec2_fftri(codec2_fftr_cfg cfg, codec2_fft_cpx* in, codec2_fft_scalar* out)
{
#ifdef USE_KISS_FFT
      kiss_fftri(cfg, (kiss_fft_cpx*)in, out);
#else
    arm_rfft_fast_f32(cfg->instance,(float*)in,out,cfg->inverse);
    // arm_scale_f32(out,cfg->instance->fftLenRFFT,out,cfg->instance->fftLenRFFT);
#endif

}

/**
 * @brief 分配/初始化复数 FFT 配置
 * @param nfft FFT 点数
 * @param inverse_fft 非零表示配置为逆 FFT，0 表示正向 FFT
 * @param mem 用户提供的内存（可为 NULL）
 * @param lenmem 用户内存长度（可为 NULL）
 * @return FFT 配置句柄
 */
codec2_fft_cfg codec2_fft_alloc(int nfft, int inverse_fft, void* mem, size_t* lenmem);
/**
 * @brief 分配/初始化实数 FFT 配置
 * @param nfft 实数 FFT 点数
 * @param inverse_fft 非零表示配置为逆 FFT，0 表示正向 FFT
 * @param mem 用户提供的内存（可为 NULL）
 * @param lenmem 用户内存长度（可为 NULL）
 * @return 实数 FFT 配置句柄
 */
codec2_fftr_cfg codec2_fftr_alloc(int nfft, int inverse_fft, void* mem, size_t* lenmem);
/**
 * @brief 释放由 codec2_fft_alloc() 分配的复数 FFT 配置
 * @param cfg 待释放的 FFT 配置句柄
 */
void codec2_fft_free(codec2_fft_cfg cfg);
/**
 * @brief 释放由 codec2_fftr_alloc() 分配的实数 FFT 配置
 * @param cfg 待释放的实数 FFT 配置句柄
 */
void codec2_fftr_free(codec2_fftr_cfg cfg);


/**
 * @brief 复数 FFT/IFFT：将输入复数序列变换到输出复数序列
 * @param cfg FFT 配置句柄
 * @param in 输入复数样本数组
 * @param out 输出复数结果数组
 */
static inline void codec2_fft(codec2_fft_cfg cfg, codec2_fft_cpx* in, codec2_fft_cpx* out)
{

#ifdef USE_KISS_FFT
      kiss_fft(cfg, (kiss_fft_cpx*)in, (kiss_fft_cpx*)out);
#else
    memcpy(out,in,cfg->instance->fftLen*2*sizeof(float));
    arm_cfft_f32(cfg->instance,(float*)out,cfg->inverse, 1);
    // TODO: 这样做并不优雅，但为了将改动控制在最小范围内，目前必须如此
    // 不过，既然主要目标是减少内存占用，
    // 我们应当改用原地（in place）接口
    // 在 PC 一类平台上，使用"原地"方式 kiss_fft 调用带来的开销
    // 与 STM32 平台上内存占用方面的收益相比可以忽略不计
    if (cfg->inverse)
    {
        arm_scale_f32((float*)out,cfg->instance->fftLen,(float*)out,cfg->instance->fftLen*2);
    }
#endif
}

/**
 * @brief 原地执行复数 FFT/IFFT，结果直接写回输入缓冲区
 * @param cfg FFT 配置句柄
 * @param inout 输入/输出复数样本缓冲区（原地变换）
 */
void codec2_fft_inplace(codec2_fft_cfg cfg, codec2_fft_cpx* inout);


#endif
