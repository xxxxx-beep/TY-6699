/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file decode_text.c
 * @brief 解码文字行的环形缓冲(从 drivers/ui/ui_textmsg.c 迁出)。
 */
#include "decode_text.h"

#include "stm32f4xx_hal.h"

/* 多留一个字节给结尾 '\0'。 */
static char decode_text_buffer[DECODE_TEXT_LEN + 1];
static int decode_text_idx = 0;

static inline uint32_t decode_text_lock(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    return primask;
}

static inline void decode_text_unlock(uint32_t primask)
{
    __set_PRIMASK(primask);
}

void DecodeText_Clear(void)
{
    uint32_t primask = decode_text_lock();

    for (int i = 0; i < DECODE_TEXT_LEN; i++)
    {
        decode_text_buffer[i] = ' ';
    }
    decode_text_buffer[DECODE_TEXT_LEN] = '\0';
    decode_text_idx = 0;

    decode_text_unlock(primask);
}

void DecodeText_PutChar(char ch)
{
    uint32_t primask = decode_text_lock();

    if (ch == '\n' || ch == '\r')
    {
        decode_text_idx = 0;
        decode_text_buffer[0] = '\0';
    }
    else if (decode_text_idx < DECODE_TEXT_LEN)
    {
        decode_text_idx++;
        decode_text_buffer[decode_text_idx] = '\0';       // 先补结尾符,防止字符串未终止
        decode_text_buffer[decode_text_idx - 1] = ch;
    }
    else
    {
        for (int i = 0; i < DECODE_TEXT_LEN - 1; i++)
        {
            decode_text_buffer[i] = decode_text_buffer[i + 1];
        }
        decode_text_buffer[DECODE_TEXT_LEN - 1] = ch;
    }

    decode_text_unlock(primask);
}

size_t DecodeText_Get(char *dst, size_t dst_size)
{
    uint32_t primask = decode_text_lock();

    const char *src = (decode_text_idx == 0) ? "" : decode_text_buffer;
    size_t full_len = (decode_text_idx == 0) ? 0U : (size_t)decode_text_idx;
    size_t len = full_len;

    if (dst != NULL && dst_size > 0U)
    {
        if (len > dst_size - 1U)
        {
            len = dst_size - 1U;
        }
        for (size_t i = 0; i < len; i++)
        {
            dst[i] = src[i];
        }
        dst[len] = '\0';
    }
    else if (dst != NULL)
    {
        len = 0U;
    }

    decode_text_unlock(primask);
    return (dst == NULL) ? full_len : len;
}

void DecodeText_PutSign(const char *s)
{
    DecodeText_PutChar('<');
    DecodeText_PutChar(s[0]);
    DecodeText_PutChar(s[1]);
    DecodeText_PutChar('>');
}
