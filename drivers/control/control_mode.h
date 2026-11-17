/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file control_mode.h  (drivers/control/control_mode.c 对外接口) */
#ifndef MODULE_CONTROL_MODE_H
#define MODULE_CONTROL_MODE_H

#include <stdbool.h>
#include <stdint.h>

/** 频谱显示模式。 */
typedef enum
{
    SPECTRUM_BLANK = 0,
    SPECTRUM_WATERFALL = 1,
    SPECTRUM_SCOPE = 2,
    SPECTRUM_DUAL = 3
} SpectrumMode_t;

void UiDriver_ToggleDigitalMode();
void UiDriver_FrequencyUpdateLOandDisplay(bool full_update);
/** 控制层 API:CAT 等非界面调用方使用。 */
void Control_SetSplit(bool mode_active);
void UiDriver_SetSplitMode(bool mode_active);
void UiDriver_SetSpectrumMode(SpectrumMode_t mode);
SpectrumMode_t UiDriver_GetSpectrumMode();
void UiDriver_SetDemodMode(uint8_t new_mode);
void UiDriver_ChangeToNextDemodMode(bool select_alternative_mode);
uint32_t UiDriver_GetActiveDSPFunctions();
void UiDriver_UpdateDSPmode(uint8_t new_dsp_mode);

#endif /* MODULE_CONTROL_MODE_H */
