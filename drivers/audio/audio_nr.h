/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **               a powerful firmware for STM32 based SDR transceivers              **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  File name:                                                                     **
 **  Description:                                                                   **
 **  Last Modified:                                                                 **
 **  Licence:		GNU GPLv3                                                      **
 ************************************************************************************/

#ifndef __AUDIO_NR_H
#define __AUDIO_NR_H

#include "uhsdr_board_config.h"

#ifdef USE_ALTERNATE_NR
// 此处包含共享缓冲区结构，因为 FreeDV 与降噪功能互斥
// 它们可以使用同一组缓冲区，在音频中断与用户代码之间交换数据
#include "audio_nr_buffers.h"

#define NR_FFT_SIZE 128

// 对于 mcHF，我们会取消以下四行注释中的 //！
//#if defined(STM32F7) || defined(STM32H7)
#define NR_FFT_L_2 (NR_FFT_SIZE * 2) // 降噪 FFT 大小为 256
//#else
//#define NR_FFT_L_2 (NR_FFT_SIZE) // 降噪 FFT 大小为 128
//#endif



// 由于需要为小 RAM（192 KB）的 mcHF 硬件用户严格分配内存，
// 因此需要另一个结构体
typedef struct NoiseReduction2 // 声明
{
    float32_t                   Hk[NR_FFT_L_2 / 2]; // 增益因子
	float32_t 					X[NR_FFT_L_2 / 2][2]; // 当前及上一次 FFT 频点的幅度
	//float32_t 					X[NR_FFT_L/2]; // magnitudes of the current and the last FFT bins
//	float32_t 					long_tone_gain[NR_FFT_L_2 / 2];
//	float32_t 					long_tone[NR_FFT_L_2 / 2][2];
//	int 						VAD_delay;
//	int 						VAD_duration; //takes the duration of the last vowel
//	uint32_t 					VAD_crash_detector; // this is counted upwards during speech detection, if noise is detected, it is reset to zero
	// 如果超过某个限制，无论 VAD 值如何都会进行噪声估计
	// 这有助于将噪声估计从极低位置恢复——“VAD 崩溃”
//	uint8_t						VAD_type; // 0 = Sohn et al. VAD, 1 = Esch & Vary 2009 VAD
	bool 						notch_change; // 表示必须更改陷波滤波器
//	uint32_t					long_tone_counter[NR_FFT_L_2 / 2]; // holds the notch index for every bin, the higher, the more notchworthy is a bin
	uint8_t					notch1_bin; // 陷波滤波器 1 工作的频率频点
	uint8_t					max_bin; // 持续音调检测期间最强频点的编号
	float32_t					long_tone_max; // 最强持续音调的功率值，用于最大值搜索
    bool notch1_active; // 陷波滤波器 1 是否启用？
    bool notch2_active; // 陷波滤波器 2 是否启用？
    bool notch3_active; // 陷波滤波器 3 是否启用？
    bool notch4_active; // 陷波滤波器 4 是否启用？
	//float32_t					tax; // for NR devel2: noise output smoothing time constant = -tinc/ln(0.8)
	//int16_t						tax_int;
	//float32_t					tap; // for NR devel2: speech prob smoothing time constant = -tinc/ln(0.9) tinc = frame time (5.33ms)
	//int16_t						tap_int;
	int16_t					asnr; // 用于 NR devel2：有源 SNR，单位 dB
	float32_t					ax;
	float32_t					ap;
	float32_t					xih1;
	float32_t					xih1r;
	float32_t					pfac;
	int16_t						snr_prio_min_int;
	float32_t					snr_prio_min;
	int16_t					NN;// 用于音乐噪声抑制
	int16_t					width;// 用于音乐噪声抑制
	float32_t 					pre_power;// 用于音乐噪声抑制
	float32_t					post_power;// 用于音乐噪声抑制
	float32_t					power_ratio; // 用于音乐噪声抑制
	float32_t					power_threshold;
	int16_t					power_threshold_int;
} NoiseReduction2;

extern NoiseReduction2  NR2; // 声明，定义位于 audio_nr.c

typedef struct
{
    bool enable; // 启用频谱降噪
    uint8_t first_time; // 设置为 1 以初始化降噪变量

    float32_t alpha; // 频谱降噪的平滑常数
    float32_t beta; // 频谱降噪的平滑常数

    //  bool gain_smooth_enable; // enable gain smoothing
    //  float32_t gain_smooth_alpha; // smoothing constant for gain smoothing in the spectral noise reduction
    //  bool long_tone_enable; // enable elimination of long tones in the spectral NR algorithm
    //  float32_t long_tone_alpha; // time constant for long tone detection
    //  int16_t long_tone_thresh; // threshold for long tone detection
    //  bool long_tone_reset; // used to reset gains of the long tone detection to 1.0
    //  int16_t vad_delay; // how many frames to delay the noise estimate after VAD has detected NOISE
    //  int16_t mode;
    //  float32_t vad_thresh; // threshold for voice activity detector in spectral noise reduction

    bool fft_256_enable; // 调试：启用 FFT256 而不是 FFT128 进行频谱降噪

    uint16_t NR_FFT_L; // 最终 FFT 长度：128 或 256
    uint8_t NR_FFT_LOOP_NO;
    bool NR_decimation_enable; // 设置为 true 时，在频谱降噪前增加一级抽取，使采样率达到 6 ksps
    bool NR_decimation_active; // 设置为 true 时，当前缓冲区内容已进行“双重抽取”至 6 kHz，由缓冲区生产者设置

} audio_nr_params_t;

extern audio_nr_params_t nr_params;


/** 初始化备用降噪引擎。
 * @return 无
 */
void NR_Init(void);
/** 准备降噪处理。
 * @return 无
 */
void AudioNr_Prepare(void);
/** 处理下一个降噪数据块。
 * @return 无
 */
void AudioNr_HandleNoiseReduction(void);
/** 启用或禁用自动陷波滤波器频点。
 * @param notch1_bin 陷波滤波器 1 使用的频点
 * @param notch1_active 是否启用陷波滤波器 1
 * @return 无
 */
void AudioNr_ActivateAutoNotch(uint8_t notch1_bin, bool notch1_active);

/** 查看下一个输入缓冲区。 */
int NR_in_buffer_peek(NR_Buffer** c_ptr);
/** 移除下一个输入缓冲区。 */
int NR_in_buffer_remove(NR_Buffer** c_ptr);
/** 添加输入缓冲区，缓冲区已满时返回零。 */
int NR_in_buffer_add(NR_Buffer* c);
/** 重置输入缓冲区队列。 */
void NR_in_buffer_reset(void);
/** 返回是否有输入数据可用。 */
int8_t NR_in_has_data(void);
/** 返回可用的输入缓冲区容量。 */
int32_t NR_in_has_room(void);

/** 查看下一个输出缓冲区。 */
int NR_out_buffer_peek(NR_Buffer** c_ptr);
/** 移除下一个输出缓冲区。 */
int NR_out_buffer_remove(NR_Buffer** c_ptr);
/** 添加输出缓冲区，缓冲区已满时返回零。 */
int NR_out_buffer_add(NR_Buffer* c);
/** 重置输出缓冲区队列。 */
void NR_out_buffer_reset(void);
/** 返回是否有输出数据可用。 */
int8_t NR_out_has_data(void);
/** 返回可用的输出缓冲区容量。 */
int32_t NR_out_has_room(void);
#endif

#endif
