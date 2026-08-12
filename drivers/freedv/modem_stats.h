/*---------------------------------------------------------------------------*\

  文件名称：modem_stats.h
  作者......: David Rowe
  创建日期：2015年6月

  用于从 fdmdv 和 cohpsk 调制解调器返回解调统计信息的通用结构。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2015 David Rowe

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

#ifdef __cplusplus
  extern "C" {
#endif

#ifndef __MODEM_STATS__
#define __MODEM_STATS__

#include "comp.h"
#include "kiss_fft.h"

#define MODEM_STATS_NC_MAX      20
#define MODEM_STATS_NR_MAX      8
#define MODEM_STATS_ET_MAX      8
#define MODEM_STATS_EYE_IND_MAX 160     
#define MODEM_STATS_NSPEC       512
#define MODEM_STATS_MAX_F_HZ    4000
#define MODEM_STATS_MAX_F_EST   4
      
/**
 * @brief 调制解调器统计信息结构
 *
 * 用于从 fdmdv 和 cohpsk 调制解调器返回解调状态、眼图、频谱等统计数据。
 */
struct MODEM_STATS {
    int    Nc;                                /**< 载波数量 */
    float  snr_est;                           /**< 接收信号估计信噪比（单位：dB，3 kHz 噪声带宽） */
    COMP   rx_symbols[MODEM_STATS_NR_MAX][MODEM_STATS_NC_MAX+1];
                                            /**< 最新接收符号，用于散点图 */
    int    nr;                                /**< rx_symbols 中的行数 */
    int    sync;                              /**< 解调同步状态 */
    float  foff;                              /**< 估计的频率偏移（单位：Hz） */
    float  rx_timing;                         /**< 估计的最佳定时偏移（单位：采样点） */
    float  clock_offset;                      /**< 估计的收发端采样时钟偏移（单位：ppm） */
    float  sync_metric;                       /**< 0 到 1 之间的数值，表示同步质量 */
    
    /* 眼图轨迹 */
    /* 眼图绘制——第一维为轨迹编号，第二维为轨迹索引 */
    float  rx_eye[MODEM_STATS_ET_MAX][MODEM_STATS_EYE_IND_MAX];
    int    neyetr;                            /**< 已绘制的眼图轨迹数量 */
    int    neyesamp;                          /**< 眼图中的采样点数量 */

    /* 可选，用于 FSK 调制解调器——估计音调频率 */

    float f_est[MODEM_STATS_MAX_F_EST];       /**< 估计的频率值数组 */
    
    /* FFT/瀑布图缓冲区 */

    float        fft_buf[2*MODEM_STATS_NSPEC];  /**< FFT 运算缓冲区 */
    kiss_fft_cfg fft_cfg;                       /**< FFT 配置句柄 */
};


/** @brief 打开并初始化调制解调器统计结构
 * @param f 指向 MODEM_STATS 结构的指针
 */
void modem_stats_open(struct MODEM_STATS *f);

/** @brief 关闭并释放调制解调器统计结构资源
 * @param f 指向 MODEM_STATS 结构的指针
 */
void modem_stats_close(struct MODEM_STATS *f);

/** @brief 获取接收信号频谱
 * @param f 指向 MODEM_STATS 结构的指针
 * @param mag_spec_dB 输出幅度谱（单位：dB）
 * @param rx_fdm 输入 FDM 复信号
 * @param nin 输入采样点数量
 */
void modem_stats_get_rx_spectrum(struct MODEM_STATS *f, float mag_spec_dB[], COMP rx_fdm[], int nin);
#endif

#ifdef __cplusplus
}
#endif
