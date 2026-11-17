/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **            一款用于基于 STM32 的 SDR 收发机的功能强大的固件                  **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  File name:                                                                     **
 **  Description:                                                                   **
 **  Last Modified:                                                                 **
 **  Licence:		GNU GPLv3                                                      **
 ************************************************************************************/

// 公共头文件
#include <assert.h>
#include "radio_management.h"
#include "cb_state.h"
#include "cb_control.h"
#include "profiling.h"
#include "adc.h"

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <soft_tcxo.h>

#include "uhsdr_hw_i2c.h"

// SI570 控制
#include "osc_interface.h"
#include "codec.h"
#include "audio_driver.h"
#include "audio_management.h"

#include "cat_driver.h"
#include "ui_spectrum.h"


#include "ui_configuration.h"
#include "ui_menu.h"  // 用于 CONFIG_160M_FULL_POWER_ADJUST 等
#include "ui_driver.h" // 用于 SWR_MIN_CALC_POWER

#include "config_storage.h"

#include "cw_gen.h"

#include "cw_decoder.h"

#include "psk.h"
#include "rtty.h"
#include "uhsdr_digi_buffer.h"

#include "audio_nr.h"

#define SWR_SAMPLES_SKP             1   //5000
#define SWR_SAMPLES_CNT             5//10
#define SWR_ADC_FULL_SCALE          4095    // A/D 转换器的满量程（4095 = 10 位）
#define SWR_ADC_VOLT_REFERENCE          3.3     // A/D 的标称基准电压。精确值由菜单项校准！（可能是 "FWD/REV ADC Cal."）
//
// 极低功率（<75 毫瓦）电平的计算系数。输入电压超过约 0.07 伏时切勿使用这些系数！
//
#define LOW_RF_PWR_COEFF_A          -0.0338205168744131     // 常数项（偏移）
#define LOW_RF_PWR_COEFF_B          5.02584652062682        // "b" 系数（对应 x）
#define LOW_RF_PWR_COEFF_C          -106.610490958242       // "c" 系数（对应 x^2）
#define LOW_RF_PWR_COEFF_D          853.156505329744        // "d" 系数（对应 x^3）
//
// 较高功率电平（>50 毫瓦）的计算系数。实际上低至约 25 毫瓦时依然适用。
//
#define HIGH_RF_PWR_COEFF_A         0.01209 //0.0120972709513557        // 常数项（偏移）
#define HIGH_RF_PWR_COEFF_B         0.8334  //0.833438917330908     // "b" 系数（对应 x）
#define HIGH_RF_PWR_COEFF_C             1.569   //1.56930042559198      // "c" 系数（对应 x^2）

#define LOW_POWER_CALC_THRESHOLD        0.05    // 传感器电压低于此值时使用"低功率"计算，高于此值时使用高功率计算


// SWR/功率表
SWRMeter                    swrm;

// ------------------------------------------------
// 频率公共变量
DialFrequency               df;

//
// 波段定义
//
//
// 首先定义各个单独的波段
static const BandInfo bi_2200m_all =   { .tune = 135700,       .size = 2100,       .name = "2200m", BAND_MODE_2200};
static const BandInfo bi_630m_all =    { .tune = 472000,       .size = 7000,       .name = "630m",  BAND_MODE_630};
static const BandInfo bi_160m_all =    { .tune = 1810000,      .size = 190000,     .name = "160m",  BAND_MODE_160};
static const BandInfo bi_80m_r1 =      { .tune = 3500000,      .size = 300000,     .name = "80m",   BAND_MODE_80};
static const BandInfo bi_80m_r2 =      { .tune = 3500000,      .size = 500000,     .name = "80m",   BAND_MODE_80};
static const BandInfo bi_80m_r3 =      { .tune = 3500000,      .size = 400000,     .name = "80m",   BAND_MODE_80};
static const BandInfo bi_60m_gen =     { .tune = 5250000,      .size = 200000,     .name = "60m",   BAND_MODE_60};
static const BandInfo bi_40m_r1 =      { .tune = 7000000,      .size = 200000,     .name = "40m",   BAND_MODE_40};
static const BandInfo bi_40m_r2_3 =    { .tune = 7000000,      .size = 300000,     .name = "40m",   BAND_MODE_40};
static const BandInfo bi_30m_all =     { .tune = 10100000,     .size = 50000,      .name = "30m",   BAND_MODE_30};
static const BandInfo bi_20m_all =     { .tune = 14000000,     .size = 350000,     .name = "20m",   BAND_MODE_20};
static const BandInfo bi_17m_all =     { .tune = 18068000,     .size = 100000,     .name = "17m",   BAND_MODE_17};
static const BandInfo bi_15m_all =     { .tune = 21000000,     .size = 450000,     .name = "15m",   BAND_MODE_15};
static const BandInfo bi_12m_all =     { .tune = 24890000,     .size = 100000,     .name = "12m",   BAND_MODE_12};
static const BandInfo bi_10m_all =     { .tune = 28000000,     .size = 1700000,    .name = "10m",   BAND_MODE_10};
static const BandInfo bi_6m_r2_3 =     { .tune = 50000000,     .size = 4000000,    .name = "6m",    BAND_MODE_6};
static const BandInfo bi_4m_gen =      { .tune = 70000000,     .size = 500000,     .name = "4m",    BAND_MODE_4};
static const BandInfo bi_2m_r1 =       { .tune = 144000000,    .size = 2000000,    .name = "2m",    BAND_MODE_2};
static const BandInfo bi_2m_r2_3 =     { .tune = 144000000,    .size = 4000000,    .name = "2m",    BAND_MODE_2};
static const BandInfo bi_70cm_r1 =     { .tune = 430000000,    .size = 10000000,   .name = "70cm",  BAND_MODE_70};
static const BandInfo bi_70cm_r2_3 =   { .tune = 430000000,    .size = 20000000,   .name = "70cm",  BAND_MODE_70};
static const BandInfo bi_23cm_all =    { .tune = 1240000000,   .size = 60000000,   .name = "23cm",  BAND_MODE_23};

static const BandInfo bi_160m_r3_thai ={ .tune = 1800000,      .size = 200000,     .name = "160m",  BAND_MODE_160};
static const BandInfo bi_80m_r3_thai = { .tune = 3500000,      .size = 100000,     .name = "80m",   BAND_MODE_80};
static const BandInfo bi_2m_r3_thai =  { .tune = 144000000,    .size = 3000000,    .name = "2m",    BAND_MODE_2};
static const BandInfo bi_60m_rx =     { .tune = 5250000,      .size = 200000,     .name = "60m",   .band_mode = BAND_MODE_60, .rx_only = true };
static const BandInfo bi_gen_all =     { .tune = 0,            .size = 0,          .name = "Gen",   BAND_MODE_GEN};

// 下面我们从上面定义的各波段中，为每个区域组合出一套波段
// 为了向后兼容，我们提供了原始的波段集合，
// 即三个 IARU 区域中波段最大范围的合集
// 重要提示：当前列表中波段的顺序固定为 BAND_MODE_xxx 的顺序（从低到高）
// TODO: 将该列表改为按频率排序
static const BandInfo *bandInfo_combined[MAX_BAND_NUM] = 
{
    &bi_80m_r2,
    &bi_60m_gen,
    &bi_40m_r2_3,
    &bi_30m_all,
    &bi_20m_all,
    &bi_17m_all,
    &bi_15m_all,
    &bi_12m_all,
    &bi_10m_all,
    &bi_6m_r2_3,
    &bi_4m_gen,
    &bi_2m_r2_3,
    &bi_70cm_r2_3,
    &bi_23cm_all,
    &bi_2200m_all,
    &bi_630m_all,
    &bi_160m_all,
    &bi_gen_all,
};

static const BandInfo* bandInfo_region1[MAX_BAND_NUM] =
{
        &bi_80m_r1,
        &bi_60m_gen, // 应覆盖所有区域
        &bi_40m_r1,
        &bi_30m_all,
        &bi_20m_all,
        &bi_17m_all,
        &bi_15m_all,
        &bi_12m_all,
        &bi_10m_all,
        &bi_6m_r2_3,
        &bi_4m_gen,
        &bi_2m_r1,
        &bi_70cm_r1,
        &bi_23cm_all,
        &bi_2200m_all,
        &bi_630m_all,
        &bi_160m_all,
        &bi_gen_all,
};

static const BandInfo* bandInfo_region2[MAX_BAND_NUM] =
{
        &bi_80m_r2,
        &bi_60m_gen, // 应覆盖所有区域
        &bi_40m_r2_3,
        &bi_30m_all,
        &bi_20m_all,
        &bi_17m_all,
        &bi_15m_all,
        &bi_12m_all,
        &bi_10m_all,
        &bi_6m_r2_3,
        &bi_4m_gen,
        &bi_2m_r2_3,
        &bi_70cm_r2_3,
        &bi_23cm_all,
        &bi_2200m_all,
        &bi_630m_all,
        &bi_160m_all,
        &bi_gen_all,
};

static const BandInfo* bandInfo_region3[MAX_BAND_NUM] =
{
        &bi_80m_r3,
        &bi_60m_gen, // 应覆盖所有区域
        &bi_40m_r2_3,
        &bi_30m_all,
        &bi_20m_all,
        &bi_17m_all,
        &bi_15m_all,
        &bi_12m_all,
        &bi_10m_all,
        &bi_6m_r2_3,
        &bi_4m_gen,
        &bi_2m_r2_3,
        &bi_70cm_r2_3,
        &bi_23cm_all,
        &bi_2200m_all,
        &bi_630m_all,
        &bi_160m_all,
        &bi_gen_all,
};

static const BandInfo* bandInfo_region3_thai[MAX_BAND_NUM] =
{
        &bi_80m_r3_thai,
        &bi_60m_rx, // 应覆盖所有区域
        &bi_40m_r1,
        &bi_30m_all,
        &bi_20m_all,
        &bi_17m_all,
        &bi_15m_all,
        &bi_12m_all,
        &bi_10m_all,
        &bi_6m_r2_3,
        &bi_4m_gen,
        &bi_2m_r3_thai,
        &bi_70cm_r2_3,
        &bi_23cm_all,
        &bi_2200m_all,
        &bi_630m_all,
        &bi_160m_r3_thai,
        &bi_gen_all,
};

// 最后，将所有波段集合列入一张表，并为菜单显示命名
const BandInfoSet bandInfos[] =
{
        { bandInfo_combined, "R1+2+3" },
        { bandInfo_region1,  "Region 1" },
        { bandInfo_region2,  "Region 2" },
        { bandInfo_region3,  "Region 3" },
        { bandInfo_region3_thai,  "Thailand" },
};

const int BAND_INFO_SET_NUM = sizeof(bandInfos)/sizeof(BandInfoSet);

BandInfo_c **bandInfo = bandInfo_combined;

uint8_t bandinfo_idx; // 默认初始化为 0 即可

/**
 * 根据频段存储器索引查找对应的频段信息。
 * 这样 VFO 频段存储就无需与频段信息严格同序。
 *
 * @param new_band_index 频段模式索引
 * @return 与给定索引匹配的频段；若未找到则返回当前频段信息
 */
