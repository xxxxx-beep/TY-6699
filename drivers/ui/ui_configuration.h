/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **               a powerful firmware for STM32 based SDR transceivers              **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  File name:                                                                     **
 **  Description:                                                                   **
 **  Last Modified:                                                                 **
 **  Licence:		GNU GPLv3                                                      **
 ************************************************************************************/

#ifndef DRIVERS_UI_UI_CONFIGURATION_H_
#define DRIVERS_UI_UI_CONFIGURATION_H_
#include "uhsdr_board.h"

enum
{
    ConfigEntry_Stop = 0,
    ConfigEntry_UInt8,
    ConfigEntry_UInt16,
    ConfigEntry_UInt32_16,
    ConfigEntry_Int32_16,
    ConfigEntry_Int16,
	ConfigEntry_Int32,			//此类型保存并读取后续两个 16 位字
	ConfigEntry_UInt8x2,      // 此类型保存存储于 16 位结构中的两个独立 8 位值；这适用于彼此独立的默认值
//  ConfigEntry_Bool,
	Calib_Val = 0x10000000,     // 若与普通 ConfigEntry_... 值进行或运算，则表示该参数为硬件校准参数。
	ConfigEntry_TypeMask = 0x0000ffff, // 支持 2^16 种不同类型，数量充足。
};

typedef struct
{
    int typeId;
    uint16_t id;
    volatile void* val_ptr;
    int32_t val_default;
    int32_t val_min;
    int32_t val_max;
    // uint16_t item_count; // 0 or 1 indicates single value; higher values indicate arrays
    // uint16_t  item_data_spacing; // only used for 32bit values; indicates the distance of the higher 16 bits from the lower 16bits
} ConfigEntryDescriptor;

const ConfigEntryDescriptor* UiConfiguration_GetEntry(uint16_t id);

void        UiConfiguration_LoadEepromValues(bool load_freq_mode_defaults, bool load_eeprom_defaults);
uint16_t    UiConfiguration_SaveEepromValues(void);
/** 只把 CB 分区恢复为默认值(内存中,下次保存写入);SDR 配置与当前模式选择不动。 */
void        UiConfiguration_ResetCbToDefaults(void);

// 以下为配置值定义
//
//
#define SIDETONE_MAX_GAIN   15      // 最大侧音增益
#define DEFAULT_SIDETONE_GAIN   5   // 默认侧音增益
//
#define CW_KEYER_SPEED_MIN     5       // 最小键控速度
#define CW_KEYER_SPEED_MAX     48      // 最大键控速度
#define CW_KEYER_SPEED_DEFAULT 20      // 默认键控速度
//

//
#define USB_FREQ_THRESHOLD  (10000000)    // 默认使用 USB 的拨号频率（及以上），单位 Hz
//
//
#define MIN_RIT_VALUE       -60     // 最小 RIT 值：-1.2 kHz
#define MAX_RIT_VALUE       60      // 最大 RIT 值：+1.2 kHz

#define LINEOUT_GAIN_DEFAULT    0x49    // 默认线路输出增益设置，单位 dB 步进
#define LINEOUT_GAIN_MIN        1       // 最小线路输出增益设置，单位 dB 步进
#define LINEOUT_GAIN_MAX        0x50    // 最大线路输出增益设置，单位 dB 步进


#define AUDIO_GAIN_DEFAULT  30      // 默认音频增益
#define AUDIO_GAIN_MAX      30      // 最大音频增益设置

#define DIG_GAIN_MAX        31      // 最大数字(DIG)模式增益设置
#define DIG_GAIN_DEFAULT    16      // 默认数字(DIG)模式增益

//
// 以下定义菜单系统中的最大音量设置
//
#define MAX_VOLUME_MIN              8       // 最大音量的最小设置
#define MAX_VOLUME_MAX              AUDIO_GAIN_MAX      // 最大音量的最大设置
#define MAX_VOLUME_DEFAULT          AUDIO_GAIN_DEFAULT
//
#define MAX_VOLUME_RED_THRESH  10      // “最大音量”设置小于等于此值时显示红色警告
#define MAX_VOLUME_YELLOW_THRESH  16  // “最大音量”设置小于等于此值时显示黄色警告

#define MAGNIFY_MIN                 0
#define MAGNIFY_MAX                 5
#define MAGNIFY_DEFAULT             0
#define MAGNIFY_NUM                 (MAGNIFY_MAX+1)

//
#define PA_BIAS_MAX         115     // 最大 PA 偏置设置
#define PA_BIAS_DEFAULT     50       // 默认 PA 偏置设置
#define PA_BIAS_LOW_LIMIT   20      // 最小偏置设置（低于此值时显示红色）
//
#define BIAS_OFFSET         25      // 加到偏置设置上的偏移值
// DA 值 =（偏移量 + 2×设置值），DA 值范围为 0–255
//

#define XVERTER_MULT_MAX        10      // xverter 模式下的最大 LO 倍频
#define XVERTER_OFFSET_MAX_HZ    999999000   // 收发转换器偏移量单位为 Hz（999,999,999 Hz），超过千赫兹范围
#define XVERTER_OFFSET_MAX      1019999999   // 最大收发转换器偏移量（19,999,999,999 kHz，约 20 GHz）
//
#define AUTO_LSB_USB_OFF        0
#define AUTO_LSB_USB_ON         1
#define AUTO_LSB_USB_60M        2
#define AUTO_LSB_USB_MAX        2
#define AUTO_LSB_USB_DEFAULT    AUTO_LSB_USB_60M

