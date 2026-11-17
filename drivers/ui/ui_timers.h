/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file ui_timers.h  (自动生成:ui_driver 拆分后的 drivers/ui/ui_timers.c 对外接口) */
#ifndef MODULE_UI_TIMERS_H
#define MODULE_UI_TIMERS_H
#include "ui_driver_internal.h"

void UiDriver_LcdBlankingStartTimer();
void UiDriver_LcdBlankingStealthSwitch();
void UiDriver_TimeScheduler();
bool UiDriver_TimerIsExpired(SysClockTimers sct,uint32_t now, uint32_t divider);
void UiDriver_TimerRewind(SysClockTimers sct,uint32_t now, uint32_t divider);
bool UiDriver_TimerExpireAndRewind(SysClockTimers sct,uint32_t now, uint32_t divider);
void UiDriver_BacklightDimHandler();

#endif /* MODULE_UI_TIMERS_H */
