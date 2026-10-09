/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **               a powerful firmware for STM32 based SDR transceivers              **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  File name:                                                                     **
 **  Description:   SI5351A 振荡器驱动程序                                 **
 **  Last Modified:                                                                 **
 **  Licence:		GNU GPLv3                                                      **
 ************************************************************************************/

// 公共头文件
#include "uhsdr_board.h"

#include <math.h>

#include "uhsdr_hw_i2c.h"
#include "osc_si5351a.h"

#ifdef USE_OSC_SI5351A
// 后续将移除并改为动态配置项
#ifdef UI_BRD_OVI40
    #define TEST_QUADRATURE
#endif

// 参考振荡器晶振频率
#define SI5351_XTAL_FREQ		27000000			// 晶振频率
#define SI5351_MIN_PLL			405000000			// 最小 PLL 频率，官方标称 600 MHz，但 405 MHz 也能正常工作
#define SI5351_MAX_PLL		    900000000			// 最大 PLL 频率，官方标称 900 MHz，实测可到约 1168 MHz

#define SI5351_MAX_DIVIDER				900

#define SI5351_MAX_DIVIDER_PHASE90		126
// 若需要 90 度相位时钟时分频器的最大值，必须为偶数且 ≤127
#define SI5351_MIN_FREQ_PHASE90		((SI5351_MIN_PLL/SI5351_MAX_DIVIDER_PHASE90)+1)
// 最小 PLL 频率 / 90 度相位的最大分频比 → 可实现 90 度相移的最低频率

// 寄存器定义
#define SI5351_CLK0_CONTROL		16
#define SI5351_CLK1_CONTROL		17
#define SI5351_CLK2_CONTROL		18
#define SI5351_SYNTH_PLL_A		26
#define SI5351_SYNTH_PLL_B		34
#define SI5351_SYNTH_MS_0		42
#define SI5351_SYNTH_MS_1		50
#define SI5351_SYNTH_MS_2		58

#define SI5351_CLK0_PHASE_OFFSET 165
#define SI5351_CLK1_PHASE_OFFSET 166
#define SI5351_CLK2_PHASE_OFFSET 167
#define SI5351_PLL_RESET		177

// R 分频比定义
#define SI5351_R_DIV_1			0b00000000
#define SI5351_R_DIV_2			0b00010000
#define SI5351_R_DIV_4			0b00100000
#define SI5351_R_DIV_8			0b00110000
#define SI5351_R_DIV_16			0b01000000
#define SI5351_R_DIV_32			0b01010000
#define SI5351_R_DIV_64			0b01100000
#define SI5351_R_DIV_128		0b01110000
#define SI5351_R_DIV_MASK		0b01110000

#define SI5351_DIV_BY_4			0b00001100

#define SI5351_CLK_SRC_PLL_A	0b00000000
#define SI5351_CLK_SRC_PLL_B	0b00100000

// 命令
#define SI5351_OUTPUT_OFF		0x80
#define SI5351_OUTPUT_ON		0x4F			// 详见 AN619：该值会同时设置多个选项！
#define SI5351_PLLA_RESET		0x20
#define SI5351_PLLB_RESET		0x80


#define SI5351_I2C_WRITE 192						// I2C 写地址
#define SI5351_I2C_READ  193						// I2C 读地址


#define MAX_UINT20 1048575


/**
 * @brief 向 SI5351A 的指定寄存器写入一个字节
 * @param reg  寄存器地址
 * @param val  要写入的字节值
 * @return 操作成功返回 HAL_OK，否则返回错误码
 */
static uint16_t Si5351a_WriteRegister(uint8_t reg, uint8_t val)
{
    return UhsdrHw_I2C_WriteRegister(SI5351A_I2C, SI5351_I2C_WRITE, reg, 1, val);
}

/**
 * @brief 向 SI5351A 的指定寄存器起始地址连续写入多个字节
 * @param reg    起始寄存器地址
 * @param val_p  指向待写入数据缓冲区的指针
 * @param size   待写入数据的字节数
 * @return 操作成功返回 HAL_OK，否则返回错误码
 */
static uint16_t Si5351a_WriteRegisters(uint8_t reg, uint8_t* val_p, uint32_t size)
{
	return 	UhsdrHw_I2C_WriteBlock(SI5351A_I2C,SI5351_I2C_WRITE, reg, 1, val_p, size);
}


typedef struct
{
	uint32_t frequency;
	uint32_t pll_num;
	uint32_t pll_denom;
	uint32_t multisynth_divider;
	uint8_t  multisynth_rdiv;
	uint32_t pll_mult;
	bool phasedOutput;
	bool pllreset;

} Si5351a_Config_t;