// 用于限制电压表校准参数
//
#define POWER_VOLTMETER_CALIBRATE_DEFAULT   100
#define POWER_VOLTMETER_CALIBRATE_MIN       00
#define POWER_VOLTMETER_CALIBRATE_MAX       200

#define LOW_POWER_CONFIG_DEFAULT  (90-LOW_POWER_THRESHOLD_OFFSET)
#define LOW_POWER_CONFIG_MIN  0
#define LOW_POWER_CONFIG_MAX  (LOW_POWER_ENABLE_MASK + LOW_POWER_THRESHOLD_MAX)

#define SWR_CAL_MIN             75
#define SWR_CAL_MAX             150
#define SWR_CAL_DEFAULT             100
//
#define SENSOR_NULL_MIN             75
#define SENSOR_NULL_MAX             125
#define SENSOR_NULL_DEFAULT         100


#define SPEC_COLOUR_TRACE_DEFAULT   SPEC_RED1   // RS-918: 频谱迹线默认红色
#define SPEC_COLOUR_TRACEBW_DEFAULT SPEC_WHITE
#define SPEC_COLOUR_BACKGRBW_DEFAULT 20
#define SPEC_COLOUR_GRID_DEFAULT    SPEC_BLACK  // RS-918: 频谱网格默认黑色
#define SPEC_COLOUR_SCALE_DEFAULT   SPEC_GREY4
#define FILTER_DISP_COLOUR_DEFAULT  SPEC_GREY4

//
// *************************************************************************************************************************
//
// EEPROM 项目 ID
//
// 这些不使用 enum，因为编号绝不能改变
// 插入新变量时：所有新变量都应放在
// 列表末尾，以保持与旧版本及其设置的兼容性！
// 若固件不再使用某个 ID，不要删除该 ID 条目，只需将其注释掉！
// 这样可跟踪某个 ID 过去的特定用途。
// 未经慎重考虑不得重复使用已用过的 ID。旧条目可能
// 导致新固件出现意外行为，反之亦然
// 从新固件降级到旧固件时。
//
//

#define EEPROM_ZERO_LOC			            0
#define EEPROM_BAND_MODE					1
#define EEPROM_FREQ_HIGH					2
#define EEPROM_FREQ_LOW						3
#define EEPROM_FREQ_STEP					4
#define EEPROM_TX_AUDIO_SRC					5
#define EEPROM_TCXO_STATE					6
#define EEPROM_PA_BIAS						7
#define EEPROM_AUDIO_GAIN					8
#define EEPROM_RX_CODEC_GAIN				9
#define EEPROM_MAX_VOLUME					10
#define EEPROM_POWER_STATE					11
#define EEPROM_TX_POWER_LEVEL				12
#define EEPROM_CW_KEYER_SPEED				13
#define EEPROM_CW_KEYER_MODE				14
#define EEPROM_CW_SIDETONE_GAIN				15
#define EEPROM_MIC_BOOST					16
#define EEPROM_TX_IQ_80M_GAIN_BALANCE		17      // 发射增益平衡
#define EEPROM_TX_IQ_80M_PHASE_BALANCE		18      // 发射相位平衡
#define EEPROM_RX_IQ_80M_GAIN_BALANCE		19
#define EEPROM_RX_IQ_80M_PHASE_BALANCE		20

#if 0 /* config value locations below are no longer in use since 2.5.18 */
#define EEPROM_BAND0_MODE					21      // 每波段的频段/模式/滤波器存储，波段索引从此处开始
#define EEPROM_BAND1_MODE					22
#define EEPROM_BAND2_MODE					23
#define EEPROM_BAND3_MODE					24
#define EEPROM_BAND4_MODE					25
#define EEPROM_BAND5_MODE					26
#define EEPROM_BAND6_MODE					27
#define EEPROM_BAND7_MODE					28
#define EEPROM_BAND8_MODE					29
#define EEPROM_BAND9_MODE					30
#define EEPROM_BAND10_MODE					31
#define EEPROM_BAND11_MODE					32
#define EEPROM_BAND12_MODE					33
#define EEPROM_BAND13_MODE					34
#define EEPROM_BAND14_MODE					35
#define EEPROM_BAND15_MODE					36
#define EEPROM_BAND16_MODE					37
#define EEPROM_BAND17_MODE					38      // “浮动”通用覆盖波段
//
//
#define EEPROM_BAND0_FREQ_HIGH				39      // 每波段频率高字，波段索引从此处开始
#define EEPROM_BAND1_FREQ_HIGH				40
#define EEPROM_BAND2_FREQ_HIGH				41
#define EEPROM_BAND3_FREQ_HIGH				42
#define EEPROM_BAND4_FREQ_HIGH				43
#define EEPROM_BAND5_FREQ_HIGH				44
#define EEPROM_BAND6_FREQ_HIGH				45
#define EEPROM_BAND7_FREQ_HIGH				46
#define EEPROM_BAND8_FREQ_HIGH				47
#define EEPROM_BAND9_FREQ_HIGH				48
#define EEPROM_BAND10_FREQ_HIGH				49
#define EEPROM_BAND11_FREQ_HIGH				50
#define EEPROM_BAND12_FREQ_HIGH				51
#define EEPROM_BAND13_FREQ_HIGH				52
#define EEPROM_BAND14_FREQ_HIGH				53
#define EEPROM_BAND15_FREQ_HIGH				54
#define EEPROM_BAND16_FREQ_HIGH				55
#define EEPROM_BAND17_FREQ_HIGH				56      // “浮动”通用覆盖波段
//
//
#define EEPROM_BAND0_FREQ_LOW				57      // 每波段频率高字，波段索引从此处开始
#define EEPROM_BAND1_FREQ_LOW				58
#define EEPROM_BAND2_FREQ_LOW				59
#define EEPROM_BAND3_FREQ_LOW				60
#define EEPROM_BAND4_FREQ_LOW				61
#define EEPROM_BAND5_FREQ_LOW				62
#define EEPROM_BAND6_FREQ_LOW				63
#define EEPROM_BAND7_FREQ_LOW				64
#define EEPROM_BAND8_FREQ_LOW				65
#define EEPROM_BAND9_FREQ_LOW				66
#define EEPROM_BAND10_FREQ_LOW				67
#define EEPROM_BAND11_FREQ_LOW				68
#define EEPROM_BAND12_FREQ_LOW				69
#define EEPROM_BAND13_FREQ_LOW				70
#define EEPROM_BAND14_FREQ_LOW				71
#define EEPROM_BAND15_FREQ_LOW				72
#define EEPROM_BAND16_FREQ_LOW				73
#define EEPROM_BAND17_FREQ_LOW				74      // “浮动”通用覆盖波段

