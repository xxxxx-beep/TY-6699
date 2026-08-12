#ifndef KISS_FTR_H
#define KISS_FTR_H

#include "kiss_fft.h"
#ifdef __cplusplus
extern "C" {
#endif

    
/* 

 实数优化版本与对实数序列做复数 FFT 相比，可节省约 45% 的 CPU 时间。
 
 
 
 */

typedef struct kiss_fftr_state *kiss_fftr_cfg;


/**
 *  @brief 分配并初始化实数 FFT（或 IFFT）的配置/状态。
 *
 *  @param nfft        FFT 长度，必须为偶数
 *  @param inverse_fft 非零表示 IFFT（逆变换），0 表示 FFT（正向变换）
 *  @param mem         用户提供的缓冲区指针，可为 NULL
 *  @param lenmem      指向缓冲区大小的指针，可为 NULL
 *  @return 成功时返回配置句柄 kiss_fftr_cfg，失败时返回 NULL
 */
kiss_fftr_cfg kiss_fftr_alloc(int nfft,int inverse_fft,void * mem, size_t * lenmem);
/*
 nfft 必须为偶数

 如果不关心内存分配方式，请使用 mem = lenmem = NULL 
*/


/**
 *  @brief 对实数时域信号执行正向实数 FFT。
 *
 *  @param st        kiss_fftr_alloc 返回的配置句柄（必须为正向 FFT 配置）
 *  @param timedata  输入实数时域缓冲区，包含 nfft 个标量采样
 *  @param freqdata  输出复数频域缓冲区，包含 nfft/2+1 个复数采样
 *  @return void
 */
void kiss_fftr(kiss_fftr_cfg cfg,const kiss_fft_scalar *timedata,kiss_fft_cpx *freqdata);
/*
 输入 timedata 包含 nfft 个标量点，
 输出 freqdata 包含 nfft/2+1 个复数点。
*/

/**
 *  @brief 执行实数 FFT 的逆变换（频域到时域）。
 *
 *  @param st        kiss_fftr_alloc 返回的配置句柄（必须为逆变换配置）
 *  @param freqdata  输入复数频域缓冲区，包含 nfft/2+1 个复数采样
 *  @param timedata  输出实数时域缓冲区，包含 nfft 个标量采样
 *  @return void
 */
void kiss_fftri(kiss_fftr_cfg cfg,const kiss_fft_cpx *freqdata,kiss_fft_scalar *timedata);
/*
 输入 freqdata 包含 nfft/2+1 个复数点，
 输出 timedata 包含 nfft 个标量点。
*/

#define kiss_fftr_free free

#ifdef __cplusplus
}
#endif
#endif
