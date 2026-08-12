/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **        一款适用于基于 STM32 的 SDR 收发信机的强大固件                           **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  文件名:                                                                        **
 **  描述:   发射音频处理(压缩、削波、ALC、调制)                                    **
 **  最后修改:                                                                      **
 **  Licence:		GNU GPLv3                                                      **
 ************************************************************************************/

#ifndef __TX_PROCESSOR_H
#define __TX_PROCESSOR_H

#include "uhsdr_board_config.h"
#include "uhsdr_types.h"
#include "audio_driver.h" // 用于类型定义

/**
 * @brief 初始化发射处理器
 */
void TxProcessor_Init(void);
/**
 * @brief 按调制模式设置发射处理器的参数
 * @param dmod_mode 调制模式(如 SSB、AM、FM)
 */
void TxProcessor_Set(uint8_t dmod_mode);
/**
 * @brief 发射前的准备工作
 */
void TxProcessor_PrepareRun(void);
/**
 * @brief 发射处理器主运行函数,完成语音压缩、滤波与调制
 * @param srcCodec 指向输入音频采样缓冲区的指针
 * @param dst 指向输出 I/Q 采样缓冲区的指针
 * @param audioDst 指向输出音频采样缓冲区的指针(用于监听)
 * @param blockSize 本次处理的采样块大小
 * @param external_mute 外部静音标志
 */
void TxProcessor_Run(AudioSample_t * const srcCodec, IqSample_t * const dst, AudioSample_t * const audioDst, uint16_t blockSize, bool external_mute);
#endif
