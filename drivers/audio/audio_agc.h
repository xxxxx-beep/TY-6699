/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                **
 **                                        UHSDR                                   **
 **        一款适用于基于 STM32 的 SDR 收发信机的强大固件                          **
 **                                                                                **
 **--------------------------------------------------------------------------------**
 **                                                                                **
 **  Description:   基于 WDSP 库的自动增益控制代码                                **
 **  Licence:		GNU GPLv3                                                      **
 ************************************************************************************/

/* 定义以防止递归包含 -------------------------------------*/
#ifndef __AUDIO_AGC_H
#define __AUDIO_AGC_H

#include "uhsdr_board_config.h"
#include "uhsdr_types.h"

// 这些是控制参数
// 用于 AGC 的外部运行时
// 配置
typedef struct
{
    uint8_t mode;
    uint8_t slope;
    uint8_t hang_enable;
    int     thresh;
    int     hang_thresh;
    int hang_time;
    uint8_t action;
    uint8_t switch_mode;
    uint8_t hang_action;
    int tau_decay[6];
    int tau_hang_decay;
} agc_wdsp_params_t;


extern agc_wdsp_params_t agc_wdsp_conf;

/**
 * @brief 运行 WDSP 自动增益控制处理
 * @param blockSize 本次处理的采样点数
 * @param agcbuffer 指向待处理的音频采样缓冲区的指针
 * @param use_stereo 是否对立体声(双声道)进行处理
 */
void AudioAgc_RunAgcWdsp(int16_t blockSize, float32_t (*agcbuffer)[AUDIO_BLOCK_SIZE], const bool use_stereo );
/**
 * @brief 设置 WDSP 自动增益控制的相关参数
 * @param sample_rate 采样率(Hz)
 * @param remove_dc 是否去除直流分量
 */
void AudioAgc_SetupAgcWdsp(float32_t sample_rate, bool remove_dc);
/**
 * @brief 初始化 WDSP 自动增益控制
 */
void AudioAgc_AgcWdsp_Init(void);


#endif