#endif
//
//
#define EEPROM_FREQ_CAL						75      // 频率校准
#define EEPROM_NB_SETTING					76      // 噪声抑制器设置
//#define EEPROM_AGC_MODE						77      // AGC setting
#define EEPROM_MIC_GAIN						78      // 麦克风增益设置
#define EEPROM_LINE_GAIN					79      // 线路增益设置
#define EEPROM_SIDETONE_FREQ				80      // 侧音频率（Hz）
#define EEPROM_SPEC_SCOPE_SPEED				81      // 频谱显示速度
#define EEPROM_SPECTRUM_FILTER				82      // 频谱显示滤波器强度
//#define EEPROM_RX_GAIN						83      // RX Gain setting (e.g. minimum RF gain as might be used for manual AGC)
//#define EEPROM_AGC_CUSTOM_DECAY				84      // Custom setting for AGC decay rate
#define EEPROM_SPECTRUM_TRACE_COLOUR		85      // 频谱轨迹颜色自定义设置
#define EEPROM_SPECTRUM_GRID_COLOUR			86      // 频谱网格颜色自定义设置
#define EEPROM_SPECTRUM_SCALE_COLOUR		87      // 频谱频率刻度颜色自定义设置
#define EEPROM_PADDLE_REVERSE				88      // 为真时反转电键
#define EEPROM_CW_RX_DELAY					89      // 最后一个 CW 单元结束后返回接收的延迟
#define EEPROM_SPECTRUM_CENTRE_LINE_COLOUR	90  // 频谱网格中心标记颜色自定义设置
//
#define EEPROM_DETECTOR_COUPLING_COEFF_2200M 91  // 80 米正向/反向功率传感器的校准耦合系数
#define EEPROM_DETECTOR_COUPLING_COEFF_630M	92  // 80 米正向/反向功率传感器的校准耦合系数
#define EEPROM_DETECTOR_COUPLING_COEFF_80M	93  // 80 米正向/反向功率传感器的校准耦合系数
#define EEPROM_DETECTOR_COUPLING_COEFF_40M	94  // 60/40 米正向/反向功率传感器的校准耦合系数
#define EEPROM_DETECTOR_COUPLING_COEFF_20M	95  // 30/20/17 米正向/反向功率传感器的校准耦合系数
#define EEPROM_DETECTOR_COUPLING_COEFF_15M	96  // 15/12/10 米正向/反向功率传感器的校准耦合系数
//
// 以下系数用于设置 RF 输出功率
//
#define EEPROM_BAND0_5W						97      // 5 瓦功率设置，80m
#define EEPROM_BAND1_5W						98      // 5 瓦功率设置，60m
#define EEPROM_BAND2_5W						99      // 5 瓦功率设置，40m
#define EEPROM_BAND3_5W						100     // 5 瓦功率设置，30m
#define EEPROM_BAND4_5W						101     // 5 瓦功率设置，20m
#define EEPROM_BAND5_5W						102     // 5 瓦功率设置，17m
#define EEPROM_BAND6_5W						103     // 5 瓦功率设置，15m
#define EEPROM_BAND7_5W						104     // 5 瓦功率设置，12m
#define EEPROM_BAND8_5W						105     // 5 瓦功率设置，10m
#define EEPROM_BAND9_5W						106     // 5 瓦功率设置，6m
#define EEPROM_BAND10_5W					107     // 5 瓦功率设置，4m
#define EEPROM_BAND11_5W					108     // 5 瓦功率设置，2m
#define EEPROM_BAND12_5W					109     // 5 瓦功率设置，70cm
#define EEPROM_BAND13_5W					110     // 5 瓦功率设置，23cm
#define EEPROM_BAND14_5W					111     // 5 瓦功率设置，2200m
#define EEPROM_BAND15_5W					112     // 5 瓦功率设置，630m
#define EEPROM_BAND16_5W					113     // 5 瓦功率设置，160m
#define EEPROM_BAND17_5W					114     // 保留
//
#define EEPROM_BAND0_FULL					115     // “满功率”设置，80m
#define EEPROM_BAND1_FULL					116     // “满功率”设置，60m
#define EEPROM_BAND2_FULL					117     // “满功率”设置，40m
#define EEPROM_BAND3_FULL					118     // “满功率”设置，30m
#define EEPROM_BAND4_FULL					119     // “满功率”设置，20m
#define EEPROM_BAND5_FULL					120     // “满功率”设置，17m
#define EEPROM_BAND6_FULL					121     // “满功率”设置，15m
#define EEPROM_BAND7_FULL					122     // “满功率”设置，12m
#define EEPROM_BAND8_FULL					123     // “满功率”设置，10m
#define EEPROM_BAND9_FULL					124     // “满功率”设置，6m
#define EEPROM_BAND10_FULL					125     // “满功率”设置，4m
#define EEPROM_BAND11_FULL					126     // “满功率”设置，2m
#define EEPROM_BAND12_FULL					127     // “满功率”设置，70cm
#define EEPROM_BAND13_FULL					128     // “满功率”设置，23cm
#define EEPROM_BAND14_FULL					129     // “满功率”设置，2200m
#define EEPROM_BAND15_FULL					130     // “满功率”设置，630m
#define EEPROM_BAND16_FULL					131     // “满功率”设置，160m
#define EEPROM_BAND17_FULL					132     // 保留
//
#if 0 // No longer being used, superseded by filter path
#define EEPROM_FILTER_300HZ_SEL				133     // Selection of 300 Hz filter
#define EEPROM_FILTER_500HZ_SEL				134     // Selection of 500 Hz filter
#define EEPROM_FILTER_1K8_SEL				135     // Selection of 1.8 kHz filter
#define EEPROM_FILTER_2K3_SEL				136     // Selection of 2.3 kHz filter
#define EEPROM_FILTER_3K6_SEL				137     // Selection of 3.6 kHz filter
#define EEPROM_FILTER_WIDE_SEL				138     // Selection of "Wide" filter (>3.6kHz)
//
#endif
#define EEPROM_TX_IQ_10M_GAIN_BALANCE		139     // 发射增益平衡
#define EEPROM_TX_IQ_10M_PHASE_BALANCE		140     // 发射相位平衡
#define EEPROM_RX_IQ_10M_GAIN_BALANCE		141
#define EEPROM_RX_IQ_10M_PHASE_BALANCE		142
#define EEPROM_SENSOR_NULL					143     // 功率表传感器零点校准
//#define   EEPROM_REV_PWR_CAL				144     // REV power meter calibrate
//
#define EEPROM_XVERTER_DISP					145     // 为真时，显示频率叠加收发转换器偏移量
#define EEPROM_XVERTER_OFFSET_HIGH			146     // 收发转换器模式下显示频率偏移量，高字节
//
#define EEPROM_VFO_MEM_MODE					147     // VFO/分离/存储器配置位设置，详见变量“vfo_mem_mode”
//
#define EEPROM_XVERTER_OFFSET_LOW			148     // 上述值的低字节
//
#define EEPROM_SPECTRUM_MAGNIFY				149     // 为真时放大频谱显示
//
//#define EEPROM_WIDE_FILT_CW_DISABLE			150     // TRUE if wide filters are to be disabled in CW mode
//#define EEPROM_NARROW_FILT_SSB_DISABLE		151     // TRUE if narrow filters are to be disabled in SSB mode
//
#define EEPROM_AM_MODE_DISABLE				152     // 为真时禁用 AM 模式
//
#define EEPROM_PA_CW_BIAS					153     // 非零时，这是 CW 模式下的 PA 偏置设置
//
#define EEPROM_SPECTRUM_DB_DIV				154     // 频谱显示 dB/刻度
#define EEPROM_SPECTRUM_AGC_RATE			155     // 频谱显示的 AGC 设置
//
#define EEPROM_METER_MODE					156     // 保存的仪表模式设置
//
#define EEPROM_ALC_DECAY_TIME				157     // ALC 衰减时间
#define EEPROM_ALC_POSTFILT_TX_GAIN			158     // ALC 后置滤波器发射音频增益
//
#define EEPROM_STEP_SIZE_CONFIG				159     // 为真时，在频率数字下显示表示步进大小的下划线
//
#define EEPROM_DSP_MODE						160     // 保存 DSP 工作模式
#define EEPROM_DSP_NR_STRENGTH				161     // 保存 DSP 降噪工作强度
#ifdef OBSOLETE_NR
#define EEPROM_DSP_NR_DECOR_BUFLEN			162     // DSP Noise Reduction De-correlator buffer length
#define EEPROM_DSP_NR_FFT_NUMTAPS			163     // DSP Noise Reduction FFT number of taps

