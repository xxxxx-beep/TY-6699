/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               mcHF QRP 收发信机                                 **
**                             K Atanassov - M0NKA 2014                            **
**                                                                                 **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  文件名:                                                                        **
**  描述:                                                                          **
**  最后修改:                                                                      **
**  许可:           GNU GPLv3                                                      **
************************************************************************************/

#ifndef DRIVERS_AUDIO_AUDIO_FILTER_H_
#define DRIVERS_AUDIO_AUDIO_FILTER_H_

#include "uhsdr_types.h"
#include "arm_math.h"

// TODO: 决定是否切换为使用此结构体
typedef struct
{
    arm_fir_instance_f32 I;
    arm_fir_instance_f32 Q;
} FIR_IQ_t;

extern arm_fir_instance_f32    Fir_Tx_Hilbert_Q;
extern arm_fir_instance_f32    Fir_Tx_Hilbert_I;
extern arm_fir_instance_f32    Fir_Rx_Hilbert_Q;
extern arm_fir_instance_f32    Fir_Rx_Hilbert_I;
extern arm_fir_instance_f32    Fir_TxFreeDV_Interpolate_Q;
extern arm_fir_instance_f32    Fir_TxFreeDV_Interpolate_I;
extern arm_fir_decimate_instance_f32 DECIMATE_RX_I;
extern arm_fir_decimate_instance_f32 DECIMATE_RX_Q;


/**
 * @brief 根据解调模式设置接收希尔伯特变换 FIR 滤波器与抽取 FIR 滤波器
 * @param dmod_mode 解调模式 (DEMOD_xxx)
 * @return 无
 */
void 	AudioFilter_SetRxHilbertAndDecimationFIR(uint8_t dmod_mode);
/**
 * @brief 根据所选语音配置设置发射希尔伯特变换 FIR 滤波器，须在进入发射前调用
 * @return 无
 */
void 	AudioFilter_SetTxHilbertFIR(void);

enum
{
    AUDIO_300HZ = 0,
    AUDIO_500HZ,
    AUDIO_1P4KHZ,
    AUDIO_1P6KHZ,
    AUDIO_1P8KHZ,
    AUDIO_2P1KHZ,
    AUDIO_2P3KHZ,
    AUDIO_2P5KHZ,
    AUDIO_2P7KHZ,
    AUDIO_2P9KHZ,
    AUDIO_3P2KHZ,
    AUDIO_3P4KHZ,
    AUDIO_3P6KHZ,
    AUDIO_3P8KHZ,
    AUDIO_4P0KHZ,
    AUDIO_4P2KHZ,
    AUDIO_4P4KHZ,
    AUDIO_4P6KHZ,
    AUDIO_4P8KHZ,
    AUDIO_5P0KHZ,
    AUDIO_5P5KHZ,
    AUDIO_6P0KHZ,
    AUDIO_6P5KHZ,
    AUDIO_7P0KHZ,
    AUDIO_7P5KHZ,
    AUDIO_8P0KHZ,
    AUDIO_8P5KHZ,
    AUDIO_9P0KHZ,
    AUDIO_9P5KHZ,
    AUDIO_10P0KHZ,
    AUDIO_OFF,
    AUDIO_FILTER_NUM
};

enum
{
    FILTER_MODE_CW = 0,
    FILTER_MODE_SSB,
    FILTER_MODE_AM,
    FILTER_MODE_FM,
    FILTER_MODE_SAM,
    FILTER_MODE_MAX
};

#define AUDIO_DEFAULT_FILTER        AUDIO_2P3KHZ
//
// 以下用于定义所使用的最小滤波器编号
//
#define AUDIO_MIN_FILTER        0
//
// 以下用于定义所使用的最大滤波器编号减 1
//
#define AUDIO_MAX_FILTER        (AUDIO_FILTER_NUM-1)


typedef struct FilterDescriptor_s
{
    const uint8_t id;
    const char* const name;
    const uint16_t width;
} FilterDescriptor;

extern const FilterDescriptor FilterInfo[AUDIO_FILTER_NUM];
extern uint16_t filterpath_mode_map[FILTER_MODE_MAX];

