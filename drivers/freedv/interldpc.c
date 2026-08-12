/*---------------------------------------------------------------------------*\

  FILE........: interldpc.c
  AUTHOR......: David Rowe
  DATE CREATED: April 2018

  交织 LDPC 波形的辅助函数。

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

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#include "interldpc.h"
#include "ofdm_internal.h"
#include "mpdecode_core.h"
#include "gp_interleaver.h"
#include "HRA_112_112.h"
#include "HRAb_396_504.h"

/* 类 CRC 函数，用于调试时比较 QPSK 向量 */

/** @brief 对向量各分量的四舍五入值求和（类 CRC 校验）
 *
 * @param v 复数向量
 * @param n 向量长度
 * @return 实部与虚部分别求和后的复数结果
 */
COMP test_acc(COMP v[], int n) {
    COMP acc = {0.0f, 0.0f};
    int i;
    
    for (i = 0; i < n; i++) {
        acc.real += roundf(v[i].real);
        acc.imag += roundf(v[i].imag);
    }

    return acc;
}

/** @brief 打印向量前 n 个分量（四舍五入后的值）
 *
 * @param v 复数向量
 * @param n 要打印的分量个数
 */
void printf_n(COMP v[], int n) {
    int i;
    
    for (i = 0; i < n; i++) {
        fprintf(stderr, "%d %10f %10f\n", i, round(v[i].real), round(v[i].imag));
    }
}

/** @brief 设置 LDPC 常量（帧数据比特数、编码比特数、符号数）
 *
 * @param ldpc LDPC 结构体
 * @param code_length LDPC 码长
 * @param parity_bits 校验比特数
 * @param bps 每个符号承载的比特数
 */
void set_up_ldpc_constants(struct LDPC *ldpc, int code_length, int parity_bits, int bps) {
    /* 以下为便于使用并与 Octave 变量名保持一致而提供 */

    /* 这些值保持不变 */
    ldpc->ldpc_data_bits_per_frame = code_length - parity_bits;
    ldpc->ldpc_coded_bits_per_frame = code_length;

    /* 如果存在一些未使用的数据比特，下面的值可能会被修改为
       小于上面 ldpc->ldpc_xxx 版本的值。我们在未使用的数据比特
       位置上放置已知比特，这会使编码更强，并允许我们在不设计
       新的 LDPC 码的情况下尝试不同的语音编解码器比特分配。 */
    
    ldpc->data_bits_per_frame = ldpc->ldpc_data_bits_per_frame;
    ldpc->coded_bits_per_frame = ldpc->ldpc_coded_bits_per_frame;
    ldpc->coded_syms_per_frame = ldpc->coded_bits_per_frame / bps;
}

/** @brief 设置每帧数据比特数，并据此更新编码比特数和符号数
 *
 * @param ldpc LDPC 结构体
 * @param new_data_bits_per_frame 新的每帧数据比特数
 * @param bps 每个符号承载的比特数
 */
void set_data_bits_per_frame(struct LDPC *ldpc, int new_data_bits_per_frame, int bps) {
    ldpc->data_bits_per_frame = new_data_bits_per_frame;
    ldpc->coded_bits_per_frame = ldpc->data_bits_per_frame + ldpc->NumberParityBits;
    ldpc->coded_syms_per_frame = ldpc->coded_bits_per_frame / bps;
}
    
// TODO: 这里应该采用 (n,k) = (224,112) 的格式，以后再修正

/** @brief 用 HRA_112_112 LDPC 码的参数初始化 LDPC 结构体
 *
 * @param ldpc 要初始化的 LDPC 结构体
 * @param config OFDM 配置
 */
void set_up_hra_112_112(struct LDPC *ldpc, struct OFDM_CONFIG *config) {
    ldpc->max_iter = HRA_112_112_MAX_ITER;
    ldpc->dec_type = 0;
    ldpc->q_scale_factor = 1;
    ldpc->r_scale_factor = 1;
    ldpc->CodeLength = HRA_112_112_CODELENGTH;
    ldpc->NumberParityBits = HRA_112_112_NUMBERPARITYBITS;
    ldpc->NumberRowsHcols = HRA_112_112_NUMBERROWSHCOLS;
    ldpc->max_row_weight = HRA_112_112_MAX_ROW_WEIGHT;
    ldpc->max_col_weight = HRA_112_112_MAX_COL_WEIGHT;
    ldpc->H_rows = (uint16_t *) HRA_112_112_H_rows;
    ldpc->H_cols = (uint16_t *) HRA_112_112_H_cols;

    /* 为便于使用并与 Octave 变量名保持一致而提供 */

    set_up_ldpc_constants(ldpc, HRA_112_112_CODELENGTH, HRA_112_112_NUMBERPARITYBITS, config->bps);
}

// 注意：下面的码 #define 应该采用 (n,k) = (504,396) 的格式
// TODO：以后再修正
/** @brief 用 HRAb_396_504 LDPC 码的参数初始化 LDPC 结构体
 *
 * @param ldpc 要初始化的 LDPC 结构体
 * @param config OFDM 配置
 */
