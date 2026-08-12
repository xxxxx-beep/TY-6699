/*
  FILE...: mpdecode_core.h
  AUTHOR.: David Rowe
  CREATED: Sep 2016

  MpDecode 中可在 C 中调用的核心函数，这样它们既可用于
  Octave，也可用于 C 程序。另外还提供了一些便捷函数，
  帮助在 C 程序中使用该可在 C 中调用的 LDPC 解码器。
*/

#ifndef __MPDECODE_CORE__
#define __MPDECODE_CORE__

#include <stdint.h>

#include "comp.h"

/** LDPC 编解码器配置与状态结构体 */
struct LDPC {
    int max_iter;
    int dec_type;
    int q_scale_factor;
    int r_scale_factor;
    int CodeLength;
    int NumberParityBits;
    int NumberRowsHcols;
    int max_row_weight;
    int max_col_weight;

    /* 以下两个值由编码参数固定决定 */
    int ldpc_data_bits_per_frame;
    int ldpc_coded_bits_per_frame;

    /* 如果不使用编码中的全部数据比特，以下三个值可能变化 */
    int data_bits_per_frame;
    int coded_bits_per_frame;
    int coded_syms_per_frame;

    uint16_t *H_rows;
    uint16_t *H_cols;
};

/**
 * @brief 根据 H_rows 描述的 LDPC 码结构，对信息比特执行 LDPC 编码
 *        生成校验比特。
 * @param ldpc  LDPC 编解码器参数结构体
 * @param ibits 输入信息比特数组
 * @param pbits 输出校验比特数组
 */
void encode(struct LDPC *ldpc, unsigned char ibits[], unsigned char pbits[]);

/**
 * @brief 运行 LDPC 解码器（SumProduct 乘积和迭代解码）。
 * @param ldpc             LDPC 编解码器参数结构体
 * @param out_char         解码输出的比特数组（长度为码字长度）
 * @param input            接收到的 LLR 软信息数组
 * @param parityCheckCount 输出满足的校验方程数目
 * @return 实际使用的迭代次数
 */
int run_ldpc_decoder(struct LDPC *ldpc, uint8_t out_char[], float input[], int *parityCheckCount);

/**
 * @brief 将接收到的软判决（SD）样本转换为 LLR 软信息。
 * @param llr 输出的 LLR 数组
 * @param sd  输入的软判决样本数组
 * @param n   样本个数
 */
void sd_to_llr(float llr[], double sd[], int n);

/**
 * @brief 根据接收到的 QPSK 符号计算符号似然值。
 * @param symbol_likelihood 输出符号似然值数组，大小为 M*number_symbols
 * @param r                 接收到的 QPSK 符号，共 number_symbols 个
 * @param S_matrix          大小为 M 的星座图
 * @param EsNo              符号能量与噪声功率之比
 * @param fading            实数衰落值数组，共 number_symbols 个
 * @param mean_amp          平均幅度（用于归一化）
 * @param number_symbols    符号个数
 */
void Demod2D(float symbol_likelihood[], COMP r[], COMP S_matrix[], float EsNo, float fading[], float mean_amp, int number_symbols);

/**
 * @brief 由符号似然值计算比特似然值（基于线性 log-MAP 算法）。
 * @param bit_likelihood    输出比特似然值数组，大小为 bps*number_symbols
 * @param symbol_likelihood 输入符号似然值数组，大小为 M*number_symbols
 * @param number_symbols    符号个数
 */
void Somap(float bit_likelihood[], float symbol_likelihood[], int number_symbols);

/**
 * @brief 将接收到的 QPSK 符号经过 Demod2D 和 Somap 转换为 LLR 值。
 * @param llr             输出 LLR 数组
 * @param rx_qpsk_symbols 接收到的 QPSK 符号数组
 * @param rx_amps         接收到的符号幅度数组
 * @param EsNo            符号能量与噪声功率之比
 * @param mean_amp        平均幅度（用于归一化）
 * @param nsyms           符号个数
 */
void symbols_to_llrs(float llr[], COMP rx_qpsk_symbols[], float rx_amps[], float EsNo, float mean_amp, int nsyms);

/**
 * @brief 打印 LDPC 编解码器的主要参数信息（调试用）。
 * @param ldpc LDPC 编解码器参数结构体
 */
void ldpc_print_info(struct LDPC *ldpc);


#endif
