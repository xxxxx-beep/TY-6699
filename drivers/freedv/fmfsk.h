/*---------------------------------------------------------------------------*\

  文件........: fmfsk.h
  作者........: Brady O'Brien
  创建日期....: 2016 年 2 月 6 日

  基于 mancyfsk.m 和 fmfsk.m 的 FM 上 2FSK+曼彻斯特编码调制/解调器的 C 语言实现。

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

#ifndef __C2FMFSK_H
#define __C2FMFSK_H
#include <stdint.h>
#include "comp.h"
#include "modem_stats.h"

#define FMFSK_SCALE 16383

/* 
 * fm-me-2fsk 状态结构
 */
struct FMFSK{
    /* 静态 FMFSK 参数 */
    int Rb;             /**< 曼彻斯特编码后的比特率 */
    int Rs;             /**< 原始调制解调器符号率 */
    int Fs;             /**< 采样率 */
    int Ts;             /**< 每符号采样数 */
    int N;              /**< 采样处理缓冲区大小 */
    int nsym;           /**< 每次解调调用处理的原始调制符号数 */
    int nbit;           /**< 每次解调调用输出的比特数 */
    int nmem;           /**< 解调调用之间保留的采样数 */
    
    /* 解调器保持的状态 */
    int nin;            /**< 下一周期需要解调的采样数 */
    int lodd;           /**< 奇比特流生成的上次积分采样值 */
    float * oldsamps;   /**< 旧采样的内存，用于实现时钟偏移容限 */
    
    /* 解调器生成的统计信息 */
    float norm_rx_timing; /**< 接收端定时归一化值，用于计算时钟偏移 */
    int ppm;			/**< 以百万分比为单位的时钟偏移 */
    float snr_mean;		/**< 平均信噪比 */
    
    /* 调制解调器统计结构 */
    struct MODEM_STATS * stats;
};

/**
 * @brief 创建一个新的 FMFSK 调制解调器实例
 * @param Fs 采样率
 * @param Rb 非曼彻斯特比特率
 * @return 成功时返回新的 struct FMFSK 指针，失败时返回 NULL
 */
struct FMFSK * fmfsk_create(int Fs,int Rb);

/**
 * @brief 销毁 FMFSK 调制解调器并释放内存
 * @param fmfsk FMFSK 配置/状态结构指针
 */
void fmfsk_destroy(struct FMFSK *fmfsk);

/**
 * @brief 将解调统计数据填入 MODEM_STATS 结构
 * @param fmfsk FMFSK 配置/状态结构指针
 * @param stats 输出调制解调器统计信息的结构指针
 */
void fmfsk_get_demod_stats(struct FMFSK *fmfsk,struct MODEM_STATS *stats);

/**
 * @brief 返回下一周期需要送入 fmfsk_demod 的采样数
 * @param fmfsk FMFSK 配置/状态结构指针
 * @return 下一周期需要解调的采样数
 */
uint32_t fmfsk_nin(struct FMFSK *fmfsk);

/**
 * @brief 将 nbit 比特调制为 N 个采样，通过 FM 无线电发送
 * @param fmfsk FMFSK 配置/状态结构指针
 * @param fmfsk_out 输出已调制 FMFSK 采样的缓冲区
 * @param bits_in 输入未打包比特的缓冲区
 */
void fmfsk_mod(struct FMFSK *fmfsk, float fmfsk_out[],uint8_t bits_in[]);


/**
 * @brief 解调若干 FMFSK 采样；待解调采样数可通过 fmfsk_nin() 获取
 * @param fmfsk FMFSK 配置/状态结构指针
 * @param rx_bits 输出解调后未打包比特的缓冲区
 * @param fmfsk_in 输入已调制 FMFSK 采样的缓冲区（来自 FM 无线电）
 */
void fmfsk_demod(struct FMFSK *fmfsk, uint8_t rx_bits[],float fmfsk_in[]);

#endif