const BandInfo* RadioManagement_GetBandInfo(uint8_t new_band_index)
{
    const BandInfo* bi = ts.band;

    for (int idx = 0; idx < MAX_BANDS; idx ++)
    {
        if (bandInfo[idx]->band_mode == new_band_index)
        {
            bi = bandInfo[idx];
            break;
        }
    }
    return bi;
}

// 该结构必须与 power_level_t 中条目的顺序一致！
static const power_level_desc_t mchf_rf_power_levels[] =
{
        { .id = PA_LEVEL_FULL,   .mW = 0,    }, // 用 0 表示最大功率
        { .id = PA_LEVEL_HIGH,   .mW = 5000, },
        { .id = PA_LEVEL_MEDIUM, .mW = 2000, },
        { .id = PA_LEVEL_LOW,    .mW = 1000, },
        { .id = PA_LEVEL_MINIMAL,.mW =  500, },
};


const pa_power_levels_info_t mchf_power_levelsInfo =
{
        .levels = mchf_rf_power_levels,
        .count = sizeof(mchf_rf_power_levels)/sizeof(*mchf_rf_power_levels),
};

#ifdef RF_BRD_MCHF
const pa_info_t mchf_pa =
{
        .name  = "mcHF PA",
        .reference_power = 5000.0,
        .max_freq = 32000000,
        .min_freq =  1800000,
        .max_am_power = 2000,
        .max_power = 10000,
};
#endif  // RF_BRD_MCHF


#ifdef RF_BRD_LAPWING
const pa_info_t mchf_pa =
{
        .name  = "Lapwing PA",
        .reference_power = 5000.0,
        .max_freq = 1300 * 1000000,
        .min_freq = 1240 * 1000000,
        .max_am_power = 2000,
        .max_power = 20000,
};
#endif // LAPWING



// 以下描述表必须按 radio_management.h 中枚举 digital_modes_t 的顺序排列
// 该表存放在闪存中（由于 const 修饰），不可写入
// 如需按模式存放运行数据 [可读/可写]，请使用另一张按模式排序的表
const digital_mode_desc_t digimodes[DigitalMode_Num_Modes] =
{
    { "DIGITAL" , true },
    { ""        , false },   /* 保留:原 FreeDV 的编号,界面上不可选 */
    { "RTTY"    , true },
    { "BPSK"    , true },
};

static void RadioManagement_SetCouplingForFrequency(uint32_t freq);
static void RadioManagement_SetHWFiltersForFrequency(uint32_t freq);


/**
 * @brief 返回给定收发状态下"真实"的频率搬移模式。实际模式可能因调制需求而与配置值不同
 *
 * @param txrx_mode 收发模式（RX/TX）
 * @param dmod_mode 解调模式
 * @param iq_freq_mode 已配置的 IQ 频率搬移模式
 * @return 实际使用的频率搬移模式
 */
uint32_t RadioManagement_GetRealFreqTranslationMode(uint32_t txrx_mode, uint32_t dmod_mode, uint32_t iq_freq_mode)
{
    uint32_t retval = iq_freq_mode;
    if (dmod_mode == DEMOD_CW && txrx_mode == TRX_MODE_TX)
    {
        retval = FREQ_IQ_CONV_MODE_OFF;
    }
    return retval;
}


/**
 * @brief 启用或停用数字编解码器（或恢复模拟方式）
 * @param codec 编解码器编号（0 表示模拟语音）
 * @param enableCodec 是否启用数字编解码器
 */
void RadioManagement_ChangeCodec(uint32_t codec, bool enableCodec)
{
    // codec == 0 -> 模拟语音
    // 其他所有编解码器 -> 数字编解码器
    (void)enableCodec;   // FreeDV 移除后不再有独立的编解码器使能状态
    ts.digital_mode = codec;
}







/**
 * 返回需要对标准信号电平（该电平对应 PA_REFERENCE_POWER 输出）施加的缩放系数，
 * 以便输出所请求的功率。
 * @param powerMw 请求的功率，单位 mW。若 mW <= 0.0 则返回缩放系数 1
 * @return 缩放系数（增益）
 */
float32_t RadioManagement_CalculatePowerFactorScale(float32_t powerMw)
{
    float32_t retval = 1.0;
    if (powerMw > 0)
    {
        retval = sqrtf(powerMw / mchf_pa.reference_power);
    }
    return retval;
}

/**
 * @brief 设置指定频段的发射功率系数
 *
 * 依赖的全局变量: ts.pwr_adj, ts.power_level, df.tune_old, ts.flags2 & FLAGS2_LOW_BAND_BIAS_REDUCE
 *                 (带外时还调用 RadioManagement_GetClosestBand,间接依赖 ts.band 的推导规则)
 * 影响的全局变量:    ts.tx_power_factor
 * @param band 频段信息
 * @param power 请求的功率（mW），0 表示全功率
 * @return 若功率系数值与之前不同则返回 true
 */
static bool RadioManagement_SetBandPowerFactor(const BandInfo* band, int32_t power)
{
    float32_t   pf_bandvalue;    // 用作功率输出缩放百分比的暂存变量

    if (RadioManagement_IsGenericBand(band)) // 当前位于发射波段之外
    {
        // ---- 带外发射的功率系数:采用"最近业余波段"的校准值 ----
        // 上游 UHSDR 在这里用的是"80m 与 10m 两个点做线性插值/外推"的粗糙近似,
        // 并在注释里自称 FIXME。本项目已改为:
        //   ts.band 恒等于"离当前频率最近的业余波段"(见 UiDriver_DisplayBandForFreq),
        //   即频率与波段设置已经一一对应,那么带外的功率系数理应跟随同一个最近波段。
        // 好处:
        //   1) 与带内完全一致,跨越波段边界时输出功率连续,不会跳变;
        //   2) 不再在 1.8MHz / 32MHz 两端做外推(原算法取 80m 的 tune 1.813MHz 作
        //      freq_min,因此 160m 的校准值在原算法中根本用不到);
        //   3) 每个波段有自己的 PA 校准值,用最近波段比跨 26MHz 插值更接近实际增益。
        // 注意:这只影响功率系数(校准值),是否允许带外发射由 FLAGS1_TX_OUTSIDE_BANDS
        //       在 RadioManagement_SetPowerLevel() 中决定。
        const BandInfo* closest = RadioManagement_GetClosestBand(df.tune_old);

        pf_bandvalue = ts.pwr_adj[power == 0?ADJ_FULL_POWER:ADJ_REF_PWR][closest->band_mode];
        pf_bandvalue /= RadioManagement_IsPowerFactorReduce(df.tune_old)? 400: 100;
    }
    else
    {
        pf_bandvalue = ts.pwr_adj[power == 0?ADJ_FULL_POWER:ADJ_REF_PWR][band->band_mode];
        pf_bandvalue /= RadioManagement_IsPowerFactorReduce(df.tune_old)? 400: 100;
    }

    float32_t power_factor_scale = 1.0 ;
    // 如有必要，现在将功率重新缩放到基准功率以下的电平（即对 mcHF 而言小于 5 瓦）。
    if (power != 0)
    {
        power_factor_scale = RadioManagement_CalculatePowerFactorScale(power);
    }

    float32_t power_factor = pf_bandvalue * power_factor_scale;

    // 对功率系数设置硬性上限，否则可能会使 PA 部分过载

    const float32_t old_pf = ts.tx_power_factor;

    ts.tx_power_factor =
            (power_factor > TX_POWER_FACTOR_MAX_INTERNAL) ?
            TX_POWER_FACTOR_MAX_INTERNAL : power_factor;

    ts.power_modified |=  (power_factor == 0 || ts.tx_power_factor != power_factor);

    return ts.tx_power_factor != old_pf;
}

/**
 * CB 的功率系数:以该调制 FULL 时的实测输出(CbPower_FullMw)为基准,按 sqrt(目标/实测) 缩小。
 * 不走 SDR 的"5 W 基准点"换算:各调制(FM 恒包络 / SSB 峰值)在同一系数下输出不同,以 FULL 实测为准最直接。
 * @param target_mw 目标功率(mW,峰值表基准);0 或不低于实测 FULL = 直接发 FULL
 * @return 系数是否变化
 */
static bool RadioManagement_SetCbPowerFactor(const BandInfo* band, uint32_t target_mw)
{
    const float32_t old_pf = ts.tx_power_factor;
    const uint32_t full_mw = CbPower_FullMw();

    (void)RadioManagement_SetBandPowerFactor(band, 0);     /* FULL 的系数(含封顶) */
    if (target_mw != 0 && target_mw < full_mw)
    {
        ts.tx_power_factor *= sqrtf((float32_t)target_mw / (float32_t)full_mw);
    }
    return ts.tx_power_factor != old_pf;
}

/**
 * 判断当前活动的调制/收发模式在发射期间是否能产生侧音。
 * RX 和 TX 期间均可调用。
 *
 * @return 若所选调制模式允许使用侧音则返回 true
 */
bool RadioManagement_UsesTxSidetone()
{
    return ts.dmod_mode == DEMOD_CW || is_demod_rtty() || is_demod_psk() || (ts.tune && !ts.iq_freq_mode);
}

/**
 * @brief API 函数，实现更改功率电平（含滤波器更改）的应用逻辑
 *
 *
 * @param band 当前频段信息
 * @param power_level 请求的功率电平（PA_LEVEL 常量）。无效值不会被接受
 * @returns 若功率电平已更改则返回 true，否则返回 false
 */
