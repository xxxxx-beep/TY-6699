#ifndef SOFT_TCXO_H_
#define SOFT_TCXO_H_
/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **               一款功能强大的、面向基于 STM32 的 SDR 收发信机的固件              **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  文件名:                                                                        **
 **  描述:                                                                          **
 **  最后修改时间:                                                                  **
 **  许可证:		GNU GPLv3                                                       **
 ************************************************************************************/

//
// Si570 频率偏移表
//       0-100 摄氏度范围
//       数据来源于 20m 波段（56MHz）
//
// 该频率补偿表由 KA7OEI 于 2014 年 10 月使用 GPS 参考源
// 在温控环境中以 14.000 MHz 为参考测得，17°C 以下和 70°C 以上
// 为外推值。
//
// 温度以 43°C 为基准归一化，这是 Si570 与温度传感器热耦合后
// 上电不久即可达到的温度。
//
// 注意：每颗 Si570 的精确频率/温度特性可能因器件而异，
// 但以下数值大致符合典型 AT 切晶体的温度-频率曲线。
//
#include "uhsdr_types.h"

// 本机振荡器温度补偿
typedef struct LoTcxo
{
    // 当前补偿值
    // 加载到本机振荡器
    int32_t comp;
    int32_t temp;

    // 外部温度传感器(MCP9801)是否已检测到
    bool    sensor_present;
    // 当前 LO 是否支持软件 TCXO 温度补偿(即是否需要外部温度传感器)。
    // 供菜单项 enabled 字段引用,因此必须是 volatile bool 变量而非函数调用。
    // Si570 为 true,Si5351A 与虚拟振荡器为 false。
    volatile bool soft_tcxo_supported;
} LoTcxo;


// ------------------------------------------------
// 本机振荡器 TCXO
extern LoTcxo lo;

/** @brief 处理本机振荡器温度漂移：读取外部温度传感器并计算补偿值
 *  @return 若成功读取温度值并更新补偿则返回 true
 */
bool SoftTcxo_HandleLoTemperatureDrift(void);
/** @brief 初始化软件 TCXO 子系统：复位状态变量，探测外部温度传感器 */
void SoftTcxo_Init(void);
/** @brief 查询当前 LO 是否支持软件 TCXO 温度补偿
 *  @return 支持(即需要外部温度传感器)返回 true；Si5351A 等自带 TCXO 的
 *          振荡器以及尚未探测到振荡器时返回 false
 */
bool SoftTcxo_IsSupported(void);

#endif /* SOFT_TCXO_H_ */