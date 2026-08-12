/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               mcHF QRP 收发信机                                 **
**                             K Atanassov - M0NKA 2014                            **
**                                                                                 **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  文件名:                                                                        **
**  描述:   音频管理(增益计算、I/Q 平衡调整、提示音)                               **
**  最后修改:                                                                      **
**  许可:        GNU GPLv3                                                      **
************************************************************************************/

#ifndef DRIVERS_AUDIO_AUDIO_MANAGEMENT_H_
#define DRIVERS_AUDIO_AUDIO_MANAGEMENT_H_

#include "uhsdr_types.h"

/**
 * @brief 计算 I/Q 相位增益调整值
 * @param freq 当前频率(Hz)
 */
void    AudioManagement_CalcIqPhaseGainAdjust(float32_t freq);

/**
 * @brief 计算发射语音压缩电平
 */
void    AudioManagement_CalcTxCompLevel(void);
/**
 * @brief 计算噪声门限与自动增益控制联动值
 */
void    AudioManagement_CalcNB_AGC(void);
/**
 * @brief 计算自动增益控制相关数值
 */
void    AudioManagement_CalcAGCVals(void);
/**
 * @brief 计算射频增益
 */
void    AudioManagement_CalcRFGain(void);
/**
 * @brief 计算自动电平控制(ALC)的释放时间
 */
void    AudioManagement_CalcALCDecay(void);
/**
 * @brief 计算自动增益控制(AGC)的释放时间
 */
void    AudioManagement_CalcAGCDecay(void);
/**
 * @brief 按解调模式设置侧音电平
 * @param dmod_mode 解调模式
 * @param tune_mode 是否处于调谐模式
 */
void    AudioManagement_SetSidetoneForDemodMode(uint8_t dmod_mode, bool tune_mode);

/**
 * @brief 加载音调突发模式设置
 */
void    AudioManagement_LoadToneBurstMode(void);
/**
 * @brief 计算亚音频音生成频率
 * @param freq 亚音频音频率(Hz)
 */
void    AudioManagement_CalcSubaudibleGenFreq(float32_t freq);        // 加载/设置用于生成的当前 FM 亚音频音设置
/**
 * @brief 计算亚音频音检测频率
 * @param freq 待检测的亚音频音频率(Hz)
 */
void    AudioManagement_CalcSubaudibleDetFreq(float32_t freq);

/**
 * @brief 发出按键提示音
 */
void    AudioManagement_KeyBeep(void);
/**
 * @brief 按键提示音的准备工作
 */
void    AudioManagement_KeyBeepPrepare(void);


#define IQ_BALANCE_OFF  -128 // I/Q 平衡的最小设置
#define IQ_BALANCE_MAX  127 // I/Q 平衡的最大设置

#define MIN_IQ_GAIN_BALANCE  IQ_BALANCE_OFF // I/Q 增益平衡的最小设置
#define MAX_IQ_GAIN_BALANCE  IQ_BALANCE_MAX  // I/Q 增益平衡的最大设置

#define MIN_IQ_PHASE_BALANCE IQ_BALANCE_OFF // I/Q 相位平衡的最小设置
#define MAX_IQ_PHASE_BALANCE IQ_BALANCE_MAX  // I/Q 相位平衡的最大设置

typedef struct
{
    int32_t phase;
    int32_t gain;
} iq_adjust_balance_t;

typedef enum
{
    IQ_RX_GAIN,
    IQ_RX_PHASE,
    IQ_TX_TRANS_ON_GAIN,
    IQ_TX_TRANS_OFF_GAIN,
    IQ_TX_TRANS_ON_PHASE,
    IQ_TX_TRANS_OFF_PHASE,

} iq_adjust_params_t;



typedef struct {
   iq_adjust_balance_t rx;
   iq_adjust_balance_t tx[2];
} iq_adjust_vals_t;

typedef struct
{
    int32_t freq;
    iq_adjust_vals_t adj;
}  freq_adjust_point_t;


// 此数据结构至少须包含 2 个元素(包括终止元素)
// 对应的频率存储在常量数组 iq_adjust_freq 中
typedef enum {
    IQ_80M = 0,
    IQ_20M,
    IQ_15M,
    IQ_10M,
    IQ_10M_UP,
    IQ_FREQ_NUM
} iq_freq_enum_t;

// 此处枚举的顺序必须与下面结构体中的顺序一致!

extern freq_adjust_point_t iq_adjust[];


#endif /* DRIVERS_AUDIO_AUDIO_MANAGEMENT_H_ 文件结束 */