bool RadioManagement_SetPowerLevel(const BandInfo* band, power_level_t power_level)
{
    bool retval = false;
    bool power_modified = false;

    if (g_app_mode == APP_MODE_CB && band != NULL)
    {
        // CB 模式:功率由制式/信道/模式的法规上限和 H/L 档决定(CbPower_TargetMw),
        // 与 SDR 的功率档无关。因此:
        //  - 不套用 SDR 的 AM 2 W 软封顶,也不走"带外发射"的 5 mW 分支
        //    (27 MHz 不在业余波段内,但 CB 信道本身就是许可的发射频率);
        //  - 不写 ts.power_level,它属于 SDR 的存档配置,CB 不得改动。
        const int32_t power = (int32_t)CbPower_TargetMw();     // 0 = FULL
        const bool pf_change = RadioManagement_SetCbPowerFactor(band, (uint32_t)power);
        if (pf_change || power != ts.power || ts.power_modified)
        {
            retval = true;
            ts.power = power;
            ts.power_modified = false;
            if (RadioManagement_UsesTxSidetone())
            {
                Codec_TxSidetoneSetgain(ts.txrx_mode);
            }
        }
        return retval;
    }

    int32_t power = power_level < mchf_power_levelsInfo.count ? mchf_power_levelsInfo.levels[power_level].mW : -1;

    if (power != -1 && band != NULL)
    {
        if (RadioManagement_IsGenericBand(band))
        {
            // ---- 带外(Gen)发射:功率限制已解除,但保留警告 ----
            // 上游 UHSDR 在此把请求功率硬钳到 50mW,导致带外只能"象征性"发射。
            // 本项目按用户要求解除该限制:
            //   开关 ON  -> 不再改动 power,按用户选择的功率等级正常输出;
            //   开关 OFF -> 仍然给 5mW(实际上等于禁止带外发射),维持原有安全语义。
            // 两种情况下都保持 power_modified = true,它不再表示"功率被调低了",
            // 而是表示"当前发射条件非标准,请注意"。显示端据此把 PW_IND 画成橙底:
            //   ui_driver.c 的 UiDriver_DisplayPowerLevel() -> bg_clr = Orange。
            // 千万不要因为"功率没被改"就把 power_modified 置 false,否则橙底警告会消失。
            // 警告:带外发射请勿接天线,务必使用假负载!
            if(ts.flags1 & FLAGS1_TX_OUTSIDE_BANDS)
            {
                power_modified = true;    // 仅作橙底提示,不修改 power
            }
            else
            {
                power = 5; // 5mW,在误调用本函数时使用极低的功率值
                power_modified = true;
            }
        }

        if(ts.dmod_mode == DEMOD_AM)                // 处于 AM 模式？
        {
            if(power > mchf_pa.max_am_power || power == 0)     // 是，功率超过 AM 限制？
            {
                power = mchf_pa.max_am_power;  // 强制保持 AM 限制
                power_modified = true;
            }
        }
        else if(power > mchf_pa.reference_power)
        {
            power = 0; //  0 == 全功率
            power_level = PA_LEVEL_FULL;
        }


        // 计算发射功率系数 - 查看功率是否有变化
        bool pf_change = RadioManagement_SetBandPowerFactor(band, power);

        if (pf_change == true || power != ts.power || ts.power_level != power_level || ts.power_modified != power_modified)
        {
            retval = true;
            ts.power_level = power_level;
            ts.power = power;
            ts.power_modified = power_modified;

            if (RadioManagement_UsesTxSidetone())
            {
                Codec_TxSidetoneSetgain(ts.txrx_mode);
            }
        }
    }

    return retval;
}

/**
 * @brief 开启或关闭调谐（TUNE）模式
 * @param tune true 进入调谐，false 退出调谐
 * @return 若当前处于发射（调谐）状态则返回 true
 */
bool RadioManagement_Tune(bool tune)
{
    bool retval = tune;
    if(RadioManagement_IsTxDisabled() == false &&  (ts.dmod_mode != DEMOD_SAM))
    {
        if(tune)
        {
            if(ts.tune_power_level != PA_LEVEL_TUNE_KEEP_CURRENT)
            {
                ts.power_temp  = ts.power_level;             //保存发射电平并设置调谐电平
                ts.power_level = ts.tune_power_level;
            }

            RadioManagement_SwitchTxRx(TRX_MODE_TX,true);
            // 调谐开启，这同时会把功率更新为
            // 我们临时更改的电平

            retval = (ts.txrx_mode == TRX_MODE_TX);
        }
        else
        {
            RadioManagement_SwitchTxRx(TRX_MODE_RX,true);                // 调谐关闭
            if(ts.tune_power_level != PA_LEVEL_TUNE_KEEP_CURRENT)
            {
                RadioManagement_SetPowerLevel(RadioManagement_GetBand(df.tune_new), ts.power_temp);
            }

            retval = (ts.txrx_mode == TRX_MODE_TX); // 不再处于调谐状态
        }
    }
    else
    {
        retval = false;    // AM 或 FM 模式下，或发射被禁用时，没有 TUNE 模式！
    }
    return retval;
}

/**
 * @returns CW 模式下已调谐频率相对拨盘频率的偏移量，单位 Hz
 */
int32_t RadioManagement_GetCWDialOffset()
{

    int32_t retval = 0;

    switch(ts.cw_offset_mode)
    {
    case CW_OFFSET_USB_SHIFT:    // 是 - USB？
    case CW_OFFSET_LSB_SHIFT:   // LSB？
    case CW_OFFSET_AUTO_SHIFT:  // 自动模式？检查标志位
        if(ts.cw_lsb)
        {
            retval += ts.cw_sidetone_freq;          // 之前是 LSB - 加上侧音量
        }
        else
        {
            retval -= ts.cw_sidetone_freq;          // 之前是 USB - 减去侧音量
        }
    }

    return retval;
}

/**
 * @brief 若模式参数表明将在零中频（而非偏移频率）发射则返回 true
 * @param dmod_mode 解调模式
 * @param digital_mode 数字模式
 */
bool RadioManagement_IsTxAtZeroIF(uint8_t dmod_mode, uint8_t digital_mode)
{
    return  (
                dmod_mode == DEMOD_CW ||
                (dmod_mode == DEMOD_DIGI &&
                    (
                            is_demod_psk()
#ifdef USE_RTTY_PROCESSOR
                            || is_demod_rtty()
#endif
                    )
                )
             );
}
/**
 * @brief 将拨盘频率换算为实际需要设置的调谐（LO）频率，包含 CW 偏移、频率搬移和 RIT 等修正
 * @param dial_freq 拨盘频率
 * @param txrx_mode 收发模式（RX/TX）
 * @return 调谐频率，单位 Hz
 */
uint32_t RadioManagement_Dial2TuneFrequency(const uint32_t dial_freq, uint8_t txrx_mode)
{
    uint32_t tune_freq = dial_freq;

    //
    // 在 "CW OFFSET" 模式下，对 LO 施加 "Icom" 式的频率偏移。（显示频率同样被偏移！）
    if(ts.dmod_mode == DEMOD_CW)            // 处于 CW 模式？
    {
        tune_freq += RadioManagement_GetCWDialOffset();
    }


    // 当 RX/TX 频率搬移有效、且当前不是在不使用频率搬移的模式下发射时，偏移拨盘频率，
    // 这样可以用生成的 I 或 Q 通道作为音频侧音，
    // 目前适用于 RTTY、FreeDV、CW、BPSK
    if(txrx_mode != TRX_MODE_TX || RadioManagement_IsTxAtZeroIF(ts.dmod_mode, ts.digital_mode) == false)
    {
        tune_freq += AudioDriver_GetTranslateFreq();
    }

    // 额外的调谐操作
    if(txrx_mode == TRX_MODE_RX)
    {
        tune_freq += (ts.rit_value*20); // 接收时加上 RIT
    }

    return tune_freq;
}

/**
 * @brief 关闭 PA 偏置以静音 HF 输出（即使 PTT 处于按下状态）
 * 使用此方法后，无论主偏置开关处于何种设置（该开关直接连接 PTT 硬件信号），
 * PA 都会被有效静音。
 * 用于抑制收/发与发/收切换期间信号路径重构产生的噪声
 */
void RadioManagement_DisablePaBias()
{
    Board_SetPaBiasValue(0);
}

/**
 * @brief 按请求值重新计算并设置 PA 偏置
 *
 * 请注意，在 mcHF 上，仅当 PTT 硬件信号有效时偏置才会施加
 * （由 MchfBoard_EnableTXSignalPath() 控制）
 */
void RadioManagement_SetPaBias()
{

    uint32_t   calc_var;

    if((ts.pa_cw_bias) && (ts.dmod_mode == DEMOD_CW))       // CW 的 PA 偏置非零且当前处于 CW 模式？
    {
        calc_var = ts.pa_cw_bias;       // 使用 CW 模式专用的偏置设置
    }
    else
    {
        calc_var = ts.pa_bias;      // 使用"默认"偏置设置
    }
    calc_var = calc_var *2 + BIAS_OFFSET;

    if(calc_var > 255)
    {
        calc_var = 255;
    }
    Board_SetPaBiasValue(calc_var);
}


/**
 * @brief 将本振（LO）更改到由拨盘频率换算出的调谐频率
 * @param force_update 是否强制更新
 * @param dial_freq 拨盘频率
 * @param txrx_mode 收发模式
 * @return 若频率更改已成功执行（无待处理）则返回 true
 */
bool RadioManagement_ChangeFrequency(bool force_update, uint32_t dial_freq,uint8_t txrx_mode)
{
    // 其余部分都使用主 VFO 频率
    // uint32_t    tune_freq;
    bool lo_change_pending = false;

    // 计算实际的调谐频率
    ts.tune_freq_req = RadioManagement_Dial2TuneFrequency(dial_freq, txrx_mode);

    if((ts.tune_freq != ts.tune_freq_req) || df.temp_factor_changed || force_update )  // 频率未变化且未请求刷新显示？？
    {

        if(ts.sysclock-ts.last_tuning > 5 || ts.last_tuning == 0)     // 防止因频率变化过快导致 SI570 崩溃
        {
            Oscillator_ResultCodes_t lo_prep_result = osc->prepareNextFrequency(ts.tune_freq_req, df.temp_factor);
            // 若要执行大幅度步进，先检查并静音输出
            if(osc->isNextStepLarge() == true)     // 调谐是否需要执行一个大幅度的步进？
            {
                // 18 略大于 10ms（15 == 10ms），这是 Si570 改变频率所需的最长时间
                if (ts.audio_dac_muting_buffer_count < 18)
                {
                    ts.audio_dac_muting_buffer_count = 18;
                }
                if (ts.audio_processor_input_mute_counter < 18)
                {
                    ts.audio_processor_input_mute_counter = 18;
                }
            }

            ts.last_tuning = ts.sysclock;


            ts.last_lo_result  = lo_prep_result;

            Oscillator_ResultCodes_t lo_exec_result = OSC_TUNE_IMPOSSIBLE;
            if (lo_prep_result != OSC_TUNE_IMPOSSIBLE)
            {
                // 设置频率
                lo_exec_result = osc->changeToNextFrequency();
            }

            // 若出现 i2c 错误或校验错误，我们有机会修复，因此将其标记为
            // 未执行；其他所有情况下，我们认为更改已完成（但可能会阻止发射）
            if (lo_exec_result != OSC_COMM_ERROR && lo_exec_result != OSC_ERROR_VERIFY)
            {
                df.temp_factor_changed = false;
                ts.tune_freq = ts.tune_freq_req;        // 频率变化已生效 - 更新变化检测器
                // 保存当前频率
                df.tune_old = dial_freq;
            }
            else
            {
                ts.last_lo_result = lo_exec_result;
            }

            if (ts.last_lo_result == OSC_OK || ts.last_lo_result == OSC_TUNE_LIMITED)
            {

                ts.tx_disable &= ~TX_DISABLE_OUTOFRANGE;
            }
            else
            {
                ts.tx_disable |= TX_DISABLE_OUTOFRANGE;
            }

            uint32_t tune_freq_real = ts.tune_freq;

            RadioManagement_SetCouplingForFrequency(tune_freq_real);    // 调整功率表的耦合系数
            RadioManagement_SetHWFiltersForFrequency(tune_freq_real);  // 按新频率检查滤波器状态
            AudioManagement_CalcIqPhaseGainAdjust(tune_freq_real);

            // 通知频谱显示代码频率已经变化
            ts.dial_moved = 1;
        }
        else
        {
            lo_change_pending = true;
        }

    }

    // 已成功执行更改
    return lo_change_pending == false;
}

