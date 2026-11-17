/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file ui_frontend.c
 * @brief 界面门面实现:只做转发,不改逻辑。
 */
#include "ui_frontend.h"

#include "ui_driver.h"
#include "ui_startup.h"
#include "lvgl_port/ui_boot.h"

void UiFrontend_StartupBegin(void)
{
    UiDriver_StartUpScreenInit();
}

void UiFrontend_StartupEnd(void)
{
    UiDriver_StartUpScreenFinish();
}

void UiFrontend_Init(void)
{
    UiDriver_Init();
}

void UiFrontend_LogConfig(void)
{
    UiBoot_LogConfig();
}

void UiFrontend_LogCodec(void)
{
    UiBoot_LogCodec();
}

void UiFrontend_LogBootloader(const char* version)
{
    UiBoot_LogBootloader(version);
}

void UiFrontend_LogProblem(bool isProblem, const char* text)
{
    UiDriver_StartupScreen_LogIfProblem(isProblem, text);
}
