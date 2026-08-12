/*---------------------------------------------------------------------------*\

  文件........: codec2.h
  作者........: David Rowe
  创建日期....: 2010 年 8 月 21 日

  Codec 2 全量化编码器和解码器函数。如果您想使用 Codec 2，
  这些就是您需要调用的函数。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2010 David Rowe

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

#ifndef __CODEC2__
#define  __CODEC2__

#include <codec2/version.h>

#define CODEC2_MODE_3200 	0
#define CODEC2_MODE_2400 	1
#define CODEC2_MODE_1600 	2
#define CODEC2_MODE_1400 	3
#define CODEC2_MODE_1300 	4
#define CODEC2_MODE_1200 	5
#define CODEC2_MODE_700  	6
#define CODEC2_MODE_700B 	7
#define CODEC2_MODE_700C 	8
#define CODEC2_MODE_WB 		9
#define CODEC2_MODE_450 	10
#define CODEC2_MODE_450PWB 	11

#ifndef CODEC2_MODE_EN_DEFAULT
#define CODEC2_MODE_EN_DEFAULT 1
#endif

// 默认情况下我们启用所有模式
// 在编译时通过 -DCODEC2_MODE_1600_EN=0 来禁用
// 这样除了 CODEC2 1600 之外的所有模式都会被启用

// 或者反过来
// -DCODEC2_MODE_EN_DEFAULT=0 -DCODEC2_MODE_1600_EN=1
// 仅启用 CODEC2 模式 1600
#if !defined(CODEC2_MODE_3200_EN)
        #define CODEC2_MODE_3200_EN CODEC2_MODE_EN_DEFAULT
#endif
#if !defined(CODEC2_MODE_2400_EN)
        #define CODEC2_MODE_2400_EN CODEC2_MODE_EN_DEFAULT
#endif
#if !defined(CODEC2_MODE_1600_EN)
        #define CODEC2_MODE_1600_EN CODEC2_MODE_EN_DEFAULT
#endif
#if !defined(CODEC2_MODE_1400_EN)
        #define CODEC2_MODE_1400_EN CODEC2_MODE_EN_DEFAULT
#endif
#if !defined(CODEC2_MODE_1300_EN)
        #define CODEC2_MODE_1300_EN CODEC2_MODE_EN_DEFAULT
#endif
#if !defined(CODEC2_MODE_1200_EN)
        #define CODEC2_MODE_1200_EN CODEC2_MODE_EN_DEFAULT
#endif
#if !defined(CODEC2_MODE_700_EN)
        #define CODEC2_MODE_700_EN CODEC2_MODE_EN_DEFAULT
#endif
#if !defined(CODEC2_MODE_700B_EN)
        #define CODEC2_MODE_700B_EN CODEC2_MODE_EN_DEFAULT
#endif
#if !defined(CODEC2_MODE_700C_EN)
        #define CODEC2_MODE_700C_EN CODEC2_MODE_EN_DEFAULT
#endif
#if !defined(CODEC2_MODE_WB_EN)
        #define CODEC2_MODE_WB_EN CODEC2_MODE_EN_DEFAULT
#endif
#if !defined(CODEC2_MODE_450_EN)
        #define CODEC2_MODE_450_EN CODEC2_MODE_EN_DEFAULT
#endif
#if !defined(CODEC2_MODE_450PWB_EN)
        #define CODEC2_MODE_450PWB_EN CODEC2_MODE_EN_DEFAULT
#endif

#define CODEC2_MODE_ACTIVE(mode_name, var)  ((mode_name##_EN) == 0 ? 0: (var) == mode_name)

struct CODEC2;

/**
 * @brief 创建并初始化一个 Codec 2 实例
 * @param mode Codec 2 模式（CODEC2_MODE_* 常量之一）
 * @return 指向已初始化 CODEC2 结构体的指针，失败时返回 NULL
 */
struct CODEC2 *  codec2_create(int mode);

