/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file input_isr.c
 * @brief 输入的中断侧节拍。见 input_isr.h。
 *
 * ks(KeypadState)与 DEBOUNCE_TIME_MAX 已迁到 drivers/input/input_state.h,
 * 本文件不再依赖界面头。
 */

#include "input_isr.h"

#include "input_state.h"
#include "uhsdr_keypad.h"

void Input_IsrTick(void)
{
    if (ks.debounce_time < DEBOUNCE_TIME_MAX)
    {
        ks.debounce_time++;     // 键盘消抖定时器
    }

    /*
     * 按键取样放在 ISR(1500 Hz),不放主循环。原因见 UiDriver_Callback_AudioISR
     * 迁移前的注释:主循环可能被整屏刷新占住上百毫秒,单击会整个落在两次扫描之间。
     */
    Keypad_Scan();
}
