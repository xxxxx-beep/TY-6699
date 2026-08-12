/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                **
 **                                        UHSDR                                   **
 **               基于 STM32 的强大 SDR 固件                                  **
 **                                                                                **
 **--------------------------------------------------------------------------------**
 **                                                                                **
 **  描述：请提供一个
 **  许可证：GNU GPLv3                                                      **
 ************************************************************************************/
#include <assert.h>
#include "ui_driver.h" // 用于推送到 UI 缓冲区
#include "uhsdr_digi_buffer.h"

#define DIGIMODES_TX_BUFFER_SIZE 128

static __IO uint8_t digimodes_tx_buffer[DIGIMODES_TX_BUFFER_SIZE];
static __IO int32_t digimodes_tx_buffer_head = 0;
static __IO int32_t digimodes_tx_tail = 0;
static __IO uint32_t active_consumer = 0;

// 为 DigiModes_Restore_BufferConsumer() 保存之前的消费者。
static __IO uint32_t prev_consumer = CW;

/**
 * @brief 恢复之前选择的缓冲区消费者。
 */
void DigiModes_Restore_BufferConsumer()
{
    active_consumer = prev_consumer;
}

/**
 * @brief 选择活动消费者，同时保存之前的选择。
 * @param consumer 要选择的消费者。
 * @return 切换前的消费者。
 */
digi_buff_consumer_t DigiModes_Set_BufferConsumer( digi_buff_consumer_t consumer )
{
    assert((consumer & RTTY) || (consumer & BPSK) || (consumer & CW) || (consumer & UI));
    if ( active_consumer == UI ) // <- UI 具有更高优先级
    {
        prev_consumer = consumer; // 以便我们切换模式
        return prev_consumer;
    }
    prev_consumer = active_consumer;
    active_consumer = consumer;
    return prev_consumer;
}

/**
 * @brief 返回发送缓冲区中可用的字符数。
 * @return 缓冲区中的可用字符数。
 */
uint8_t DigiModes_TxBufferHasData()
{
    int32_t len = digimodes_tx_buffer_head - digimodes_tx_tail;
    return len < 0 ? ( len + DIGIMODES_TX_BUFFER_SIZE ) : len;
}

/**
 * @brief 当请求的消费者处于活动状态时，返回可用字符数。
 * @param consumer 要查询的消费者。
 * @return 消费者活动时的可用字符数，否则为零。
 */
uint8_t DigiModes_TxBufferHasDataFor(digi_buff_consumer_t consumer)
{
    assert((consumer & RTTY) || (consumer & BPSK) || (consumer & CW) || (consumer & UI));

    return (consumer == active_consumer) ? DigiModes_TxBufferHasData() : 0;
}


/**
 * @brief 为活动消费者移除一个字符。
 * @param c_ptr 用于接收字符的指针。
 * @param consumer 请求字符的消费者。
 * @return 成功移除字符时为 true，否则为 false。
 */
bool DigiModes_TxBufferRemove( uint8_t* c_ptr, digi_buff_consumer_t consumer )
{
    assert( c_ptr );
    assert((consumer & RTTY) || (consumer & BPSK) || (consumer & CW) || (consumer & UI));

    bool retval = false;

    if ( consumer == active_consumer && digimodes_tx_buffer_head != digimodes_tx_tail)
    {
        *c_ptr = digimodes_tx_buffer[digimodes_tx_tail];
        digimodes_tx_tail = (digimodes_tx_tail + 1) % DIGIMODES_TX_BUFFER_SIZE;

        // 将移除的字符推送到 UI 缓冲区，以便在屏幕上显示。
        // UI 和 CW 的字符会在其写入 digi_buffer 时打印。
        if ( active_consumer == RTTY || active_consumer == BPSK )
        {
            UiDriver_TextMsgPutChar( *c_ptr );
        }
        retval = true;
    }
    return retval;
}

/**
 * @brief 添加一个字符；缓冲区已满时返回零。
 * @param c 要添加的字符。
 * @param source 字符来源。
 * @return 成功添加时为一，否则为零。
 */
int32_t DigiModes_TxBufferPutChar( uint8_t c, digi_buff_consumer_t source )
{
    assert((source & CW) || (source & KeyBoard) || (source & UI));

    int32_t ret = 0;
    /*
     * 当源和消费者相同时，我们只在屏幕上打印而不写入 digi_buffer，
     * 以防止无限循环
     * （CW 同时作为源和接收器工作）
     */
    if ( active_consumer == source )
    {
        UiDriver_TextMsgPutChar( c );
    }
    else
    {
        int32_t next_head = (digimodes_tx_buffer_head + 1) % DIGIMODES_TX_BUFFER_SIZE;
        if (next_head != digimodes_tx_tail)
        {
            /* 有空间 */
            digimodes_tx_buffer[digimodes_tx_buffer_head] = c;
            digimodes_tx_buffer_head = next_head;
            /*
             * 如果消费者是 UI，我们会在输入文本到缓冲区时
             * 立即在屏幕上打印
             */
            if ( active_consumer == UI )
            {
                UiDriver_TextMsgPutChar( c );
            }
            ret ++;
        }
    }
    return ret;
}

/**
 * @brief 向发送缓冲区添加一个符号标记。
 * @param s 要添加的两字符标记。
 * @param source 标记来源。
 */
void DigiModes_TxBufferPutSign( const char* s, digi_buff_consumer_t source )
{
    assert( s );
    assert((source & CW) || (source & KeyBoard));

    DigiModes_TxBufferPutChar( '<', source );
    DigiModes_TxBufferPutChar( s[0], source );
    DigiModes_TxBufferPutChar( s[1], source );
    DigiModes_TxBufferPutChar( '>', source );
}

/**
 * @brief 丢弃发送缓冲区中所有待处理的数据。
 */
void DigiModes_TxBufferReset()
{
    digimodes_tx_tail = digimodes_tx_buffer_head;
}

#if defined(_UNIT_TEST_)
/**
 * @brief 返回当前缓冲区消费者。
 * @return 当前消费者。
 */
uint32_t DigiModes_TxBufferGetCurrentConsumer( void )
{
    return active_consumer;
}
/**
 * @brief 返回之前的缓冲区消费者。
 * @return 之前的消费者。
 */
uint32_t DigiModes_TxBufferGetPrevConsumer( void )
{
    return prev_consumer;
}
#endif