void set_up_hra_504_396(struct LDPC *ldpc, struct OFDM_CONFIG *config) {
    ldpc->max_iter = HRAb_396_504_MAX_ITER;
    ldpc->dec_type = 0;
    ldpc->q_scale_factor = 1;
    ldpc->r_scale_factor = 1;
    ldpc->CodeLength = HRAb_396_504_CODELENGTH;
    ldpc->NumberParityBits = HRAb_396_504_NUMBERPARITYBITS;
    ldpc->NumberRowsHcols = HRAb_396_504_NUMBERROWSHCOLS;
    ldpc->max_row_weight = HRAb_396_504_MAX_ROW_WEIGHT;
    ldpc->max_col_weight = HRAb_396_504_MAX_COL_WEIGHT;
    ldpc->H_rows = (uint16_t *) HRAb_396_504_H_rows;
    ldpc->H_cols = (uint16_t *) HRAb_396_504_H_cols;

    set_up_ldpc_constants(ldpc, HRAb_396_504_CODELENGTH, HRAb_396_504_NUMBERPARITYBITS, config->bps);
}

/** @brief 对一帧数据进行 LDPC 编码
 *
 * @param ldpc LDPC 结构体
 * @param codeword 输出：编码后的码字
 * @param tx_bits_char 输入的发送数据比特（unsigned char 数组）
 */
void ldpc_encode_frame(struct LDPC *ldpc, int codeword[], unsigned char tx_bits_char[]) {
    unsigned char pbits[ldpc->NumberParityBits];
    int i, j;

    if (ldpc->data_bits_per_frame == ldpc->ldpc_data_bits_per_frame) {
        /* 数据比特足以填满整个码字 */
        encode(ldpc, tx_bits_char, pbits);
    } else {        
        unsigned char tx_bits_char_padded[ldpc->ldpc_data_bits_per_frame];
        /* 存在一些未使用的数据比特，将这些比特设置为已知值以增强编码 */    
        memcpy(tx_bits_char_padded, tx_bits_char, ldpc->data_bits_per_frame);
        for (i = ldpc->data_bits_per_frame; i < ldpc->ldpc_data_bits_per_frame; i++)
            tx_bits_char_padded[i] = 1;
        encode(ldpc, tx_bits_char_padded, pbits);
    }
          
    /* 输出码字是（已使用的）数据比特与校验比特的拼接，
       未使用的（已知的）数据比特不予发送 */
    for (i = 0; i < ldpc->data_bits_per_frame; i++) {
        codeword[i] = tx_bits_char[i];
    }
    for (j = 0; j < ldpc->NumberParityBits; i++, j++) {
        codeword[i] = pbits[j];
    }
}

/** @brief 将编码后的码字进行 QPSK 调制
 *
 * @param tx_symbols 输出：调制后的发送符号
 * @param codeword 编码后的码字
 * @param n 码字长度（比特数）
 */
void qpsk_modulate_frame(COMP tx_symbols[], int codeword[], int n) {
    int s, i;
    int dibit[2];
    complex float qpsk_symb;

    for (s = 0, i = 0; i < n; s += 2, i++) {
        dibit[0] = codeword[s + 1] & 0x1;
        dibit[1] = codeword[s] & 0x1;
        qpsk_symb = qpsk_mod(dibit);
        tx_symbols[i].real = crealf(qpsk_symb);
        tx_symbols[i].imag = cimagf(qpsk_symb);
    }
}

/** @brief 交织器同步状态机：尝试解码并转入同步状态
 *
 * @param ofdm OFDM 调制解调器结构体
 * @param ldpc LDPC 结构体
 * @param config OFDM 配置
 * @param codeword_symbols_de 去映射后的码字符号
 * @param codeword_amps_de 去映射后的码字幅度
 * @param EsNo 符号能量与噪声功率之比
 * @param interleave_frames 交织帧数
 * @param iter 输出：解码迭代次数
 * @param parityCheckCount 输出：通过校验的比特数
 * @param Nerrs_coded 输出：编码后的剩余错误比特数
 */
void interleaver_sync_state_machine(struct OFDM *ofdm,
        struct LDPC *ldpc,
        struct OFDM_CONFIG *config,
        COMP codeword_symbols_de[],
        float codeword_amps_de[],
        float EsNo, int interleave_frames,
        int *iter, int *parityCheckCount, int *Nerrs_coded) {
    int coded_syms_per_frame = ldpc->coded_syms_per_frame;
    int coded_bits_per_frame = ldpc->coded_bits_per_frame;
    int data_bits_per_frame = ldpc->data_bits_per_frame;
    float llr[coded_bits_per_frame];
    uint8_t out_char[coded_bits_per_frame];
    State next_sync_state_interleaver;

    next_sync_state_interleaver = ofdm->sync_state_interleaver;

    if ((ofdm->sync_state_interleaver == search) && (ofdm->frame_count >= (interleave_frames - 1))) {
        symbols_to_llrs(llr, codeword_symbols_de, codeword_amps_de, EsNo, ofdm->mean_amp, coded_syms_per_frame);
        iter[0] = run_ldpc_decoder(ldpc, out_char, llr, parityCheckCount);
        Nerrs_coded[0] = data_bits_per_frame - parityCheckCount[0];

        if ((Nerrs_coded[0] == 0) || (interleave_frames == 1)) {
            /* 解码成功！ */
            next_sync_state_interleaver = synced;
            ofdm->frame_count_interleaver = interleave_frames;
        }
    }

    ofdm->sync_state_interleaver = next_sync_state_interleaver;
}

