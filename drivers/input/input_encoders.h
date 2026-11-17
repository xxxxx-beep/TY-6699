/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file input_encoders.h  (自动生成:ui_driver 拆分后的 drivers/input/input_encoders.c 对外接口) */
#ifndef MODULE_INPUT_ENCODERS_H
#define MODULE_INPUT_ENCODERS_H
#include <stdbool.h>
#include <stdint.h>

bool UiDriver_CheckFrequencyEncoder();
void UiDriver_E4StepFilterPath(int8_t direction);
void UiDriver_E4HandleShortPress(void);
void UiDriver_E4HandleLongPress(void);
void UiDriver_CheckSingleEncoder(void);
void UiDriver_CheckEncoderOne();
void UiDriver_CheckEncoderTwo();
void UiDriver_CheckEncoderThree();
void UiDriver_ChangeEncoderOneMode();
void UiDriver_ChangeEncoderTwoMode();
void UiDriver_ChangeEncoderThreeMode();
void UiDriver_E4MenuBack(void);

#endif /* MODULE_INPUT_ENCODERS_H */