typedef struct
{
	bool is_present;
	Si5351a_Config_t current;
	Si5351a_Config_t next;
	uint32_t xtal_freq;
} Si5351a_State_t;

Si5351a_State_t si5351a_state;


/**
 * @brief 使用 mult、num 和 denom 参数配置 PLL
 * @param pll    PLL 寄存器起始地址
 * @param mult   倍频系数整数部分，取值范围 15...90
 * @param num    分数部分分子，取值范围 0...1048575
 * @param denom  分数部分分母，取值范围 0...1048575
 * @return 配置成功返回 true，否则返回 false
 */
static bool Si5351a_SetupPLL(uint8_t pll, uint8_t mult, uint32_t num, uint32_t denom)
{

	uint32_t P1;									// PLL 配置寄存器 P1
	uint32_t P2;									// PLL 配置寄存器 P2
	uint32_t P3;									// PLL 配置寄存器 P3


	uint32_t fract = 128.0 * ((float32_t)num / (float32_t)denom);

	P1 = 128 * (uint32_t)(mult) + fract - 512;
	P2 = 128 * num - denom * fract;
	P3 = denom;

	uint8_t pll_data[8] =
	{
			(P3 & 0x0000FF00) >> 8,
			P3 & 0x000000FF,
			(P1 & 0x00030000) >> 16,
			(P1 & 0x0000FF00) >> 8,
			P1 & 0x000000FF,
			((P3 & 0x000F0000) >> 12) | ((P2 & 0x000F0000) >> 16),
			(P2 & 0x0000FF00) >> 8,
			P2 & 0x000000FF
	};

	return Si5351a_WriteRegisters(pll, pll_data, 8) == HAL_OK;
}


/**
 * @brief 使用整数分频比和 R 分频设置 MultiSynth
 * @param synth    MultiSynth 寄存器起始地址
 * @param divider  主分频比（整数）
 * @param rDiv     R 分频系数（SI5351_R_DIV_* 常量）
 * @return 配置成功返回 true，否则返回 false
 */
static bool Si5351a_SetupMultisynthInteger(uint8_t synth, uint32_t divider, uint8_t rDiv)
{
	uint32_t P1;									// Synth 配置寄存器 P1
	uint32_t P2;									// Synth 配置寄存器 P2
	uint32_t P3;									// Synth 配置寄存器 P3

	P1 = 128 * divider - 512;
	P2 = 0;											// P2 = 0、P3 = 1 强制 multisynth_divider 取整数值
	P3 = 1;

	uint8_t synth_data[8] =
	{
			(P3 & 0x0000FF00) >> 8,
			(P3 & 0x000000FF),
			((P1 & 0x00030000) >> 16) | rDiv | (divider == 4?SI5351_DIV_BY_4:0),
			(P1 & 0x0000FF00) >> 8,
			(P1 & 0x000000FF),
			((P3 & 0x000F0000) >> 12) | ((P2 & 0x000F0000) >> 16),
			(P2 & 0x0000FF00) >> 8,
			(P2 & 0x000000FF)
	};

	return Si5351a_WriteRegisters(synth, synth_data, 8) == HAL_OK;
}

/**
 * @brief 校验 SI5351A 配置参数是否在数据手册及已知限制范围内
 * @param config  指向待校验配置结构体的指针
 * @return 配置合法返回 true，否则返回 false
 */
static bool Si5351a_ValidateConfig(Si5351a_Config_t* config)
{
	// 根据数据手册和已知限制进行校验
	bool retval =  (config->multisynth_divider == 4 || config->multisynth_divider == 6 || (config->multisynth_divider >= 8 && config->multisynth_divider <= SI5351_MAX_DIVIDER ));


	if (retval == true && config->phasedOutput == true)
	{
		retval = config->multisynth_divider <= SI5351_MAX_DIVIDER_PHASE90 ;

	}

	// 确保仅相关位被置位、其他位无置位，避免使用或运算设置寄存器时出问题
	// 该值将 rdiv 的指数编码在位 [6:4] 中，即 0 → 1、7 → 128
	if (retval == true)
	{
		retval = (config->multisynth_rdiv & ~SI5351_R_DIV_MASK ) == 0;

	}

	if (retval == true)
	{
		retval = ((config->pll_mult >= 15 && config->pll_mult <= 90) && (config->pll_num <= MAX_UINT20) && (config->pll_denom <= MAX_UINT20));
	}

	return retval;
}

