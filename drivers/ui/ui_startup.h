/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file ui_startup.h  (自动生成:ui_driver 拆分后的 drivers/ui/ui_startup.c 对外接口) */
#ifndef MODULE_UI_STARTUP_H
#define MODULE_UI_STARTUP_H
#include "ui_driver_internal.h"

bool UiDriver_SaveConfiguration();
void UiDriver_PowerDownCleanup(bool saveConfiguration);
bool UiDriver_LoadSavedConfigurationAtStartup();
void UiDriver_StartupScreen_LogIfProblem(bool isProblem, const char* txt);
void UiDriver_StartUpScreenInit();
void UiDriver_StartUpScreenFinish();

#endif /* MODULE_UI_STARTUP_H */