#define EEPROM_DSP_NOTCH_DECOR_BUFLEN		164     // DSP Notch De-correlator buffer length
#define EEPROM_DSP_NOTCH_CONV_RATE			165     // DSP Notch convergence rate
#endif
#ifdef USE_LMS_AUTONOTCH
#define EEPROM_DSP_NOTCH_DECOR_BUFLEN		164     // DSP Notch De-correlator buffer length
#define EEPROM_DSP_NOTCH_CONV_RATE			165     // DSP Notch convergence rate
#endif
//
//#define EEPROM_MAX_RX_GAIN					166     // Maximum RX gain - adjusts maximum allowed AGC gain in S-units
#define EEPROM_TX_AUDIO_COMPRESS			167     // 发射音频压缩器设置，用于计算其他值
//
#define EEPROM_TX_IQ_80M_GAIN_BALANCE_TRANS_OFF		168     // AM 接收的 IQ 增益平衡
//
#define EEPROM_TX_DISABLE					169     // 为真时禁用发射
#define EEPROM_FLAGS1						170     // 保存在 EEPROM 中的杂项状态标志，详见变量“flags1”
#define EEPROM_VERSION_RELEASE				171     // 存储当前版本发布号，用于检测固件变化
#define EEPROM_NB_AGC_TIME_CONST			172     // 噪声抑制器 AGC 时间常数设置
#define EEPROM_CW_OFFSET_MODE				173     // CW 偏移模式
#define EEPROM_FREQ_CONV_MODE				174     // 频率转换模式（例如在收发过程中进行 I/Q 频率转换以偏离零点）
#define EEPROM_LSB_USB_AUTO_SELECT			175     // 10 MHz 以上/以下自动选择 LSB/USB（包括 60 米波段）
#define EEPROM_VERSION_MAJOR				176     // 存储当前版本构建号，用于检测固件变化
#define EEPROM_LCD_BLANKING_CONFIG			177     // LCD 自动熄屏模式配置
#define EEPROM_VOLTMETER_CALIBRATE			178     // 屏幕电压表校准值
#define EEPROM_WATERFALL_COLOR_SCHEME		179     // 瀑布图显示配色方案
#define EEPROM_WATERFALL_VERTICAL_STEP_SIZE 180 // 瀑布图每次迭代的垂直步进数
#define EEPROM_WATERFALL_OFFSET				181     // 瀑布图调色板偏移量
#define EEPROM_WATERFALL_CONTRAST			182     // 瀑布图调色板对比度乘数
//
// VFO A 存储
//
#define EEPROM_BAND0_MODE_A					183     // 每波段的频段/模式/滤波器存储，波段索引从此处开始
#define EEPROM_BAND1_MODE_A					184
#define EEPROM_BAND2_MODE_A					185
#define EEPROM_BAND3_MODE_A					186
#define EEPROM_BAND4_MODE_A					187
#define EEPROM_BAND5_MODE_A					188
#define EEPROM_BAND6_MODE_A					189
#define EEPROM_BAND7_MODE_A					190
#define EEPROM_BAND8_MODE_A					191
#define EEPROM_BAND9_MODE_A					192
#define EEPROM_BAND10_MODE_A				193
#define EEPROM_BAND11_MODE_A				194
#define EEPROM_BAND12_MODE_A				195
#define EEPROM_BAND13_MODE_A				196
#define EEPROM_BAND14_MODE_A				197
#define EEPROM_BAND15_MODE_A				198
#define EEPROM_BAND16_MODE_A				199
#define EEPROM_BAND17_MODE_A				200     // “浮动”通用覆盖波段
//
#define EEPROM_BAND0_FREQ_HIGH_A			201     // 每波段频率高字，波段索引从此处开始
#define EEPROM_BAND1_FREQ_HIGH_A			202
#define EEPROM_BAND2_FREQ_HIGH_A			203
#define EEPROM_BAND3_FREQ_HIGH_A			204
#define EEPROM_BAND4_FREQ_HIGH_A			205
#define EEPROM_BAND5_FREQ_HIGH_A			206
#define EEPROM_BAND6_FREQ_HIGH_A			207
#define EEPROM_BAND7_FREQ_HIGH_A			208
#define EEPROM_BAND8_FREQ_HIGH_A			209
#define EEPROM_BAND9_FREQ_HIGH_A			210
#define EEPROM_BAND10_FREQ_HIGH_A			211
#define EEPROM_BAND11_FREQ_HIGH_A			212
#define EEPROM_BAND12_FREQ_HIGH_A			213
#define EEPROM_BAND13_FREQ_HIGH_A			214
#define EEPROM_BAND14_FREQ_HIGH_A			215
#define EEPROM_BAND15_FREQ_HIGH_A			216
#define EEPROM_BAND16_FREQ_HIGH_A			217
#define EEPROM_BAND17_FREQ_HIGH_A			218     // “浮动”通用覆盖波段
//
#define EEPROM_BAND0_FREQ_LOW_A				219     // 每波段频率高字，波段索引从此处开始
#define EEPROM_BAND1_FREQ_LOW_A				220
#define EEPROM_BAND2_FREQ_LOW_A				221
#define EEPROM_BAND3_FREQ_LOW_A				222
#define EEPROM_BAND4_FREQ_LOW_A				223
#define EEPROM_BAND5_FREQ_LOW_A				224
#define EEPROM_BAND6_FREQ_LOW_A				225
#define EEPROM_BAND7_FREQ_LOW_A				226
#define EEPROM_BAND8_FREQ_LOW_A				227
#define EEPROM_BAND9_FREQ_LOW_A				228
#define EEPROM_BAND10_FREQ_LOW_A			229
#define EEPROM_BAND11_FREQ_LOW_A			230
#define EEPROM_BAND12_FREQ_LOW_A			231
#define EEPROM_BAND13_FREQ_LOW_A			232
#define EEPROM_BAND14_FREQ_LOW_A			233
#define EEPROM_BAND15_FREQ_LOW_A			234
#define EEPROM_BAND16_FREQ_LOW_A			235
#define EEPROM_BAND17_FREQ_LOW_A			236     // “浮动”通用覆盖波段
//
// VFO B 存储
//
#define EEPROM_BAND0_MODE_B					237     // 每波段的频段/模式/滤波器存储，波段索引从此处开始
#define EEPROM_BAND1_MODE_B					238
#define EEPROM_BAND2_MODE_B					239
#define EEPROM_BAND3_MODE_B					240
#define EEPROM_BAND4_MODE_B					241
#define EEPROM_BAND5_MODE_B					242
#define EEPROM_BAND6_MODE_B					243
#define EEPROM_BAND7_MODE_B					244
#define EEPROM_BAND8_MODE_B					245
#define EEPROM_BAND9_MODE_B					246
#define EEPROM_BAND10_MODE_B				247
#define EEPROM_BAND11_MODE_B				248
#define EEPROM_BAND12_MODE_B				249
#define EEPROM_BAND13_MODE_B				250
#define EEPROM_BAND14_MODE_B				251
#define EEPROM_BAND15_MODE_B				252
#define EEPROM_BAND16_MODE_B				253
#define EEPROM_BAND17_MODE_B				254     // “浮动”通用覆盖波段
//
//
#define EEPROM_BAND0_FREQ_HIGH_B			255     // 每波段频率高字，波段索引从此处开始
#define EEPROM_BAND1_FREQ_HIGH_B			256
#define EEPROM_BAND2_FREQ_HIGH_B			257
#define EEPROM_BAND3_FREQ_HIGH_B			258
#define EEPROM_BAND4_FREQ_HIGH_B			259
#define EEPROM_BAND5_FREQ_HIGH_B			260
#define EEPROM_BAND6_FREQ_HIGH_B			261
#define EEPROM_BAND7_FREQ_HIGH_B			262
#define EEPROM_BAND8_FREQ_HIGH_B			263
#define EEPROM_BAND9_FREQ_HIGH_B			264
#define EEPROM_BAND10_FREQ_HIGH_B			265
#define EEPROM_BAND11_FREQ_HIGH_B			266
#define EEPROM_BAND12_FREQ_HIGH_B			267
#define EEPROM_BAND13_FREQ_HIGH_B			268
#define EEPROM_BAND14_FREQ_HIGH_B			269
#define EEPROM_BAND15_FREQ_HIGH_B			270
#define EEPROM_BAND16_FREQ_HIGH_B			271
#define EEPROM_BAND17_FREQ_HIGH_B			272     // “浮动”通用覆盖波段
//
//
#define EEPROM_BAND0_FREQ_LOW_B				273     // 每波段频率高字，波段索引从此处开始
#define EEPROM_BAND1_FREQ_LOW_B				274
#define EEPROM_BAND2_FREQ_LOW_B				275
#define EEPROM_BAND3_FREQ_LOW_B				276
#define EEPROM_BAND4_FREQ_LOW_B				277
#define EEPROM_BAND5_FREQ_LOW_B				278
#define EEPROM_BAND6_FREQ_LOW_B				279
#define EEPROM_BAND7_FREQ_LOW_B				280
#define EEPROM_BAND8_FREQ_LOW_B				281
#define EEPROM_BAND9_FREQ_LOW_B				282
#define EEPROM_BAND10_FREQ_LOW_B			283
#define EEPROM_BAND11_FREQ_LOW_B			284
#define EEPROM_BAND12_FREQ_LOW_B			285
#define EEPROM_BAND13_FREQ_LOW_B			286
#define EEPROM_BAND14_FREQ_LOW_B			287
#define EEPROM_BAND15_FREQ_LOW_B			288
#define EEPROM_BAND16_FREQ_LOW_B			289
#define EEPROM_BAND17_FREQ_LOW_B			290     // “浮动”通用覆盖波段
//
#define EEPROM_WATERFALL_SPEED				291     // 频谱显示速度
#define EEPROM_SPECTRUM_SCOPE_NOSIG_ADJUST	292 // 频谱无信号时的调整
#define EEPROM_WATERFALL_NOSIG_ADJUST		293     // 瀑布图无信号时的调整
#define EEPROM_DSP_NOTCH_FFT_NUMTAPS		294     // DSP 陷波器 FFT 抽头数
#define EEPROM_SPECTRUM_SIZE				295     // 瀑布图显示大小（及其他参数）；大小设置位于低半字节，高半字节/字节保留
#define EEPROM_FFT_WINDOW					296     // FFT 窗信息（当前使用低半字节，高半字节保留）
#define EEPROM_TXRX_SWITCH_AUDIO_MUTE_DELAY	297     // 按下 PTT 时用于静音发射音频、抑制“咔嗒”或“砰”声的计时器
#define EEPROM_FLAGS2						298     // 保存在 EEPROM 中的杂项状态标志，详见变量“flags2”
#define EEPROM_FILTER_DISP_COLOUR			299     // 频谱/瀑布图显示下方线条的颜色
#define EEPROM_TX_IQ_10M_GAIN_BALANCE_TRANS_OFF		300     // AM 发射的 IQ 增益平衡
#define EEPROM_TX_IQ_10M_PHASE_BALANCE_TRANS_OFF		301     // FM 发射的 IQ 增益平衡
#define EEPROM_FM_SUBAUDIBLE_TONE_GEN		302     // 亚音生成存储索引
#define EEPROM_FM_TONE_BURST_MODE			303     // 音频突发模式
#define EEPROM_FM_SQUELCH_SETTING			304     // FM 静噪设置
#define EEPROM_FM_RX_BANDWIDTH				305     // FM 接收带宽设置
#define EEPROM_RX_IQ_FM_GAIN_BALANCE		306     // AM 接收的 IQ 增益平衡
#define EEPROM_FM_SUBAUDIBLE_TONE_DET		307     // 亚音检测存储索引
#define EEPROM_KEYBOARD_BEEP_FREQ			308     // 键盘蜂鸣频率（Hz）
#define EEPROM_BEEP_LOUDNESS				309     // 蜂鸣声响度（键盘、侧音测试）
#define EEPROM_VERSION_MINOR				310     // 存储当前次版本号，用于检测固件变化

