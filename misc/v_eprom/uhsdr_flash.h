/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
  ******************************************************************************
  * @file    EEPROM_Emulation/inc/eeprom.h
  * @author  MCD Application Team
   * @version V1.0.0
  * @date    2011年10月10日
  * @brief   本文件包含 EEPROM 仿真固件库中
  *          所有函数的原型。
  ******************************************************************************
  * @attention
  *
  * 本固件仅作为指导用途,旨在为客户提供与其产品相关的
  * 编程信息,以节省客户的时间。因此,对于因此类固件内容
  * 和/或客户使用其中所含编程信息与其产品相关而
  * 引起的任何索赔,意法半导体不承担任何直接或间接或
  * 后果性损害的责任。
  *
  * <h2><center>&copy; 版权所有 2011 STMicroelectronics</center></h2>
  ******************************************************************************
  */

/* 防止递归包含的宏定义 -------------------------------------*/
#ifndef __UHSDR_FLASH_H
#define __UHSDR_FLASH_H

/* 导出常量 --------------------------------------------------------*/
#if defined(STM32F4) || defined(STM32F7)
    /* 定义要使用的扇区大小 */
    #define PAGE_SIZE               ((uint32_t)0x4000)  /* 页大小 = 16KByte */


    /* EEPROM 在闪存中的起始地址 */
    #define EEPROM_START_ADDRESS  ((uint32_t)0x08008000) /* EEPROM 仿真起始地址:
                                                            从 sector2 开始:位于 32KByte 已用
                                                            闪存之后 */
    #define PAGE0_ID               FLASH_SECTOR_2
    #define PAGE1_ID               FLASH_SECTOR_3
#elif defined(STM32H7)
    /* 定义要使用的扇区大小 */
    #define PAGE_SIZE               (uint32_t)0x20000  /* 页大小 = 128KByte */
    /* EEPROM 在闪存中的起始地址 */
    #define EEPROM_START_ADDRESS  ((uint32_t)0x08020000) /* EEPROM 仿真起始地址:
                                                            从 sector1 开始:位于 128KByte 已用
                                                            闪存之后 */
    #define PAGE0_ID               FLASH_SECTOR_1
    #define PAGE1_ID               FLASH_SECTOR_2
#endif


/**
 * @brief 初始化 EEPROM 仿真
 * @return 成功返回 HAL_OK,否则返回错误码
 */
uint16_t Flash_Init();
/**
 * @brief 从闪存中读取变量
 * @param addr 变量的虚拟地址
 * @param value 指向用于存放读取值的指针
 * @return 成功返回 HAL_OK,否则返回错误码
 */
uint16_t Flash_ReadVariable(uint16_t addr, uint16_t* value);
/**
 * @brief 向闪存中写入变量
 * @param addr 变量的虚拟地址
 * @param value 要写入的 16 位值
 * @return 成功返回 HAL_OK,否则返回错误码
 */
uint16_t Flash_WriteVariable(uint16_t addr, uint16_t value);
/**
 * @brief 仅在新值与已存储值不同时才更新变量
 * @param addr 变量的虚拟地址
 * @param value 要写入的 16 位值
 * @return 成功返回 HAL_OK,否则返回错误码
 */
uint16_t Flash_UpdateVariable(uint16_t addr, uint16_t value);

#endif /* __UHSDR_FLASH_H */

/******************* (C) 版权所有 2011 STMicroelectronics *****文件结束****/
