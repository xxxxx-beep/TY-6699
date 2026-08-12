/*---------------------------------------------------------------------------*\

  FILE........: interldpc.h
  AUTHOR......: David Rowe
  DATE CREATED: April 2018

  交织 LDPC 调制解调器的辅助函数。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2018 David Rowe

  版权所有。

  本程序是自由软件；您可以按照自由软件基金会发布的 GNU 宽通用
  公共许可证 2.1 版的条款重新分发和/或修改它。本程序的分发是希望
  它能有用，但没有任何担保；甚至没有对适销性或特定用途适用性的
  默示担保。有关更多详细信息，请参阅 GNU 通用公共许可证。

  您应该已经随本程序收到了一份 GNU 宽通用公共许可证的副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#ifndef __INTERLDPC__
#define __INTERLDPC__

#include <stdint.h>

#include "comp.h"
#include "mpdecode_core.h"
#include "ofdm_internal.h"

/* 类 CRC 函数，用于调试时比较 QPSK 向量 */

/** @brief 对向量各分量的四舍五入值求和（类 CRC 校验）
 *
 * @param v 复数向量
 * @param n 向量长度
 * @return 实部与虚部分别求和后的复数结果
 */
COMP test_acc(COMP v[], int n);

/** @brief 打印向量前 n 个分量（四舍五入后的值）
 *
 * @param v 复数向量
 * @param n 要打印的分量个数
 */
void printf_n(COMP v[], int n);

/** @brief 用 HRA_112_112 LDPC 码的参数初始化 LDPC 结构体
 *
 * @param ldpc 要初始化的 LDPC 结构体
 * @param config OFDM 配置
 */
void set_up_hra_112_112(struct LDPC *ldpc, struct OFDM_CONFIG *);

/** @brief 用 HRAb_396_504 LDPC 码的参数初始化 LDPC 结构体
 *
 * @param ldpc 要初始化的 LDPC 结构体
 * @param c OFDM 配置
 */
void set_up_hra_504_396(struct LDPC *ldpc, struct OFDM_CONFIG *c);

/** @brief 设置每帧数据比特数，并据此更新编码比特数和符号数
 *
 * @param ldpc LDPC 结构体
 * @param new_data_bits_per_frame 新的每帧数据比特数
 * @param bps 每个符号承载的比特数
 */
void set_data_bits_per_frame(struct LDPC *ldpc, int new_data_bits_per_frame, int bps);

/** @brief 对一帧数据进行 LDPC 编码
 *
 * @param ldpc LDPC 结构体
 * @param codeword 输出：编码后的码字
 * @param tx_bits_char 输入的发送数据比特（unsigned char 数组）
 */
void ldpc_encode_frame(struct LDPC *ldpc, int codeword[], unsigned char tx_bits_char[]);

/** @brief 将编码后的码字进行 QPSK 调制
 *
 * @param tx_symbols 输出：调制后的发送符号
 * @param codeword 编码后的码字
 * @param n 码字长度（比特数）
 */
void qpsk_modulate_frame(COMP tx_symbols[], int codeword[], int n);

/** @brief 交织器同步状态机：尝试解码并转入同步状态
 *
 * @param ofdm OFDM 调制解调器结构体
 * @param ldpc LDPC 结构体
 * @param config OFDM 配置
 * @param codeword_symbols_de 去映射后的码字符号
 * @param codeword_amps_de 去映射后的码字幅度
 * @param EsNo 符号能量与噪声功率之比
 * @param interleave_frames 交织帧数
 * @param inter 输出：解码迭代次数
 * @param parityCheckCount 输出：通过校验的比特数
 * @param Nerrs_coded 输出：编码后的剩余错误比特数
 */
void interleaver_sync_state_machine(struct OFDM *ofdm, struct LDPC *ldpc, struct OFDM_CONFIG *config,
                                    COMP codeword_symbols_de[],
                                    float codeword_amps_de[],
                                    float EsNo, int interleave_frames,
                                    int *inter, int *parityCheckCount, int *Nerrs_coded);

/** @brief 统计整个交织帧内的未编码（原始）比特错误数
 *
 * @param ldpc LDPC 结构体
 * @param config OFDM 配置
 * @param Nerrs_raw 输出：每个交织帧的原始错误数
 * @param interleave_frames 交织帧数
 * @param codeword_symbols_de 去映射后的码字符号
 * @return 所有交织帧的原始错误总数
 */
int count_uncoded_errors(struct LDPC *ldpc, struct OFDM_CONFIG *config, int Nerrs_raw[], int interleave_frames, COMP codeword_symbols_de[]);

/** @brief 比较发送比特与接收比特，统计错误数
 *
 * @param tx_bits 发送比特数组
 * @param rx_bits 接收比特数组
 * @param n 比特数
 * @return 错误比特数
 */
int count_errors(uint8_t tx_bits[], uint8_t rx_bits[], int n);

/** @brief 对给定的发送比特数组进行 LDPC 编码、交织和 OFDM 调制
 *
 * @param ofdm OFDM 调制解调器结构体
 * @param ldpc LDPC 结构体
 * @param tx_sams 输出：发送采样
 * @param tx_bits 输入的发送数据比特
 * @param txt_bits 文本比特
 * @param interleave_frames 交织帧数
 * @param config OFDM 配置
 */
void ofdm_ldpc_interleave_tx(struct OFDM *ofdm, struct LDPC *ldpc, complex float tx_sams[], uint8_t tx_bits[], uint8_t txt_bits[], int interleave_frames, struct OFDM_CONFIG *config);

/** @brief 构建带调制唯一字的帧
 *
 * @param ofdm OFDM 调制解调器结构体
 * @param tx_symbols 输出的发送符号
 * @param txt_bits 文本比特
 * @param config OFDM 配置
 */
void build_modulated_uw(struct OFDM *ofdm, complex float tx_symbols[], uint8_t txt_bits[], struct OFDM_CONFIG *config);

#endif