/**
 * @brief 销毁 Codec 2 实例并释放相关资源
 * @param codec2_state 指向 CODEC2 结构体的指针
 */
void codec2_destroy(struct CODEC2 *codec2_state);

/**
 * @brief 将一帧语音样本编码为压缩比特
 * @param codec2_state 指向 CODEC2 结构体的指针
 * @param bits 输出的编码比特数组（打包后的字节）
 * @param speech_in 输入的语音样本（16 位有符号整型）
 */
void codec2_encode(struct CODEC2 *codec2_state, unsigned char * bits, short speech_in[]);

/**
 * @brief 将压缩比特解码为语音样本
 * @param codec2_state 指向 CODEC2 结构体的指针
 * @param speech_out 输出的语音样本数组
 * @param bits 输入的编码比特（打包后的字节）
 */
void codec2_decode(struct CODEC2 *codec2_state, short speech_out[], const unsigned char *bits);

/**
 * @brief 使用估计的误码率将压缩比特解码为语音样本
 * @param codec2_state 指向 CODEC2 结构体的指针
 * @param speech_out 输出的语音样本数组
 * @param bits 输入的编码比特（打包后的字节）
 * @param ber_est 估计的误码率
 */
void codec2_decode_ber(struct CODEC2 *codec2_state, short speech_out[], const unsigned char *bits, float ber_est);

/**
 * @brief 获取每帧的语音样本数
 * @param codec2_state 指向 CODEC2 结构体的指针
 * @return 每帧的样本数
 */
int  codec2_samples_per_frame(struct CODEC2 *codec2_state);

/**
 * @brief 获取每帧的比特数
 * @param codec2_state 指向 CODEC2 结构体的指针
 * @return 每帧的比特数
 */
int  codec2_bits_per_frame(struct CODEC2 *codec2_state);

/**
 * @brief 设置 LPC 后置滤波器参数
 * @param codec2_state 指向 CODEC2 结构体的指针
 * @param enable 是否启用后置滤波器（1 启用，0 禁用）
 * @param bass_boost 低音提升参数
 * @param beta 后置滤波器 beta 参数
 * @param gamma 后置滤波器 gamma 参数
 */
void codec2_set_lpc_post_filter(struct CODEC2 *codec2_state, int enable, int bass_boost, float beta, float gamma);

/**
 * @brief 获取备用比特的索引位置
 * @param codec2_state 指向 CODEC2 结构体的指针
 * @return 备用比特在帧中的索引
 */
int  codec2_get_spare_bit_index(struct CODEC2 *codec2_state);

/**
 * @brief 重建被"偷走"用于数据传输的备用比特
 * @param codec2_state 指向 CODEC2 结构体的指针
 * @param unpacked_bits 解包后的比特数组
 * @return 重建操作的状态值
 */
int  codec2_rebuild_spare_bit(struct CODEC2 *codec2_state, int unpacked_bits[]);

/**
 * @brief 设置使用自然二进制码还是格雷码
 * @param codec2_state 指向 CODEC2 结构体的指针
 * @param gray 1 表示格雷码，0 表示自然二进制码
 */
void codec2_set_natural_or_gray(struct CODEC2 *codec2_state, int gray);

/**
 * @brief 设置软判决解码器指针
 * @param c2 指向 CODEC2 结构体的指针
 * @param softdec 指向软判决浮点数组的指针
 */
void codec2_set_softdec(struct CODEC2 *c2, float *softdec);

/**
 * @brief 从编码比特中获取能量估计值
 * @param codec2_state 指向 CODEC2 结构体的指针
 * @param bits 输入的编码比特数组
 * @return 估计的能量值
 */
float codec2_get_energy(struct CODEC2 *codec2_state, const unsigned char *bits);

/**
 * @brief 打开 LSP 实验性写入（EWov）调试功能
 * @param codec2_state 指向 CODEC2 结构体的指针
 * @param filename 输出文件名
 */
void codec2_open_lspEWov(struct CODEC2 *codec2_state, char *filename);
#endif

#ifdef __cplusplus
}
#endif

