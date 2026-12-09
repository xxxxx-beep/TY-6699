/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **              基于 STM32 的 SDR 收发信机的功能强大的固件                         **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  文件名:                                                                        **
 **  描述:                                                                          **
 **  最后修改:                                                                      **
 **  许可:		GNU GPLv3                                                            **
 ************************************************************************************/

/* 防止头文件被重复包含的定义 -------------------------------------*/
#ifndef _BOOTLOADER_MAIN_H
#define _BOOTLOADER_MAIN_H

#ifdef __cplusplus
extern "C" {
#endif


#include <stdbool.h>
#include <stdint.h>

/**
 * @brief 检查给定地址是否指向一个有效的应用程序中断向量表
 */
bool uhsdrBl_IsValidApplication(uint32_t ApplicationAddress);

/**
 * @brief USB 主机应用状态机处理,根据 USB 主机应用状态执行相应操作
 */
void Bootloader_UsbHostApplication(void);
/**
 * @brief 引导加载程序主入口
 *
 * 根据按键状态决定进入 DFU 模式、升级模式,或直接跳转到用户固件。
 *
 * @return 正常情况下返回 0
 */
int  Bootloader_Main(void);
/**
 * @brief 检查 SRAM 中的启动目标标志并跳转到相应的启动目标(DFU 模式或用户固件)
 */
void Bootloader_CheckAndGoForBootTarget(void);
/**
 * @brief 在 LCD 上逐行打印引导加载程序信息
 *
 * @param txt 要打印的文本行
 */
void Bootloader_PrintLine(const char* txt);

enum
{
    BOOT_CLEARED = 0,
    BOOT_REBOOT = 0x55, // 该命令也可以由固件发出,表示立即启动
    BOOT_DFU = 0x99,
    BOOT_FIRMWARE = 0x66993300,
};

#ifdef __cplusplus
}
#endif

#endif  /* _BOOTLOADER_MAIN 头文件保护宏 */



