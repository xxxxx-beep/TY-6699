/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file legacy_encoders.h  (自动生成:ui_driver 拆分后的 drivers/ui/legacy/legacy_encoders.c 对外接口) */
#ifndef MODULE_LEGACY_ENCODERS_H
#define MODULE_LEGACY_ENCODERS_H
#include "ui_driver_internal.h"

void UiDriver_DrawFButtonLabel(uint8_t button_num, const char* label, uint32_t label_color);
void UiDriver_EncoderDisplay(const uint8_t row, const uint8_t column, const char *label, bool encoder_active, const char temp[5], uint32_t color);
void UiDriver_EncoderDisplaySimple(const uint8_t column, const uint8_t row, const char *label, bool encoder_active, ulong value);
void UiDriver_DisplayEncoderOneMode();
void UiDriver_DisplayEncoderTwoMode();
void UiDriver_DisplayEncoderThreeMode();
void UiDriver_DisplayAfGain(bool encoder_active);
void UiDriver_DisplaySidetoneGain(bool encoder_active);
void UiDriver_DisplayCmpLevel(bool encoder_active);
void UiDriver_DisplayDSPMode(bool encoder_active);
void UiDriver_DisplayKeyerSpeed(bool encoder_active);
void UiDriver_DisplayRttySpeed(bool encoder_active);
void UiDriver_DisplayPskSpeed(bool encoder_active);
void UiDriver_DisplayRttyShift(bool encoder_active);
void UiDriver_DisplayLineInModeAndGain(bool encoder_active);
void UiDriver_DisplayRfGain(bool encoder_active);
uint32_t UiDriver_GetNBColor();
void UiDriver_DisplayNoiseBlanker(bool encoder_active);
void UiDriver_DisplayTone(bool encoder_active);
void UiDriver_DisplayRit(bool encoder_active);

#endif /* MODULE_LEGACY_ENCODERS_H */
