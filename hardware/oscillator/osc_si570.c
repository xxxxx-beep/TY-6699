/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **               a powerful firmware for STM32 based SDR transceivers              **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  文件名:                                                                       **
 **  描述:                                                                         **
 **  最后修改:                                                                     **
 **  许可证:		GNU GPLv3                                                      **
 ************************************************************************************/

// 通用头文件
#include "uhsdr_board.h"
#include "codec.h"
//
#include <math.h>
#include <string.h>
#include <stdio.h>

#include "uhsdr_hw_i2c.h"
#include "osc_si570.h"

// -------------------------------------------------------------------------------------
// 本地振荡器
// ------------------
/* Si570 支持两种可选配置：
     USE_SI570_CMOS     频率最高 160/220 MHz，用于大多数电路板
     USE_SI570_CGRADE   频率最高 280 MHz，用于 Lapwing 板
*/
#ifndef RF_BRD_LAPWING
    #define USE_SI570_CMOS
#else
    #define USE_SI570_CGRADE
#endif

// SI570 最小/最大频率（来自规格书）
// "硬极限"频率：合成器无法调整到该频率以下/以上，否则系统可能崩溃
// 下限适用于所有情况

#define SI570_MIN_FREQ          10000000    //10.0=2.5 MHz
#define SI570_HARD_MIN_FREQ     3500000     // 3.5=0.875 MHz

#ifdef USE_SI570_CGRADE
    #define SI570_MAX_FREQ          280000000   // 280=70 Mhz
    #define SI570_HARD_MAX_FREQ     280000000   // 280=70 MHz
#endif

#ifdef USE_SI570_CMOS
    #define SI570_MAX_FREQ          160000000   // 160=40 Mhz
    #define SI570_HARD_MAX_FREQ     220000000   // 220=55 MHz
#endif

#define SI570_RECALL            (1<<0)
#define SI570_FREEZE_DCO        (1<<4)
#define SI570_FREEZE_M          (1<<5)
#define SI570_NEW_FREQ          (1<<6)

#define SI570_REG_135           135
#define SI570_REG_137           137

#define FACTORY_FXTAL           114.285

// VCO 范围
#define FDCO_MAX                5670
#define FDCO_MIN                4850

#define POW_2_28                268435456.0


typedef struct {
    uint8_t hsdiv;
    uint8_t n1;
    float64_t fdco;
    float64_t rfreq;
    float64_t freq;
} Si570_FreqConfig;

typedef struct OscillatorState
{
    Si570_FreqConfig    cur_config;
    Si570_FreqConfig    next_config;

    float64_t               fxtal;      // 基准 fxtal 值
    float64_t               fxtal_ppm;  // fxtal_calc 的频率校正值
    float64_t               fxtal_calc; // 经 PPM 校正后的 fxtal 值

    uint8_t             cur_regs[6];

    bool                next_is_small;

    float               fout;       // 保存 Si570 的启动频率信息

    unsigned short      si570_address;

    uint8_t             base_reg;

    bool                present; // 是否存在可用的 Si570？
} OscillatorState;


#define SMOOTH_DELTA (0.0035)
// 数据手册称 0.0035 == 3500PPM，但当我们接近该值时曾出现过问题。
// 为安全起见，我们将 delta 范围缩小一点。
// 如果你想尝试，请调到 10 米波段的末端，设置 100 kHz 步进并旋转旋钮
// 迟早，接近 0.0035 的跳变（实际上计算出的 delta 为 0.00334）会导致 Si570 "崩溃"

static const uchar	hs_div[6]	= {11, 9, 7, 6, 5, 4};
static const float	fdco_max	= FDCO_MAX;
static const float	fdco_min	= FDCO_MIN;

OscillatorState os;

/**
 * @brief 设置寄存器的位值：先按复位掩码清零，再或上新值
 * @param original 原始字节值
 * @param reset_mask 复位掩码（需要清零的位）
 * @param new_val 要设置的新位值
 * @return 修改后的字节值
 */
