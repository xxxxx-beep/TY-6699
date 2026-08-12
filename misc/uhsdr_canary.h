/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **               适用于基于 STM32 的 SDR 收发信机的强大固件                      **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  许可:          GNU GPLv3                                                       **
 ************************************************************************************/
#ifndef __UHSDR_CANARY_H
#define __UHSDR_CANARY_H

#include "uhsdr_types.h"

/**
 * @brief 创建金丝雀(canary)字,用于检测堆内存越界写入
 * 必须在所有动态内存分配完成之后调用
 */
void     Canary_Create ( void );
/**
 * @brief 检查金丝雀字是否完好无损
 * @return 金丝雀字未被破坏返回 true,否则返回 false
 */
bool     Canary_IsIntact ( void );
/**
 * @brief 获取金丝雀字所在内存地址
 * @return 指向金丝雀字的指针
 */
uint8_t* Canary_GetAddr ( void );

#endif // __UHSDR_CANARY_H