/**
 * @brief 在可能引起可闻爆音等干扰的更改期间临时静音接收器，数十毫秒后将自动解除静音
 *
 */
void RadioManagement_MuteTemporarilyRxAudio()
{
    // 避免切换波段时出现响亮的"爆音"
    ts.audio_processor_input_mute_counter = 5 * 15;
    ts.audio_dac_muting_buffer_count = 13 * 15;
}

/**
 * @brief 校验指定拨盘频率是否可用于发射（频段非仅接收、PA 频率范围支持且 LO 可调谐）
 * @param dial_freq 拨盘频率
 * @return 振荡器结果码，可发射时为 OSC_OK
 */
Oscillator_ResultCodes_t RadioManagement_ValidateFrequencyForTX(uint32_t dial_freq)
{
    // 获取频段信息，检查是否为仅接收
    const BandInfo* bi = RadioManagement_GetBand(dial_freq);

    // 同时检查我们的 PA 是否能支持该频率
    bool pa_ok = dial_freq >= mchf_pa.min_freq && dial_freq <= mchf_pa.max_freq;

    Oscillator_ResultCodes_t retval = (pa_ok && bi != NULL && bi->rx_only == false)? OSC_OK : OSC_TUNE_IMPOSSIBLE;

    if (retval == OSC_OK)
    {
        // 用 si570 的代码检查该频率是否可调谐，并不实际调谐过去。
        retval = osc->prepareNextFrequency(RadioManagement_Dial2TuneFrequency(dial_freq, TRX_MODE_TX), df.temp_factor);
    }

    return retval;
}

/**
 * @brief 返回当前发射所用的 LO 调谐频率
 * @returns LO 频率，单位 Hz
 */
uint32_t RadioManagement_GetTXDialFrequency()
{
    uint32_t retval;
    if (ts.txrx_mode != TRX_MODE_TX)
    {
        if(is_splitmode())                  // SPLIT 模式处于活动状态？
        {
            uint8_t vfo_tx;
            if (is_vfo_b())
            {
                vfo_tx = VFO_A;
            }
            else
            {
                vfo_tx = VFO_B;
            }
            retval = vfo[vfo_tx].band[ts.band->band_mode].dial_value;    // 载入 VFO-A 频率
        }
        else
        {
            retval = df.tune_new;
        }
    }
    else
    {
        retval = df.tune_new;
    }
    return retval;
}
/**
 * @brief 返回当前接收所用的 LO 拨盘频率
 * @returns LO 频率，单位 Hz
 */
uint32_t RadioManagement_GetRXDialFrequency()
{
    uint32_t baseval;
    if (ts.txrx_mode != TRX_MODE_RX)
    {
        if(is_splitmode())                  // SPLIT 模式处于活动状态？
        {
            uint8_t vfo_rx;
            if (is_vfo_b())
            {
                vfo_rx = VFO_B;
            }
            else
            {
                vfo_rx = VFO_A;
            }
            baseval = vfo[vfo_rx].band[ts.band->band_mode].dial_value;    // 载入 VFO-A 频率
        }
        else
        {
            baseval = df.tune_new;
        }
    }
    else
    {
        baseval = df.tune_new;
    }

    return baseval + (ts.rit_value*20);
}

// 使用的全局变量:
// ts.trx_mode -> R / W
// ts.band -> R
// vfo[] -> r / w
// df.tune_new -> r
// ts.dmod_mode -> r
// ts.cw_text_entry -> r
// 调用的函数:
// RadioManagement_ValidateFrequencyForTX
// RadioManagement_IsTxDisabled()
// ts.audio_dac_muting_buffer_count -> r/w
// ts.audio_dac_muting_flag = true; // 让音频先保持静音，持续我们需要的时间
// ads.agc_holder -> w
// ads.agc_val -> r
// RadioManagement_DisablePaBias(); // 关闭偏置以快速静音 HF 输出
// Board_RedLed(LED_STATE_ON); // TX
// Board_GreenLed(LED_STATE_OFF);
// Board_EnableTXSignalPath(true); // 将天线切换到输出，并将编解码器输出切换到 QSE 混频器
// RadioManagement_ChangeFrequency(false,df.tune_new, txrx_mode_final);
// uint8_t tx_band = RadioManagement_GetBand(tune_new);
// RadioManagement_PowerLevelChange(tx_band,ts.power_level);
// RadioManagement_SetBandPowerFactor(tx_band);
// AudioManagement_SetSidetoneForDemodMode(ts.dmod_mode,txrx_mode_final == TRX_MODE_RX?false:tune_mode);
// Codec_SwitchTxRxMode(txrx_mode_final);
// RadioManagement_SetPaBias();
// ts.txrx_switch_audio_muting_timing -> r;
// ts.audio_processor_input_mute_counter -> w;
// ts.audio_dac_muting_buffer_count -> w
// ts.audio_dac_muting_flag -> w;
// ts.tx_audio_source -> r
// ts.power_level -> r

/**
 * @brief 检查所有资源是否可用，以判断能否在中断中切换收/发模式
 * @return 若所有资源都可用、可以在中断中切换收/发模式则返回 true
 */
static __IO bool  radioManagement_SwitchTxRx_running;

/**
 * 本函数只有在确实可以在中断中安全地进行 Tx 与 Rx 切换时才返回 true。宁可不切换，不可不安全。
 * @return 若因为没有代码在临界区中运行而可以切换则返回 true
 */
bool RadioManagement_SwitchTxRx_Possible()
{
    // 检查所有可能被用户模式（非中断活动）锁定的资源
    return RadioManagement_TxRxSwitching_IsEnabled() && osc->readyForIrqCall() && Codec_ReadyForIrqCall() && radioManagement_SwitchTxRx_running == false;
}

/**
 * @brief 在接收与发射模式之间切换，执行 PTT 相关的全部信号路径切换
 * @param txrx_mode 目标收发模式（RX/TX）
 * @param tune_mode 是否处于调谐模式（影响侧音设置）
 */
void RadioManagement_SwitchTxRx(uint8_t txrx_mode, bool tune_mode)
{
    radioManagement_SwitchTxRx_running = true;
    uint32_t tune_new;
    bool tx_ok = false;
    bool tx_pa_disabled = false;

    // ts.last_tuning = 0;                  // 防止在 "RX bk phases" 期间在错误频率上发射

    if(is_splitmode())                  // SPLIT 模式处于活动状态？
    {
        uint8_t vfo_tx,vfo_rx;
        if (is_vfo_b())
        {
            vfo_rx = VFO_B;
            vfo_tx = VFO_A;
        }
        else
        {
            vfo_rx = VFO_A;
            vfo_tx = VFO_B;
        }
        if(txrx_mode == TRX_MODE_TX)     // 当前处于 TX 模式？
        {
            if(ts.txrx_mode == TRX_MODE_RX)                         // 我们想进入 TX 模式？
            {
                vfo[vfo_rx].band[ts.band->band_mode].dial_value = df.tune_new; // 是 - 将当前 RX 频率保存到 RX VFO 的位置
            }
            tune_new = vfo[vfo_tx].band[ts.band->band_mode].dial_value;    // 载入 TX VFO 频率
        }
        else                    // 我们处于 RX 模式
        {
            tune_new = vfo[vfo_rx].band[ts.band->band_mode].dial_value;    // 载入 RX VFO 频率
        }
    }
    else
    {
        // 不在 split 模式时，直接使用当前频率
        tune_new = df.tune_new;
    }

    if(txrx_mode == TRX_MODE_TX)
    {
        // FIXME: 代码不够健壮，请确保出现问题时 Validate 总是返回 TUNE_IMPOSSIBLE
        tx_ok = RadioManagement_ValidateFrequencyForTX(tune_new) != OSC_TUNE_IMPOSSIBLE;


        // 这段代码处理 ts.tx_disable：
        // 即使设置了 ts.tx_disable，仅在 CW 模式下我们仍切换到 TX，
        // 但保持 PA 关闭。这是为了支持直接用 mcHF 进行 CW 练习。
        if (RadioManagement_IsTxDisabled() || ts.cw_text_entry)
        {
            if ((tx_ok == true && ts.dmod_mode == DEMOD_CW) || ts.cw_text_entry)
            {
                tx_pa_disabled = true;
            }
            else
            {
                // 其他任何情况下，ts.tx_disable == true 时都不允许发射
                tx_ok = false;
            }
        }

        // CB 模式:只有信道频率上、该制式/信道许可的调制才能发射(不是靠全局的带外发射开关)
        if (CbControl_TxAllowed() == false)
        {
            tx_ok = false;
        }

        if (is_demod_psk())
        {
        	Psk_Modulator_PrepareTx();
        }
    }

    uint8_t txrx_mode_final = tx_ok?txrx_mode:TRX_MODE_RX;

    // 仅在发射被允许或请求接收时才切换模式
    if (txrx_mode_final != ts.txrx_mode || txrx_mode_final == TRX_MODE_RX)
    {
        // 这里确实发生了一次切换，
        // 可能会引起音频问题
        if (txrx_mode_final != ts.txrx_mode)
        {

            ts.audio_dac_muting_buffer_count = 2; // 至少等待 2 个缓冲周期
            ts.audio_dac_muting_flag = true; // 让音频先保持静音，持续我们需要的时间
            RadioManagement_DisablePaBias(); // 关闭偏置以快速静音 HF 输出
        }

        if(txrx_mode_final == TRX_MODE_TX)
        {


            // 我们在激活 PTT 之前先静音音频。
            // 这是必要的，因为在激活的瞬间 U3 就会切换，
            // 重新路由音频路径，引起包括咔哒声和啸叫在内的各种干扰。
            Codec_PrepareTx(ts.txrx_mode); // 5ms

            while (ts.audio_dac_muting_buffer_count >0)
            {
                // TODO: 这里需要找到更好的解决方案
                asm("nop"); // 只是稍等片刻，让音频路径中的静默输出
                // 这最多可能需要 1.2ms（处理两个音频缓冲 DMA 请求的时间）
            }

            // 此处用于支持 CW 练习：
            // 在 ts.tx_disable 开启时不会有任何发射，但可以听到侧音
            if (tx_pa_disabled == false)
            {
                Board_RedLed(LED_STATE_ON); // TX
                Board_GreenLed(LED_STATE_OFF);
                Board_EnableTXSignalPath(true); // 将天线切换到输出，并将编解码器输出切换到 QSE 混频器
            }
        }

        df.tune_new = tune_new;
        RadioManagement_ChangeFrequency(false,df.tune_new, txrx_mode_final);
        // ts.audio_dac_muting_flag = true; // 让音频先保持静音，持续我们需要的时间

        // 模式之间可能发生过波段变化，确保功率设置与该模式匹配
        if (txrx_mode_final == TRX_MODE_TX)
        {
            RadioManagement_SetPowerLevel(RadioManagement_GetBand(tune_new),ts.power_level);
        }

        AudioManagement_SetSidetoneForDemodMode(ts.dmod_mode,txrx_mode_final == TRX_MODE_RX?false:tune_mode);
        // 确保根据 txrx 和 tune 模式正确设置音频

        if (txrx_mode_final == TRX_MODE_RX)
        {

            while (ts.audio_dac_muting_buffer_count >0)
            {
                // TODO: 这里需要找到更好的解决方案
                asm("nop"); // 只是稍等片刻，让音频路径中的静默输出
                // 这最多可能需要 1.2ms（处理两个音频缓冲 DMA 请求的时间）
            }

            Board_EnableTXSignalPath(false); // 将天线切换到输入，并将编解码器输出切换到 lineout
            Board_RedLed(LED_STATE_OFF);      // TX 指示灯熄灭
            Board_GreenLed(LED_STATE_ON);      // TX 指示灯熄灭
            ts.audio_dac_muting_flag = false; // 解除音频输出静音
            //CwGen_PrepareTx(); // 确保电键器为下一轮正确设置
            // 已注释掉，因为复位现在是 cw_gen 状态机的一部分
        }

        if (ts.txrx_mode != txrx_mode_final)
        {
            Codec_SwitchTxRxMode(txrx_mode_final);

            if (txrx_mode_final == TRX_MODE_TX)
            {
                RadioManagement_SetPaBias();
                uint32_t input_mute_time = 0, dac_mute_time = 0, dac_mute_time_mode = 0, input_mute_time_mode = 0; // 即 1.3ms
                // 计算以中断计数的音频静音到期时间，每 10ms 为 15 个中断
                dac_mute_time = ts.txrx_switch_audio_muting_timing * 15;

                if (ts.dmod_mode != DEMOD_CW)
                {
                    switch(ts.tx_audio_source)
                    {

                    case TX_AUDIO_DIG:
                        dac_mute_time_mode = 0* 15; // 最短时间为 0ms
                        break;
                    case TX_AUDIO_LINEIN_L:
                    case TX_AUDIO_LINEIN_R:
                        dac_mute_time_mode = 4 * 15; // 最短时间为 40ms
                        input_mute_time_mode = dac_mute_time_mode;
                        break;
                    case TX_AUDIO_MIC:
                        dac_mute_time_mode = 4* 15; // 最短时间为 40ms
                        input_mute_time_mode = dac_mute_time_mode;
                        break;
                    }
                }

                dac_mute_time = (dac_mute_time > dac_mute_time_mode)? dac_mute_time : dac_mute_time_mode;
                input_mute_time = (input_mute_time > input_mute_time_mode)? input_mute_time : input_mute_time_mode;

                ts.audio_processor_input_mute_counter = input_mute_time;
                ts.audio_dac_muting_buffer_count =   dac_mute_time; // 15 == 10ms

                ts.audio_dac_muting_flag = false; // 解除音频输出静音，除非定时静音处于活动状态
            }
            ts.txrx_mode = txrx_mode_final;
        }
    }
    radioManagement_SwitchTxRx_running = false;
}



