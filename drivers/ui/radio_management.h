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
/*
 * radio_management.h
 *
 *  创建时间: 23.12.2016
 *      作者: danilo
 */

#ifndef DRIVERS_UI_RADIO_MANAGEMENT_H_
#define DRIVERS_UI_RADIO_MANAGEMENT_H_

#include "uhsdr_types.h"
#include "uhsdr_board.h"
// 频率公共结构体

#define MAX_DIGITS 11

typedef struct DialFrequency
{
    // 电位器值
    //
    // 用户可见频率，即拨盘频率
    // 并不总是 LO 频率，因为本设备是 IQ 收发机，
    // 在很多情况下会使用频率搬移。
    ulong   tune_old;           // 当前值
    ulong   tune_new;           // 请求值

    // 当前调谐步进
    ulong   tuning_step;        // 用户选择的步进
    ulong   selected_idx;       // 步进索引
    ulong   step_new;           // 以太网驱动请求的步进

    ulong   update_skip;

    // TCXO 例程系数/标志
    int     temp_factor;
    bool    temp_factor_changed;
    uchar   temp_enabled;
#define TCXO_MODE_MASK 0x0f
#define TCXO_UNIT_MASK 0x10
#define TCXO_UNIT_C 0x00
#define TCXO_UNIT_F 0x10

} DialFrequency;

// ------------------------------------------------
// 频率公共变量
extern DialFrequency               df;

typedef enum
{
    TCXO_OFF =              0,      // TXCO 温度补偿关闭,
    TCXO_ON  =              1,      // TCXO 温度补偿开启
    TCXO_STOP =             2,      // TXCO 温度补偿关闭，但仍读取温度传感器
    TCXO_STATE_NUMBER               // TCXO 设置状态的最大取值
} Tcxo_Mode_t;


/**
 * @brief 获取当前 TCXO 温度补偿模式
 * @return 当前 TCXO 模式（Tcxo_Mode_t 枚举值）
 */
static inline Tcxo_Mode_t RadioManagement_TcxoGetMode()
{
    return (df.temp_enabled & TCXO_MODE_MASK);
}
/**
 * @brief 设置 TCXO 温度补偿模式
 * @param mode 要设置的 TCXO 模式（Tcxo_Mode_t 枚举值）
 */
static inline void RadioManagement_TcxoSetMode(Tcxo_Mode_t mode)
{
    df.temp_enabled = (df.temp_enabled & ~TCXO_MODE_MASK) | (mode & TCXO_MODE_MASK) ;
}

/**
 * @brief 判断 TCXO 温度补偿是否处于启用状态
 * @return 若 TCXO 模式不为 TCXO_OFF 则返回 true
 */
static inline bool RadioManagement_TcxoIsEnabled()
{
    return (RadioManagement_TcxoGetMode())!= TCXO_OFF;
}

/**
 * @brief 设置 TCXO 温度显示所用的单位
 * @param unit 温度单位（TCXO_UNIT_C 或 TCXO_UNIT_F）
 */
static inline void RadioManagement_TcxoSetUnit(uint8_t unit)
{
    df.temp_enabled = (df.temp_enabled & ~TCXO_UNIT_MASK) | (unit & TCXO_UNIT_MASK);
}

/**
 * @brief 判断 TCXO 温度单位是否为华氏度
 * @return 若温度单位为 TCXO_UNIT_F 则返回 true
 */
static inline bool RadioManagement_TcxoIsFahrenheit()
{
    return (df.temp_enabled & TCXO_UNIT_MASK) == TCXO_UNIT_F;
}

// PA 功率电平设置枚举
// 此顺序必须与 radio_management.c 中 power_levels 的条目顺序一致！
typedef enum
{
    PA_LEVEL_FULL = 0,
    PA_LEVEL_HIGH,
    PA_LEVEL_MEDIUM,
    PA_LEVEL_LOW,
    PA_LEVEL_MINIMAL,
    PA_LEVEL_TUNE_KEEP_CURRENT
} power_level_t;


typedef struct {
    power_level_t id;
    int32_t   mW;
} power_level_desc_t;

typedef struct {
    const power_level_desc_t* levels;
    const uint32_t count;
} pa_power_levels_info_t;

extern const pa_power_levels_info_t mchf_power_levelsInfo;

