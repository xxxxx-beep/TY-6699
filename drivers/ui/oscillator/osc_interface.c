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

// 公共部分
#include "osc_interface.h"
#include "uhsdr_board.h"
#include "osc_si570.h"
#include "osc_si5351a.h"
#include "soft_tcxo.h"
// -------------------------------------------------------------------------------------
// 本机振荡器
// ------------------
static void OscDummy_Init(void);

const OscillatorInterface_t* osc;

/** @brief 检测虚拟振荡器是否存在（始终返回 false，作为占位实现）
 *  @return 始终返回 false
 */
static bool OscDummy_IsPresent(void)
{
	return false;
}
/** @brief 设置虚拟振荡器的 PPM 校正值（空实现，无实际效果）
 *  @param ppm PPM 校正值
 */
static void OscDummy_SetPPM(float32_t ppm)
{
	(void)ppm;
}

/** @brief 虚拟振荡器不支持软件 TCXO 温度补偿
 *  @return 始终返回 false
 */
static bool OscDummy_SupportsSoftTcxo(void)
{
	return false;
}

/** @brief 准备虚拟振荡器的下一个频率（空实现，直接返回成功）
 *  @param freq 目标频率（单位 Hz）
 *  @param temp_factor 温度因子
 *  @return 始终返回 OSC_OK
 */
static Oscillator_ResultCodes_t OscDummy_PrepareNextFrequency(ulong freq, int temp_factor)
{
	(void)freq; (void)temp_factor;
	return OSC_OK;
}
/** @brief 切换到虚拟振荡器的下一个已准备频率（空实现，直接返回成功）
 *  @return 始终返回 OSC_OK
 */
static Oscillator_ResultCodes_t OscDummy_ChangeToNextFrequency(void)
{
	return OSC_OK;
}
/** @brief 判断虚拟振荡器的下一步频率切换是否为大步进（始终返回 false）
 *  @return 始终返回 false
 */
static bool              OscDummy_IsNextStepLarge(void)
{
	return false;
}
/**
 * @brief 检查所有振荡器资源是否可用于切换频率
 * 在中断中切换振荡器之前必须调用本函数，
 * 否则可能发生死锁
 * @return 若在中断中调用振荡器函数是安全的则返回 true
 */
static bool              OscDummy_ReadyForIrqCall(void)
{
    return true;
}

/** @brief 获取振荡器支持的最低输出频率（虚拟振荡器为 1 Hz） */
static uint32_t OscDummy_getMinFrequency(void)
{
    return 1; // 1 Hz（1 赫兹）
}

/** @brief 获取振荡器支持的最高输出频率（虚拟振荡器为 UINT32_MAX-1） */
static uint32_t OscDummy_getMaxFrequency(void)
{
    return UINT32_MAX-1;
}

/** 虚拟振荡器接口实例：所有操作均为占位实现，实际不控制任何硬件 */
const OscillatorInterface_t osc_dummy =
{
		.init = OscDummy_Init,
		.isPresent = OscDummy_IsPresent,
		.setPPM = OscDummy_SetPPM,
		.supportsSoftTcxo = OscDummy_SupportsSoftTcxo,
		.prepareNextFrequency = OscDummy_PrepareNextFrequency,
		.changeToNextFrequency = OscDummy_ChangeToNextFrequency,
		.isNextStepLarge = OscDummy_IsNextStepLarge,
		.readyForIrqCall = OscDummy_ReadyForIrqCall,
        .name = "Dummy",
        .type = OSC_DUMMY,
        .getMinFrequency = OscDummy_getMinFrequency,
		.getMaxFrequency = OscDummy_getMaxFrequency,
};

/** @brief 初始化虚拟振荡器：将全局振荡器接口指针指向虚拟振荡器实例 */
static void OscDummy_Init(void)
{
	osc = &osc_dummy;
}

/** @brief 初始化振荡器子系统：按 Si5351A、Si570 顺序探测硬件，均未检测到时回退为虚拟振荡器，最后初始化软件 TCXO */
void Osc_Init(void)
{
#ifdef USE_OSC_SI5351A
	if (osc == NULL)
	{
		Si5351a_Init();
	}
#endif
#ifdef USE_OSC_SI570
	if (osc == NULL)
	{
		Si570_Init();
	}
#endif
	if (osc == NULL)
	{
		OscDummy_Init();
	}

	SoftTcxo_Init();
}
