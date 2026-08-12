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

#ifndef __MCHF_HW_I2C_H
#define __MCHF_HW_I2C_H

#include "i2c.h"

#define I2C_BUS_SPEED_MULT                      20000 // 20kHz 是配置变量的乘数

#define I2C1_SPEED_DEFAULT                      (100000/I2C_BUS_SPEED_MULT) // 20 * 20kHz == 200kHz,400000 不可用,可能需要电阻改装(现已降至 100KHz)
#define I2C2_SPEED_DEFAULT                      (100000/I2C_BUS_SPEED_MULT) // 10 * 20kHz == 100kHz,原为 25000,400000 不可用,可能需要电阻改装

// MCHF 中用于处理 I2C 总线的通用函数

uint16_t UhsdrHw_I2C_WriteRegister(I2C_HandleTypeDef* i2c, uchar I2CAddr,uint16_t addr,uint16_t addr_size, uchar RegisterValue);
uint16_t UhsdrHw_I2C_WriteBlock(I2C_HandleTypeDef* i2c, uchar I2CAddr, uint16_t addr, uint16_t addr_size, const uint8_t* data, uint32_t size);
uint16_t UhsdrHw_I2C_ReadRegister(I2C_HandleTypeDef* i2c, uchar I2CAddr, uint16_t addr, uint16_t addr_size, uint8_t *RegisterValue);
uint16_t UhsdrHw_I2C_ReadBlock(I2C_HandleTypeDef* i2c, uchar I2CAddr,uint16_t addr, uint16_t addr_size, uint8_t *data, uint32_t size);

uint16_t UhsdrHw_I2C_DeviceReady(I2C_HandleTypeDef* hi2c, uchar I2CAddr);

#ifdef STM32F4
// I2C 总线 1 的特殊初始化与封装函数
void UhsdrHw_I2C_ChangeSpeed(I2C_HandleTypeDef* hi2c);
#endif

// 根据我的测试,标志位实际上不需要超时。
#define MCHF_I2C_FLAG_TIMEOUT                ((uint32_t)1)
// 根据测试,事件超时取决于总线的实际速度
// 200 kHz 总线 -> 100 就足够了
// 100 kHz 总线 -> 200,50kHz -> 400,25kHz -> 800
// 其他地方我看到使用 20000 作为超时值
#define MCHF_I2C_LONG_TIMEOUT                ((uint32_t)1000)


// extern uint32_t i2c_flag_timeout_max; // 值越小,超时时间越长!
extern uint32_t i2c_event_timeout_max; // 值越小,超时时间越长!

#define I2C_FlagStatusOrReturn(BUS, FLAG, RETURN) { \
        uint32_t timeout = MCHF_I2C_FLAG_TIMEOUT;\
        while(I2C_GetFlagStatus((BUS), (FLAG)))\
        { if ((timeout--) == 0) { return (RETURN); } } \
        /* if (timeout < i2c_flag_timeout_max){ i2c_flag_timeout_max = timeout; }*/ \
        }

#define I2C_EventCompleteOrReturn(BUS,EVENT, RETURN) { \
        uint32_t timeout = MCHF_I2C_LONG_TIMEOUT;\
        while(!I2C_CheckEvent((BUS), (EVENT)))\
        { if ((timeout--) == 0) { return (RETURN); } } \
        if (timeout < i2c_event_timeout_max){ i2c_event_timeout_max = timeout; } }


#endif
