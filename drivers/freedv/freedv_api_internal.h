/*---------------------------------------------------------------------------*\

  FILE........: freedv_api_internal.h
  AUTHOR......: David Rowe
  DATE CREATED: August 2014

  本文件声明 freedv 结构体。FreeDV API 的 freedv_open() 函数
  返回指向该结构的指针。该指针供 freedv_api.h 中声明的
  其他 FreeDV API 函数使用。此结构旨在作为 FreeDV API 的
  内部实现。公共函数在 freedv_api.h 中声明。对此结构的
  修改是预期之内的。不建议对 freedv_api.h 进行修改
  （新增除外）。

\*---------------------------------------------------------------------------*/

/*
  版权所有 (C) 2014 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  分发本程序是希望它有用，但没有任何担保；甚至没有对
  适销性或特定用途适用性的默示担保。有关更多详细信息，
  请参阅 GNU 通用公共许可证。

  您应该已随本程序收到一份 GNU 宽通用公共许可证副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#ifdef __cplusplus
  extern "C" {
#endif

#ifndef __FREEDV_API_INTERNAL__
#define __FREEDV_API_INTERNAL__

#include "varicode.h"
#include "fsk.h"
#include "fmfsk.h"
#include "codec2_fdmdv.h"
#include "codec2_cohpsk.h"

/** FreeDV API 内部状态结构 */
struct freedv {
    int                  mode;

    /* 我们所支持的各种调制解调器的状态 */
    
    struct CODEC2       *codec2;
    struct FDMDV        *fdmdv;
    struct COHPSK       *cohpsk;
    struct FSK          *fsk;
    struct FMFSK        *fmfsk;
    struct OFDM         *ofdm;
    struct LDPC         *ldpc;
    struct MODEM_STATS   stats;
    
    struct freedv_vhf_deframer * deframer;      // 从 VHF 数据流中提取帧

    struct quisk_cfFilter * ptFilter7500to8000; // 用于 700 .... 700C 模式在 7500 与 8000 sps 之间转换的滤波器
    struct quisk_cfFilter * ptFilter8000to7500;

    int                  n_speech_samples;       // 每次 freedv_tx() 调用所需的语音样本数
                                                 // freedv_rx() 调用输出的语音样本数
    int                  n_nom_modem_samples;    // 发射及多数接收调制解调器样本缓冲区的大小
    int                  n_max_modem_samples;    // 接收调制解调器样本缓冲区应按此大小分配
    int                  n_nat_modem_samples;    // 调制解调器在插值到输出之前使用的发射调制解调器样本块长度
                                                 // 通常与 n_nom_modem_samples 相同，700..700C 模式除外
    int                  modem_sample_rate;      // 调用方负责满足此采样率要求
    int                  modem_symbol_rate;      // 对 2400A 和 800XA 的外部 VCO 操作有用
    int                  clip;                   // 非零表示对 cohpsk 调制解调器输出进行限幅以降低 PAPR

    unsigned char       *packed_codec_bits;
    unsigned char       *packed_codec_bits_tx;    // 对于 700D，由于交织的原因需要分离打包比特以保持状态
    int                  nbyte_packed_codec_bits; // 在 700D 中跟踪上述数组的大小
    int                 *codec_bits;
    int                 *tx_bits;
    int                 *fdmdv_bits;
    int                 *rx_bits;
    int                  n_codec_bits;           // 每帧中的编码比特数

    int                  tx_sync_bit;
    int                  smooth_symbols;
    int                  frames;
    
    /* 测试帧状态 -------------------------------------------------------------------------*/
    
    int                 *ptest_bits_coh;
    int                 *ptest_bits_coh_end;

    int                  test_frames;            // 置 1 可发送/接收测试帧以考察误码统计
    int                  test_frames_diversity;  // 1 -> 在 700 波形上使用合并载波进行误码计数
    int                  test_frame_sync_state;
    int                  test_frame_sync_state_upper;  // 当 test_frames_diveristy==0 时需要为高组载波维护额外状态
    int                  test_frame_count;
    int                  total_bits;
    int                  total_bit_errors;
    int                  total_bits_coded;
    int                  total_bit_errors_coded;
    int                  sz_error_pattern;

    /* 可选的用户自定义函数，在接收到测试帧时传递错误图样 */

    void                *error_pattern_callback_state;
    void (*freedv_put_error_pattern)(void *error_pattern_callback_state, short error_pattern[], int sz_error_pattern);

    /* 杂项 ---------------------------------------------------------------------------------------------*/

    int                  sync;
    int                  evenframe;
    float                snr_est;
    float                snr_squelch_thresh;
    int                  squelch_en;
    int                  nin;
    int                  verbose;
    int                  ext_vco;                            /* 2400A/800XA 使用外部 VCO 标志 */

    /* Varicode 文本信道状态 ----------------------------------------------------------------------*/
    
    struct VARICODE_DEC  varicode_dec_states;
    short                tx_varicode_bits[VARICODE_MAX_BITS];
    int                  nvaricode_bits;
    int                  varicode_bit_index;

    /* 交织 LDPC OFDM 状态 ---------------------------------------------------------------------*/

    int                  interleave_frames;          // 交织器中 OFDM 调制解调器帧的数量，例如 1、2、4、8、16
    COMP                *codeword_symbols;
    float               *codeword_amps;
    int                  modem_frame_count_tx;       // 发射侧调制解调器帧计数器
    int                  modem_frame_count_rx;       // 接收侧调制解调器帧计数器
    COMP                *mod_out;                    // 交织帧的输出缓冲区
    
    /* 用户自定义函数指针，用于通过辅助文本信道
      生成和消费 ASCII 字符 */

    char (*freedv_get_next_tx_char)(void *callback_state);
    void (*freedv_put_next_rx_char)(void *callback_state, char c);
    void                *callback_state;
    
    /* 用户自定义函数，用于生成和消费协议比特 */
    /* 协议比特按最高有效位（MSB）优先打包 */
    void (*freedv_put_next_proto)(void *callback_state, char *proto_bits_packed);
    void (*freedv_get_next_proto)(void *callback_state, char *proto_bits_packed);
    void *proto_callback_state;
    int n_protocol_bits;
};

#endif

#ifdef __cplusplus
}
#endif
