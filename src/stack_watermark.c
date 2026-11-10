/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file stack_watermark.c
 * @brief 栈高水位测量。见 stack_watermark.h。
 *
 * 做法:上电时把 `.bss` 结束(_end)到当前 SP 之间的空闲 RAM 全填成 0xA5A5A5A5,
 * 之后每隔一秒从低往高扫,找到第一个不再是特征值的位置 —— 那就是栈曾经触及的
 * 最低地址,`_estack - 该地址` 就是实测的最大栈深度。
 *
 * 两个前提:
 *  1. 从 _end 往上留 8 KB 不填。newlib 的堆从 _end 往上长(USBD_malloc 就是
 *     malloc),USB 那些 class 结构体住在那里,填了会把它们冲掉。8 KB 远大于
 *     实际堆用量,真碰到它会先在读数上暴露出来(那时的"栈深"是假的)。
 *  2. 填充止于当前 SP - 64 字节,避免把调用自己的栈帧踩掉。
 *
 * 读数含义:它覆盖音频中断、LVGL 渲染、USB 等所有嵌套过的最深一次,因为特征值
 * 只能被真正写过的内存抹掉,而不是靠采样碰运气。
 */

#include "stack_watermark.h"

#ifndef BOOTLOADER_BUILD

#include <stddef.h>

/* 链接脚本里的符号:已用 RAM 的末端与栈顶。
   声明成不定长数组,编译器才不会把它们当成单个 4 字节对象去推断边界
   (那样会把下面的填充循环报成越界写)。 */
extern uint8_t _end[];
extern uint8_t _estack[];

#define SW_PATTERN      0xA5A5A5A5u
#define SW_HEAP_RESERVE (8u * 1024u)    /* 留给 newlib 堆,不填 */
#define SW_LEAD_MARGIN  64u             /* 当前 SP 以下留出的安全距离 */

volatile uint32_t StackWatermark_PeakUsed;
volatile uint32_t StackWatermark_FreeMin;

/** 填充区的起点(填过特征值的第一个字)。 */
static uint32_t* sw_fill_lo;

static uint32_t sw_current_sp(void)
{
    uint32_t sp;

    __asm volatile ("mov %0, sp" : "=r" (sp));

    return sp;
}

void StackWatermark_Init(void)
{
    uint32_t* lo = (uint32_t*)_end;

    StackWatermark_PeakUsed = 0;
    StackWatermark_FreeMin  = 0;
    sw_fill_lo = NULL;

    if ((uint8_t*)lo + SW_HEAP_RESERVE >= (uint8_t*)_estack)
    {
        return;     /* 空闲区小到没法测,直接放弃 */
    }

    lo = (uint32_t*)((uint8_t*)lo + SW_HEAP_RESERVE);

    const uint32_t sp = sw_current_sp();

    if (sp <= (uint32_t)lo + SW_LEAD_MARGIN)
    {
        return;
    }

    uint32_t* hi = (uint32_t*)((sp - SW_LEAD_MARGIN) & ~3u);

    for (uint32_t* p = lo; p < hi; p++)
    {
        *p = SW_PATTERN;
    }

    sw_fill_lo = lo;
}

void StackWatermark_Scan(void)
{
    if (sw_fill_lo == NULL)
    {
        return;
    }

    const uint32_t* p   = sw_fill_lo;
    const uint32_t* top = (const uint32_t*)_estack;

    while (p < top && *p == SW_PATTERN)
    {
        p++;
    }

    StackWatermark_PeakUsed = (uint32_t)((const uint8_t*)top - (const uint8_t*)p);
    StackWatermark_FreeMin  = (uint32_t)((const uint8_t*)p - (const uint8_t*)sw_fill_lo);
}

#else /* BOOTLOADER_BUILD */

volatile uint32_t StackWatermark_PeakUsed;
volatile uint32_t StackWatermark_FreeMin;

void StackWatermark_Init(void)
{
}

void StackWatermark_Scan(void)
{
}

#endif /* BOOTLOADER_BUILD */
