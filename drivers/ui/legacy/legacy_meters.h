/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file legacy_meters.h  (自动生成:ui_driver 拆分后的 drivers/ui/legacy/legacy_meters.c 对外接口) */
#ifndef MODULE_LEGACY_METERS_H
#define MODULE_LEGACY_METERS_H
#include "ui_driver_internal.h"

void UiDriver_DeleteMeters();
void UiDriver_DeleteSMeterLabels();
void UiDriver_DrawPowerMeterLabels();
void UiDriver_DrawSMeterLabels();
void UiDriver_CreateMeters();
void UiDriver_UpdateBtmMeter(float val, uchar warn);
void UiDriver_ShowTxErrorMessages();
void RadioManagement_HandleIqGainAndSMeter();
void UiDriver_HandleSMeter();
void UiDriver_TxMeterGet(uint8_t* val, uint8_t* red, uint8_t* power);
void UiDriver_HandleTXMeters();

#endif /* MODULE_LEGACY_METERS_H */
