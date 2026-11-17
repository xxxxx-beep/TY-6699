/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file legacy_desktop.h  (自动生成:ui_driver 拆分后的 drivers/ui/legacy/legacy_desktop.c 对外接口) */
#ifndef MODULE_LEGACY_DESKTOP_H
#define MODULE_LEGACY_DESKTOP_H
#include "ui_driver_internal.h"

void UiDriver_LeftBoxDisplay(const uint8_t row, const char *label, bool encoder_active, const char* text, uint32_t color, uint32_t clr_val, bool text_is_value);
void UiDriver_DisplayFilter();
void UiDriver_DebugInfo_DisplayEnable(bool enable);
void UiDriver_SpectrumChangeLayoutParameters();
void UiDriver_DisplayFButton_F1MenuExit();
void UiDriver_FButton_F3MemSplit();
void UiDriver_FButton_F4ActiveVFO();
void UiDriver_FButton_F5Tune();
void UiDriver_RefreshEncoderDisplay();
void UiDriver_ModeSpecificDisplayClear(uint8_t dmod_mode, uint8_t digital_mode);
void UiDriver_ModeSpecificDisplayPrepare(uint8_t dmod_mode, uint8_t digital_mode);
void UiDriver_UpdateDemodSpecificDisplayAfterParamChange();
void UiDriver_UpdateDisplayAfterParamChange();
void UiDriver_DisplayDemodMode();
void UiDriver_DisplayFreqStepSize();
void UiDriver_DisplayMemoryLabel();
void UiDriver_DisplayBand(const BandInfo* band);
void UiDriver_CreateMainFreqDisplay();
void UiDriver_CreateFunctionButtons(bool full_repaint);
void UiDriver_CreateDesktop();

#endif /* MODULE_LEGACY_DESKTOP_H */