/**
 * @brief 根据 CW 偏移设置计算 CW 应使用的边带模式
 * @returns false 表示使用 USB，true 表示使用 LSB
 */
bool RadioManagement_CalculateCWSidebandMode()
{
    bool retval = false;
    switch(RadioManagement_CWConfigValueToModeEntry(ts.cw_offset_mode)->sideband_mode)
    {
    case CW_SB_AUTO:                     // 对于 "auto" 模式，判断当前频率高于还是低于门限频率
        // if (RadioManagement_SSB_AutoSideBand(df.tune_new) == DEMOD_USB)   // 当前频率是否高于 USB 门限？
        retval = (df.tune_new <= USB_FREQ_THRESHOLD && RadioManagement_GetBand(df.tune_new)->band_mode != BAND_MODE_60);
        // 当前频率低于 USB 门限且不在 60m 波段？ -> LSB
        break;
    case CW_SB_LSB:
        retval = true;
        break;
    case CW_SB_USB:
    default:
        retval = false;
        break;
    }
    return retval;
}


typedef struct BandFilterDescriptor
{
    uint32_t upper;
    uint16_t band_mode;
} BandFilterDescriptor;

// TODO: 下面的代码假定所有滤波器硬件使用一组独立的滤波器组，
// 可配置滤波器等其他方式需要不同的处理方法，将来应该抽离到
// 某种硬件抽象层中

// 下面的描述数组必须按 BPF 滤波器频率从低到高
// 排序。
static const BandFilterDescriptor mchf_rf_bandFilters[] =
{
    {  4000000,  0 },
    {  8000000,  1 },
    { 16000000,  2 },
    { 32000000,  3 },
};

const int BAND_FILTER_NUM = sizeof(mchf_rf_bandFilters)/sizeof(BandFilterDescriptor);


/**
 * @brief 为 @p freq 指定的频率选择并激活正确的 BPF
 *
 *
 * @param freq 要激活 BPF 的频率，单位 Hz
 *
 * @warning 若 @p freq 给出的频率对任何滤波器而言都过高，则不执行滤波器切换。
 */
static void RadioManagement_SetHWFiltersForFrequency(uint32_t freq)
{
    for (int idx = 0; idx < BAND_FILTER_NUM; idx++)
    {
        if(freq < mchf_rf_bandFilters[idx].upper)       // 频率对于该波段滤波器来说足够低了吗？
        {
            if(ts.filter_band != mchf_rf_bandFilters[idx].band_mode)
            {
                Board_SelectLpfBpf(mchf_rf_bandFilters[idx].band_mode);
                ts.filter_band = mchf_rf_bandFilters[idx].band_mode;
                nr_params.first_time = 1; // 任何波段滤波器变化时重启 NR 例程
            }
            break;
        }
    }
}

typedef struct
{
    uint32_t upper;
    uint16_t coupling_band;
} CouplingDescriptor;

static const CouplingDescriptor mchf_rf_coupling[] =
{
    { 200000,  COUPLING_2200M},
    { 600000,  COUPLING_630M},
    { 2500000, COUPLING_160M},
    { 4250000, COUPLING_80M},
    { 8000000, COUPLING_40M},
    { 16000000, COUPLING_20M},
    { 32000000, COUPLING_15M},
    { 60000000, COUPLING_6M},
};

const int COUPLING_NUM = sizeof(mchf_rf_coupling)/sizeof(CouplingDescriptor);


/**
 * @brief 为 @p freq 指定的频率选择并激活功率表正确的耦合系数
 *
 *
 * @param freq 频率，单位 Hz
 *
 * @warning 若 @p freq 给出的频率过高，则不执行更改。
 */
static void RadioManagement_SetCouplingForFrequency(uint32_t freq)
{
    for (int idx = 0; idx < COUPLING_NUM; idx++)
    {
        if(freq < mchf_rf_coupling[idx].upper)       // 频率对于该耦合系数来说足够低了吗？
        {
            ts.coupling_band = mchf_rf_coupling[idx].coupling_band;
            break;
        }
    }
}

/**
 * @brief 判断存储的功率系数应按粗调还是细调（分辨率为粗调的 4 倍）解释
 * @param freq 频率，单位 Hz
 * @return 若启用了相应频段的功率系数衰减则返回 true
 */
bool RadioManagement_IsPowerFactorReduce(uint32_t freq)
{
    return (((freq < 8000000) && (ts.flags2 & FLAGS2_LOW_BAND_BIAS_REDUCE))
        || ((freq >= 8000000) && (ts.flags2 & FLAGS2_HIGH_BAND_BIAS_REDUCE))) != 0;

}




/**
 * @brief 切换到新的解调模式，完成编解码器、处理链、侧音及相关状态的全部切换
 * @param new_mode 新的解调模式
 */
void RadioManagement_SetDemodMode(uint8_t new_mode)
{
    ts.dsp.inhibit++;
    ads.af_disabled++;

    if (new_mode == DEMOD_DIGI)
    {
        if (ts.digital_mode == DigitalMode_None)
        {
            ts.digital_mode = 1;
            // 这映射到第一个可用的数字模式（如果存在）
        }
        RadioManagement_ChangeCodec(ts.digital_mode,1);
    }
    else if (ts.dmod_mode == DEMOD_DIGI)
    {
            RadioManagement_ChangeCodec(ts.digital_mode,0);
            // FIXME: 也许我们应该更好地对所有模式的
            // 模式切换进行集中处理
            AudioNr_Prepare(); // 在 FreeDV 之后使用同一缓冲区前，为 AudioNr 做准备
    }

    if (new_mode == DEMOD_FM && ts.dmod_mode != DEMOD_FM)
    {
        // ads.fm_squelched = true;
        // ads.fm_sql_avg = 1;
    }

    if (ts.cw_offset_shift_keep_signal == true && (ts.cw_offset_mode == CW_OFFSET_AUTO_SHIFT || ts.cw_offset_mode == CW_OFFSET_LSB_SHIFT || ts.cw_offset_mode == CW_OFFSET_USB_SHIFT))
    {
        static  int16_t sidetone_mult = 0;

        if (new_mode == DEMOD_CW && ts.dmod_mode != DEMOD_CW)
        {
            // 我们从非 CW 模式切换过来
            if (RadioManagement_UsesBothSidebands(ts.dmod_mode) == false)
            {
                sidetone_mult = RadioManagement_LSBActive(ts.dmod_mode) ? -1 : 1;
                // 如果当前是单边带模式，
                // 则按侧音偏移调整拨盘频率；
                // 若侧音频率未改变，我们将精确回到之前的频率，
                // 这在仅仅循环切换模式时很重要。
                df.tune_new += sidetone_mult * ts.cw_sidetone_freq;
            }
            else
            {
                sidetone_mult = 0;
            }
        }
        if (new_mode != DEMOD_CW && ts.dmod_mode == DEMOD_CW)
        {
             // 现在撤销我们的频率更改
             // 我们切换到非 CW 模式
             // 按之前的侧音偏移调整拨盘频率
             df.tune_new -= sidetone_mult * ts.cw_sidetone_freq;
         }
    }
    AudioDriver_SetProcessingChain(new_mode, false);
    AudioManagement_SetSidetoneForDemodMode(new_mode,false);

    if (new_mode == DEMOD_SAM)
    {
        ts.tx_disable |= TX_DISABLE_RXMODE; // 置位
    }
    else
    {
        ts.tx_disable &= ~TX_DISABLE_RXMODE; // 清除该位
    }
    ts.dmod_mode = new_mode;

    if  (ads.af_disabled) { ads.af_disabled--; }
    if (ts.dsp.inhibit) { ts.dsp.inhibit--; }
    nr_params.first_time = 1; // 当 dmod_mode 变化时重新初始化频谱降噪

}

/**
 * @brief 给定频率是否位于某频段的范围内？
 * @param bandinfo 指向该频段信息的指针
 * @param freq 待检查的频率
 * @return 若频率在该频段范围内则返回 true
 */
bool RadioManagement_FreqIsInBand(const BandInfo* bandinfo, const uint32_t freq)
{
    assert(bandinfo != NULL);
    return (freq >= bandinfo->tune) && (freq <= (bandinfo->tune + bandinfo->size));
}