/**
 * @brief 在指定分频比下计算 PLL 与 MultiSynth 配置参数
 * @param new_config  指向输出配置结构体的指针，计算结果写回其中
 * @param divider     MultiSynth 分频比
 * @return 计算结果合法返回 true，否则返回 false
 */
static bool Si5351a_CalculateConfigForDivider(Si5351a_Config_t* new_config, uint32_t divider)
{

	uint32_t pllFreq = divider * new_config->frequency;		// 计算 PLL 频率：multisynth_divider * 期望输出频率


	uint32_t l = pllFreq % si5351a_state.xtal_freq;							// 频率由三部分组成：
	float32_t f = l;											// mult 为整数，取值范围 15...90
	f *= MAX_UINT20;								// num 和 denom 为分数部分的分子与分母
	f /= si5351a_state.xtal_freq;									// 各占 20 位（范围 0...1048575）

	new_config->pll_mult = pllFreq / si5351a_state.xtal_freq;			// 求出达到目标 PLL 频率所需的倍频系数
	new_config->pll_num = f;							// 实际倍频系数为 pll_mult + pll_num / denom
	new_config->pll_denom = MAX_UINT20;					// 为简化计算，将分母设为最大值 1048575
	new_config->multisynth_divider = divider;
	new_config->multisynth_rdiv = SI5351_R_DIV_1;		// TODO: 对于更低的频率，需要使用 R_DIV
	return Si5351a_ValidateConfig(new_config);
}

/**
 * @brief 根据目标频率计算完整的 SI5351A 配置参数
 * @param frequency   目标输出频率（单位：Hz）
 * @param new_config  指向新配置结构体的指针，计算结果写回其中
 * @param cur_config  指向当前配置结构体的指针，用于尽可能复用现有分频比
 * @return 计算成功且配置合法返回 true，否则返回 false
 */
static bool Si5351a_CalculateConfig(uint32_t frequency, Si5351a_Config_t* new_config, Si5351a_Config_t* cur_config)
{
	bool retval = false;
	new_config->frequency = frequency;

	uint32_t divider_max = SI5351_MAX_PLL / frequency;			// 计算分频比

	if ((new_config->phasedOutput == true || divider_max < 8) && divider_max % 2)
	{
		divider_max--;						// 确保整数分频比为偶数
	}

	uint32_t divider_min = SI5351_MIN_PLL / frequency;			// 计算分频比
	if (SI5351_MIN_PLL % frequency)
	{
		divider_min++;
	}

	if ( (new_config->phasedOutput == true || divider_min < 8) && divider_min % 2)
	{
		divider_min++;						// 确保整数分频比为偶数
	}


	// 在正交模式下，分频比不能高于 SI5351_MAX_DIVIDER_PHASE90 == 126
	const uint32_t divider_limit = new_config->phasedOutput?SI5351_MAX_DIVIDER_PHASE90:SI5351_MAX_DIVIDER;

	// 尽可能复用当前分频比，理论上这种情况下无需执行 PLLRESET
	// TODO: 验证该理论，并验证是否确实需要跳过 PLLRESET
	if (cur_config->phasedOutput == new_config->phasedOutput && cur_config->multisynth_divider >= divider_min && cur_config->multisynth_divider <= divider_max)
	{
		retval = Si5351a_CalculateConfigForDivider(new_config, cur_config->multisynth_divider);
	}

	if ( retval == false && divider_max <= divider_limit)
	{
		retval = Si5351a_CalculateConfigForDivider(new_config, divider_max);
	}

	if (retval == false && divider_min >= 4)
	{
		retval = Si5351a_CalculateConfigForDivider(new_config, divider_min);
	}

	if (retval == false)
	{
		new_config->multisynth_divider = 0;
	}

	switch(ts.debug_si5351a_pllreset)
	{
	case 0:
		new_config->pllreset = true;
		break;
	case 1:
		new_config->pllreset = cur_config->multisynth_divider != new_config->multisynth_divider;
		break;
	case 2:
		if (new_config->phasedOutput)
		{
			new_config->pllreset = cur_config->multisynth_divider != new_config->multisynth_divider;
		}
		break;
	case 3:
		new_config->pllreset = false;
	}

	return retval;
}

/**
 * @brief 将计算出的配置应用到 SI5351A 硬件
 * @param config  指向待应用配置结构体的指针
 * @return 应用成功返回 true，否则返回 false
 */
