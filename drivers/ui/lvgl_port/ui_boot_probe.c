/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file ui_boot_probe.c
 * @brief 开机自检:读硬件状态,写成一行行日志交给 UiBoot_Log()。
 *
 * 从 ui_boot.c 拆出来:ui_boot.c 只管画,不碰 ts / osc,这样宿主机预览
 * (support/ui-preview)可以单独编译它;这里只管取数,不碰 LVGL。
 */

#include "ui_boot.h"

#ifdef UHSDR_LVGL_BOOT

#include <stdio.h>

#include "ui_lcd_hy28.h"
#include "uhsdr_board.h"
#include "drivers/ui/oscillator/osc_interface.h"

void UiBoot_LogRam(void)
{
    char buf[16];

    snprintf(buf, sizeof(buf), "%u KB", (unsigned)ts.ramsize);
    UiBoot_Log("RAM", buf, (ts.ramsize != 0) ? UI_BOOT_ST_OK : UI_BOOT_ST_FAIL);
}

void UiBoot_LogDisplay(void)
{
    char buf[32];
    const uhsdr_display_info_t* info = UiLcdHy28_DisplayInfoGet(ts.display->display_type);

    if (info == NULL)
    {
        UiBoot_Log("Display", "unknown", UI_BOOT_ST_FAIL);
        return;
    }

    if (ts.display->DeviceCode != 0)
    {
        snprintf(buf, sizeof(buf), "%s 0x%04X", info->name, (unsigned)ts.display->DeviceCode);
    }
    else
    {
        snprintf(buf, sizeof(buf), "%s", info->name);
    }

    UiBoot_Log("Display", buf, (ts.display->display_type != DISPLAY_NONE) ? UI_BOOT_ST_OK : UI_BOOT_ST_FAIL);
}

void UiBoot_LogConfig(void)
{
    const char* value;

    switch (ts.configstore_in_use)
    {
    case CONFIGSTORE_IN_USE_I2C:
        value = "I2C EEPROM";
        break;
    case CONFIGSTORE_IN_USE_FLASH:
        value = "internal flash";
        break;
    case CONFIGSTORE_IN_USE_RAMCACHE:
        value = "RAM only";
        break;
    default:
        value = "not usable";
        break;
    }

    UiBoot_Log("Config", value,
               (ts.configstore_in_use != CONFIGSTORE_IN_USE_ERROR) ? UI_BOOT_ST_OK : UI_BOOT_ST_FAIL);
}

void UiBoot_LogCodec(void)
{
    UiBoot_Log("Codec", ts.codec_present ? "WM8731" : "not found",
               ts.codec_present ? UI_BOOT_ST_OK : UI_BOOT_ST_FAIL);
}

void UiBoot_LogBootloader(const char* version)
{
    /* 5.0.1 之前的引导程序缺 DFU 修复,老代码也是按首字符判断的 */
    const bool ok = (version != NULL) && (version[0] >= '5');

    UiBoot_Log("Bootloader", (version != NULL) ? version : "unknown",
               ok ? UI_BOOT_ST_OK : UI_BOOT_ST_FAIL);
}

void UiBoot_LogOsc(void)
{
    const bool present = (osc != NULL) && osc->isPresent();

    UiBoot_Log("Local osc", (present && (osc->name != NULL)) ? osc->name : "not found",
               present ? UI_BOOT_ST_OK : UI_BOOT_ST_FAIL);
}

void UiBoot_LogTcxo(bool present)
{
    UiBoot_Log("TCXO sensor", present ? "MCP9801" : "not found",
               present ? UI_BOOT_ST_OK : UI_BOOT_ST_FAIL);
}

void UiBoot_LogSwr(bool mod_ok)
{
    UiBoot_Log("SWR bridge", mod_ok ? "mod done" : "mod missing",
               mod_ok ? UI_BOOT_ST_OK : UI_BOOT_ST_FAIL);
}

void UiBoot_LogPaBias(void)
{
    char buf[16];

    snprintf(buf, sizeof(buf), "%u", (unsigned)ts.pa_bias);
    UiBoot_Log("PA bias", buf, (ts.pa_bias != 0) ? UI_BOOT_ST_OK : UI_BOOT_ST_FAIL);
}

#else /* UHSDR_LVGL_BOOT */

/* 没有 LVGL 启动画面时这些函数仍要可调用,调用方不必写 #ifdef */

void UiBoot_LogRam(void)
{
}

void UiBoot_LogDisplay(void)
{
}

void UiBoot_LogConfig(void)
{
}

void UiBoot_LogCodec(void)
{
}

void UiBoot_LogBootloader(const char* version)
{
    (void)version;
}

void UiBoot_LogOsc(void)
{
}

void UiBoot_LogTcxo(bool present)
{
    (void)present;
}

void UiBoot_LogSwr(bool mod_ok)
{
    (void)mod_ok;
}

void UiBoot_LogPaBias(void)
{
}

#endif /* UHSDR_LVGL_BOOT */