bool band_enabled[MAX_BAND_NUM]; // 记录哪些频段将被使用（或被忽略）

/**
 * 给定频率是否位于已启用的频段内？
 * @param freq 待检查的频率
 * @returns 若位于当前任一已启用频段内则返回 true
 */
bool RadioManagement_FreqIsInEnabledBand ( uint32_t freq )
{
    bool retval = false;
    for ( int idx = 0; idx < MAX_BAND_NUM; idx++ )
    {
        if ( band_enabled[idx] )
        {
            retval = true;
            RadioManagement_FreqIsInBand( bandInfo[idx], freq);
            break; // 找到当前频段之后的第一个已启用频段
        }
    }
    return retval;
}

/**
 * 为给定频率识别业余波段
 * @param freq 频率，单位 Hz
 * @return 业余波段信息；若不属于已知业余波段则返回通用波段信息
 */
const BandInfo* RadioManagement_GetBand(ulong freq)
{
    static const BandInfo* band_scan_old = &bi_gen_all;

    const BandInfo*   band_scan = &bi_gen_all;
    // 通用波段，当找不到匹配时返回


    // 先尝试上一次选中的波段，看是否匹配
    if (RadioManagement_FreqIsInBand(band_scan_old, freq) == true)
    {
        band_scan = band_scan_old;
    }
    else
    {
        // 搜索所有波段，但不包括通用波段（它在最后）
        for(int band_idx = 0; band_idx < MAX_BANDS; band_idx++)
        {
            if(RadioManagement_FreqIsInBand(bandInfo[band_idx],freq))   // 该频率是否位于此波段内？
            {
                band_scan = bandInfo[band_idx];
                break;  // 是 - 停止扫描
            }
        }
    }

    band_scan_old = band_scan; // 记住上次的结果

    return band_scan;       // 返回波段
}

/**
 * @brief 返回该频率"应该使用"的业余波段(按频率到波段区间的距离取最近者)
 *
 * 与 RadioManagement_GetBand() 的分工(两者必须区分清楚,不要互相替代):
 *   - RadioManagement_GetBand()   频率落在业余波段之外时返回 bi_gen_all(size==0),
 *                                 它服务于"当前实际是什么情况"的显示与计算:
 *                                 276,107 处派生波段框显示的 Gen/广播段名(11m/31m 等)、
 *                                 功率系数插值、发射限制。这些行为全部保持原样。
 *   - RadioManagement_GetClosestBand() 永远返回一个真实业余波段(size != 0),
 *                                 它服务于"应当使用哪套波段设置"的推导:
 *                                 ts.band 以及依赖它的 Bnd 标签、vfo[] 槽位、EEPROM、CAT。
 *
 * 判据:频率到区间 [tune, tune+size] 的距离最小;距离相等时取 tune 较小者,保证结果确定。
 * 因此该规则把可调范围切成若干连续区间。以默认的 "R1+2+3" 波段集与 1.800~32.000 MHz
 * 可调范围为例,实际分界为
 *   2.750 / 4.525 / 6.225 / 8.700 / 12.075 / 16.209 / 19.584 / 23.170 / 26.495 MHz
 * 依次分隔 160m | 80m | 60m | 40m | 30m | 20m | 17m | 15m | 12m | 10m。
 * 注意:这些分界只是上述判据的推论,代码里不硬编码;换区域波段集(各 size 不同)时自动改变。
 *
 * @param freq 频率,单位 Hz
 * @return 最近的业余波段;若一个可用波段都没有,则退回 RadioManagement_GetBand(freq)
 */
const BandInfo* RadioManagement_GetClosestBand(uint32_t freq)
{
    const BandInfo* retval = NULL;
    uint32_t best_dist = 0;

    // 第一趟只在已启用的波段里找;若 band_enabled[] 尚未填充(一个都没启用),
    // 第二趟退化为在所有真实业余波段里找,以免依赖初始化顺序。
    for (int pass = 0; pass < 2 && retval == NULL; pass++)
    {
        const bool use_enabled_only = (pass == 0);

        if (use_enabled_only)
        {
            bool any_enabled = false;
            for (int idx = 0; idx < MAX_BANDS; idx++)
            {
                if (band_enabled[idx])
                {
                    any_enabled = true;
                    break;
                }
            }
            if (any_enabled == false)
            {
                continue;   // 没有已启用波段,交给第二趟
            }
        }

        for (int idx = 0; idx < MAX_BANDS; idx++)
        {
            const BandInfo* bi = bandInfo[idx];

            if (bi == NULL || RadioManagement_IsGenericBand(bi))
            {
                continue;   // 跳过 Gen(size==0):它不是"应该使用的波段"
            }
            if (use_enabled_only && (band_enabled[idx] == false))
            {
                continue;
            }

            const uint32_t band_start = bi->tune;
            const uint32_t band_end   = bi->tune + bi->size;

            uint32_t dist;
            if (freq < band_start)
            {
                dist = band_start - freq;
            }
            else if (freq > band_end)
            {
                dist = freq - band_end;
            }
            else
            {
                dist = 0;   // 落在带内
            }

            if ((retval == NULL) || (dist < best_dist)
                    || ((dist == best_dist) && (bi->tune < retval->tune)))
            {
                retval = bi;
                best_dist = dist;
            }
        }
    }

    if (retval == NULL)
    {
        retval = RadioManagement_GetBand(freq);   // 退化:至少返回 Gen,绝不返回空指针
    }

    return retval;
}

/**
 * @brief 根据频率和自动边带设置决定 SSB 应使用 LSB 还是 USB
 * @param freq 频率，单位 Hz
 * @return 解调模式（DEMOD_LSB 或 DEMOD_USB）
 */
uint32_t RadioManagement_SSB_AutoSideBand(uint32_t freq) {
    uint32_t retval;

    if((ts.lsb_usb_auto_select == AUTO_LSB_USB_60M) && ((freq < USB_FREQ_THRESHOLD) && (RadioManagement_GetBand(freq)->band_mode != BAND_MODE_60)))       // 频率是否 <10 MHz 且不在 60 米波段？
    {
        retval = DEMOD_LSB;
    }
    else if((ts.lsb_usb_auto_select == AUTO_LSB_USB_ON) && (freq < USB_FREQ_THRESHOLD))      // 频率是否 <10 MHz（不考虑 60 米模式）
    {
        retval = DEMOD_LSB;
    }
    else        // 频率必然 > 10 MHz 或位于 60 米波段
    {
        retval = DEMOD_USB;
    }
    return retval;
}

/**
 * 调用本函数以尽快开启发射。
 * 请注意，这是一个异步请求，TX 真正开启前可能有延迟！
 */
void RadioManagement_Request_TxOn()
{
    ts.ptt_req = true;
}

/**
 * 调用本函数以尽快关闭发射。
 * 请注意，这是一个异步请求，TX 真正关闭前可能有延迟！
 */
void RadioManagement_Request_TxOff()
{

    // 这里必须两者都做，以处理潜在的竞态条件：
    // CAT 代码可能在我们实际切换到 TX 之前就取消了 RTS 的置位。
    ts.ptt_req = false;
    ts.tx_stop_req = true;
}

const int32_t ptt_debounce_time = 3; // n*10ms，对手动启动发射（使用 PTT 按钮/输入线）进行去抖的延时

#define PTT_BREAK_IDLE (-1)
/**
 * @brief 处理 PTT 的按下与释放，完成 TX 的开始、去抖与结束
 */
void RadioManagement_HandlePttOnOff()
{
    static int64_t ptt_break_timer = PTT_BREAK_IDLE;

    // 调谐时不处理，此时无论如何都在发射，直到调谐被停止
    if(ts.tune == false)
    {
        // 收到开始发射的请求
        if(ts.ptt_req)
        {
            if(ts.txrx_mode == TRX_MODE_RX && (RadioManagement_IsTxDisabled() == false || ts.dmod_mode == DEMOD_CW || ts.cw_text_entry)) // FIXME cw_text_entry 情况未被正确处理
            {
                if(df.tune_old == df.tune_new)
                {
                    RadioManagement_SwitchTxRx(TRX_MODE_TX,false);
                }
                else
                {
                    return;
                }
            }

            // 若有 ptt 请求，则取消所有停止请求
            ts.tx_stop_req = false;
            // ptt 请求已处理完毕
            ts.ptt_req = false;
        }
        else if (CatDriver_CatPttActive() == false && CbControl_SoftPttActive() == false)
        {
            // 当 CAT 驱动或 CB 的 F5 软件 PTT "按下"了 PTT 时，跳过自动返回 RX
        	if (ts.tx_stop_req == true && is_demod_psk() && Psk_Modulator_GetState() == PSK_MOD_ACTIVE)
        	{
        		Psk_Modulator_SetState(PSK_MOD_POSTAMBLE);
        		ts.tx_stop_req = false;
        	}
        	else if(!(ts.dmod_mode == DEMOD_CW || is_demod_rtty() || is_demod_psk() || ts.cw_text_entry) || ts.tx_stop_req == true)
            {
        	    // 到达这里的情况：一是无论处于何种模式都有明确的停止发射请求；
        	    // 二是该模式依赖我们在 PTT 释放后关闭发射（我们通过排除法定义这一点：
        	    // 排除那些通过电键或键盘控制发射状态的模式）

        	    // 若我们处于 TX 状态
                if(ts.txrx_mode == TRX_MODE_TX)
                {
                    // ... 且 PTT 线已释放 ...
                    if(Board_PttDahLinePressed() == false)
                    {
                        // ... 若尚未启动则启动断开计时器！
                        if (ptt_break_timer == PTT_BREAK_IDLE)
                        {
                            ptt_break_timer = ts.sysclock + ptt_debounce_time;
                        }
                    }
                    else
                    {
                        // ... 但若未释放则停止断开计时器
                        ptt_break_timer = PTT_BREAK_IDLE;
                    }

                    // ... 若断开时间已到，或被迫立即离开 TX ...
                    if((ptt_break_timer < ts.sysclock && ptt_break_timer != PTT_BREAK_IDLE) || ts.tx_stop_req == true) {
                        // ... 返回 RX 并 ...
                        RadioManagement_SwitchTxRx(TRX_MODE_RX,false);
                        // ... 停止计时器
                        ptt_break_timer = PTT_BREAK_IDLE;
                    }
                }
                // 到达这里时，停止请求已被完全处理
                ts.tx_stop_req = false;
            }
        }
    }
}

/**
 * @brief 判断给定解调模式在当前配置下是否可用（未被禁用且符合自动选择规则）
 * @param demod_mode 待检查的解调模式
 * @return 若该模式当前可用则返回 true
 */
