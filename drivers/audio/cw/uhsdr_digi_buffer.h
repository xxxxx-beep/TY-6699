/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                **
 **                                        UHSDR                                   **
 **               基于 STM32 的强大 SDR 收发器固件                         **
 **                                                                                **
 **--------------------------------------------------------------------------------**
 **                                                                                **
 **  描述：       请提供描述                                                   **
 **  许可证：     GNU GPLv3                                                      **
 ************************************************************************************/

#ifndef __UHSDR_DIGI_BUFFER_H
#define __UHSDR_DIGI_BUFFER_H

#include "uhsdr_types.h"

typedef enum
{
    RTTY       = 1,
    BPSK       = 2,
    CW         = 4,
    UI         = 8,
    KeyBoard   = 16, // <- 键盘只能作为源使用
} digi_buff_consumer_t;

#ifdef __cplusplus
extern "C" {
#endif

/** 返回发送缓冲区是否包含数据。 */
uint8_t DigiModes_TxBufferHasData(void);
/** 返回指定使用者是否有可用数据。 */
uint8_t DigiModes_TxBufferHasDataFor(digi_buff_consumer_t consumer);

/** 选择活动缓冲区使用者，并返回之前的使用者。 */
digi_buff_consumer_t DigiModes_Set_BufferConsumer( digi_buff_consumer_t consumer );
/** 恢复之前的活动缓冲区使用者。 */
void DigiModes_Restore_BufferConsumer(void);

/** 为活动使用者移除一个字节，并返回操作是否成功。 */
bool DigiModes_TxBufferRemove( uint8_t* c_ptr, digi_buff_consumer_t consumer );

/** 向发送缓冲区添加一个字节。 */
int32_t DigiModes_TxBufferPutChar( uint8_t c, digi_buff_consumer_t source );
/** 向发送缓冲区添加三个字符的符号标记。 */
void DigiModes_TxBufferPutSign( const char* s, digi_buff_consumer_t source );

/** 丢弃发送缓冲区中所有待处理的数据。 */
void DigiModes_TxBufferReset( );

#if defined(_UNIT_TEST_)
    uint32_t DigiModes_TxBufferGetCurrentConsumer( void );
    uint32_t DigiModes_TxBufferGetPrevConsumer( void );
#endif

#ifdef __cplusplus
}
#endif
#endif // __UHSDR_DIGI_BUFFER_H