static uchar Si570_SetBits(unsigned char original, unsigned char reset_mask, unsigned char new_val)
{
    return ((original & reset_mask) | new_val);
}

/**
 * @brief 读取 Si570 的 6 个频率寄存器
 * @param regs 用于存放读取结果的 6 字节缓冲区
 * @return 0 表示成功，非 0 表示 I2C 通信错误
 */
static uint16_t Si570_ReadRegisters(uint8_t* regs)
{
    return UhsdrHw_I2C_ReadBlock(SI570_I2C, os.si570_address, os.base_reg, 1, regs, 6);
}

/**
 * @brief 读取 Si570 寄存器并与本地设置副本进行校验
 * @return 匹配返回 OSC_OK，I2C 不工作返回 OSC_COMM_ERROR，其他情况返回 OSC_ERROR_VERIFY
 */
static Oscillator_ResultCodes_t Si570_VerifyFrequencyRegisters(void)
{
    Oscillator_ResultCodes_t retval = OSC_OK;
    uchar	regs[6];

    // 读取所有寄存器
    if (Si570_ReadRegisters(&regs[0]))
    {
            retval = OSC_COMM_ERROR;
    }

    if (retval == OSC_OK)
    {
        // 不可用 - 需要修复
        // memset(regs, 0, 6);
        // trx4m_hw_i2c_ReadData(os.si570_address, 7, regs, 5);

        if(memcmp(regs, (uchar*)os.cur_regs, 6) != 0)
        {
            retval = OSC_ERROR_VERIFY;
        }
    }

    return retval;
}

/**
 * @brief 设置 Si570 指定寄存器中的某些位（读-改-写）
 * @param si570_address Si570 的 I2C 地址
 * @param regaddr 寄存器地址
 * @param reg_ptr 用于存放读取到的寄存器值的指针
 * @param val 要置位的位掩码
 * @return 0 表示成功，非 0 表示 I2C 通信错误
 */
static uint16_t Si570_SetRegisterBits(uint8_t si570_address, uint8_t regaddr ,uint8_t* reg_ptr,uint8_t val){
    uint16_t retval = UhsdrHw_I2C_ReadRegister(SI570_I2C, si570_address, regaddr, 1, reg_ptr);
    if (retval == 0)
    {
        retval = UhsdrHw_I2C_WriteRegister(SI570_I2C, si570_address, regaddr, 1, (*reg_ptr|val));
    }
    return retval;
}

/**
 * @brief 清除 Si570 指定寄存器中的某些位（读-改-写）
 * @param si570_address Si570 的 I2C 地址
 * @param regaddr 寄存器地址
 * @param reg_ptr 用于存放读取到的寄存器值的指针
 * @param val 要清除的位掩码
 * @return 0 表示成功，非 0 表示 I2C 通信错误
 */
static uint16_t Si570_ClearRegisterBits(uint8_t si570_address, uint8_t regaddr ,uint8_t* reg_ptr,uint8_t val){
    uint16_t retval = UhsdrHw_I2C_ReadRegister(SI570_I2C, si570_address, regaddr, 1, reg_ptr);
    if (retval == 0)
    {
        retval = UhsdrHw_I2C_WriteRegister(SI570_I2C, si570_address, regaddr, 1, (*reg_ptr & ~val));
    }
    return retval;
}



/**
 * @brief 执行小频率变更（使用 FREEZE_M 方式，适用于 ±3500 ppm 以内的变化）
 * @return 成功返回 OSC_OK，I2C 通信失败返回 OSC_COMM_ERROR，校验失败返回 OSC_ERROR_VERIFY
 */
