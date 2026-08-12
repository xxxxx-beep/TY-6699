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
#ifndef USE_HAL_DRIVER
    #define USE_HAL_DRIVER
#endif
#include "uhsdr_board.h"
#include <stdint.h>
#include "config_storage.h"
#include "ui_configuration.h"
#include "serial_eeprom.h"
#include "uhsdr_flash.h"

static uint8_t config_ramcache[MAX_VAR_ADDR*2+2];


#ifdef USE_CONFIGSTORAGE_FLASH
/**
 * @brief 将闪存中的配置数据复制到 RAM 缓存
 */
void ConfigStorage_CopyFlash2RAMCache()
{
    uint16_t i, data;

    config_ramcache[0] = ts.ser_eeprom_type;
    config_ramcache[1] = ts.configstore_in_use;
    for(i=1; i <= MAX_VAR_ADDR; i++)
    {
        Flash_ReadVariable(i, &data);
        config_ramcache[i*2+1] = (uint8_t)((0x00FF)&data);
        data = data>>8;
        config_ramcache[i*2] = (uint8_t)((0x00FF)&data);
    }
    ts.configstore_in_use = CONFIGSTORE_IN_USE_RAMCACHE;
}
/** @brief 将数据从闪存存储复制到串行 EEPROM */
void ConfigStorage_CopyFlash2Serial(void)
{
    ConfigStorage_CopyFlash2RAMCache();
    ConfigStorage_CopyRAMCache2Serial();
}

/** @brief 将数据从串行 EEPROM 复制到虚拟 EEPROM(闪存) */
void ConfigStorage_CopySerial2Flash(void)
{
    uint16_t count;
    uint16_t data;

    for(count=1; count <= MAX_VAR_ADDR; count++)
    {
        if (SerialEEPROM_ReadVariable(count, &data) == HAL_OK)
        {
            Flash_UpdateVariable(count, data);
        }
    }
}

/**
 * @brief 校验串行 EEPROM / 虚拟 EEPROM 的数据
 * 如果发现闪存与 I2C 数据之间存在差异,
 * 则将 ts.configstore_in_use 设置为 CONFIGSTORE_IN_USE_ERROR
 * 仅用于调试
 * @return 两者内容一致返回 true,否则返回 false
 */
static bool ConfigStorage_CheckSameContentSerialAndFlash(void)
{
    bool retval = true;
    for(uint16_t count=1; retval == true && count <= MAX_VAR_ADDR; count++)
    {
        uint16_t data1, data2;
        if (SerialEEPROM_ReadVariable(count, &data1) == HAL_OK)
        {
            Flash_ReadVariable(count, &data2);
            if(data1 != data2)
            {
                retval = false;
                ts.configstore_in_use = CONFIGSTORE_IN_USE_ERROR; // 将数据副本标记为损坏
            }
        }
        else
        {
            retval = false;
        }
    }
    return retval;
}
#endif

//
// 所有 EEPROM(串行/虚拟)函数与我们代码之间的接口
//
// 如果 configstore_in_use == 0,则读写串行 EEPROM,
// 如果为 0xAA,则使用缓冲区中的数据,
// 否则使用虚拟 EEPROM
/**
 * @brief 读取配置变量
 * 根据 ts.configstore_in_use 从串行 EEPROM、闪存或 RAM 缓存中读取
 * @param addr 要读取的变量地址
 * @param value 指向用于存放读取值的指针
 * @return 成功返回 HAL_OK,否则返回错误码
 */
uint16_t ConfigStorage_ReadVariable(uint16_t addr, uint16_t *value)
{
    uint16_t retval;
    switch(ts.configstore_in_use){
    case CONFIGSTORE_IN_USE_I2C:
        retval = SerialEEPROM_ReadVariable(addr, value);
        break;
    case CONFIGSTORE_IN_USE_FLASH:
    case SER_EEPROM_TOO_SMALL:
        retval = Flash_ReadVariable(addr, value);
        break;
    case CONFIGSTORE_IN_USE_RAMCACHE:
    {
        uint8_t lowbyte;
        uint8_t highbyte;
        uint16_t data;

        highbyte = config_ramcache[addr*2];
        lowbyte = config_ramcache[addr*2+1];
        data = lowbyte + (highbyte<<8);
        *value = data;
        retval = 0;
        break;
    }
    default:
        retval = 0;
    }
    return retval;
}

/**
 * @brief 写入配置变量(Write_EEPROM)
 * @param addr 要写入的目标地址
 * @param value 作为数据的 16 位值
 * @return 成功返回 HAL_OK,否则返回各种错误码。
 *         如果 eeprom_in_use 包含无效值,也会返回 FLASH_ERROR_OPERATION。
 */
uint16_t ConfigStorage_WriteVariable(uint16_t addr, uint16_t value)
{
    HAL_StatusTypeDef status = HAL_ERROR;
    if(ts.configstore_in_use == CONFIGSTORE_IN_USE_I2C)
    {
        SerialEEPROM_UpdateVariable(addr, value);
        status = HAL_OK;
    }
    else if(ts.configstore_in_use == CONFIGSTORE_IN_USE_FLASH)
    {
        status = (Flash_UpdateVariable(addr, value));
    }
    else if(ts.configstore_in_use == CONFIGSTORE_IN_USE_RAMCACHE)
    {
        /**
         * 发现在保存设置期间,
         * 前两个单元会被损坏。
         * 这只是临时保护措施……
         */
        if ( addr == 0 )
        {
            status = HAL_ERROR;
        }
        else
        {
            uint8_t lowbyte;
            uint8_t highbyte;

            lowbyte = (uint8_t)((0x00FF)&value);
            highbyte = (uint8_t)((0x00FF)&(value >> 8));
            config_ramcache[addr*2] = highbyte;
            config_ramcache[addr*2+1] = lowbyte;
            status = HAL_OK;
        }
    }
    return status;
}