/* 统计整个交织帧内的未编码（原始）比特错误数。注意，这里不包含
   txt 比特，因为那是在拆帧之后才完成的 */

/** @brief 统计整个交织帧内的未编码（原始）比特错误数
 *
 * @param ldpc LDPC 结构体
 * @param config OFDM 配置
 * @param Nerrs_raw 输出：每个交织帧的原始错误数
 * @param interleave_frames 交织帧数
 * @param codeword_symbols_de 去映射后的码字符号
 * @return 所有交织帧的原始错误总数
 */
int count_uncoded_errors(struct LDPC *ldpc, struct OFDM_CONFIG *config, int Nerrs_raw[], int interleave_frames, COMP codeword_symbols_de[]) {
    int i, j, Nerrs, Terrs;

    int coded_syms_per_frame = ldpc->coded_syms_per_frame;
    int coded_bits_per_frame = ldpc->coded_bits_per_frame;
    int data_bits_per_frame = ldpc->data_bits_per_frame;
    int rx_bits_raw[coded_bits_per_frame];

    /* 从已知的负载数据比特生成测试码字 */

    int test_codeword[coded_bits_per_frame];
    uint16_t r[data_bits_per_frame];
    uint8_t tx_bits[data_bits_per_frame];

    ofdm_rand(r, data_bits_per_frame);
    
    for (i = 0; i < data_bits_per_frame; i++) {
        tx_bits[i] = r[i] > 16384;
    }
    
    ldpc_encode_frame(ldpc, test_codeword, tx_bits);

    Terrs = 0;
    for (j = 0; j < interleave_frames; j++) {
        for (i = 0; i < coded_syms_per_frame; i++) {
            int bits[2];
            complex float s = codeword_symbols_de[j * coded_syms_per_frame + i].real + I * codeword_symbols_de[j * coded_syms_per_frame + i].imag;
            qpsk_demod(s, bits);
            rx_bits_raw[config->bps * i] = bits[1];
            rx_bits_raw[config->bps * i + 1] = bits[0];
        }
        
        Nerrs = 0;
        
        for (i = 0; i < coded_bits_per_frame; i++) {
            if (test_codeword[i] != rx_bits_raw[i]) {
                Nerrs++;
            }
        }

        Nerrs_raw[j] = Nerrs;
        Terrs += Nerrs;
    }

    return Terrs;
}

/** @brief 比较发送比特与接收比特，统计错误数
 *
 * @param tx_bits 发送比特数组
 * @param rx_bits 接收比特数组
 * @param n 比特数
 * @return 错误比特数
 */
int count_errors(uint8_t tx_bits[], uint8_t rx_bits[], int n) {
    int i;
    int Nerrs = 0;

    for (i = 0; i < n; i++) {
        if (tx_bits[i] != rx_bits[i]) {
            Nerrs++;
        }
    }
    
    return Nerrs;
}

/*
   给定一个 tx_bits 数组，对其进行 LDPC 编码、交织和 OFDM 调制。

   注意：这里可以重构以节省内存，例如对于嵌入式应用，
   我们可以逐帧调用 ofdm_txframe
 */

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
void ofdm_ldpc_interleave_tx(struct OFDM *ofdm, struct LDPC *ldpc, complex float tx_sams[], uint8_t tx_bits[], uint8_t txt_bits[], int interleave_frames, struct OFDM_CONFIG *config) {
    int coded_syms_per_frame = ldpc->coded_syms_per_frame;
    int coded_bits_per_frame = ldpc->coded_bits_per_frame;
    int data_bits_per_frame = ldpc->data_bits_per_frame;
    int ofdm_bitsperframe = ofdm_get_bits_per_frame();
    int codeword[coded_bits_per_frame];
    COMP coded_symbols[interleave_frames * coded_syms_per_frame];
    COMP coded_symbols_inter[interleave_frames * coded_syms_per_frame];
    int Nsamperframe = ofdm_get_samples_per_frame();
    complex float tx_symbols[ofdm_bitsperframe / config->bps];
    int j;

    for (j = 0; j < interleave_frames; j++) {
        ldpc_encode_frame(ldpc, codeword, &tx_bits[j * data_bits_per_frame]);
        qpsk_modulate_frame(&coded_symbols[j * coded_syms_per_frame], codeword, coded_syms_per_frame);
    }

    gp_interleave_comp(coded_symbols_inter, coded_symbols, interleave_frames * coded_syms_per_frame);

    for (j = 0; j < interleave_frames; j++) {
        ofdm_assemble_modem_frame_symbols(tx_symbols, &coded_symbols_inter[j * coded_syms_per_frame], &txt_bits[config->txtbits * j]);
        ofdm_txframe(ofdm, &tx_sams[j * Nsamperframe], tx_symbols);
    }
}