static bool Si5351a_ApplyConfig(Si5351a_Config_t* config)
{

	// 使用计算出的倍频比配置 PLL A
	bool result = Si5351a_SetupPLL(SI5351_SYNTH_PLL_A, config->pll_mult, config->pll_num, config->pll_denom);

	// 使用计算出的分频比设置 MultiSynth 分频器 0。
	// 末级 R 分频级可进行 2 的幂次分频（1...128），
	// 由常量 SI5351_R_DIV_1 至 SI5351_R_DIV_128 表示（参见 si5351a.h 头文件）。
	// 若需输出 1MHz 以下的频率，必须使用末级 R 分频级
	if (result == true)
	{
	    if (config->phasedOutput)
	    {
	        result = Si5351a_SetupMultisynthInteger(SI5351_SYNTH_MS_2, config->multisynth_divider, config->multisynth_rdiv);
	        result &= Si5351a_SetupMultisynthInteger(SI5351_SYNTH_MS_1, config->multisynth_divider, config->multisynth_rdiv);
	    }
	    else
	    {
	        result = Si5351a_SetupMultisynthInteger(SI5351_SYNTH_MS_0, config->multisynth_divider, config->multisynth_rdiv);
	    }

	}

	// 复位 PLL。这会在输出端产生毛刺。若参数变化很小，
	// 则无需复位 PLL，输出也不会出现毛刺。
	// 最后开启 CLK0 输出（0x4F），
	// 并将 MultiSynth0 的输入选择为 PLL A
	if (result == true)
	{
	    // 仅当相位输出激活时，才需要关注 CLK1 的相位偏移
	    if (config->phasedOutput)
	    {
	        Si5351a_WriteRegister(SI5351_CLK1_PHASE_OFFSET, config->multisynth_divider);
	    }
#ifdef IQ_CLOCK_DIV4_SIG
	    if (config->phasedOutput)
	    {
            GPIO_ResetBits(IQ_CLOCK_DIV4_SIG_PIO,IQ_CLOCK_DIV4_SIG);
	    }
	    else
	    {
	        GPIO_SetBits(IQ_CLOCK_DIV4_SIG_PIO,IQ_CLOCK_DIV4_SIG);
	    }
#endif

		// CLK0 与 CLK2 的相位在启动后不再改变，因此无需设置。
		Si5351a_WriteRegister( SI5351_CLK0_CONTROL, config->phasedOutput==true?SI5351_OUTPUT_OFF:SI5351_OUTPUT_ON);
		Si5351a_WriteRegister( SI5351_CLK1_CONTROL, config->phasedOutput==true?SI5351_OUTPUT_ON:SI5351_OUTPUT_OFF);
        Si5351a_WriteRegister( SI5351_CLK2_CONTROL, config->phasedOutput==true?SI5351_OUTPUT_ON:SI5351_OUTPUT_OFF);

		if (config->pllreset)
		{
			Si5351a_WriteRegister( SI5351_PLL_RESET, SI5351_PLLA_RESET);
		}
	}

	return result;
}


/**
 * @brief 检测 SI5351A 芯片是否已被识别并存在于总线上
 * @return 芯片存在返回 true，否则返回 false
 */
bool Si5351a_IsPresent(void)
{
	return si5351a_state.is_present;
}
/**
 * @brief 设置晶振频率的 PPM 校正值
 * @param ppm  以百万分之一为单位的频率偏差校正量
 */
static void Si5351a_SetPPM(float32_t ppm)
{
	si5351a_state.xtal_freq = ((float64_t)SI5351_XTAL_FREQ) + (((float64_t)SI5351_XTAL_FREQ)*(float64_t)ppm/1000000.0);
}

/**
 * @brief 计算下一个目标频率对应的配置并准备切换
 * @param freq         目标输出频率（单位：Hz）
 * @param temp_factor  温度补偿因子（未使用）
 * @return 成功返回 OSC_OK，无法调谐返回 OSC_TUNE_IMPOSSIBLE
 */
static Oscillator_ResultCodes_t Si5351a_PrepareNextFrequency(ulong freq, int temp_factor)
{
    UNUSED(temp_factor);

#ifdef TEST_QUADRATURE
	// TODO: 替换为合适的可配置切换点，当前限制为可实现 90 度相位的最低频率
	si5351a_state.next.phasedOutput = freq > SI5351_MIN_FREQ_PHASE90;
#else
	si5351a_state.next.phasedOutput = false;
#endif
	if (si5351a_state.next.phasedOutput == false)
	{
		freq *= 4;
		// 我们将以 4 倍期望频率驱动约翰逊计数器，
		// 从而获得两个 1/4 时钟、即频率为 freq 且相位相差 90 度的时钟
	}
	return Si5351a_CalculateConfig(freq, &si5351a_state.next, &si5351a_state.current) == true?OSC_OK:OSC_TUNE_IMPOSSIBLE;
}

