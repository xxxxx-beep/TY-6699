/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               mcHF QRP Transceiver                              **
**                             K Atanassov - M0NKA 2014                            **
**                                                                                 **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  File name:                                                                     **
**  Description:                                                                   **
**  Last Modified:                                                                 **
**  Licence:		GNU GPLv3                                                      **
************************************************************************************/
#ifndef __CW_GEN_H
#define __CW_GEN_H

#include "arm_math.h"

/**
 * @brief 初始化 CW 发生器状态。
 */
void    CwGen_Init(void);

/**
 * @brief 准备 CW 发生器进行发射。
 */
void    CwGen_PrepareTx(void);

/**
 * @brief 应用已配置的 CW 速度。
 */
void    CwGen_SetSpeed(void);

/**
 * @brief 将 CW 音频样本生成到同相和正交缓冲区。
 *
 * @param i_buffer 同相音频样本缓冲区。
 * @param q_buffer 正交音频样本缓冲区。
 * @param size 要生成的样本数量。
 * @return 处理成功返回 true，否则返回 false。
 */
bool    CwGen_Process( float32_t *i_buffer, float32_t *q_buffer, uint32_t size );

/**
 * @brief 处理 Ultimatic 模式下的 dah 中断。
 */
void    CwGen_DahIRQ(void);

/**
 * @brief 处理 Ultimatic 模式下的 dit 中断。
 */
void    CwGen_DitIRQ(void);

/**
 * @brief 返回 CW 字符的内部标识符。
 *
 * @param character 要查询的 CW 字符值。
 * @return CW 字符对应的内部标识符。
 */
uint8_t CwGen_CharacterIdFunc( uint32_t );


#endif