static Oscillator_ResultCodes_t Si570_SmallFrequencyChange(void)
{
    uint16_t ret;
    Oscillator_ResultCodes_t retval = OSC_OK;
    uchar reg_135;

    // 读取当前值
    ret = Si570_SetRegisterBits(os.si570_address, SI570_REG_135, &reg_135, SI570_FREEZE_M);
    if (ret == 0)
    {
        // 以块方式写入寄存器 7-12
        ret = UhsdrHw_I2C_WriteBlock(SI570_I2C, os.si570_address, os.base_reg, 1, (uchar*)os.cur_regs, 6);
        if (ret == 0)
        {
            retval = Si570_VerifyFrequencyRegisters();
        }
        else
        {
            retval = OSC_COMM_ERROR;
        }
    }
    Si570_ClearRegisterBits(os.si570_address, SI570_REG_135, &reg_135, SI570_FREEZE_M);
    return retval;
}

/**
 * @brief 执行大频率变更（使用 FREEZE_DCO 方式，适用于超出 ±3500 ppm 的变化）
 * @return 成功返回 OSC_OK，I2C 通信失败返回 OSC_COMM_ERROR，校验失败返回 OSC_ERROR_VERIFY
 */
static Oscillator_ResultCodes_t Si570_LargeFrequencyChange(void)
{
    uint16_t ret;
    uint8_t reg_135, reg_137;
    Oscillator_ResultCodes_t retval = OSC_COMM_ERROR;

    if (Si570_SetRegisterBits(os.si570_address, SI570_REG_137, &reg_137, SI570_FREEZE_DCO) == 0)
    {
        // 以块方式写入寄存器 7-12
        if(UhsdrHw_I2C_WriteBlock(SI570_I2C, os.si570_address, os.base_reg, 1, (uchar*)os.cur_regs, 6) == 0)
        {
            retval = Si570_VerifyFrequencyRegisters();
        }
    }

    // 无论发生什么，尝试解冻 Si570
    ret = Si570_ClearRegisterBits(os.si570_address, SI570_REG_137, &reg_137, SI570_FREEZE_DCO);

    if (ret == 0 && retval == OSC_OK)
    {
        if (Si570_SetRegisterBits(os.si570_address, SI570_REG_135, &reg_135, SI570_NEW_FREQ) == 0)
        {
            // 等待操作完成
            do
            {
                ret = UhsdrHw_I2C_ReadRegister(SI570_I2C, os.si570_address, SI570_REG_135, 1, &reg_135);
            } while(ret == 0 && (reg_135 & SI570_NEW_FREQ));
        }
    }
    return ret!=0?OSC_COMM_ERROR:retval;
}




/**
 * @brief 清零 Si570 频率配置结构体
 * @param in 指向要清零的配置结构体的指针
 */
static void Si570_ClearConfig(Si570_FreqConfig *in) {
    memset(in,0,sizeof(Si570_FreqConfig));
}


/**
 * @brief 复制 Si570 频率配置结构体
 * @param in 指向源配置结构体的指针
 * @param out 指向目标配置结构体的指针
 */
static void Si570_CopyConfig(Si570_FreqConfig *in, Si570_FreqConfig* out) {
    memcpy(out,in,sizeof(Si570_FreqConfig));
}

/**
 * @brief 检查 DCO 频率是否在有效范围内
 * @param fdco 待检查的 DCO 频率
 * @return 在范围内返回 true，否则返回 false
 */
static float64_t Si570_FDCO_InRange(float64_t fdco){
    return (fdco >= fdco_min && fdco <= fdco_max);
}

/**
 * @brief 根据输出频率、N1 分频器和 HS_DIV 分频器计算 DCO 频率
 * @param new_freq 输出频率
 * @param n1 N1 分频系数
 * @param hsdiv 高速分频系数
 * @return 计算得到的 DCO 频率
 */
static float64_t Si570_GetFDCOForFreq(float64_t new_freq, uint8_t n1, uint8_t hsdiv){
    return (new_freq * (float64_t)(n1 * hsdiv));
}

/**
 * @brief 尝试使用平滑（小步长）方式为目标频率查找新的 RFREQ 配置
 * @param cur_config 当前频率配置（保持 N1 和 HS_DIV 不变）
 * @param new_config 输出：新的频率配置（freq 为输入，其余字段为输出）
 * @return 找到有效平滑配置返回 true，否则返回 false
 */
