/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               mcHF QRP 收发信机                                 **
**                             K Atanassov - M0NKA 2014                            **
**                                                                                 **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  文件名:                                                                        **
**  描述:                                                                          **
**  最后修改:                                                                      **
**  许可:          GNU GPLv3                                                       **
************************************************************************************/
#ifndef __CONFIG_STORAGE_H
#define __CONFIG_STORAGE_H

/* 最大变量数量 */
#define NB_OF_VAR               (0x1ff)


/**
 * @brief 初始化配置存储
 */
void ConfigStorage_Init();

/**
 * @brief 读取配置变量
 * @param addr 要读取的变量地址
 * @param value 指向用于存放读取值的指针
 * @return 成功返回 HAL_OK,否则返回错误码
 */
uint16_t ConfigStorage_ReadVariable(uint16_t addr, uint16_t *value);
/**
 * @brief 写入配置变量
 * @param addr 要写入的目标地址
 * @param value 要写入的 16 位数据
 * @return 成功返回 HAL_OK,否则返回错误码
 */
uint16_t ConfigStorage_WriteVariable(uint16_t addr, uint16_t value);

/**
 * @brief 将数据从虚拟 EEPROM(闪存)复制到串行 EEPROM
 */
void ConfigStorage_CopyFlash2Serial(void);
/**
 * @brief 将数据从串行 EEPROM 复制到虚拟 EEPROM(闪存)
 */
void ConfigStorage_CopySerial2Flash(void);

/**
 * @brief 将串行 EEPROM 中的数据复制到 RAM 缓存
 */
void ConfigStorage_CopySerial2RAMCache();
/**
 * @brief 将 RAM 缓存中的数据复制到串行 EEPROM
 * @return 成功返回 HAL_OK,否则返回错误码
 */
uint16_t ConfigStorage_CopyRAMCache2Serial();

/**
 * @brief 将数组直接复制到串行 EEPROM
 * @param Addr 目标 EEPROM 地址
 * @param buffer 要写入的数据缓冲区
 * @param length 要写入的数据长度
 * @return 成功返回 HAL_OK,否则返回错误码
 */
uint16_t ConfigStorage_CopyArray2Serial(uint32_t Addr, const uint8_t *buffer, uint16_t length);
/**
 * @brief 直接从串行 EEPROM 读取数组
 * @param Addr 源 EEPROM 地址
 * @param buffer 用于存放读取数据的缓冲区
 * @param length 要读取的数据长度
 */
void ConfigStorage_CopySerial2Array(uint32_t Addr, uint8_t *buffer, uint16_t length);

#endif
