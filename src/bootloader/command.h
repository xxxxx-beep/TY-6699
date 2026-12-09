/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
  ******************************************************************************
  * @author  MCD Application Team
  * @version V1.0.0
  * @date    28-October-2011
  * @brief   command.c 的头文件
  ******************************************************************************
  * @attention
  *
  * 本固件仅供参考,旨在为客户提供其产品的编码信息,以节省
  * 客户的时间。因此,对于因此类固件内容所含信息和/或客户将其
  * 用于其产品而引发的任何索赔,意法半导体不承担任何
  * 直接、间接或连带损害的责任。
  *
  * <h2><center>&copy; COPYRIGHT 2011 STMicroelectronics</center></h2>
  ******************************************************************************
  */

/* 防止头文件被重复包含的定义 -------------------------------------*/
#ifndef _COMMAND_H
#define _COMMAND_H

#ifdef __cplusplus
extern "C" {
#endif

/* 头文件 ------------------------------------------------------------------*/
#include "gpio.h" // 为 HAL 引入的空包含
#include "flash_if.h"
#include "uhsdr_version.h"

/* 导出类型 ------------------------------------------------------------*/
typedef enum {
    BL_ERR_NONE = 0,
    BL_ERR_USBPROBLEM = 1,
    BL_ERR_NOIMAGE = 2,
    BL_ERR_FLASHTOOSMALL = 3,
    BL_ERR_WRITEDISK = 4,
    BL_ERR_READDISK = 5,
    BL_ERR_FLASHPROG = 6,
    BL_ERR_FLASHERASE = 7,
    BL_ERR_FLASHPROTECT = 8,
} mchf_bootloader_error_t;

/* 导出常量 --------------------------------------------------------*/
/* 导出宏 -----------------------------------------------------------*/
#define BASE_PREFIX                 "fw-"
#define BASE_FILE                  BASE_PREFIX TRX_ID

#define UPLOAD_FILE                BASE_FILE  ".old"
#define DOWNLOAD_FILE              BASE_FILE  ".bin"
#define UPLOAD_FILENAME            "0:"  UPLOAD_FILE
#define DOWNLOAD_FILENAME          "0:"  DOWNLOAD_FILE
#define VERSION                    "Version: "UHSDR_BOOT_VER
#define AUTHOR                     "Author: DF8OE"
/* 导出函数 ------------------------------------------------------- */
/* 32 KB 共享工作缓冲(U 盘读写与 DFU Bootloader 暂存互斥复用) */
extern uint8_t bl_shared_32k_buf[512U * 64U];

/**
 * @brief 读取 Flash 内容并将其写入磁盘上的镜像文件
 */
void COMMAND_UPLOAD(void);
/**
 * @brief 读取固件文件并将其烧写到 Flash
 */
void COMMAND_DOWNLOAD(void);
/**
 * @brief 复位重启 mchf
 *
 * @param code 写入 SRAM 的启动代码,决定重启后的行为
 */
void COMMAND_ResetMCU(uint32_t code);



/**
 * @brief 启动失败处理程序,通过背光闪烁次数指示失败原因
 *
 * @param count 背光闪烁次数
 */
void BootFail_Handler(uint8_t count);
/**
 * @brief Flash 操作失败处理程序,在屏幕上显示错误码并用红色 LED 闪烁指示
 *
 * @param errcode 错误码,同时决定红色 LED 的闪烁次数
 */
void FlashFail_Handler(mchf_bootloader_error_t errcode);

#ifdef __cplusplus
}
#endif

#endif  /* _COMMAND_H 头文件保护宏 */