static bool Si570_FindSmoothRFreqForFreq(const Si570_FreqConfig* cur_config, Si570_FreqConfig* new_config) {
    float64_t fdco = Si570_GetFDCOForFreq(new_config->freq, cur_config->n1, cur_config->hsdiv);
    bool retval = false;
    float64_t fdiff = (fdco - cur_config->fdco)/cur_config->fdco;

    if (fdiff < 0.0)
    {
        fdiff = -fdiff;
    }

    if (fdiff <= SMOOTH_DELTA && Si570_FDCO_InRange(fdco))
    {
        new_config->rfreq = fdco / (float64_t)os.fxtal_calc;
        new_config->fdco = cur_config->fdco; // 因为我们只做小步长调整，fdco 保持不变，以便我们能监控 ±3500 ppm 规则
        new_config->n1 = cur_config->n1;
        new_config->hsdiv = cur_config->hsdiv;

        retval = true;
    }
    return retval;
}


/**
 * @brief 为目标频率查找完整的分频器配置（HS_DIV + N1 + RFREQ）
 * @param config 输入输出结构体：freq 为目标频率（输入），其余字段为计算结果（输出）
 * @return 找到有效配置返回 true，否则返回 false
 */
static bool Si570_FindConfigForFreq(Si570_FreqConfig* config) {
    uchar   i;
    uint16_t  divider_max, curr_div;
    bool retval = false;

    bool    n1_found = false;
    uint8_t   n1 = 1; // 这是为了消除 gcc 4.9.x 关于未初始化变量的警告
    uint8_t   hsdiv;
    float64_t fdco;

    divider_max = (ushort)floorf(fdco_max / config->freq);
    curr_div    = (ushort)ceilf (fdco_min / config->freq);

    // 对每个可用的 hsdiv 分频系数，计算 n1 的范围
    // 并检查是否存在可接受的 n1（1，以及 2..128 之间的所有偶数）
    // 这最多需要 12 次浮点除法
    // 对于 3.45 到 120 MHz 范围内的频率最多如此
    for(i = 0; i < 6 && n1_found == false; i++)
    {
        hsdiv = hs_div[i];
        uint8_t n1_cand_min = ceilf((float)curr_div / (float)hsdiv);
        uint8_t n1_cand_max = floorf((float)divider_max / (float)hsdiv);

        if ((n1_cand_max >= 1) && (n1_cand_min <= 128) ) {
            if (n1_cand_min <= 1)
            {
                n1 = 1;
                n1_found = true;
            } else {
                n1 = ((n1_cand_min+1)& ~1);
                // 获取最接近的偶数（向大的方向取）
                if (n1 <= n1_cand_max) {
                    n1_found = true;
                }
            }
        }
    }
    if (n1_found) {
        fdco = Si570_GetFDCOForFreq(config->freq,n1,hsdiv);
        if (Si570_FDCO_InRange(fdco)) {
            config->n1 =n1;
            config->hsdiv = hsdiv;
            config->fdco = fdco;
            config->rfreq = fdco / os.fxtal_calc;

            retval = true;
        }
    }
    return retval;
}

/**
 * @brief 将频率配置转换为 Si570 的 6 字节寄存器格式
 * @param config 指向频率配置的指针
 * @param regs 用于存放 6 字节寄存器值的数组
 * @return 成功返回 OSC_OK
 */
