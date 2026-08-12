/*---------------------------------------------------------------------------*\

  文件名称：ofdm_internal.h
  作者......: David Rowe 和 Steve Sampson
  创建日期：2017年6月

  OFDM 内部定义。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2017 David Rowe

  All rights reserved.

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU Lesser General Public License version 2.1, as
  published by the Free Software Foundation.  This program is
  distributed in the hope that it will be useful, but WITHOUT ANY
  WARRANTY; without even the implied warranty of MERCHANTABILITY or
  FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public
  License for more details.

  You should have received a copy of the GNU Lesser General Public License
  along with this program; if not, see <http://www.gnu.org/licenses/>.
 */

#ifndef OFDM_INTERNAL_H
#define OFDM_INTERNAL_H

#ifdef __cplusplus
extern "C"
{
#endif

#include <complex.h>
#include <stdbool.h>
#include <stdint.h>

#include "codec2_ofdm.h"
#include "filter.h"
#include "fdv_arm_math.h"
    
#ifndef M_PI
#define M_PI        3.14159265358979323846f
#endif

#define TAU         (2.0f * M_PI)
#define ROT45       (M_PI / 4.0f)

#define cmplx(value) (COSF(value) + SINF(value) * I)
#define cmplxconj(value) (COSF(value) + SINF(value) * -I)

/**
 * @brief 同步状态枚举
 */
typedef enum {
    search,    /**< 搜索状态 */
    trial,     /**< 尝试同步状态 */
    synced     /**< 已同步状态 */
} State;

/**
 * @brief 同步模式枚举
 */
typedef enum {
    unsync,             /**< 强制同步状态机失步，并重新搜索新的同步 */
    autosync,           /**< 自动失步 */
    manualsync          /**< 仅在操作员控制下失步 */
} Sync;

/**
 * @brief OFDM 调制解调器用户配置结构
 */
struct OFDM_CONFIG {
    float tx_centre;       /**< 发射中心音频频率 */
    float rx_centre;       /**< 接收中心音频频率 */
    float fs;              /**< 采样频率 */
    float rs;              /**< 调制符号率 */
    float ts;              /**< 符号持续时间 */
    float tcp;             /**< 循环前缀持续时间 */
    float ofdm_timing_mx_thresh;  /**< OFDM 定时相关阈值 */

    int nc;                /**< 载波数量 */
    int ns;                /**< 符号帧数 */
    int bps;               /**< 每符号比特数 */
    int txtbits;           /**< 辅助数据比特数 */
    int ftwindowwidth;     /**< 细定时窗口宽度 */
};

/**
 * @brief OFDM 调制解调器内部状态结构
 */
struct OFDM {
    complex float *pilot_samples;           /**< 导频样本 */
    complex float *rxbuf;                   /**< 接收缓冲区 */
    complex float *pilots;                  /**< 导频符号 */
    complex float **rx_sym;                 /**< 接收符号矩阵 */
    complex float *rx_np;                   /**< 不带导频的接收数据 */

    float *rx_amp;                          /**< 接收幅度 */
    float *aphase_est_pilot_log;            /**< 绝对相位估计导频日志 */

    uint8_t *tx_uw;                         /**< 发射唯一字 */

    State sync_state;                       /**< 当前同步状态 */
    State last_sync_state;                  /**< 上一同步状态 */
    State sync_state_interleaver;           /**< 交织器同步状态 */
    State last_sync_state_interleaver;      /**< 交织器上一同步状态 */

    Sync sync_mode;                         /**< 同步模式 */

    struct quisk_cfFilter *ofdm_tx_bpf;     /**< OFDM 发射带通滤波器 */
    
    complex float foff_metric;              /**< 频率偏移度量值 */
    
    float foff_est_gain;                    /**< 频率偏移估计增益 */
    float foff_est_hz;                      /**< 频率偏移估计值（单位：Hz） */
    float timing_mx;                        /**< 定时度量值 */
    float coarse_foff_est_hz;               /**< 粗频率偏移估计值（单位：Hz） */
    float timing_norm;                      /**< 归一化定时值 */
    float sig_var;                          /**< 信号方差 */
    float noise_var;                        /**< 噪声方差 */
    float mean_amp;                         /**< 平均幅度 */

    int clock_offset_counter;               /**< 时钟偏移计数器 */
    int verbose;                            /**< 详细输出级别 */
    int sample_point;                       /**< 采样点 */
    int timing_est;                         /**< 定时估计值 */
    int timing_valid;                       /**< 定时有效标志 */
    int nin;                                /**< 输入采样点数 */
    int uw_errors;                          /**< 唯一字错误数 */
    int sync_counter;                       /**< 同步计数器 */
    int frame_count;                        /**< 帧计数 */

    int frame_count_interleaver;            /**< 交织器帧计数 */

    bool sync_start;                        /**< 同步起始标志 */
    bool sync_end;                          /**< 同步结束标志 */
    bool timing_en;                         /**< 定时估计使能 */
    bool foff_est_en;                       /**< 频率偏移估计使能 */
    bool phase_est_en;                      /**< 相位估计使能 */
    bool tx_bpf_en;                         /**< 发射带通滤波使能 */
};

/* 为 LDPC 工作而暴露的函数声明 */

/** @brief QPSK 调制
 * @param 输入/输出：比特指针，调制后指针前进
 * @return 调制后的复符号
 */
complex float qpsk_mod(int *);

/** @brief QPSK 解调
 * @param 输入复符号
 * @param 输出：解调后的比特指针
 */
void qpsk_demod(complex float, int *);

/** @brief 组装 OFDM 发射帧
 * @param ofdm 指向 OFDM 状态结构的指针
 * @param tx_fdm 输出：频分复用复信号
 * @param payload_sym 负载符号数组
 */
void ofdm_txframe(struct OFDM *, complex float *, complex float []);

/** @brief 组装调制解调器帧
 * @param ofdm 指向 OFDM 状态结构的指针
 * @param payload_data_bits 负载数据比特
 * @param txt_bits 辅助数据比特
 * @param tx_frame_bits 输出：发射帧比特
 */
void ofdm_assemble_modem_frame(struct OFDM *, uint8_t [], uint8_t [], uint8_t []);

/** @brief 组装调制解调器帧符号
 * @param tx_symbols 输出：发射符号
 * @param payload_symbols 负载符号
 * @param tx_frame_bits 发射帧比特
 */
void ofdm_assemble_modem_frame_symbols(complex float [], COMP [], uint8_t []);

/** @brief 拆解调制解调器帧
 * @param ofdm 指向 OFDM 状态结构的指针
 * @param payload_data_bits 输出：负载数据比特
 * @param rx_sym 接收符号
 * @param rx_amp 接收幅度
 * @param rx_phase 接收相位
 */
void ofdm_disassemble_modem_frame(struct OFDM *, uint8_t [], COMP [], float [], short []);

/** @brief 生成 OFDM 随机序列
 * @param x 输出：随机序列数组
 * @param n 序列长度
 */
void ofdm_rand(uint16_t [], int);

/** @brief 生成负载数据比特
 * @param payload_data_bits 输出：负载数据比特数组
 * @param data_bits_per_frame 每帧数据比特数
 */
void ofdm_generate_payload_data_bits(uint8_t payload_data_bits[], int data_bits_per_frame);

#ifdef __cplusplus
}
#endif

#endif
