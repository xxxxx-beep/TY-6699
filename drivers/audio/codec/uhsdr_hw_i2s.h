/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               mcHF QRP 收发信机                                 **
**                             K Atanassov - M0NKA 2014                            **
**                                                                                 **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  文件名:                                                                       **
**  描述:                                                                         **
**  最后修改时间:                                                                 **
**  许可证:		GNU GPLv3                                                      **
************************************************************************************/

#ifndef __MCHF_HW_I2S_H
#define __MCHF_HW_I2S_H

#include "uhsdr_board_config.h"

/**
 * @brief 启动编解码器的 DMA 传输
 * @return 无
 */
void UhsdrHwI2s_Codec_StartDMA(void);

/**
 * @brief 停止编解码器的 DMA 传输
 * @return 无
 */
void UhsdrHwI2s_Codec_StopDMA(void);

/**
 * @brief 清空编解码器的发送 DMA 缓冲区
 * @return 无
 */
void UhsdrHwI2s_Codec_ClearTxDmaBuffer(void);

#endif