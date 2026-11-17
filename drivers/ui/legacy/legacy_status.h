/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file legacy_status.h  (自动生成:ui_driver 拆分后的 drivers/ui/legacy/legacy_status.c 对外接口) */
#ifndef MODULE_LEGACY_STATUS_H
#define MODULE_LEGACY_STATUS_H
#include "ui_driver_internal.h"

void UiDriver_DisplayMessageStart();
void UiDriver_DisplayMessageStop();
void UiDriver_DisplayModulationType();
void UiDriver_DisplayPowerLevel();
void UiDriver_DisplayDbm();
void UiDriver_CreateVoltageDisplay();
void UiDriver_DisplayVoltage();
bool UiDriver_HandleVoltage();
void UiDriver_CreateTemperatureDisplay();
void UiDriver_HandleLoTemperature();

#endif /* MODULE_LEGACY_STATUS_H */
