/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file measure.h
 * @brief 测量计算模块:S 表、发射表、电源电压、LO 温度。
 *
 * 这些量由主循环每轮计算一次,供 CAT、电源管理与界面读取。它们以前长在旧界面的
 * 绘制代码里(legacy_meters.c / legacy_status.c),现在独立成计算模块:
 *  - 不包含任何界面头文件,不做任何绘制;
 *  - 界面层(ui_model)只读这里的结果,不在这里改状态。
 */

#ifndef DRIVERS_MEASURE_MEASURE_H_
#define DRIVERS_MEASURE_MEASURE_H_

#include <stdbool.h>
#include <stdint.h>

/** S 表校准表的条目数(dBm 与 S 值对应表,见 measure.c) */
#ifndef S_Meter_Cal_Size
#define S_Meter_Cal_Size  33
#endif

/** S 表满量程刻度(原 legacy_meters.c 定义)。 */
#ifndef SMETER_MAX_LEVEL
#define SMETER_MAX_LEVEL 33
#endif

/** dBm -> S 值对应表(measure.c 定义)。 */
extern const float S_Meter_Cal_dbm[S_Meter_Cal_Size];

#ifdef __cplusplus
extern "C" {
#endif

/** @brief IQ 增益与 S 表平滑(RX):更新 sm.dbm / sm.dbmhz。 */
void Measure_IqAndSmeter(void);

/** @brief S 值计算(RX):更新 sm.s_count,并清除 A/D 削波标志。 */
void Measure_SMeterLevel(void);

/** @brief 发射表计算(TX 时计算,RX 时清零):驻波、功率平滑、底部表值。 */
void Measure_TxMeters(void);

/** @brief 取最近一次发射表读数(任一参数可为 NULL)。 */
void Measure_TxMeterGet(uint8_t* val, uint8_t* red, uint8_t* power);

/**
 * @brief 电源电压采样与欠压保护。
 * @return 本次读数有变化或欠压状态改变时返回 true。
 */
bool Measure_Voltage(void);

/** @brief LO 温度漂移处理(由 SoftTcxo 完成)。 */
void Measure_LoTemperature(void);

#ifdef __cplusplus
}
#endif

#endif /* DRIVERS_MEASURE_MEASURE_H_ */