/**
 * @brief 初始化配置存储
 * 检测闪存与串行 EEPROM,并确定使用哪个配置存储后端
 */
void ConfigStorage_Init()
{
    // 虚拟 EEPROM 初始化
#ifdef USE_CONFIGSTORAGE_FLASH
    ts.ee_init_stat = Flash_Init(); // 获取 EEPROM 初始化状态
#else
    ts.ee_init_stat = HAL_ERROR; // 获取 EEPROM 初始化状态
#endif

    ts.configstore_in_use = ts.ee_init_stat == HAL_OK? CONFIGSTORE_IN_USE_FLASH: CONFIGSTORE_IN_USE_ERROR;
    // 此时,闪存配置存储已可正常工作(或者不可用)

    ts.ser_eeprom_type = SerialEEPROM_Detect();

    // 不兼容的 EEPROM、完全没有 EEPROM、EEPROM 过小
    if(SerialEEPROM_eepromTypeDescs[ts.ser_eeprom_type].supported == true)
    {
        // 我们在这里读取"使用中"签名,首先使用 16 位值以便保留错误代码(如有)
        // 这是在问题 #857 中报告的
        uint16_t ser_eeprom_in_use = SerialEEPROM_Get_UseStateInSignature();

        if(ser_eeprom_in_use == SER_EEPROM_NOT_IN_USE) // 空 EEPROM
        {

#ifdef USE_CONFIGSTORAGE_FLASH
            // 如果有闪存存储可用,则将其内容复制到 EEPROM
            if (ts.ee_init_stat == HAL_OK)
            {
                ts.configstore_in_use = CONFIGSTORE_IN_USE_FLASH;

                ConfigStorage_CopyFlash2Serial();               // 将数据从虚拟 EEPROM 复制到串行 EEPROM
                ConfigStorage_CheckSameContentSerialAndFlash();             // 仅用于调试
            }
#endif
        SerialEEPROM_Set_UseStateInSignature(SER_EEPROM_IN_USE);      // 串行 EEPROM 现在处于使用状态
        }
        else
        {
            // 如果大于 255,则 I2C 代码报告了错误
            if (ser_eeprom_in_use > 0x00ff)
            {
                ts.configstore_in_use = CONFIGSTORE_IN_USE_ERROR;
            }
            else
            {
                ts.configstore_in_use = CONFIGSTORE_IN_USE_I2C;
            }
        }
    }
}


/**
 * @brief 将串行 EEPROM 中的数据复制到 RAM 缓存
 */
void ConfigStorage_CopySerial2RAMCache()
{
    SerialEEPROM_24Cxx_ReadBulk(0, config_ramcache, MAX_VAR_ADDR*2+2, ts.ser_eeprom_type);

    config_ramcache[0] = ts.ser_eeprom_type;
    config_ramcache[1] = ts.configstore_in_use;

    ts.configstore_in_use = CONFIGSTORE_IN_USE_RAMCACHE;
}

/**
 * @brief 将 RAM 缓存中的数据复制到串行 EEPROM
 * @return 成功返回 HAL_OK,否则返回错误码
 */
uint16_t ConfigStorage_CopyRAMCache2Serial()
{
    // 从签名之后开始写入,因为我们不想更改签名
    uint16_t retval = SerialEEPROM_24Cxx_WriteBulk(2, config_ramcache+2, MAX_VAR_ADDR*2, ts.ser_eeprom_type);
    if (retval == HAL_OK)
    {
        ts.configstore_in_use = CONFIGSTORE_IN_USE_I2C;
    }
    return retval;
}

/**
 * @brief 将数组直接复制到串行 EEPROM
 * @param Addr 目标 EEPROM 地址
 * @param buffer 要写入的数据缓冲区
 * @param length 要写入的数据长度
 * @return 成功返回 HAL_OK,否则返回错误码
 */
uint16_t ConfigStorage_CopyArray2Serial(uint32_t Addr, const uint8_t *buffer, uint16_t length)
{
    uint16_t retval = HAL_OK;
    if(ts.configstore_in_use == CONFIGSTORE_IN_USE_I2C)
    {
        retval = SerialEEPROM_24Cxx_WriteBulk(Addr, buffer, length, ts.ser_eeprom_type);
    }

    return retval;
}

/**
 * @brief 直接从串行 EEPROM 读取数组
 * @param Addr 源 EEPROM 地址
 * @param buffer 用于存放读取数据的缓冲区
 * @param length 要读取的数据长度
 */
void ConfigStorage_CopySerial2Array(uint32_t Addr, uint8_t *buffer, uint16_t length)
{
    if(ts.configstore_in_use == CONFIGSTORE_IN_USE_I2C)
    {
        SerialEEPROM_24Cxx_ReadBulk(Addr, buffer, length, ts.ser_eeprom_type);
    }

}
