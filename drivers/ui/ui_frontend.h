/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file ui_frontend.h
 * @brief 界面层对应用层的唯一门面。
 *
 * uhsdr_main.c 只认识这里的函数,不再直接调用 UiDriver_ 与 UiBoot_ 的内部接口。
 * 门面内部再转发现有的界面实现,因此行为不变。
 */
#ifndef UI_FRONTEND_H
#define UI_FRONTEND_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** 建立 LVGL 启动画面并完成 LCD 初始化(替换原 UiDriver_StartUpScreenInit)。 */
void UiFrontend_StartupBegin(void);

/** 启动画面收尾并停留(替换原 UiDriver_StartUpScreenFinish)。 */
void UiFrontend_StartupEnd(void);

/** 界面驱动初始化(替换原 UiDriver_Init)。 */
void UiFrontend_Init(void);

/** 启动自检日志:配置、编解码器、bootloader 版本。 */
void UiFrontend_LogConfig(void);
void UiFrontend_LogCodec(void);
void UiFrontend_LogBootloader(const char* version);

/** 启动自检日志:失败项。 */
void UiFrontend_LogProblem(bool isProblem, const char* text);

#ifdef __cplusplus
}
#endif

#endif /* UI_FRONTEND_H */
