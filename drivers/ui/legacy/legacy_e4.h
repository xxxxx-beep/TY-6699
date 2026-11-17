/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file legacy_e4.h  (自动生成:ui_driver 拆分后的 drivers/ui/legacy/legacy_e4.c 对外接口) */
#ifndef MODULE_LEGACY_E4_H
#define MODULE_LEGACY_E4_H
#include "ui_driver_internal.h"

void UiDriver_InvalidateDisplayCaches(void);
void UiDriver_E4MarkStatusDirtyIfOverlapped(uint16_t x, uint16_t w);
void UiDriver_E4FormatValue(uint8_t index, char* out, size_t out_len);
void UiDriver_E4RenderPanel(void);
void UiDriver_E4RenderStatus(void);

#endif /* MODULE_LEGACY_E4_H */