static Oscillator_ResultCodes_t Si570_ConfigToRegs(Si570_FreqConfig* config, uint8_t regs[6]) {

    uint32_t   frac_bits;
    uint16_t whole;

    uint8_t n1_regVal = config->n1 - 1;
    uint8_t hsdiv_regVal = config->hsdiv - 4;
    uint8_t i;
    // 根据数据手册，写入的值为 n1 - 1，hsdiv - 4
    Oscillator_ResultCodes_t retval = OSC_OK;

    for(i = 0; i < 6; i++)
    {
        regs[i] = 0;
    }

    regs[0] = (hsdiv_regVal << 5);

    regs[0] = Si570_SetBits(regs[0], 0xE0, (n1_regVal >> 2));
    regs[1] = (n1_regVal & 3) << 6;

    whole = floorf(config->rfreq);
    frac_bits = floorf((config->rfreq - whole) * POW_2_28);

    for(i = 5; i >= 3; i--)
    {
        regs[i] = frac_bits & 0xFF;
        frac_bits = frac_bits >> 8;
    }

    regs[2] = Si570_SetBits(regs[2], 0xF0, (frac_bits & 0xF));
    regs[2] = Si570_SetBits(regs[2], 0x0F, (whole & 0xF) << 4);
    regs[1] = Si570_SetBits(regs[1], 0xC0, (whole >> 4) & 0x3F);

    return retval;
}


/**
 * @brief 将当前寄存器值写入 Si570（根据 is_small 选择小步长或大步长方式），并进行二次校验
 * @param is_small true 表示使用小频率变更方式，false 表示使用大频率变更方式
 * @return 成功返回 OSC_OK，I2C 通信失败返回 OSC_COMM_ERROR，校验失败返回 OSC_ERROR_VERIFY
 */
static Oscillator_ResultCodes_t Si570_WriteRegs(bool is_small) {

    Oscillator_ResultCodes_t retval = OSC_OK;

    if(is_small)
    {
        retval = Si570_SmallFrequencyChange();
    }
    else
    {
        retval = Si570_LargeFrequencyChange();
    }
    if(retval == OSC_OK)
    {

        // 第二次校验 - 我们可能正在发射，因此
        // 如果发生任何 I2C 错误或芯片复位，
        // 停留在启动时的 SI570 频率是绝对不可接受的！
        retval = Si570_VerifyFrequencyRegisters();
    }
    return retval;
}


/**
 * @brief 准备频率变更：计算新的分频器配置并转换为寄存器值
 * @param new_freq 新的目标频率（单位：MHz）
 * @return 成功返回 OSC_OK，无法调谐返回 OSC_TUNE_IMPOSSIBLE
 */
static Oscillator_ResultCodes_t Si570_PrepareChangeFrequency(float64_t new_freq)
{
    Oscillator_ResultCodes_t retval = OSC_OK;
    Si570_FreqConfig* next_config_ptr = &os.next_config;
    Si570_FreqConfig* cur_config_ptr = &os.cur_config;

    next_config_ptr->freq = new_freq;

    os.next_is_small = Si570_FindSmoothRFreqForFreq(cur_config_ptr,next_config_ptr);

    if (os.next_is_small == false && Si570_FindConfigForFreq(next_config_ptr) == false)
    {
        retval = OSC_TUNE_IMPOSSIBLE;
    }
    else
    {
        retval = Si570_ConfigToRegs(next_config_ptr,os.cur_regs);
    }
    return retval;

}

/**
 * @brief 判断下一次准备好的频率步进是否为大步长（需要静音等处理）
 *
 * 需要先调用 Si570_PrepareNextFrequency 才能获得正确信息
 *
 * @return 大步长返回 true，小步长返回 false
 */
static bool Si570_IsNextStepLarge(void)
{
    return os.next_is_small == false;
}

/**
 * @brief 执行已准备好的频率变更。如果 I2C 出现问题，可多次调用
 * @return 成功返回 OSC_OK；I2C 通信失败返回 OSC_COMM_ERROR（在 I2C 速度非常高时可能发生）；
 *         OSC_ERROR_VERIFY 理论上不应再发生
 */
