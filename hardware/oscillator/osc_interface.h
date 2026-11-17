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

#ifndef __OSC_INTERFACE
#define __OSC_INTERFACE

#include "uhsdr_types.h"

/** 振荡器调谐操作结果代码 */
typedef enum
{
    OSC_OK = 0, // 调谐成功
    OSC_TUNE_LIMITED, // 调谐到接近目标频率的频率，仍属正常
    OSC_TUNE_IMPOSSIBLE, // 未调谐，目标频率状态未知
    OSC_COMM_ERROR, // 无法与 Si570 通信，目标频率状态未知
    OSC_ERROR_VERIFY, // 寄存器校验不一致，目标频率状态未知
    OSC_LARGE_STEP, // 未调谐，仅为探测性检查

} Oscillator_ResultCodes_t;

/** 支持的振荡器类型 */
typedef enum
{
    OSC_UNKNOWN,
    OSC_DUMMY,
    OSC_SI570,
    OSC_SI5351A,
} Oscillator_Type_t;

/** 振荡器抽象接口：定义振荡器驱动统一实现的操作集合 */
typedef struct
{
	// 启动处理
	void  (*init)(void);

	// 存在状态信息
	bool  (*isPresent)(void);
	// 启动/运行时重新配置
	void  (*setPPM)(float32_t ppm);

	// 该振荡器的参考时钟是否对温度敏感,从而可由软件 TCXO
	// (soft_tcxo.c, 借助 MCP9801 外部温度传感器) 进行补偿。
	// Si570 为分立晶振,需要补偿并返回 true;
	// Si5351A 自带 TCXO/晶振,固件不作补偿,返回 false。
	// 返回 false 时,固件不得探测或读取外部温度传感器。
	bool  (*supportsSoftTcxo)(void);

	// 常规操作接口
	// freq 以 Hz 为单位，为 QSD 混频频率，
	// 若电路需要，内部会将其乘以 4 供约翰逊计数器时钟计数器使用
	Oscillator_ResultCodes_t (*prepareNextFrequency)(ulong freq, int temp_factor);
	Oscillator_ResultCodes_t (*changeToNextFrequency)(void);
	bool 			  (*isNextStepLarge)(void);
	bool              (*readyForIrqCall)(void);
	uint32_t    (*getMinFrequency)(void);
	uint32_t    (*getMaxFrequency)(void);
    const char*  name;
    const Oscillator_Type_t  type;

} OscillatorInterface_t;

/** 当前振荡器接口指针，由 Osc_Init() 设置 */
extern const OscillatorInterface_t *osc;

/** @brief 初始化振荡器子系统：按 Si5351A、Si570 顺序探测硬件，均未检测到时回退为虚拟振荡器，最后初始化软件 TCXO */
void Osc_Init(void);
#endif
