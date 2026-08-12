/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
  ******************************************************************************
  * @author  MCD Application Team
  * @version V1.0.0
  * @date    28-October-2011
  * @brief   flash_layer.c 的头文件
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
#ifndef _FLASH_ACCESS_LAYER_H
#define _FLASH_ACCESS_LAYER_H

#ifdef __cplusplus
extern "C" {
#endif

/* 头文件 ------------------------------------------------------------------*/
#include "uhsdr_mcu.h"

/* 导出类型 ------------------------------------------------------------*/
typedef  void (*pFunction)(void);
/* 导出常量 --------------------------------------------------------*/
/* extern const char* version;
extern const char* author; */

#ifndef STM32H7
    /* 定义 Flash 存储器的起始地址 */
    #define USER_FLASH_STARTADDRESS    ((uint32_t)0x08000000) /* Flash 起始地址 */

    /* 最大器件的 Flash 结束地址,实际使用时会根据处理器的真实 Flash 大小动态缩小 */
    #define USER_FLASH_END_ADDRESS     ((uint32_t)0x081FFFFF)

    #define MCHF_FLASHRESERVED      (64)
#else
    /* 定义 Flash 存储器的起始地址 */
    #define USER_FLASH_STARTADDRESS    ((uint32_t)0x08000000) /* Flash 起始地址 */

/* 最大器件的 Flash 结束地址,实际使用时会根据处理器的真实 Flash 大小动态缩小 */
    #define USER_FLASH_END_ADDRESS     ((uint32_t)0x081FFFFF)

    #define MCHF_FLASHRESERVED      (384)
#endif

/* 定义用户应用程序的加载地址。 */
#define APPLICATION_ADDRESS        (USER_FLASH_STARTADDRESS + (MCHF_FLASHRESERVED * 1024))


/**
 * @brief 微处理器的实际用户 Flash 大小(Flash 总大小 - 引导加载程序/配置区 Flash 大小)
 * @returns 用户 Flash 大小(以字节为单位)
 */
static inline uint32_t flashIf_userFlashSize()  {  return ((STM32_GetFlashSize() - MCHF_FLASHRESERVED)*1024); }


/* 导出宏 -----------------------------------------------------------*/
/* 导出函数 ------------------------------------------------------- */
/**
 * @brief 解锁内部 Flash 存储器,允许擦除和编程操作
 */
void flashIf_FlashUnlock(void);
/**
 * @brief 锁定内部 Flash 存储器
 */
void flashIf_FlashLock(void);
/**
 * @brief 获取 Flash 读出保护状态
 *
 * @return SET 表示读出保护已启用,RESET 表示未启用
 */
FlagStatus flashIf_ReadOutProtectionStatus(void);
/**
 * @brief 擦除所需的 FLASH 扇区
 *
 * @param Address 擦除区域的起始地址
 * @param Length 擦除区域的长度(字节)
 * @return 扇区擦除状态,HAL_OK 表示擦除成功,其他值表示擦除错误
 */
uint32_t flashIf_EraseSectors(uint32_t Address, uint32_t Length);
/**
 * @brief 在指定地址处编程一个 256 位字
 *
 * @param Address 要编程的地址
 * @param Data 要编程的数据(8 个 32 位字)
 * @return FLASH 状态:HAL_OK、FLASH_ERROR_PG、FLASH_ERROR_WRP 或 FLASH_TIMEOUT
 */
HAL_StatusTypeDef flashIf_Program256Bit(uint32_t Address, uint32_t Data[8]);


#ifdef __cplusplus
}
#endif

#endif  /* _FLASH_IF_H 头文件保护宏 */

/*******************(C)COPYRIGHT 2011 STMicroelectronics *****文件结尾******/


