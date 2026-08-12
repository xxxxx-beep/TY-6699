/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               UHSDR 固件                                      **
**                                                                                 **
**---------------------------------------------------------------------------------**
** 许可证：		GNU GPLv3，详见 LICENSE.md                                                      **
************************************************************************************/

/* 定义以防止递归包含 -------------------------------------*/
#ifndef __PSK_H
#define __PSK_H

#include "uhsdr_types.h"

// 频谱标记使用的频偏和搜索范围。
#define PSK_OFFSET 500
#define PSK_SNAP_RANGE 100 // PSK 载波的频谱 SNAP 算法搜索范围


typedef enum {
    PSK_SPEED_31,
    PSK_SPEED_63,
	PSK_SPEED_125,
    PSK_SPEED_NUM
} psk_speed_t;

typedef struct
{
    psk_speed_t id;
    float32_t value;
    const float32_t* bpf_b;
    const float32_t* bpf_a;
    uint16_t rate;
    char* label;
} psk_speed_item_t;


extern const psk_speed_item_t psk_speeds[PSK_SPEED_NUM];

typedef struct
{
    psk_speed_t speed_idx;
}  psk_ctrl_t;

extern psk_ctrl_t psk_ctrl_config;

typedef enum {
    PSK_MOD_OFF,
    PSK_MOD_PREAMBLE,
    PSK_MOD_ACTIVE,
    PSK_MOD_POSTAMBLE,
    PSK_MOD_INACTIVE
} psk_modulator_t;

/**
 * @brief 获取当前 PSK 调制器状态。
 * @return 当前调制器状态。
 */
psk_modulator_t Psk_Modulator_GetState(void);
/**
 * @brief 更改 PSK 调制器状态。
 * @param newState 要设置的新状态。
 * @return 更改后的调制器状态。
 */
psk_modulator_t Psk_Modulator_SetState(psk_modulator_t newState);

/**
 * @brief 按请求的输出采样率初始化 PSK 调制解调器。
 * @param output_sample_rate 输出采样率。
 */
void Psk_Modem_Init(uint32_t output_sample_rate);
/**
 * @brief 启动 PSK 传输前导码。
 */
void Psk_Modulator_PrepareTx(void);
/**
 * @brief 处理一个接收到的 PSK 音频采样。
 * @param sample 接收到的音频采样值。
 */
void Psk_Demodulator_ProcessSample(float32_t sample);
/**
 * @brief 生成一个 PSK 调制器音频采样。
 * @return 生成的音频采样值。
 */
int16_t Psk_Modulator_GenSample(void);

#endif