typedef struct
{
    char* name;
    float32_t  reference_power;
    uint32_t  max_freq;
    uint32_t  min_freq;
    int32_t max_am_power;
    int32_t max_power; // 功率电平上限，用于显示
} pa_info_t;

extern const pa_info_t mchf_pa;


#define PA_LEVEL_DEFAULT        PA_LEVEL_MEDIUM     // 默认功率电平

#define DEFAULT_FREQ_OFFSET     3000              // 加载"默认"频率时在 LO 频率上施加的偏移量

// 该列表必须与 RadioManagement.h 中定义的 bandInfo 结构的顺序一致
typedef enum
{
    BAND_MODE_80 = 0,
    BAND_MODE_60 = 1,
    BAND_MODE_40 = 2,
    BAND_MODE_30 = 3,
    BAND_MODE_20 = 4,
    BAND_MODE_17 = 5,
    BAND_MODE_15 = 6,
    BAND_MODE_12 = 7,
    BAND_MODE_10 = 8,
    BAND_MODE_6 =  9,
    BAND_MODE_4 =  10,
    BAND_MODE_2 =  11,
    BAND_MODE_70 = 12,
    BAND_MODE_23 = 13,
    BAND_MODE_2200 = 14,
    BAND_MODE_630 = 15,
    BAND_MODE_160 = 16,
    BAND_MODE_GEN = 17          // 全段覆盖
} band_mode_t;


typedef enum
{
    COUPLING_2200M = 0,
    COUPLING_630M,
    COUPLING_160M,
    COUPLING_80M,
    COUPLING_40M,
    COUPLING_20M,
    COUPLING_15M,
    COUPLING_6M,
    COUPLING_2M,
    COUPLING_70CM,
    COUPLING_23CM,
    COUPLING_MAX
} filter_band_t;

typedef struct BandInfo
{
    uint32_t tune;
    uint32_t size;
    const char* name;
    uint32_t band_mode;
    bool    rx_only;
} BandInfo;

#define RADIO_BAND_SELECT_MIN_FREQ  1800000U
#define RADIO_BAND_SELECT_WRAP_FREQ 32000000U

/**
 * @brief 判断指定频段是否可被选择（位于可选频率范围内）
 * @param band 指向频段信息结构体的指针
 * @return 若该频段有效且完全落在可选范围内则返回 true
 */
static inline bool RadioManagement_IsBandSelectable(const BandInfo* band)
{
    return band != 0
            && band->tune >= RADIO_BAND_SELECT_MIN_FREQ
            && band->tune < RADIO_BAND_SELECT_WRAP_FREQ
            && band->size <= (RADIO_BAND_SELECT_WRAP_FREQ - band->tune);
}

/**
 *
 * @param band
 * @return 若该频段为所谓的通用频段（即所有不属于业余发射频段的部分）则返回 true
 */
static inline bool RadioManagement_IsGenericBand(const BandInfo* band)
{
    return band->size == 0;
}

typedef struct
{
    const BandInfo** bands;
    const char* name;
} BandInfoSet;

extern const BandInfoSet bandInfos[];
extern const int BAND_INFO_SET_NUM;
#define BAND_INFO_SET_DEFAULT 0 // 第一个条目为默认条目，这是一个"覆盖所有区域"的频段集
extern uint8_t bandinfo_idx;

typedef const BandInfo BandInfo_c;
extern BandInfo_c **bandInfo;

typedef struct band_regs_s
{
    VfoReg band[MAX_BAND_NUM];
} BandRegs;

extern bool band_enabled[MAX_BAND_NUM]; // 记录哪些频段将被使用（或被忽略）

typedef enum
{
    // VFO_WORK = 0
    VFO_A = 0,
    VFO_B,
    VFO_MAX
} vfo_name_t;
// 工作寄存器加上 VFO A 和 VFO B 寄存器。
extern BandRegs vfo[VFO_MAX];

/**
 * @brief 获取当前活动的 VFO
 * @return 当前活动的 VFO 名称（VFO_A 或 VFO_B）
 */
vfo_name_t get_active_vfo(void);