static Oscillator_ResultCodes_t Si570_ChangeToNextFrequency(void)
{
    Oscillator_ResultCodes_t retval = OSC_OK;
    Si570_FreqConfig* next_config_ptr = &os.next_config;
    Si570_FreqConfig* cur_config_ptr = &os.cur_config;

    retval = Si570_WriteRegs(os.next_is_small);

    // TODO：移除这段处理逻辑，因为它几乎可以肯定是由于
    // 对数据手册中小步长的错误解读造成的。
    if (retval == OSC_ERROR_VERIFY && os.next_is_small == true)
    {
        //
        // 有时小变更就是不起作用
        // 原因不明，因此我们执行大步长
        // 来恢复。
        retval = Si570_WriteRegs(false);
    }

    // 如果一切正常，继续更新当前配置
    if (retval == OSC_OK) {
        Si570_CopyConfig(next_config_ptr,cur_config_ptr);
    }
    else
    {
        Si570_ClearConfig(cur_config_ptr);
    }
    return retval;
}



//
// 作者：DF8OE
//
// 启动频率计算子函数
/**
 * @brief 计算 Si570 的启动频率（从当前寄存器值反推）
 */
static void Si570_CalcSufHelper(void)
{
    uchar si_regs[6];
    int hs_div;
    int n1;
    float rsfreq;
    Si570_ReadRegisters(si_regs);
    // 计算启动频率
    rsfreq = (float)((si_regs[5] + (si_regs[4] * 0x100) + (si_regs[3] * 0x10000) + (double)((double)si_regs[2] * (double)0x1000000) + (double)((double)(si_regs[1] & 0x3F) * (double)0x100000000)) / (double)POW_2_28);
    hs_div = (si_regs[0] & 0xE0) / 32 + 4;
    n1 = (si_regs[1] & 0xC0) / 64 + (si_regs[0] & 0x1F) *4 + 1;
    if (n1 %2 != 0 && n1 != 1)
    {
        n1++;
    }
    os.fout = roundf((1142850 * rsfreq) / (hs_div * n1)) / 10000;
}



/**
 * @brief 返回 Si570 的启动频率值，仅在 Si570 初始化后调用
 * @return 启动频率（单位：MHz）
 */
float   Si570_GetStartupFrequency(void)
{
    return os.fout;
}

/**
 * @brief 返回 Si570 的 I2C 地址
 * @return Si570 的 I2C 地址
 */
uint8_t   Si570_GetI2CAddress(void)
{
    return os.si570_address;
}

/**
 * @brief 设置新的 PPM 值，并相应地校正内部使用的晶振频率
 * @param ppm PPM 校正值
 */
static void Si570_SetPPM(float32_t ppm)
{
    os.fxtal_ppm = ppm;
    os.fxtal_calc = os.fxtal + (os.fxtal / (float64_t)1000000.0) * os.fxtal_ppm;
    if (Si570_PrepareChangeFrequency(os.cur_config.freq) == OSC_OK)
    {
        Si570_ChangeToNextFrequency();
    }
}

/**
 * @brief 复位 Si570 配置：调用 RECALL 命令恢复出厂设置，然后重新读取寄存器并计算晶振频率
 * @return 0 表示成功，非 0 表示错误码（1=写失败, 2=读失败, 3=超时, 4=读寄存器失败）
 */