/**
 * @brief 将振荡器切换到已准备好的下一个频率
 * @return 切换成功返回 OSC_OK，通信失败返回 OSC_COMM_ERROR
 */
static Oscillator_ResultCodes_t Si5351a_ChangeToNextFrequency(void)
{
	Oscillator_ResultCodes_t retval = OSC_COMM_ERROR;
	if (Si5351a_ApplyConfig(&si5351a_state.next) == true)
	{
		memcpy(&si5351a_state.current, &si5351a_state.next, sizeof(si5351a_state.next));
		retval = OSC_OK;
	}
	return retval;
}

/**
 * @brief 判断下一次频率切换是否为大步进
 * @return 始终返回 false（SI5351A 无大步进限制）
 */
static bool              Si5351a_IsNextStepLarge(void)
{
	return false;
}
/**
 * @brief 检查所有振荡器资源是否均可用于切换频率
 * 本质上是检查 I2C 当前是否被占用。
 * 在中断中更改振荡器频率之前必须调用此函数，
 * 否则可能发生死锁。
 * @return 若在中断中调用振荡器函数是安全的则返回 true
 */
bool Si5351a_ReadyForIrqCall(void)
{
    return (SI5351A_I2C->Lock == HAL_UNLOCKED);
}

// FIXME: 该限制假设有一个 4 倍约翰逊计数器，
// 并未考虑同样可行的内部 QSD 生成方式

/**
 * @brief 获取振荡器可输出的最低频率
 * @return 最低输出频率（单位：Hz）
 */
static uint32_t Si5351a_getMinFrequency(void)
{
    return SI5351_MIN_PLL / (SI5351_MAX_DIVIDER / 4);
}

/**
 * @brief 获取振荡器可输出的最高频率
 * @return 最高输出频率（单位：Hz）
 */
static uint32_t Si5351a_getMaxFrequency(void)
{
    // 这是一个实验值
    // 超出数据手册规格，但
    // 绝大多数（即使不是全部）Si5351a 都可以达到
    return 290000000 / 4;
}

/** @brief Si5351A 板载其自身的 TCXO/晶振参考源,固件不对其做
 *         频率温度补偿(需温度为 0 ppm 的稳定参考时钟)
 *  @return 始终返回 false;调用方据此不得探测 MCP9801 外部温度传感器
 */
static bool Si5351a_SupportsSoftTcxo(void)
{
	return false;
}

const OscillatorInterface_t osc_si5351a =
{
		.init = Si5351a_Init,
		.isPresent = Si5351a_IsPresent,
		.setPPM = Si5351a_SetPPM,
		.supportsSoftTcxo = Si5351a_SupportsSoftTcxo,
		.prepareNextFrequency = Si5351a_PrepareNextFrequency,
		.changeToNextFrequency = Si5351a_ChangeToNextFrequency,
		.isNextStepLarge = Si5351a_IsNextStepLarge,
		.readyForIrqCall = Si5351a_ReadyForIrqCall,
        .name = "Si5351a",
        .type = OSC_SI5351A,
        .getMinFrequency = Si5351a_getMinFrequency,
        .getMaxFrequency = Si5351a_getMaxFrequency,
};

/**
 * @brief 初始化 SI5351A 振荡器驱动
 * 清零内部状态，检测芯片是否存在，并在存在时关闭所有输出、清零相位偏移。
 */
void Si5351a_Init(void)
{
	si5351a_state.current.frequency = 0;
	si5351a_state.next.frequency = 0;
	si5351a_state.current.multisynth_divider = 0;
	si5351a_state.next.multisynth_divider = 0;

	si5351a_state.is_present = UhsdrHw_I2C_DeviceReady(SI5351A_I2C,SI5351_I2C_WRITE) == HAL_OK;

	if (si5351a_state.is_present)
	{
	    Si5351a_WriteRegister(SI5351_CLK0_PHASE_OFFSET, 0);
        Si5351a_WriteRegister(SI5351_CLK1_PHASE_OFFSET, 0);
	    Si5351a_WriteRegister(SI5351_CLK2_PHASE_OFFSET, 0);
        Si5351a_WriteRegister( SI5351_CLK0_CONTROL, SI5351_OUTPUT_OFF);
        Si5351a_WriteRegister( SI5351_CLK1_CONTROL, SI5351_OUTPUT_OFF);
        Si5351a_WriteRegister( SI5351_CLK2_CONTROL, SI5351_OUTPUT_OFF);
	}


	osc = Si5351a_IsPresent()?&osc_si5351a:NULL;


}
#endif