bool RadioManagement_IsApplicableDemodMode(uint32_t demod_mode)
{
    if (g_app_mode == APP_MODE_CB)
    {
        // CB 模式只认制式/信道表里许可的 AM、FM、USB、LSB;SDR 的禁用/自动边带选项不适用
        const uint8_t reg = cb.reg_b ? CB_REG_B : CB_REG_A;
        return CbBand_DemodAllowed((cb_region_t)cb.region, cb.channel[reg], (uint8_t)demod_mode);
    }

    bool retval = false;
    switch(demod_mode)
    {
    case DEMOD_LSB:
    case DEMOD_USB:
        if((ts.lsb_usb_auto_select))       // LSB/USB 自动选择模式已启用且模式跳过未启用？
        {
            retval = RadioManagement_SSB_AutoSideBand(df.tune_new) == demod_mode;       // 这是受 "auto" LSB/USB 选择约束的语音模式吗？
        }
        else
        {
            retval = true;
        }
        break;
    case DEMOD_AM:
        retval = (ts.demod_mode_disable & DEMOD_AM_DISABLE) == 0;      // AM 已启用？
        break;
    case DEMOD_DIGI:
        retval = (ts.demod_mode_disable & DEMOD_DIGI_DISABLE) == 0;      // DIGI 已启用？
        if((ts.lsb_usb_auto_select) && retval == true)       // LSB/USB 自动选择模式已启用且模式跳过未启用？
        {
            // TODO: 这只对 FreeDV 成立，但目前我们只有 FreeDV...
            ts.digi_lsb = RadioManagement_SSB_AutoSideBand(df.tune_new) == DEMOD_LSB;
            // 这是受 "auto" LSB/USB 选择约束的语音模式吗？
        }
        break;
    case DEMOD_CW:
        retval = (ts.demod_mode_disable & DEMOD_CW_DISABLE) == 0;      // CW 已启用？
        break;
    case DEMOD_FM:
        // FIXME: ts.lsb_usb_auto_select 在这里起 fm 选择的作用。需要重命名！
        retval = (ts.iq_freq_mode != FREQ_IQ_CONV_MODE_OFF) && (((ts.flags2 & FLAGS2_FM_MODE_ENABLE) != 0) || (ts.band->band_mode == BAND_MODE_10 && ts.lsb_usb_auto_select));   // FM 已启用？
        break;
    case DEMOD_SAM:
        retval =( ts.flags1 & FLAGS1_SAM_ENABLE) != 0;        // SAM 已启用？
        break;
#ifdef USE_TWO_CHANNEL_AUDIO
    case DEMOD_SSBSTEREO:
    case DEMOD_IQ:
    	if(!ts.stereo_enable)
    	{
    		retval = false;
    	}
    	else
    	{
    		retval = true;
    	}
    	break;
#endif
    default:
        retval = true;
    }
    return retval;
}

/**
 * @brief 为给定模式查找下一个相关的备选模式（例如对 USB 返回 LSB）
 * @returns 下一个备选模式；若未找到则返回原模式。
 * @param loc_mode 当前解调模式
 */
uint32_t RadioManagement_NextAlternativeDemodMode(uint32_t loc_mode)
{
    uint32_t retval = loc_mode;
    // 默认是直接返回原模式
    switch(loc_mode)
    {
    case DEMOD_USB:
        retval = DEMOD_LSB;
        break;
    case DEMOD_LSB:
        retval = DEMOD_USB;
        break;
    case DEMOD_CW:
        // FIXME: 移除 ts.cw_lsb，
        // 最好改为通用地指示所选边带（在 SSB 中同样适用）
        ts.cw_lsb = !ts.cw_lsb;
        break;
    case DEMOD_AM:
        retval = DEMOD_SAM;
        break;
    case DEMOD_SAM:
        ads.sam_sideband ++;

        // 只有在启用了立体声模式时，立体声 SAM 才可切换
#ifdef USE_TWO_CHANNEL_AUDIO
        if (ts.stereo_enable == false && ads.sam_sideband == SAM_SIDEBAND_STEREO)
        {
            // 若立体声被禁用则跳过
            ads.sam_sideband ++;
        }
#endif
        if (ads.sam_sideband >= SAM_SIDEBAND_MAX)
        {
            ads.sam_sideband = SAM_SIDEBAND_BOTH;
            retval = DEMOD_AM;
        }
        break;
    case DEMOD_DIGI:
        ts.digi_lsb = !ts.digi_lsb;
        break;
    case DEMOD_FM:
        // 在窄带与宽带 FM 之间切换
        RadioManagement_FmDevSet5khz( !RadioManagement_FmDevIs5khz() );
    }
    // 若没有明确的备选模式，
    // 则返回原模式。
    return retval;
}

/**
 * @brief 查找下一个已启用的"不同"解调模式。
 * @returns 新模式；若无其他可用模式则返回当前模式
 * @param loc_mode 当前解调模式
 */
uint32_t RadioManagement_NextNormalDemodMode(uint32_t loc_mode)
{
    uint32_t retval = loc_mode;
    // 默认是直接返回原模式
    do {
        retval++;
        if (retval > DEMOD_MAX_MODE)
        {
            retval = 0;
            // 环绕归零;
        }
    }    while (RadioManagement_IsApplicableDemodMode(retval) == false && retval != loc_mode);
    // 若循环回到初始模式，说明除原模式外没有其他选择，
    // 因此返回原模式；否则返回新模式。

    return retval;
}


/**
 * @brief 判断指定解调模式是否同时使用上下两个边带
 * @param dmod_mode 解调模式
 * @return 若使用双边带则返回 true
 */
bool RadioManagement_UsesBothSidebands(uint16_t dmod_mode)
{
    bool retval =
            (
                    (dmod_mode == DEMOD_AM)
                    ||(dmod_mode == DEMOD_SAM && (ads.sam_sideband == SAM_SIDEBAND_BOTH))
                    || (dmod_mode == DEMOD_FM)
            );


#ifdef USE_TWO_CHANNEL_AUDIO
    // 若支持双通道音频，则还有一些额外模式会同时使用两个边带
    retval = retval ||
            (
                    (dmod_mode == DEMOD_SSBSTEREO)
                    || (dmod_mode == DEMOD_IQ)
                    || (dmod_mode == DEMOD_SAM && ads.sam_sideband == SAM_SIDEBAND_STEREO )
            );
#endif
    return retval;
}

/**
 * @brief 判断指定解调模式当前是否使用 LSB 边带
 * @param dmod_mode 解调模式
 * @return 若为 LSB 则返回 true
 */
bool RadioManagement_LSBActive(uint16_t dmod_mode)
{
    bool    is_lsb;

    switch(dmod_mode)        // 判断接收机当前设置为 LSB、USB 还是 FM
    {
    case DEMOD_SAM:
        is_lsb = ads.sam_sideband == SAM_SIDEBAND_LSB;
        break;
    case DEMOD_LSB:
        is_lsb = true;      // 是 LSB
        break;
    case DEMOD_CW:
        is_lsb = ts.cw_lsb; // 这是 USB 接收模式吗？（模式字节的 LSB 位为零）
        break;
    case DEMOD_DIGI:
        is_lsb = ts.digi_lsb;
        break;
    case DEMOD_USB:
    default:
        is_lsb = false;     // 是 USB
        break;
    }

    return is_lsb;
}

/**
 * @brief 判断指定解调模式当前是否使用 USB 边带
 * @param dmod_mode 解调模式
 * @return 若不使用双边带且不是 LSB 则返回 true
 */
bool RadioManagement_USBActive(uint16_t dmod_mode)
{
    return RadioManagement_UsesBothSidebands(dmod_mode) == false && RadioManagement_LSBActive(dmod_mode) == false;
}


/**
 * @brief 根据 ADC 采样值、传感器零点与耦合系数计算 RF 功率（瓦）与 dBm 值
 * @param inval ADC 累加平均后的采样值
 * @param sensor_null 传感器零点偏置电压
 * @param coupling_calc 耦合系数（dB）
 * @param pwr_ptr 输出功率值（瓦）的存放地址
 * @param dbm_ptr 输出功率值（dBm）的存放地址
 */
static void RadioManagement_PowerFromADCValue(float inval, float sensor_null, float coupling_calc,volatile float* pwr_ptr, volatile float* dbm_ptr)
{
    float32_t pwr;
    const float32_t val = sensor_null + ((inval * SWR_ADC_VOLT_REFERENCE) / SWR_ADC_FULL_SCALE);
    // 取得标称 A/D 基准电压，
    // 除以 A/D 满量程计数，得到检波器的实际输入电压，
    // 再对结果进行偏移修正

    if(val <= LOW_POWER_CALC_THRESHOLD)     // 传感器电压较低，表明这是低功率？
    {
        pwr = LOW_RF_PWR_COEFF_A + (LOW_RF_PWR_COEFF_B * val) + (LOW_RF_PWR_COEFF_C * (val * val) ) + (LOW_RF_PWR_COEFF_D * powf(val, 3));
    }
    else            // 是高功率
    {
        pwr = HIGH_RF_PWR_COEFF_A + (HIGH_RF_PWR_COEFF_B * val) + (HIGH_RF_PWR_COEFF_C * (val * val));
    }
    // 按 (p = a + bx + cx^2) 计算高功率（50-60 瓦以上）时的正向与反向 RF 功率（瓦）

    if(pwr < 0)     // 防止公式算出负的功率读数 - 尤其是在零输出功率时
    {
        pwr = 0;
    }

    const float32_t dbm = (10 * (log10f(pwr))) + 30 + coupling_calc;
    *dbm_ptr = dbm;
    *pwr_ptr = pow10f(dbm/10)/1000;
}

/**
 * @brief 测量并计算发射输出功率和驻波比，需定期调用
 * @returns 若计算出了新的数值则返回 true
 */
bool RadioManagement_UpdatePowerAndVSWR()
{

    uint16_t  val_p,val_s = 0;
    float sensor_null, coupling_calc;
    bool retval = false;

    // 采集样本
    if(swrm.p_curr < SWR_SAMPLES_CNT)
    {
        // 获取下一个样本
        if(!(ts.flags1 & FLAGS1_SWAP_FWDREV_SENSE))       // 该位未置位？若是，则不交换功率检波器的 FWD/REV 输入
        {
            val_p = HAL_ADC_GetValue(&hadc2); // 正向
            val_s = HAL_ADC_GetValue(&hadc3); // 反向
        }
        else        // 应交换 FWD/REV 位
        {
            val_p = HAL_ADC_GetValue(&hadc3); // 正向
            val_s = HAL_ADC_GetValue(&hadc2); // 反向
        }

        // 累加以对 A/D 值求平均
        swrm.fwd_calc += val_p;
        swrm.rev_calc += val_s;

        swrm.p_curr++;
    }
    else
    {
        // 获取并计算功率表的耦合系数
        coupling_calc = (swrm.coupling_calc[ts.coupling_band] - 100.0)/10.0;
        // 零点偏移并重新缩放为每单位 0.1 dB


        sensor_null = (swrm.sensor_null - 100.0) / 1000 ;
        // 获取校准系数，
        // 将其偏移使 100 = 0，
        // 再缩放使每步 = 1 毫伏

        // 计算平均值
        RadioManagement_PowerFromADCValue(swrm.fwd_calc / SWR_SAMPLES_CNT, sensor_null, coupling_calc,&swrm.fwd_pwr, &swrm.fwd_dbm);
        RadioManagement_PowerFromADCValue(swrm.rev_calc / SWR_SAMPLES_CNT, sensor_null, coupling_calc,&swrm.rev_pwr, &swrm.rev_dbm);

        // 复位功率测量的累加器和变量
        swrm.p_curr   = 0;
        swrm.fwd_calc = 0;
        swrm.rev_calc = 0;
        // 由功率读数计算 VSWR

        swrm.vswr = (1+sqrtf(swrm.rev_pwr/swrm.fwd_pwr))/(1-sqrtf(swrm.rev_pwr/swrm.fwd_pwr));

		// 当门限 > 1 且正向功率足够大可以作出有效计算时，执行 VSWR 保护
        if ( ts.vswr_protection_threshold > 1 && swrm.fwd_pwr >= SWR_MIN_CALC_POWER)
        {
            if ( swrm.vswr > ts.vswr_protection_threshold )
            {
                RadioManagement_DisablePaBias ( );
                swrm.high_vswr_detected = true;

                // 当 VSWR 保护激活时，将输出功率改为 "PA_LEVEL_0_5W"
                RadioManagement_SetPowerLevel ( RadioManagement_GetBand ( df.tune_new), PA_LEVEL_MINIMAL );
            }
        }

        retval = true;
    }
    return retval;
}

