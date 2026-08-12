/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               mcHF QRP 收发器                                   **
**                             K Atanassov - M0NKA 2014                            **
**                                                                                 **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  文件名:                                                                        **
**  描述:                                                                          **
**  最后修改:                                                                      **
**  许可证:		GNU GPLv3                                                      **
************************************************************************************/

// 公共
#include "uhsdr_board.h"
#include "uhsdr_hw_i2c.h"
#include "i2c.h"

/**
 * @brief 检测指定地址的 I2C 设备是否就绪
 * @param hi2c I2C 句柄指针
 * @param I2CAddr I2C 设备地址
 * @return 设备就绪返回 HAL_OK,否则返回错误码
 */
uint16_t UhsdrHw_I2C_DeviceReady(I2C_HandleTypeDef* hi2c, uchar I2CAddr)
{
	return HAL_I2C_IsDeviceReady(hi2c, I2CAddr,100,100);
}

/**
 * @brief 向 I2C 设备寄存器写入单个字节
 * @param hi2c I2C 句柄指针
 * @param I2CAddr I2C 设备地址
 * @param addr 目标寄存器地址
 * @param addr_size 寄存器地址宽度(字节数)
 * @param RegisterValue 要写入的寄存器值
 * @return 成功返回 0,失败返回 0xFF00
 */
uint16_t UhsdrHw_I2C_WriteRegister(I2C_HandleTypeDef* hi2c, uchar I2CAddr,uint16_t addr,uint16_t addr_size, uchar RegisterValue)
{
    HAL_StatusTypeDef i2cRet = HAL_I2C_Mem_Write(hi2c,I2CAddr,addr,addr_size,&RegisterValue,1,100);

    return  i2cRet != HAL_OK?0xFF00:0;
}

/**
 * @brief 向 I2C 设备写入数据块
 * @param hi2c I2C 句柄指针
 * @param I2CAddr I2C 设备地址
 * @param addr 起始寄存器地址
 * @param addr_size 寄存器地址宽度(字节数)
 * @param data 要写入的数据缓冲区指针
 * @param size 数据字节数
 * @return 成功返回 0,失败返回 0xFF00
 */
uint16_t UhsdrHw_I2C_WriteBlock(I2C_HandleTypeDef* hi2c, uchar I2CAddr, uint16_t addr, uint16_t addr_size, const uint8_t* data, uint32_t size)
{
    HAL_StatusTypeDef i2cRet = HAL_I2C_Mem_Write(hi2c,I2CAddr,addr,addr_size,(uint8_t*)data,size,100);

    return  i2cRet != HAL_OK?0xFF00:0;
}

/**
 * @brief 从 I2C 设备寄存器读取单个字节
 * @param hi2c I2C 句柄指针
 * @param I2CAddr I2C 设备地址
 * @param addr 目标寄存器地址
 * @param addr_size 寄存器地址宽度(字节数)
 * @param RegisterValue 存储读取结果的指针
 * @return 成功返回 0,失败返回 0xFF00
 */
uint16_t UhsdrHw_I2C_ReadRegister(I2C_HandleTypeDef* hi2c, uchar I2CAddr, uint16_t addr, uint16_t addr_size, uint8_t *RegisterValue)
{
    HAL_StatusTypeDef i2cRet = HAL_I2C_Mem_Read(hi2c,I2CAddr,addr,addr_size,RegisterValue,1,100);

    return  i2cRet != HAL_OK?0xFF00:0;
}

/**
 * @brief 从 I2C 设备读取数据块
 * @param hi2c I2C 句柄指针
 * @param I2CAddr I2C 设备地址
 * @param addr 起始寄存器地址
 * @param addr_size 寄存器地址宽度(字节数)
 * @param data 存储读取结果的缓冲区指针
 * @param size 要读取的数据字节数
 * @return 成功返回 0,失败返回 0xFF00
 */
uint16_t UhsdrHw_I2C_ReadBlock(I2C_HandleTypeDef* hi2c, uchar I2CAddr,uint16_t addr, uint16_t addr_size, uint8_t *data, uint32_t size)
{

    HAL_StatusTypeDef i2cRet = HAL_I2C_Mem_Read(hi2c,I2CAddr,addr,addr_size,data,size,100);

    return  i2cRet != HAL_OK?0xFF00:0;
}
#ifdef STM32F4
/**
 * @brief 初始化 I2C 速度(速度值以赫兹为单位!!!)
 * @param hi2c I2C 句柄指针
 */
void UhsdrHw_I2C_ChangeSpeed(I2C_HandleTypeDef* hi2c)
{

    /// FIXME: 支持除 I2C1 和 I2C2 之外的更多总线
    uint8_t speedIdx;

    if (hi2c->Instance == I2C1)
    {
        speedIdx = I2C_BUS_1;
    }
    else
    {
        speedIdx = I2C_BUS_2;
    }


    HAL_I2C_DeInit(hi2c);
    // FIXME: F7PORT: F7 上的 I2C 时钟时序计算方式不同,我们需要提供正确的寄存器值而不是简单的速度值
    hi2c->Init.ClockSpeed = ts.i2c_speed[speedIdx] * I2C_BUS_SPEED_MULT;

    HAL_I2C_Init(hi2c);

}
#endif



