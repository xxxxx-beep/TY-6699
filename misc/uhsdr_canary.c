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
#include <malloc.h>
#include <string.h>
#include <assert.h>
#include "uhsdr_canary.h"

static const uint8_t canary_word[] = { 'D', 'O', ' ', 'G', 'N', 'U', ' ', 'G', 'P', 'L', 'v', '3' };
uint8_t* canary_word_ptr;

/**
 * @brief 创建金丝雀(canary)字
 * 必须在所有动态内存分配完成之后调用
 */
void Canary_Create( void )
{
    canary_word_ptr = (uint8_t*)malloc( sizeof( canary_word ));
    assert( canary_word_ptr );
    memcpy ( canary_word_ptr, canary_word, sizeof(canary_word) );
}

/**
 * @brief 检查金丝雀字是否未被破坏(即没有发生额外的内存分配,并且/或者没有代码越界写内存)
 *
 * 必须在所有动态内存分配完成之后,且 Canary_Create 已被调用之后调用
 *
 * @return 如果先前写入的金丝雀字仍在其原位置找到,则返回 true
 */
bool Canary_IsIntact( void )
{
    return memcmp ( canary_word_ptr, canary_word, sizeof(canary_word) ) == 0;
}

/**
 * @brief 获取金丝雀字所在内存地址
 * @return 指向金丝雀字的指针
 */
uint8_t* Canary_GetAddr( void )
{
    return canary_word_ptr;
}