// SWR 与 RF 功率表公共变量
typedef struct SWRMeter
{
    float fwd_calc;         // 以 A/D 单位表示的正向功率读数
    float rev_calc;         // 以 A/D 单位表示的反向功率读数
    float fwd_pwr;          // 正向功率（瓦），当前测量值
    float rev_pwr;          // 反向功率（瓦），当前测量值
    float fwd_pwr_avg;      // 正向功率（瓦），平均值
    float rev_pwr_avg;      // 反向功率（瓦），平均值

    float fwd_dbm;          // 正向功率（dBm）
    float rev_dbm;          // 反向功率（dBm）
    float vswr;             // 电压驻波比
    float vswr_dampened;        // 经阻尼处理的驻波比读数
    bool  pwr_meter_disp;       // 若需要显示数值式 FWD/REV 功率表（毫瓦）则为 TRUE
    bool  pwr_meter_was_disp;   // 若数值式 FWD/REV 功率表之前正在显示则为 TRUE（用于清除显示）
    uchar   p_curr;         // 用于更新功率表的计数
    uchar   sensor_null;        // 用于抵消传感器的偏置电压

    uint8_t coupling_calc[COUPLING_MAX];

    bool high_vswr_detected;

} SWRMeter;

// 新增模式时须保持配置兼容性，
// 同时还需要扩展 radio_management.c 中的 cw_mode_map 以包含新模式
enum {
    CW_OFFSET_USB_TX  =   0,        // USB 模式下的 CW，当接收频率已调至零拍时显示的是发射频率
    CW_OFFSET_LSB_TX,               // LSB 模式下的 CW，当接收频率已调至零拍时显示的是发射频率
    CW_OFFSET_AUTO_TX,              // 与 CW_OFFSET_USB_TX 相同，但频率 < 10 MHz 时用 LSB，>= 10 MHz 时用 USB
    CW_OFFSET_USB_RX,               // USB 模式下的 CW，当接收信号与侧音一致时显示的是接收频率
    CW_OFFSET_LSB_RX,               // LSB 模式下的 CW，当接收信号与侧音一致时显示的是接收频率
    CW_OFFSET_AUTO_RX,              // 与 CW_OFFSET_USB_RX 相同，但频率 < 10 MHz 时用 LSB，>= 10 MHz 时用 USB
    CW_OFFSET_USB_SHIFT,            // USB 模式下的 CW，LO 偏移，当信号与侧音一致时显示的是接收频率
    CW_OFFSET_LSB_SHIFT,            // LSB 模式下的 CW，LO 偏移，当信号与侧音一致时显示的是接收频率
    CW_OFFSET_AUTO_SHIFT,           // 与 "CW_OFFSET_USB_SHIFT" 相同，但频率 <10 MHz 时用 LSB，>= 10 MHz 时用 USB
    CW_OFFSET_NUM                   // 模式总数
};

#define CW_OFFSET_MODE_DEFAULT  CW_OFFSET_USB_TX   // 默认 CW 偏移设置

typedef enum {
    CW_SB_USB = 0,
    CW_SB_LSB,
    CW_SB_AUTO
} cw_sb_t;

typedef enum {
    CW_OFFSET_TX = 0,
    CW_OFFSET_RX,
    CW_OFFSET_SHIFT
} cw_dial_t;

typedef enum
{
    DigitalMode_None = 0,
    /* 占位:这个编号曾经是 FreeDV。保留空位是为了让已保存的配置和
     * CAT 命令里的数字模式编号保持不变(RTTY 仍是 2、BPSK 仍是 3)。
     * 该项在 digimodes[] 里 enabled=false,界面上不会被选中。 */
    DigitalMode_Reserved_FreeDV,
    DigitalMode_RTTY,
    DigitalMode_BPSK,
    DigitalMode_Num_Modes
} digital_modes_t;

typedef struct
{
    const char* label;
    const uint32_t enabled;
} digital_mode_desc_t;

// 以下描述表必须按 radio_management.h 中枚举 digital_modes_t 的顺序排列
// 该表存放在闪存中（由于 const 修饰），不可写入
// 如需按模式存放运行数据 [可读/可写]，请使用另一张按模式排序的表
extern const digital_mode_desc_t digimodes[DigitalMode_Num_Modes];


typedef struct
{
    cw_dial_t dial_mode;
    cw_sb_t sideband_mode;
} cw_mode_map_entry_t;

extern const cw_mode_map_entry_t cw_mode_map[];

// SWR/功率表
extern SWRMeter                    swrm;

/**
 * @brief 判断发射是否被禁用
 * @return 若存在任何发射禁用标志则返回 true
 */
static inline bool RadioManagement_IsTxDisabled()
{
    return (ts.tx_disable > 0);
}