/**
 * @brief 计算并设置 IQ 信号 ADC 的接收音频编解码器增益，并检测信号削波，需每 40ms 定期调用。
 */
void RadioManagement_HandleRxIQSignalCodecGain()
{
    static  uint16_t    rfg_timer= 0;   // 用于计时的计数器，控制 RFG 控制的衰减
    static  float       auto_rfg = 8;
    float   rfg_calc;
    float gcalc;

    // ************************
    // 更新 S 表并控制编解码器的输入增益，以最大化 A/D 和接收机的动态范围
    // ************************
    //
    // 计算 "RF Codec Gain" 设置的衰减量，以便对 S 表读数进行补偿，
    // 用于输入 RF 衰减设置
    //
    if(ts.rf_codec_gain == RF_CODEC_GAIN_AUTO)      // RF 增益处于 "AUTO" 模式？
    {
        rfg_calc = auto_rfg;
    }
    else                    // 不在 "AUTO" 模式
    {
        rfg_calc = ts.rf_codec_gain;     // 获取 RF 增益设置的副本
        auto_rfg = rfg_calc;        // 手动模式下，用手动设置保持 "auto" 变量同步更新
        rfg_timer = 0;
    }

    // 示例：rfg_calc = (auto_rfg + 1) * 2 + 13; --> 9 * 2 + 13 = 31！
    rfg_calc += 1;  // 偏移以防止出现零
    rfg_calc *= 2;  // 使调整范围加倍
    rfg_calc += 13; // 偏移，因为 A/D 增益控制范围的下端没有用处（例如 ADC 会先于 RX 硬件饱和）
    if(rfg_calc >31)    // 将计算值限制在硬件范围内
    {
        rfg_calc = 31;
    }

    Codec_IQInGainAdj(rfg_calc); // 设置编解码器上的 RX 增益

    // 现在计算 RF 增益设置
    gcalc = pow10(((rfg_calc * 1.5) - 34.5) / 10) ;

    // 编解码器为每步 1.5 dB
    // 对编解码器设置偏移 34.5db（满增益 = 12dB）
    // 转换为功率比

    ads.codec_gain_calc = sqrtf(gcalc);     // 转换为电压比 - 现在得到了当前的 A/D（编解码器）增益设置

    // 现在处理自动 A/D 输入增益控制的时序
    rfg_timer++;    // 递增 RFG 计时器

    if(rfg_timer > 10000)   // 限制 RFG 计时器的计数
    {
        rfg_timer = 10000;
    }

    if(ads.adc_half_clip)       // 是否接近发生削波？
    {
        if(rfg_timer >= AUTO_RFG_DECREASE_LOCKOUT)      // 自上次降低增益以来是否已过去足够时间？
        {
            if(auto_rfg)        // 是 - 该值非零？
            {
                auto_rfg -= 0.5;    // 降低增益一步，1.5dB（上面已乘以 2）
                rfg_timer = 0;  // 复位调整计时器
            }
        }
    }
    else if(!ads.adc_quarter_clip)      // 未发生削波
    {
        if(rfg_timer >= AUTO_RFG_INCREASE_TIMER)        // 自上次增加以来是否已过去足够时间？
        {
            auto_rfg += 0.5;    // 增加增益一步，1.5dB（上面已乘以 2）
            rfg_timer = 0;  // 复位计时器，防止执行过于频繁
            if(auto_rfg > 8)    // 限制为 8
            {
                auto_rfg = 8;
            }
        }
    }

    ads.adc_half_clip = false;      // 清除 "half clip" 指示标志，该标志提示我们应降低增益
    ads.adc_quarter_clip = false;   // 清除该指示标志；若未触发，表示我们可以增加增益
}

const cw_mode_map_entry_t cw_mode_map[] =
{
        {CW_OFFSET_TX, CW_SB_USB},      // 0
        {CW_OFFSET_TX, CW_SB_LSB},      // 1
        {CW_OFFSET_TX, CW_SB_AUTO},     // 2
        {CW_OFFSET_RX, CW_SB_USB},      // 3
        {CW_OFFSET_RX, CW_SB_LSB},      // 4
        {CW_OFFSET_RX, CW_SB_AUTO},     // 5
        {CW_OFFSET_SHIFT, CW_SB_USB},   // 6
        {CW_OFFSET_SHIFT, CW_SB_LSB},   // 7
        {CW_OFFSET_SHIFT, CW_SB_AUTO},  // 8
};


/**
 * @brief 将 CW 偏移配置值转换为对应的模式映射表条目
 * @param cw_offset_mode CW 偏移模式配置值
 * @return 指向对应映射表条目的指针；配置值越界时返回第一个条目
 */
const cw_mode_map_entry_t* RadioManagement_CWConfigValueToModeEntry(uint8_t cw_offset_mode)
{
    const cw_mode_map_entry_t* retval = &cw_mode_map[0];

    if (cw_offset_mode < CW_OFFSET_NUM)
    {
        retval = &cw_mode_map[cw_offset_mode];
    }
    return  retval;
}

/**
 * @brief 将模式映射表条目转换回 CW 偏移配置值
 * @param mode_entry 指向模式映射表条目的指针
 * @return 对应的配置值；未找到时返回默认配置值
 */
uint8_t RadioManagement_CWModeEntryToConfigValue(const cw_mode_map_entry_t* mode_entry)
{
    uint8_t retval = CW_OFFSET_MODE_DEFAULT;

    for (uint8_t cw_offset_mode = 0; cw_offset_mode < CW_OFFSET_NUM; cw_offset_mode++)
    {
        if (cw_mode_map[cw_offset_mode].dial_mode == mode_entry->dial_mode
                && cw_mode_map[cw_offset_mode].sideband_mode == mode_entry->sideband_mode
        )
        {
            retval = cw_offset_mode;
            break;
        }
    }
    return  retval;
}

/**
 * @brief 在 VFO A 与 VFO B 之间切换，保存当前 VFO 设置并载入目标 VFO 的频率与模式
 */
void RadioManagement_ToggleVfoAB()
{
    uint8_t vfo_new,vfo_active;

    if(is_vfo_b())          // VFO 模式字节的 LSB 位已置位？
    {
        vfo_new = VFO_A;
        vfo_active = VFO_B;
        ts.vfo_mem_mode &= ~VFO_MEM_MODE_VFO_B; // 是，现在处于 VFO-B 模式，故清除该位，切换到 VFO A 模式
    }
    else                            // VFO 模式字节的 LSB 位未置位？
    {
        ts.vfo_mem_mode |= VFO_MEM_MODE_VFO_B;          // 是，现在处于 VFO-A 模式，故置位，切换到 VFO B 模式
        vfo_new = VFO_B;
        vfo_active = VFO_A;
    }
    vfo[vfo_active].band[ts.band->band_mode].dial_value = df.tune_old; //band_dial_value[ts.band];     // 保存 "VFO B" 设置
    vfo[vfo_active].band[ts.band->band_mode].decod_mode = ts.dmod_mode;    // 频段解调模式
    vfo[vfo_active].band[ts.band->band_mode].digital_mode = ts.digital_mode;

    df.tune_new = vfo[vfo_new].band[ts.band->band_mode].dial_value;

    bool digitalModeDiffers = ts.digital_mode != vfo[vfo_new].band[ts.band->band_mode].digital_mode;
    bool newIsDigitalMode = vfo[vfo_new].band[ts.band->band_mode].decod_mode == DEMOD_DIGI;
    ts.digital_mode = vfo[vfo_new].band[ts.band->band_mode].digital_mode;

    if(ts.dmod_mode != vfo[vfo_new].band[ts.band->band_mode].decod_mode || (newIsDigitalMode &&  digitalModeDiffers) )
    {
        RadioManagement_SetDemodMode(vfo[vfo_new].band[ts.band->band_mode].decod_mode);
    }
    nr_params.first_time = 1; // VFO 切换时重启
}

/**
 * @returns true 表示 FM 频偏为 5khz，false 表示 FM 频偏 = 2.5khz
 */
bool RadioManagement_FmDevIs5khz()
{
    return (ts.flags2 & FLAGS2_FM_MODE_DEVIATION_5KHZ) != 0;
}

/**
 * @brief 设置 FM 频偏
 * @param is5khz true 表示 FM 频偏为 5khz，false 表示 FM 频偏 = 2.5khz
 */
void RadioManagement_FmDevSet5khz(bool is5khz)
{
    if (is5khz)
    {
        ts.flags2 |= FLAGS2_FM_MODE_DEVIATION_5KHZ;
    }
    else
    {
        ts.flags2 &= ~FLAGS2_FM_MODE_DEVIATION_5KHZ;
    }
}

/**
 * @brief 判断变频器（Transverter）功能是否启用
 * @return 若变频器模式已启用则返回 true
 */
bool RadioManagement_Transverter_IsEnabled()
{
    return (ts.xverter_mode & 0xf) > 0;
    }

/**
 * @brief 计算经变频器换算后的实际频率
 * @param dial_freq 拨盘频率
 * @param trx_mode 收发模式（RX/TX）
 * @return 换算后的实际频率
 */
uint64_t RadioManagement_Transverter_GetFreq(const uint32_t dial_freq, const uint8_t trx_mode)
{
    uint32_t xverter_offset = (ts.xverter_offset_tx != 0 && trx_mode == TRX_MODE_TX) ? ts.xverter_offset_tx : ts.xverter_offset;

    uint64_t offset_multiplier = xverter_offset>XVERTER_OFFSET_MAX_HZ? 1000 : 1;
    uint64_t offset_offset = xverter_offset - (xverter_offset>XVERTER_OFFSET_MAX_HZ ? ((XVERTER_OFFSET_MAX_HZ)-XVERTER_OFFSET_MAX_HZ/1000)  : 0);

    return dial_freq * ts.xverter_mode + offset_offset * offset_multiplier;
}
