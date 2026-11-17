/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file audio_isr_hooks.h
 * @brief 音频 ISR 钩子表。音频链路不认识谁在使用它,只按注册顺序调用。
 *
 * 为什么需要:audio_driver.c 以前直接调用 UiDriver_Callback_AudioISR(),
 * 音频因此依赖旧界面。现在音频只持有一张固定长度的函数表,
 * 由初始化代码(uhsdr_main.c)决定挂哪些回调。
 *
 * 约束:
 *  - 只在音频 ISR 中调用 AudioIsrHooks_Run(),回调必须短、不阻塞;
 *  - 注册只在初始化阶段完成,ISR 开始前结束;运行期不做增删。
 */

#ifndef DRIVERS_AUDIO_AUDIO_ISR_HOOKS_H_
#define DRIVERS_AUDIO_AUDIO_ISR_HOOKS_H_

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define AUDIO_ISR_HOOK_MAX   4

typedef void (*AudioIsrHook_t)(void);

/** @brief 注册一个回调,按注册顺序执行。表满或参数为空时返回 false。 */
bool AudioIsrHooks_Register(AudioIsrHook_t hook);

/** @brief 依次调用所有已注册回调。由音频 ISR 调用。 */
void AudioIsrHooks_Run(void);

#ifdef __cplusplus
}
#endif

#endif /* DRIVERS_AUDIO_AUDIO_ISR_HOOKS_H_ */