#define EEPROM_DETECTOR_COUPLING_COEFF_160M	311 // 160 米正向/反向功率传感器的校准耦合系数
#define EEPROM_DETECTOR_COUPLING_COEFF_6M	312 // 6 米正向/反向功率传感器的校准耦合系数
#define EEPROM_TUNE_POWER_LEVEL				313
// #define EEPROM_CAT_MODE_ACTIVE			314
#define EEPROM_CAT_XLAT						315
//#define EEPROM_CAT_IN_SANDBOX				316



#define EEPROM_METER_COLOUR_UP				327
#define EEPROM_METER_COLOUR_DOWN			328
#define EEPROM_FILTER_PATH_MAP_BASE			329 //
#define EEPROM_FILTER_PATH_MAP_END (329 + FILTER_MODE_MAX*FILTER_PATH_MEM_MAX)   // 当前为 5*5 = 25
//#define EEPROM_SPECTRUM_LIGHT_ENABLE		355
#define EEPROM_MANUAL_NOTCH					356
#define EEPROM_MANUAL_PEAK					357
#define EEPROM_TX_IQ_80M_PHASE_BALANCE_TRANS_OFF		358     // AM 接收的 IQ 增益平衡
#define EEPROM_DISPLAY_DBM					359		// dBm 显示
#define EEPROM_BASS_GAIN					360		// 低架滤波器低音增益
#define EEPROM_TREBLE_GAIN					361		// 高架滤波器高音增益
//#define	EEPROM_S_METER						362		// S-Meter configuration
#define EEPROM_TX_FILTER					363		// 发射滤波器配置
#define EEPROM_TX_BASS_GAIN					364		// 发射低架滤波器低音增益
#define EEPROM_TX_TREBLE_GAIN				365		// 发射高架滤波器高音增益
#define EEPROM_SAM_PLL_LOCKING_RANGE        366     //
#define EEPROM_SAM_PLL_STEP_RESPONSE        367     //
#define EEPROM_SAM_PLL_BANDWIDTH            368     //
#define EEPROM_I2C1_SPEED                   369     //
#define EEPROM_I2C2_SPEED                   370     //
#define EEPROM_SAM_FADE_LEVELER             371
#define EEPROM_LINEOUT_GAIN                 372
#define EEPROM_IQ_AUTO_CORRECTION           373     // 接收 IQ 自动校正开/关
//#define EEPROM_AGC_WDSP_SWITCH              374
#define EEPROM_AGC_WDSP_MODE                375
#define EEPROM_AGC_WDSP_THRESH              376
#define EEPROM_AGC_WDSP_SLOPE               377
#define EEPROM_AGC_WDSP_HANG                378
#define EEPROM_DBM_CALIBRATE                379
#define EEPROM_AGC_WDSP_TAU_DECAY_0         380
#define EEPROM_AGC_WDSP_TAU_HANG_DECAY      381
#define EEPROM_RTC_CALIB                    382
#define EEPROM_AGC_WDSP_TAU_DECAY_1         383
#define EEPROM_AGC_WDSP_TAU_DECAY_2         384
#define EEPROM_AGC_WDSP_TAU_DECAY_3         385
#define EEPROM_AGC_WDSP_TAU_DECAY_4         386

