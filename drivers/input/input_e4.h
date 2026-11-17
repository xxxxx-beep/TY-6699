/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file input_e4.h  (自动生成:ui_driver 拆分后的 drivers/input/input_e4.c 对外接口) */
#ifndef MODULE_INPUT_E4_H
#define MODULE_INPUT_E4_H
#include <stdbool.h>
#include <stdint.h>

bool UiDriver_E4IsVisible(void);
uint8_t UiDriver_E4CursorGet(void);
bool UiDriver_E4IsBwMode(void);
bool UiDriver_E4IsZoomMode(void);
uint16_t UiDriver_SpectrumSpanPm(void);
bool UiDriver_IsWatchScreen(void);
bool UiDriver_E4IsAdjusting(void);
uint16_t UiDriver_E4HoldProgressPm(void);
uint8_t UiDriver_E4EncoderMode(void);
int8_t UiDriver_E4Direction(int32_t pot_diff);
uint8_t UiDriver_E4NextApplicable(uint8_t current, int8_t direction, uint8_t count, bool (*applicable)(uint8_t));
bool UiDriver_E4ItemApplicable(uint8_t index);
uint32_t UiDriver_E4UsableMask(void);
void UiDriver_E4EnsureSelection(void);
float UiDriver_E4PeakMaxFrequency(void);

#endif /* MODULE_INPUT_E4_H */