typedef struct FilterPathDescriptor_s
{
    const uint8_t id;
    const char* name;
    const uint16_t mode;
    const uint8_t filter_select_id;


    // 类型为 arm_fir_instance_f32*
    const uint16_t FIR_numTaps;
    const float *FIR_I_coeff_file;
    // 类型为 arm_fir_instance_f32*
    const float *FIR_Q_coeff_file;

    // 类型为 arm_fir_decimate_instance_f32*
    const arm_fir_decimate_instance_f32* dec;

    const uint8_t sample_rate_dec;

    const arm_iir_lattice_instance_f32* pre_instance;
    const arm_fir_interpolate_instance_f32* interpolate;
    const arm_iir_lattice_instance_f32* iir_instance;
//  const arm_biquad_casd_df1_inst_f32* notch_instance;

    const uint16_t offset; // 滤波器中心频率相对基准频率的偏移量，单位为 Hz。
    // 注：此值实际上即为滤波器的中心频率
    // 对于大多数非 CW 滤波器，取 0 即可，
    // 此时使用的是 带宽/2。
} FilterPathDescriptor;


#define AUDIO_FILTER_PATH_NUM 87

extern const FilterPathDescriptor FilterPathInfo[AUDIO_FILTER_PATH_NUM];

enum
{
    PATH_ALL_APPLICABLE = 0,
    PATH_NEXT_BANDWIDTH = 1,
    PATH_SAME_BANDWITH =2,
    PATH_UP = 4,
    PATH_DOWN = 8,
    PATH_USE_RULES = 16,
    PATH_LAST_USED_IN_MODE = 32,
    PATH_DONT_STORE = 64,
};

/**
 * @brief 根据滤波器数据结构中的信息查找下一个适用的滤波器路径
 * @param query 选择方式标志 (PATH_xxx 的组合)
 * @param filter_mode 滤波器模式 (FILTER_MODE_xxx)
 * @param current_path 作为搜索起点的有效滤波器路径编号
 * @return 下一个适用的滤波器路径编号
 */
uint8_t  AudioFilter_NextApplicableFilterPath(const uint16_t query, const uint16_t filter_mode, const uint8_t current_path);
/**
 * @brief 判断指定滤波器路径是否适用于给定的滤波器模式
 * @param query 选择方式标志 (PATH_xxx 的组合)
 * @param filter_mode 滤波器模式 (FILTER_MODE_xxx)
 * @param filter_path 待判断的滤波器路径编号
 * @return 适用返回 true，否则返回 false
 */
bool     AudioFilter_IsApplicableFilterPath(const uint16_t query, const uint16_t filter_mode, const uint8_t filter_path);
/**
 * @brief 获取指定滤波器路径对应的带宽名称与滤波器名称
 * @param filter_path 滤波器路径编号
 * @param filter_names 输出两个字符串指针：[0] 为带宽名称，[1] 为滤波器名称
 * @return 无
 */
void     AudioFilter_GetNamesOfFilterPath(uint16_t filter_path,const char** filter_names);
/**
 * @brief 将解调模式 (DEMOD_xxx) 转换为对应的滤波器模式 (FILTER_MODE_xxx)
 * @param dmod_mode 解调模式
 * @return 对应的滤波器模式
 */
uint16_t AudioFilter_GetFilterModeFromDemodMode(uint8_t dmod_mode);
/**
 * @brief 查找下一个适用的滤波器（带宽）
 * @return 下一个适用的滤波器编号
 */
uint8_t  AudioFilter_NextApplicableFilter(void);
/**
 * @brief 设置默认的滤波器路径记忆（如 FM 模式下的滤波器选择）
 * @return 无
 */
void     AudioFilter_SetDefaultMemories(void);


typedef struct
{
	int a;
	float32_t b;
	float32_t sin;
	float32_t cos;
	float32_t r;
	float32_t buf[3];
} Goertzel;


/**
 * @brief 计算 Goertzel 算法所需的系数
 * @param g Goertzel 状态结构体指针
 * @param freq 目标检测频率，单位 Hz
 * @param size 参与计算的采样点数
 * @param goertzel_coeff Goertzel 系数
 * @param samplerate 采样率，单位 Hz
 * @return 无
 */
void AudioFilter_CalcGoertzel(Goertzel* g, float32_t freq, const uint32_t size, const float goertzel_coeff, float32_t samplerate);
/**
 * @brief 向 Goertzel 算法送入一个输入采样
 * @param goertzel Goertzel 状态结构体指针
 * @param in 输入采样值
 * @return 无
 */
void AudioFilter_GoertzelInput(Goertzel* goertzel, float32_t in);
/**
 * @brief 计算并返回 Goertzel 算法在目标频率上的能量值，同时复位内部缓冲区
 * @param goertzel Goertzel 状态结构体指针
 * @return 目标频率上的能量幅值
 */
float32_t AudioFilter_GoertzelEnergy(Goertzel* goertzel);

#endif /* DRIVERS_AUDIO_AUDIO_FILTER_H_ */