#define EEPROM_LOW_POWER_CONFIG          387
#define EEPROM_CW_KEYER_WEIGHT           388
#define EEPROM_DIGI_MODE_CONF			 389
#define EEPROM_Scope_TRACE_HL_BW			 390
#define EEPROM_Scope_TRACE_HL_BW_BGR			 391
#define EEPROM_TScal0_High						392	//触摸屏校准数据（所有数据为拆分为两个 16 位块的 int32_t）
#define EEPROM_TScal0_Low						393
#define EEPROM_TScal1_High						394
#define EEPROM_TScal1_Low						395
#define EEPROM_TScal2_High						396
#define EEPROM_TScal2_Low						397
#define EEPROM_TScal3_High						398
#define EEPROM_TScal3_Low						399
#define EEPROM_TScal4_High						400
#define EEPROM_TScal4_Low						401
#define EEPROM_TScal5_High						402
#define EEPROM_TScal5_Low						403
#define EEPROM_CW_DECODER_ENABLE				404
#define EEPROM_Scope_Graticule_Ypos				405
#define EEPROM_Freq_Display_Font				406
#define EEPROM_NUMBER_OF_ENTRIES                407 // 这是保存已用配置项数量的配置值索引
                                                    // ，而不是该值本身（实际值为 EEPROM_FIRST_UNUSED）

