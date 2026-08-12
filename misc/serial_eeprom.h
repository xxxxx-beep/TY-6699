/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               mcHF QRP 收发信机                                 **
**                             K Atanassov - M0NKA 2014                            **
**                                                                                 **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  文件名:                                                                        **
**  描述: 串行 EEPROM 功能,由 DF8OE 编写                                          **
**  最后修改:                                                                      **
**  许可:          GNU GPLv3                                                       **
************************************************************************************/

#ifndef __SERIAL_EEPROM_H
#define __SERIAL_EEPROM_H


typedef struct {
    uint32_t size; // 单位:字节
    bool supported; // 即容量足够大,可以实际使用
	uint16_t pagesize; // 单位:字节
    const char* name;
} SerialEEPROM_EEPROMTypeDescriptor;

#define SERIAL_EEPROM_DESC_NUM 20
#define SERIAL_EEPROM_DESC_REAL 7
// 第一个未被用作伪设备(24xx128)的类型编号
#define SERIAL_EEPROM_MIN_USEABLE_SIZE 32*1024

// 我们不能更改这些代码值,否则会破坏 EEPROM 中已存储的现有配置
#define SER_EEPROM_IN_USE           0x00
#define SER_EEPROM_NOT_IN_USE       0xFF
#define SER_EEPROM_TOO_SMALL        0x10



extern const SerialEEPROM_EEPROMTypeDescriptor SerialEEPROM_eepromTypeDescs[SERIAL_EEPROM_DESC_NUM];


// 底层接口
/**
 * @brief 检查是否存在任意 24xx 系列串行 EEPROM
 * @return 存在返回 true,否则返回 false
 */
bool     SerialEEPROM_24xx_Exists();
/**
 * @brief 向串行 EEPROM 写入单个字节
 * @param Addr EEPROM 内存地址
 * @param Data 要写入的数据字节
 * @param Mem_Type EEPROM 类型编号
 * @return 成功返回 0,否则返回 I2C 错误码
 */
uint16_t SerialEEPROM_24Cxx_Write(uint32_t, uint8_t, uint8_t);
/**
 * @brief 从串行 EEPROM 读取单个字节
 * @param Addr EEPROM 内存地址
 * @param Mem_Type EEPROM 类型编号
 * @return 成功时返回读取的字节值,否则返回 I2C 错误码
 */
uint16_t SerialEEPROM_24Cxx_Read(uint32_t, uint8_t);
/**
 * @brief 从 Addr 开始,将一段连续内存批量写入 I2C EEPROM
 * @param Addr 起始 EEPROM 地址
 * @param buffer 要写入的数据缓冲区
 * @param length 要写入的字节数
 * @param Mem_Type EEPROM 类型编号
 * @return 成功返回 0,否则返回 I2C 错误码
 */
uint16_t SerialEEPROM_24Cxx_WriteBulk(uint32_t, const uint8_t*, uint16_t, uint8_t);
/**
 * @brief 从串行 EEPROM 批量读取数据
 * @param Addr 起始 EEPROM 地址
 * @param buffer 用于存放读取数据的缓冲区
 * @param length 要读取的字节数
 * @param Mem_Type EEPROM 类型编号
 * @return 成功返回 0,否则返回 I2C 错误码
 */
uint16_t SerialEEPROM_24Cxx_ReadBulk(uint32_t, uint8_t*, uint16_t, uint8_t);

/**
 * @brief 从串行 EEPROM 读取 16 位变量
 * @param addr 变量地址
 * @param value 指向用于存放读取值的指针
 * @return 成功返回 HAL_OK,否则返回 I2C 错误码
 */
uint16_t SerialEEPROM_ReadVariable(uint16_t addr, uint16_t *value);
/**
 * @brief 向串行 EEPROM 写入 16 位变量
 * @param addr 变量地址
 * @param value 要写入的 16 位值
 * @return 成功返回 0,否则返回 I2C 错误码
 */
uint16_t SerialEEPROM_WriteVariable(uint16_t addr, uint16_t value);
/**
 * @brief 仅在新值与已存储值不同时才更新变量,减少不必要的写入
 * @param addr 变量地址
 * @param value 要写入的 16 位值
 * @return 成功返回 0,否则返回 I2C 错误码
 */
uint16_t SerialEEPROM_UpdateVariable(uint16_t addr, uint16_t value);

/**
 * @brief 检测并识别串行 EEPROM
 * @return EEPROM 类型编号
 */
uint8_t  SerialEEPROM_Detect();
/**
 * @brief 在签名区设置 EEPROM 的使用状态
 * @param state 要设置的状态
 * @return 成功返回 0,否则返回 I2C 错误码
 */
uint16_t SerialEEPROM_Set_UseStateInSignature(uint8_t state);
/**
 * @brief 获取签名区中的 EEPROM 使用状态
 * @return 当前使用状态值,或 I2C 错误码
 */
uint16_t SerialEEPROM_Get_UseStateInSignature();
/**
 * @brief 清除 EEPROM 签名
 */
void     SerialEEPROM_Clear_Signature();
/**
 * @brief 清除 EEPROM 中的所有变量
 */
void     SerialEEPROM_Clear_AllVariables();

#endif