/**
 * @brief 判断发射是否被指定来源禁用
 * @param whom 发射禁用标志位
 * @return 若指定来源的发射禁用标志已置位则返回 true
 */
static inline bool RadioManagement_IsTxDisabledBy(uint8_t whom)
{
    return ((ts.tx_disable & (whom)) > 0);
}

/**
 * @brief 返回给定收发状态下"真实"的频率搬移模式，实际模式可能因调制需求而与配置值不同
 * @param txrx_mode 收发模式（RX/TX）
 * @param dmod_mode 解调模式
 * @param iq_freq_mode 已配置的 IQ 频率搬移模式
 * @return 实际使用的频率搬移模式
 */
uint32_t RadioManagement_GetRealFreqTranslationMode(uint32_t txrx_mode, uint32_t dmod_mode, uint32_t iq_freq_mode);
/**
 * @brief 根据给定频率识别业余波段
 * @param freq 频率，单位 Hz
 * @return 业余波段信息；若不属于已知业余波段则返回通用波段信息
 */
const BandInfo* RadioManagement_GetBand(ulong freq);
/**
 * @brief 返回该频率"应该使用"的业余波段(按到波段区间的距离取最近者),永远不含 Gen
 *
 * 与 RadioManagement_GetBand() 分工不同,详见 radio_management.c 中的函数说明:
 * 本函数用于推导 ts.band(Bnd 标签、vfo 槽位、EEPROM、CAT),不用于显示 Gen/广播段名,
 * 也不用于功率系数或发射限制。那些仍然走 RadioManagement_GetBand()。
 *
 * @param freq 频率,单位 Hz
 * @return 最近的业余波段;若一个可用波段都没有则退回 RadioManagement_GetBand(freq)
 */
const BandInfo* RadioManagement_GetClosestBand(uint32_t freq);
/**
 * @brief 判断给定频率是否位于指定频段的范围内
 * @param bandinfo 指向该频段信息的指针
 * @param freq 待检查的频率
 * @return 若频率在该频段范围内则返回 true
 */
bool RadioManagement_FreqIsInBand(BandInfo_c * bandinfo, const uint32_t freq);
/**
 * @brief 判断给定频率是否位于任一已启用的频段内
 * @param freq 待检查的频率
 * @return 若频率位于当前任一已启用频段内则返回 true
 */
bool RadioManagement_FreqIsInEnabledBand ( uint32_t freq );
/**
 * @brief 根据频段存储器索引查找对应的频段信息，
 * 这样 VFO 频段存储就无需与频段信息严格同序
 * @param new_band_index 频段索引
 * @return 与给定索引匹配的频段；若未找到则返回当前频段信息
 */
const BandInfo* RadioManagement_GetBandInfo(uint8_t new_band_index);
/**
 * @brief API 函数，实现更改功率电平（含滤波器更改）的应用逻辑
 * @param band 当前频段信息
 * @param power_level 请求的功率电平（PA_LEVEL 常量），无效值不会被接受
 * @return 若功率电平已更改则返回 true，否则返回 false
 */
bool RadioManagement_SetPowerLevel(const BandInfo* band, power_level_t power_level);
/**
 * @brief 开启或关闭调谐（TUNE）模式
 * @param tune true 进入调谐，false 退出调谐
 * @return 若当前处于发射（调谐）状态则返回 true
 */
bool RadioManagement_Tune(bool tune);
/**
 * @brief 测量并计算发射输出功率和驻波比，需定期调用
 * @return 若计算出了新的数值则返回 true
 */
bool RadioManagement_UpdatePowerAndVSWR(void);
/**
 * @brief 启用或停用数字编解码器（或恢复模拟方式）
 * @param codec 编解码器编号（0 表示模拟语音）
 * @param enableCodec 是否启用数字编解码器
 */
void RadioManagement_ChangeCodec(uint32_t codec, bool enableCodec);
/**
 * @brief 将本振（LO）更改到由拨盘频率换算出的调谐频率
 * @param force_update 是否强制更新
 * @param dial_freq 拨盘频率
 * @param txrx_mode 收发模式
 * @return 若频率更改已成功执行（无待处理）则返回 true
 */
bool RadioManagement_ChangeFrequency(bool force_update, uint32_t dial_freq,uint8_t txrx_mode);
/**
 * @brief 处理 PTT 的按下与释放，完成 TX 的开始与结束
 */