#define EEPROM_DSP_MODE_MASK				408
#define EEPROM_ENABLE_PTT_RTS				409
#define EEPROM_CW_DECODER_THRESH			410
#define EEPROM_CW_DECODER_BLOCKSIZE			411
#define EEPROM_SMETER_ALPHAS                412
#define EEPROM_ADJ_TX_IQ_SOMEBANDS	        413     // 未使用，因原用途使用时间短可重新使用
#define EEPROM_TX_IQ_20M_GAIN_BALANCE		        414
#define EEPROM_TX_IQ_20M_PHASE_BALANCE		        415
#define EEPROM_TX_IQ_15M_GAIN_BALANCE		        416
#define EEPROM_TX_IQ_15M_PHASE_BALANCE		        417
#define EEPROM_TX_IQ_10M_UP_GAIN_BALANCE		    418
#define EEPROM_TX_IQ_10M_UP_PHASE_BALANCE		    419
#define EEPROM_TX_IQ_20M_GAIN_BALANCE_TRANS_OFF		420
#define EEPROM_TX_IQ_20M_PHASE_BALANCE_TRANS_OFF	421
#define EEPROM_TX_IQ_15M_GAIN_BALANCE_TRANS_OFF		422
#define EEPROM_TX_IQ_15M_PHASE_BALANCE_TRANS_OFF	423
#define EEPROM_TX_IQ_10M_UP_GAIN_BALANCE_TRANS_OFF	424
#define EEPROM_TX_IQ_10M_UP_PHASE_BALANCE_TRANS_OFF	425
#define EEPROM_VSWR_PROTECTION_THRESHOLD            426
#define EEPROM_EXPFLAGS1                            427     // 调试/专家菜单选项标志，参见变量 “expflags1”
#define EEPROM_XVERTER_OFFSET_TX_HIGH               428     // 收发转换器显示偏移所用的次级频率，高字
#define EEPROM_XVERTER_OFFSET_TX_LOW                429     // 收发转换器显示偏移所用的次级频率，低字
#define EEPROM_CW_DECODER_FLAGS                     430     // 控制 CW 解码器运行的各种标志
#define EEPROM_BAND_REGION                          431     // 存储收发机使用的区域

