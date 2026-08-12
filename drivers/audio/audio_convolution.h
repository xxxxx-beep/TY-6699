/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                **
 **                                        UHSDR                                   **
 **        一款适用于基于 STM32 的 SDR 收发信机的强大固件                          **
 **                                                                                **
 **--------------------------------------------------------------------------------**
 **                                                                                **
 **  Description:   用于快速卷积滤波的代码                                          **
 **  Licence:		GNU GPLv3                                                      **
 ************************************************************************************/

/* 定义以防止递归包含 -------------------------------------*/
#ifndef __AUDIO_CONVOLUTION_H
#define __AUDIO_CONVOLUTION_H

#include "arm_math.h"
//#include "softdds.h"
#include "uhsdr_hw_i2s.h"
#include "uhsdr_board.h"
#include "codec.h"
#include "audio_driver.h"
#include "radio_management.h"
#include "usbd_audio_if.h"


#define SAMPLE_BUFFER_SIZE 				256
#define SAMPLE_BUFFER_NUM 				4
#define SAMPLE_BUFFER_FIFO_SIZE 		(SAMPLE_BUFFER_NUM + 1)

extern arm_fir_decimate_instance_f32   DECIMATE_RX_I;
extern arm_fir_decimate_instance_f32   DECIMATE_RX_Q;
//extern AudioDriverBuffer adb;

#ifdef USE_CONVOLUTION
#define FFT_CONVOLUTION_SIZE 256
#define CONVOLUTION_MAX_NO_OF_BLOCKS 8
#define CONVOLUTION_MAX_NO_OF_COEFFS 2048
#endif

#ifdef USE_CONVOLUTION

typedef struct
{
    // 用于卷积滤波
    float32_t				i_buffer_convolution[FFT_CONVOLUTION_SIZE / 2];
    float32_t				q_buffer_convolution[FFT_CONVOLUTION_SIZE / 2];

    float32_t				fmask[CONVOLUTION_MAX_NO_OF_BLOCKS][FFT_CONVOLUTION_SIZE * 2];
    float32_t				fftin[FFT_CONVOLUTION_SIZE * 2];
    float32_t				fftout[CONVOLUTION_MAX_NO_OF_BLOCKS][FFT_CONVOLUTION_SIZE * 2];
    float32_t				ifftout[FFT_CONVOLUTION_SIZE * 2];
    float32_t				accum[FFT_CONVOLUTION_SIZE * 2];
    float32_t               a_buffer[2][FFT_CONVOLUTION_SIZE / 2]; // 用于卷积,我们需要一个 128 个采样点的输出缓冲区
} ConvolutionBuffers;


typedef struct
{
    // 用于卷积滤波
    int						nc; // 系数个数
    int 					size; // 输入采样点个数
    int						nfor; // 卷积中的分块个数
    int						buffidx; // 缓冲区指针
    int						DF; // 抽取因子
    float32_t				impulse[CONVOLUTION_MAX_NO_OF_COEFFS * 2]; // 冲激响应具有实部和虚部分量
    float32_t				maskgen[FFT_CONVOLUTION_SIZE * 2];
} ConvolutionBuffersShared;

extern ConvolutionBuffersShared cbs;

/**
 * @brief 计算卷积滤波器的系数
 * @param N 滤波器的抽头数
 * @param f_low 通带低截止频率(Hz)
 * @param f_high 通带高截止频率(Hz)
 * @param samplerate 采样率(Hz)
 * @param wintype 窗函数类型
 * @param rtype 滤波器响应类型(如低通、高通、带通)
 * @param scale 增益缩放系数
 */
void AudioDriver_CalcConvolutionFilterCoeffs (int N, float32_t f_low, float32_t f_high, float32_t samplerate, int wintype, int rtype, float32_t scale);
/**
 * @brief 基于快速卷积法的接收音频处理器
 * @param src 指向输入 I/Q 采样缓冲区的指针
 * @param dst 指向输出 I/Q 采样缓冲区的指针
 * @param blockSize 本次处理的采样块大小
 */
void AudioDriver_RxProcessorConvolution(AudioSample_t * const src, AudioSample_t * const dst, const uint16_t blockSize);
/**
 * @brief 卷积处理句柄,执行一次 FFT 卷积滤波运算
 */
void convolution_handle(void);

#endif

#endif
