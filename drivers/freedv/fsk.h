/*---------------------------------------------------------------------------*\

  文件........: fsk.h
  作者........: Brady O'Brien
  创建日期....: 2016 年 1 月 6 日

  基于 octave/fsk_horus.m 的 2FSK/4FSK 调制器/解调器 C 语言实现

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2016 David Rowe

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


#ifndef __C2FSK_H
#define __C2FSK_H
#include <stdint.h>
#include "comp.h"
#include "kiss_fftr.h"
#include "modem_stats.h"

#define MODE_2FSK 2
#define MODE_4FSK 4

#define MODE_M_MAX 4

#define FSK_SCALE 16383

struct FSK {
    /*  fsk_init 设置的静态参数 */
    int Ndft;               /**< 频偏估计 FFT 的缓冲区大小 */
    int Fs;                 /**< 采样频率 */
    int N;                  /**< 处理缓冲区大小 */
    int Rs;                 /**< 符号率 */
    int Ts;                 /**< 每符号采样数 */
    int Nmem;               /**< 定时调整用的额外内存大小 */
    int P;                  /**< 定时估计/调整的过采样率 */
    int Nsym;               /**< 一个处理帧输出的符号数 */
    int Nbits;              /**< 一个处理帧输出的比特数 */
    int f1_tx;              /**< 调制器的 f1 频率 */
    int fs_tx;              /**< 发送频率间隔 */
    int mode;               /**< 2FSK 或 4FSK */
    int est_min;            /**< 频率估计器的最小频率 */
    int est_max;            /**< 频率估计器的最大频率 */
    int est_space;          /**< 频率估计器的最小频率间隔 */
    float* hann_table;		/**< 预计算或运行时计算的汉宁窗表 */
    
    /*  解调器使用的参数 */
    COMP phi_c[MODE_M_MAX];
    
    kiss_fft_cfg fft_cfg;   /**< KISS FFT 配置，用于频率估计 */
    float norm_rx_timing;   /**< 归一化接收端定时 */
    
    COMP* samp_old;         /**< 上一批采样的尾部 */
    int nstash;             /**< 其中存放的元素个数 */
    
    float* fft_est;			/**< 频率估计 FFT 幅度 */
    
    /* 解调器使用但在解调帧之间不重要的内存 */
    
    /*  调制器使用的参数 */
    COMP tx_phase_c;        /**< 发送相位（复数形式） */ 
    
    /*  解调器生成的统计信息 */
    float EbNodB;           /**< 估计的 EbNo（dB） */
    float f_est[MODE_M_MAX];/**< 估计的频率 */
    float ppm;              /**< 估计的 PPM 时钟偏移 */
    
    /*  调制/解调及驱动代码使用的参数 */
    int nin;                /**< 送入下一解调周期的采样数 */
    int burst_mode;         /**< 启用/禁用"突发"模式 */
    
    /*  调制解调器统计结构 */
    struct MODEM_STATS *stats;
    int normalise_eye;      /**< 启用/禁用眼图归一化 */
};

/**
 * @brief 根据一组配置参数创建 FSK 配置/状态结构
 * @param Fs 采样频率
 * @param Rs 符号率
 * @param M 调制阶数（2 或 4）
 * @param tx_f1 '0' 频率
 * @param tx_fs 频率间隔
 * @return FSK 状态结构指针
 */
struct FSK * fsk_create(int Fs, int Rs, int M, int tx_f1, int tx_fs);

/**
 * @brief 根据一组配置参数创建高波特率 FSK 配置/状态结构
 * @param Fs 采样频率
 * @param Rs 符号率
 * @param P 过采样率
 * @param M 调制阶数（2 或 4）
 * @param tx_f1 '0' 频率
 * @param tx_fs 频率间隔
 * @return FSK 状态结构指针
 */
struct FSK * fsk_create_hbr(int Fs, int Rs, int P, int M, int tx_f1, int tx_fs);

/**
 * @brief 设置每个处理帧的新符号数
 * @param fsk FSK 配置/状态结构指针
 * @param nsym 新的每帧符号数
 */
