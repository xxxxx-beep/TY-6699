/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file input_isr.h
 * @brief 输入的中断侧节拍:按键去抖计数与 GPIO 取样。不画任何东西。
 *
 * 以音频 ISR 频率(约 1.5 kHz)由 AudioIsrHooks_Run() 调用,
 * 应当在 UiDriver 的界面回调之前注册,保证去抖时序不变。
 */

#ifndef DRIVERS_INPUT_INPUT_ISR_H_
#define DRIVERS_INPUT_INPUT_ISR_H_

#ifdef __cplusplus
extern "C" {
#endif

/** @brief 去抖计数 +1(上限 DEBOUNCE_TIME_MAX),并取样一次按键 GPIO。 */
void Input_IsrTick(void);

#ifdef __cplusplus
}
#endif

#endif /* DRIVERS_INPUT_INPUT_ISR_H_ */
