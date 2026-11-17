/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file audio_isr_hooks.c
 * @brief 音频 ISR 钩子表实现。见 audio_isr_hooks.h。
 */

#include "audio_isr_hooks.h"

#include <stddef.h>

static AudioIsrHook_t hooks[AUDIO_ISR_HOOK_MAX];
static unsigned int   hook_count;

bool AudioIsrHooks_Register(AudioIsrHook_t hook)
{
    if (hook == NULL || hook_count >= AUDIO_ISR_HOOK_MAX)
    {
        return false;
    }

    hooks[hook_count++] = hook;
    return true;
}

void AudioIsrHooks_Run(void)
{
    for (unsigned int i = 0; i < hook_count; i++)
    {
        hooks[i]();
    }
}