void fsk_set_nsym(struct FSK *fsk,int nsym);

/**
 * @brief 设置频率估计器可检测音调的最小和最大频率
 * @param fsk FSK 配置/状态结构指针
 * @param fmin 最小频率
 * @param fmax 最大频率
 */
void fsk_set_est_limits(struct FSK *fsk,int fmin, int fmax);

/**
 * @brief 清除估计器状态
 * @param fsk FSK 配置/状态结构指针
 */
void fsk_clear_estimators(struct FSK *fsk);

/**
 * @brief 将解调统计信息填入 MODEM_STATS 结构
 * @param fsk FSK 配置/状态结构指针
 * @param stats 输出调制解调器统计信息的结构指针
 */
void fsk_get_demod_stats(struct FSK *fsk, struct MODEM_STATS *stats);

/**
 * @brief 销毁 FSK 状态结构并释放其内存
 * @param fsk 要销毁的 FSK 配置/状态结构指针
 */
void fsk_destroy(struct FSK *fsk);

/**
 * @brief 将 Nsym 比特调制为 N 个采样
 * @param fsk FSK 配置/状态结构指针（由 fsk_create 设置）
 * @param fsk_out 存放 N 个已调制 FSK 采样的缓冲区
 * @param tx_bits 包含 Nbit 个未打包比特的缓冲区
 */
void fsk_mod(struct FSK *fsk, float fsk_out[], uint8_t tx_bits[]);

/**
 * @brief 将 Nsym 比特调制为 N 个外部 VCO 控制电压采样
 * @param fsk FSK 配置/状态结构指针（由 fsk_create 设置）
 * @param vco_out 存放 N 个用于调制外部 VCO 的"电压"采样的缓冲区
 * @param tx_bits 包含 Nbit 个未打包比特的缓冲区
 */
void fsk_mod_ext_vco(struct FSK *fsk, float vco_out[], uint8_t tx_bits[]);

/**
 * @brief 将 Nsym 比特调制为 N 个复采样
 * @param fsk FSK 配置/状态结构指针（由 fsk_create 设置）
 * @param fsk_out 存放 N 个已调制 FSK 复采样的缓冲区
 * @param tx_bits 包含 Nbit 个未打包比特的缓冲区
 */
void fsk_mod_c(struct FSK *fsk, COMP fsk_out[], uint8_t tx_bits[]);


/**
 * @brief 返回下一个 fsk_demod() 周期所需的采样数
 * @param fsk FSK 配置/状态结构指针（由 fsk_create 设置）
 * @return 下一周期送入 fsk_demod 的采样数
 */
uint32_t fsk_nin(struct FSK *fsk);


/**
 * @brief 解调若干 FSK 采样；待解调采样数可通过 fsk_nin() 获取
 * @param fsk FSK 配置/状态结构指针（由 fsk_create 设置）
 * @param rx_bits 写入 Nbit 个未打包硬判决比特的缓冲区
 * @param fsk_in nin 个已调制 FSK 复采样
 */
void fsk_demod(struct FSK *fsk, uint8_t rx_bits[],COMP fsk_in[]);

/**
 * @brief 解调若干 FSK 采样，输出软判决；待解调采样数可通过 fsk_nin() 获取
 * @param fsk FSK 配置/状态结构指针（由 fsk_create 设置）
 * @param rx_bits 写入 Nbit 个软判决比特的缓冲区
 * @param fsk_in nin 个已调制 FSK 复采样
 */
void fsk_demod_sd(struct FSK *fsk, float rx_bits[],COMP fsk_in[]);

/**
 * @brief 启用/禁用眼图采样的归一化
 * @param fsk FSK 配置/状态结构指针
 * @param normalise_enable 归一化使能标志
 */
void fsk_stats_normalise_eye(struct FSK *fsk, int normalise_enable);

/**
 * @brief 将 FSK 调制解调器设置为突发解调模式
 * @param fsk FSK 配置/状态结构指针
 * @param nsyms 突发模式下的符号数
 */
void fsk_enable_burst_mode(struct FSK *fsk,int nsyms);

#endif