static uint8_t Si570_ResetConfiguration(void)
{
    uint8_t retval = 0;

    short   res;

    ulong   rfreq_frac;
    ulong   rfreq_int;

    uchar   hsdiv_curr;
    uchar   n1_curr;

    // 复位公共变量
    os.fxtal        = FACTORY_FXTAL;
    os.present = false;

    res = UhsdrHw_I2C_WriteRegister(SI570_I2C, os.si570_address, SI570_REG_135, 1, SI570_RECALL);
    if(res != 0)
    {
        retval = 1;
    }
    else
    {
        uint8_t   ret;
        int i = 0;
        do
        {
            res = UhsdrHw_I2C_ReadRegister(SI570_I2C, os.si570_address, SI570_REG_135, 1, &ret);
            if(res != 0)
            {
                retval = 2;
                break;
            }

            i++;

            if(i == 30)
            {
            	retval = 3;
            	break;
            }
        }  while(ret & SI570_RECALL);

        if (retval == 0 && Si570_ReadRegisters(&(os.cur_regs[0])) != 0)
        {
        	retval = 4;
        }
        else
        {
        	hsdiv_curr = ((os.cur_regs[0] & 0xE0) >> 5) + 4;

        	n1_curr = 1 + ((os.cur_regs[0] & 0x1F) << 2) + ((os.cur_regs[1] & 0xC0) >> 6);


        	rfreq_int = (os.cur_regs[1] & 0x3F);
        	rfreq_int = (rfreq_int << 4) + ((os.cur_regs[2] & 0xF0) >> 4);

        	rfreq_frac = (os.cur_regs[2] & 0x0F);
        	rfreq_frac = (rfreq_frac << 8) + os.cur_regs[3];
        	rfreq_frac = (rfreq_frac << 8) + os.cur_regs[4];
        	rfreq_frac = (rfreq_frac << 8) + os.cur_regs[5];

        	float64_t rfreq = rfreq_int + (float64_t)rfreq_frac / POW_2_28;
        	os.fxtal = ((float64_t)os.fout * (float64_t)(n1_curr *hsdiv_curr)) / rfreq;

        	Si570_SetPPM(os.fxtal_ppm);

        	os.cur_config.rfreq = rfreq;
        	os.cur_config.n1 = n1_curr;
        	os.cur_config.hsdiv = hsdiv_curr;
        	os.cur_config.fdco = Si570_GetFDCOForFreq(os.fout,n1_curr,hsdiv_curr);

        	os.present = true;
        }
    }
    return retval;
}

static Oscillator_ResultCodes_t Si570_PrepareNextFrequency(ulong freq, int temp_factor);

/**
 * @brief 检查所有振荡器资源是否可用于切换频率
 *
 * 主要检查 I2C 当前是否正在使用
 * 此函数必须在中断中更改振荡器频率之前调用，
 * 否则可能发生死锁
 *
 * @return 在中断中调用振荡器函数是否安全，安全返回 true
 */
bool Si570_ReadyForIrqCall(void)
{
    return (SI570_I2C->Lock == HAL_UNLOCKED);
}

/**
 * @brief 检查振荡器（Si570）是否存在且可用
 * @return 存在返回 true，不存在返回 false
 */
static bool Oscillator_IsPresent(void)
{
    return os.present;
}

/**
 * @brief 获取振荡器支持的最小频率
 * @return 最小频率（单位：Hz）
 */
static uint32_t Si570_getMinFrequency(void)
{
#ifdef RF_BRD_LAPWING
    return 1240000000L;
#else
    return SI570_HARD_MIN_FREQ/4;
#endif
}

/**
 * @brief 获取振荡器支持的最大频率
 * @return 最大频率（单位：Hz）
 */
static uint32_t Si570_getMaxFrequency(void)
{
#ifdef RF_BRD_LAPWING
    return 1300000000L;
#else
    return SI570_HARD_MAX_FREQ/4;
#endif
}

/**
 * @brief 将外部频率转换为振荡器内部频率（乘以 4，或 Lapwing 板做偏移）
 * @param freq 外部频率（单位：Hz）
 * @return 振荡器内部频率（单位：Hz）
 */
static uint32_t Si570_translateExt2Osc(uint32_t freq)
{
#ifdef RF_BRD_LAPWING
    return freq - 1124500000L;
#else
    return freq * 4;
    // 频率乘以 4，因为我们使用约翰逊计数器生成相位时钟
#endif
}

/** @brief Si570 使用分立晶振,其参考频率随温度漂移,
 *         因此支持由软件 TCXO + MCP9801 外部温度传感器进行补偿
 *  @return 始终返回 true
 */
static bool Si570_SupportsSoftTcxo(void)
{
	return true;
}

const OscillatorInterface_t osc_si570 =
{
		.init = Si570_Init,
		.isPresent = Oscillator_IsPresent,
		.setPPM = Si570_SetPPM,
		.supportsSoftTcxo = Si570_SupportsSoftTcxo,
		.prepareNextFrequency = Si570_PrepareNextFrequency,
		.changeToNextFrequency = Si570_ChangeToNextFrequency,
		.isNextStepLarge = Si570_IsNextStepLarge,
		.readyForIrqCall = Si570_ReadyForIrqCall,
		.name = "Si570",
		.type = OSC_SI570,
		.getMinFrequency = Si570_getMinFrequency,
		.getMaxFrequency = Si570_getMaxFrequency,
};