void RadioManagement_HandlePttOnOff(void);
/**
 * @brief 在可能引起可闻爆音等干扰的更改期间临时静音接收音频，
 * 数十毫秒后将自动解除静音
 */
void RadioManagement_MuteTemporarilyRxAudio(void);

/**
 * @brief 查找当前模式之外的下一个可用解调模式
 * @param loc_mode 当前解调模式
 * @return 新模式；若无其他可用模式则返回当前模式
 */
uint32_t RadioManagement_NextNormalDemodMode(uint32_t loc_mode);
/**
 * @brief 为给定模式查找下一个相关的备选模式（例如对 USB 返回 LSB）
 * @param loc_mode 当前解调模式
 * @return 下一个备选模式；若未找到则返回原模式
 */
uint32_t RadioManagement_NextAlternativeDemodMode(uint32_t loc_mode);

/**
 * @brief 校验指定拨盘频率是否可用于发射（频段允许发射、PA 频率范围支持且 LO 可调谐）
 * @param dial_freq 拨盘频率
 * @return 振荡器结果码，可发射时为 OSC_OK
 */
Oscillator_ResultCodes_t RadioManagement_ValidateFrequencyForTX(uint32_t dial_freq);
/**
 * @brief 判断给定解调模式在当前配置下是否可用（未被禁用且符合自动选择规则）
 * @param demod_mode 待检查的解调模式
 * @return 若该模式当前可用则返回 true
 */
bool RadioManagement_IsApplicableDemodMode(uint32_t demod_mode);
/**
 * @brief 在接收与发射模式之间切换，执行 PTT 相关的全部信号路径切换
 * @param txrx_mode 目标收发模式（RX/TX）
 * @param tune_mode 是否处于调谐模式（影响侧音设置）
 */
void RadioManagement_SwitchTxRx(uint8_t txrx_mode, bool tune_mode);
/**
 * @brief 判断指定解调模式当前是否使用 LSB 边带
 * @param dmod_mode 解调模式
 * @return 若为 LSB 则返回 true
 */
bool RadioManagement_LSBActive(uint16_t dmod_mode);
/**
 * @brief 判断指定解调模式当前是否使用 USB 边带
 * @param dmod_mode 解调模式
 * @return 若不使用双边带且不是 LSB 则返回 true
 */
bool RadioManagement_USBActive(uint16_t dmod_mode);
/**
 * @brief 按请求值重新计算并设置 PA 偏置
 */
void RadioManagement_SetPaBias(void);
/**
 * @brief 根据 CW 偏移设置计算 CW 应使用的边带模式
 * @return false 表示使用 USB，true 表示使用 LSB
 */
bool RadioManagement_CalculateCWSidebandMode(void);
/**
 * @brief 切换到新的解调模式，完成编解码器、处理链、侧音及相关状态的全部切换
 * @param new_mode 新的解调模式
 */
void RadioManagement_SetDemodMode(uint8_t new_mode);
/**
 * @brief 计算并设置 IQ 信号 ADC 的接收音频编解码器增益，并检测信号削波，需每 40ms 定期调用
 */
void RadioManagement_HandleRxIQSignalCodecGain(void);
/**
 * @brief 将 CW 偏移配置值转换为对应的模式映射表条目
 * @param cw_offset_mode CW 偏移模式配置值
 * @return 指向对应映射表条目的指针；配置值越界时返回第一个条目
 */
const cw_mode_map_entry_t* RadioManagement_CWConfigValueToModeEntry(uint8_t cw_offset_mode);
/**
 * @brief 将模式映射表条目转换回 CW 偏移配置值
 * @param mode_entry 指向模式映射表条目的指针
 * @return 对应的配置值；未找到时返回默认配置值
 */
uint8_t RadioManagement_CWModeEntryToConfigValue(const cw_mode_map_entry_t* mode_entry);
/**
 * @brief 判断指定解调模式是否同时使用上下两个边带
 * @param dmod_mode 解调模式
 * @return 若使用双边带则返回 true
 */
bool RadioManagement_UsesBothSidebands(uint16_t dmod_mode);
/**
 * @brief 判断在给定频率下存储的功率系数应按粗调还是细调（分辨率为粗调的 4 倍）解释
 * @param freq 频率，单位 Hz
 * @return 若启用了相应频段的功率系数衰减则返回 true
 */
bool RadioManagement_IsPowerFactorReduce(uint32_t freq);
/**
 * @brief 判断当前调制/收发模式在发射期间是否能产生侧音，RX 和 TX 期间均可调用
 * @return 若所选调制模式允许使用侧音则返回 true
 */