// ---- 两种模式的配置分区 --------------------------------------------------------------------
// SDR 配置 = 1..431(上面全部,地址不变,升级固件不丢设置)。
// CB  配置 = 433..448(下面,独立结构 `cb`,见 drivers/control/cb_state.h)。
// 432 是共用的"当前模式"选择(开机进入 SDR 还是 CB),不属于任何一边。
// 两个分区各有一张描述表(ConfigEntryInfo / CbConfigEntryInfo),可单独加载默认值。
#define EEPROM_APP_MODE                             432     // 0 = SDR,1 = CB
#define EEPROM_CB_REGION                            433     // cb_region_t
#define EEPROM_CB_REG_B                             434     // 当前寄存器 0 = A,1 = B
#define EEPROM_CB_CH_A                              435     // 寄存器 A 的信道
#define EEPROM_CB_CH_B                              436     // 寄存器 B 的信道
#define EEPROM_CB_MODE_A                            437     // 寄存器 A 的解调模式 DEMOD_*
#define EEPROM_CB_MODE_B                            438     // 寄存器 B 的解调模式 DEMOD_*
#define EEPROM_CB_SQUELCH                           439     // 静噪门限,0 = 关
#define EEPROM_CB_POWER                             440     // 0 低 / 1 高
#define EEPROM_CB_AUDIO_GAIN                        441
#define EEPROM_CB_FLAGS                             442     // CB_FLAG_*
#define EEPROM_CB_CLARIFIER                         443     // 微调,Hz,有符号
#define EEPROM_CB_FAV0                              444     // 收藏位图,5 个字,连续 444..448
#define EEPROM_CB_FIRST                             EEPROM_CB_REGION
// 449 起又回到"共用"(两种模式都生效,不属于 SDR / CB 任一分区)
#define EEPROM_UI_THEME                             449     // 界面主题 0 = 暗色,1 = 浅色
#define EEPROM_SPECTRUM_STYLE                       450     // UI_SP_STYLE_*
#define EEPROM_SPECTRUM_PALETTE                     451     // UI_SP_PALETTE_*
#define EEPROM_WATERFALL_PALETTE                    452     // UI_WF_PALETTE_*
#define EEPROM_SPECTRUM_HEATMAP                     453     // 0 = 关,1 = 开
#define EEPROM_WATERFALL_HEATMAP                    454     // 0 = 关,1 = 开
#define EEPROM_HEATMAP_COLD                         455     // UI_SP_PALETTE_*
#define EEPROM_HEATMAP_HOT                          456     // UI_SP_PALETTE_*
#define EEPROM_FIRST_UNUSED                         457     // 引入新值 ID 时修改此项，必须始终保持正确

#define MAX_VAR_ADDR (EEPROM_FIRST_UNUSED - 1)

// 注意：当前定义的 EEPROM 地址最大为 383。若传入超过此值，
// 必须修改虚拟 EEPROM 例程，否则系统可能崩溃

#define EEPROM_KEYER_MEMORY_ADDRESS		0x1000

#endif /* DRIVERS_UI_UI_CONFIGURATION_H_ */