/**
 * @brief 初始化 Si570 振荡器：探测 I2C 地址、复位配置、检测启动频率、设置基址寄存器
 */
void Si570_Init(void)
{

	os.base_reg = 13;	// 先用寄存器 13+ 测试 7ppm 的 SI570
	uchar dummy;

	// 检测 SI570 的硬件地址
	os.si570_address = (0x55 << 1);
	if(UhsdrHw_I2C_ReadRegister(SI570_I2C,os.si570_address, (os.base_reg),1, &dummy) != 0)
	{
		os.si570_address = (0x50 << 1);
	}


	if (UhsdrHw_I2C_DeviceReady(SI570_I2C,os.si570_address) == HAL_OK)
	{
		// 确保所有内容已清零并处于初始状态
		Si570_ResetConfiguration();
		Si570_CalcSufHelper();

		if(os.fout > 39.2 && os.fout < 39.3)
		{
			// 这是 20 或 50 ppm 的器件，使用寄存器 7+
			os.base_reg = 7;
			Si570_CalcSufHelper();
		}

		// 所有已知的启动频率
		static const float suf_table[] =
		{
				10,
				10.356,
				14.05,
				14.1,
				15,
				16.0915,
				22.5792,
				34.285,
				56.32,
				63,
				76.8,
				100,
				122,
				125,
				156.25,
				0
		};
		// 测试启动频率是否已知
		for (int i = 0; suf_table[i] != 0; i++)
		{
			float test = os.fout - suf_table[i];
			if (test < 0)
			{
				test = -test;
			}
			if (test < 0.2)
			{
				os.fout = suf_table[i];
				break;
			}
		}

		// 我们稍等一下，然后再次复位
		HAL_Delay(40);
		Si570_ResetConfiguration();
	}
	osc = os.present?&osc_si570:NULL;
}

/**
 * @brief 为下一次频率变更准备所有必要信息
 * @param freq 本振要调谐到的频率（单位：Hz）
 * @param temp_factor SoftTCXO 代码计算出的温度校正值，用于将 Si570 虚拟为一个 TCXO
 *
 * @return 如果完全无法调谐到目标频率（多种原因）返回 OSC_TUNE_IMPOSSIBLE；
 *         如果可以调谐且在规格范围内返回 OSC_OK；
 *         如果可以调谐但超出规格范围返回 OSC_TUNE_LIMITED
 */
static Oscillator_ResultCodes_t Si570_PrepareNextFrequency(ulong freq, int temp_factor)
{
    Oscillator_ResultCodes_t retval = OSC_TUNE_IMPOSSIBLE;

    if (osc->isPresent() == true) {
        float64_t  freq_calc, temp_scale;

        freq_calc = Si570_translateExt2Osc(freq);

        temp_scale = ((float64_t)temp_factor)/14000000.0;
        // 计算温度校正的比例因子（以 14.000 MHz 为参考）

        freq_calc *= (1 + temp_scale);  // 按温度校正因子重新缩放

        // 当调谐频率超出 SI570 硬极限时，不执行调谐
        if (freq_calc <= SI570_HARD_MAX_FREQ && freq_calc >= SI570_HARD_MIN_FREQ)
        {
            // 在已知工作规格范围内调谐
            retval = Si570_PrepareChangeFrequency(freq_calc/((float64_t)1000000.0));
            if ((freq_calc > SI570_MAX_FREQ  || freq_calc < SI570_MIN_FREQ))
            {
                // 超出官方规格但已知可用
                if (retval == OSC_OK)
                {
                    retval = OSC_TUNE_LIMITED;
                }
            }
        }
    }
    return retval;
}
