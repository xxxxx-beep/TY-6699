/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file control_band.h  (drivers/control/control_band.c 对外接口) */
#ifndef MODULE_CONTROL_BAND_H
#define MODULE_CONTROL_BAND_H

#include "radio_management.h"

// 供 UpdateFrequency* 系列函数使用
enum UpdateFrequencyMode_t
{
    UFM_AUTOMATIC = 0,
    UFM_LARGE,
    UFM_SMALL_RX,
    UFM_SMALL_TX,
    UFM_SECONDARY
};

void UiDriver_HandlePowerLevelChange(const BandInfo* band, uint8_t power_level);
void UiDriver_HandleBandButtons(uint16_t button);
void UiDriver_PressHoldStep(uchar is_up);
void UiDriver_InitBandSet();
void UiDriver_InitFrequency();
void UiDriver_DisplayBandForFreq(uint32_t freq);
void UiDriver_UpdateFrequency(bool force_update, enum UpdateFrequencyMode_t mode);
void UiDriver_ChangeTuningStep(uchar is_up);
void UiDriver_SelectBandMemory(uint16_t vfo_sel, uint8_t new_band_index);
void UiDriver_SelectBandPreset(uint16_t vfo_sel, uint8_t new_band_index);

#endif /* MODULE_CONTROL_BAND_H */