bool RadioManagement_UsesTxSidetone(void);
/**
 * @brief 在 VFO A 与 VFO B 之间切换，保存当前 VFO 设置并载入目标 VFO 的频率与模式
 */
void RadioManagement_ToggleVfoAB(void);

/**
 * @brief 查询 FM 频偏设置
 * @return true 表示 FM 频偏为 5 kHz，false 表示 FM 频偏为 2.5 kHz
 */
bool RadioManagement_FmDevIs5khz(void);
/**
 * @brief 设置 FM 频偏
 * @param is5khz true 表示 FM 频偏为 5 kHz，false 表示 FM 频偏为 2.5 kHz
 */
void RadioManagement_FmDevSet5khz(bool is5khz);

/**
 * @brief 返回当前发射所用的 LO 拨盘频率
 * @return LO 频率，单位 Hz
 */
uint32_t RadioManagement_GetTXDialFrequency(void);
/**
 * @brief 返回当前接收所用的 LO 拨盘频率
 * @return LO 频率，单位 Hz
 */
uint32_t RadioManagement_GetRXDialFrequency(void);
/**
 * @brief 返回 CW 模式下已调谐频率相对拨盘频率的偏移量
 * @return 偏移量，单位 Hz
 */
int32_t  RadioManagement_GetCWDialOffset(void);

/**
 * @brief 判断变频器（Transverter）功能是否启用
 * @return 若变频器模式已启用则返回 true
 */
bool     RadioManagement_Transverter_IsEnabled(void);
/**
 * @brief 计算经变频器换算后的实际频率
 * @param dial_freq 拨盘频率
 * @param trx_mode 收发模式（RX/TX）
 * @return 换算后的实际频率
 */
uint64_t RadioManagement_Transverter_GetFreq(const uint32_t dial_freq, const uint8_t trx_mode);


/**
 * @brief 请求尽快开启发射，这是异步请求，TX 真正开启前可能有延迟
 */
void RadioManagement_Request_TxOn(void);
/**
 * @brief 请求尽快关闭发射，这是异步请求，TX 真正关闭前可能有延迟
 */
void RadioManagement_Request_TxOff(void);

/**
 * @brief 检查所有资源是否可用，以判断能否在中断中安全地进行收/发切换
 * @return 若可以在中断中切换收/发模式则返回 true
 */
bool RadioManagement_SwitchTxRx_Possible(void);
/**
 * @brief 判断给定模式参数是否表示将在零中频（而非偏移频率）发射
 * @param dmod_mode 解调模式
 * @param digital_mode 数字模式
 * @return 若在零中频发射则返回 true
 */
bool RadioManagement_IsTxAtZeroIF(uint8_t dmod_mode, uint8_t digital_mode);

/**
 * @brief 在 VFO 与存储器模式之间切换
 */
static inline void RadioManagement_ToggleVfoMem()
{
    ts.vfo_mem_flag = ! ts.vfo_mem_flag;
}

/**
 * @brief 判断当前是否处于 RTTY 数字模式
 * @return 若解调模式为 DIGI 且数字模式为 RTTY 则返回 true
 */
static inline bool is_demod_rtty()
{
	return ts.dmod_mode == DEMOD_DIGI && ts.digital_mode == DigitalMode_RTTY;
}

/**
 * @brief 判断当前是否处于 BPSK（PSK）数字模式
 * @return 若解调模式为 DIGI 且数字模式为 BPSK 则返回 true
 */
static inline bool is_demod_psk()
{
	return ts.dmod_mode == DEMOD_DIGI && ts.digital_mode == DigitalMode_BPSK;
}

/**
 * @brief 禁止在中断中进行收/发切换
 */
static inline void RadioManagement_TxRxSwitching_Disable()
{
    ts.txrx_switching_enabled = false;
}

/**
 * @brief 允许在中断中进行收/发切换
 */
static inline void RadioManagement_TxRxSwitching_Enable()
{
    ts.txrx_switching_enabled = true;
}

/**
 * @brief 查询中断中的收/发切换是否被允许
 * @return 若已允许则返回 true
 */
static inline bool RadioManagement_TxRxSwitching_IsEnabled()
{
    return ts.txrx_switching_enabled;
}

#endif /* DRIVERS_UI_RADIO_MANAGEMENT_H_ */
