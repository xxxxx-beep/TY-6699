/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file input_state.h
 * @brief 按键去抖状态(核心层,供 ISR 与界面共用)。
 *
 * 原来定义在 drivers/ui/ui_driver.h,导致 input_isr.c 必须包含界面头。
 * 这里只放状态类型和 extern,不包含任何界面声明。
 */
#ifndef INPUT_STATE_H
#define INPUT_STATE_H

#include "uhsdr_types.h"
#include "stm32f4xx.h"

#define DEBOUNCE_TIME_MAX   50000   // 去抖计数器的上限时间,防止溢出

typedef struct KeypadState
{
    // 按键实际被按下的时间
    ulong   debounce_time;

    // 按键的 GPIO 位 ID
    ulong   button_id;

    // 指示单击事件的标志
    bool    button_pressed;

    // 指示释放事件的标志
    bool    button_released;

    // 指示正在处理中的标志
    bool    button_processed;

    // 指示在去抖期间按键持续被按下的标志
    bool    button_just_pressed;

    // 指示去抖检查已完成的标志
    bool    debounce_check_complete;

    // 指示"按住(长按)"状态的标志
    bool    press_hold;

    uchar   dummy;

} KeypadState;

extern __IO KeypadState ks;

#endif /* INPUT_STATE_H */
