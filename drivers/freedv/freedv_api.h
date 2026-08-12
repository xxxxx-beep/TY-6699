/*---------------------------------------------------------------------------*\

  文件........: freedv_api.h
  作者........: David Rowe
  创建日期....: 2014 年 8 月

  实现 FreeDV 各种"模式"的 API 函数库，便于将 FreeDV
  嵌入到其他程序中。各函数的详细说明请参见 freedv_api.c
  中的文档，以及示例程序 freedv_tx.c 和 freedv_rx.c。

\*---------------------------------------------------------------------------*/

/*
  版权所有 (C) 2014 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版条款重新分发和/或修改它。
  本程序的发布是希望它能有所用处，但不提供任何担保；
  甚至没有对适销性或特定用途适用性的默示担保。
  详情请参见 GNU 通用公共许可证。

  您应当已随本程序收到 GNU 宽通用公共许可证的副本；
  如果没有，请参见 <http://www.gnu.org/licenses/>。
*/

#ifdef __cplusplus
  extern "C" {
#endif

#ifndef __FREEDV_API__
#define __FREEDV_API__

// 此处引入单精度（float）复数类型的声明
#include <sys/types.h>

#include "comp.h"
#include "codec2_ofdm.h"

#define FREEDV_MODE_1600        0
#define FREEDV_MODE_700         1
#define FREEDV_MODE_700B        2
#define FREEDV_MODE_2400A       3
#define FREEDV_MODE_2400B       4
#define FREEDV_MODE_800XA       5
#define FREEDV_MODE_700C        6
#define FREEDV_MODE_700D        7


#ifndef FREEDV_MODE_EN_DEFAULT
#define FREEDV_MODE_EN_DEFAULT 1
#endif

// 默认启用所有模式
// 可在编译时通过 -DFREEDV_MODE_1600_EN=0 禁用
// 除 FreeDV 1600 以外的所有模式

// 也可以反向配置
// -DFREEDV_MODE_EN_DEFAULT=0 -DFREEDV_MODE_1600_EN=1
// 则只启用 FreeDV 1600

#if !defined(FREEDV_MODE_1600_EN)
        #define FREEDV_MODE_1600_EN FREEDV_MODE_EN_DEFAULT
#endif
#if !defined(FREEDV_MODE_700_EN)
        #define FREEDV_MODE_700_EN FREEDV_MODE_EN_DEFAULT
#endif
#if !defined(FREEDV_MODE_700B_EN)
        #define FREEDV_MODE_700B_EN FREEDV_MODE_EN_DEFAULT
#endif
#if !defined(FREEDV_MODE_700C_EN)
        #define FREEDV_MODE_700C_EN FREEDV_MODE_EN_DEFAULT
#endif
#if !defined(FREEDV_MODE_700D_EN)
        #define FREEDV_MODE_700D_EN FREEDV_MODE_EN_DEFAULT
#endif
#if !defined(FREEDV_MODE_2400A_EN)
        #define FREEDV_MODE_2400A_EN FREEDV_MODE_EN_DEFAULT
#endif
#if !defined(FREEDV_MODE_2400B_EN)
        #define FREEDV_MODE_2400B_EN FREEDV_MODE_EN_DEFAULT
#endif
#if !defined(FREEDV_MODE_800XA_EN)
        #define FREEDV_MODE_800XA_EN FREEDV_MODE_EN_DEFAULT
#endif



#define FDV_MODE_ACTIVE(mode_name, var)  ((mode_name##_EN) == 0 ? 0: (var) == mode_name)

/* 700D 状态机的操作员控制方式 */
      
#define FREEDV_SYNC_UNSYNC 0                 /* 强制同步状态机失去同步，并重新搜索新的同步 */
#define FREEDV_SYNC_AUTO   1                 /* 自动失去同步 */
#define FREEDV_SYNC_MANUAL 2                 /* 仅在操作员控制下才失去同步 */

struct freedv;

/* 部分模式所需的高级打开选项 */

struct freedv_advanced {
    int interleave_frames;
};
      
/* 解码出文本消息字符时调用 */
typedef void (*freedv_callback_rx)(void *, char);
/* 需要新的文本消息字符时调用 */
typedef char (*freedv_callback_tx)(void *);
typedef void (*freedv_calback_error_pattern)
       (void *error_pattern_callback_state, short error_pattern[], int sz_error_pattern);

/* 协议比特按 MSB 优先方式打包 */
/* 解码出包含协议数据的帧时调用 */
typedef void (*freedv_callback_protorx)(void *, char *);
/* 需要发送包含协议数据的帧时调用 */
typedef void (*freedv_callback_prototx)(void *, char *);

/* 数据包回调函数 */
/* 接收到一个数据包时调用 */
typedef void (*freedv_callback_datarx)(void *, unsigned char *packet, size_t size);
/* 可以发送新的数据包时调用 */
typedef void (*freedv_callback_datatx)(void *, unsigned char *packet, size_t *size);


/*---------------------------------------------------------------------------*\

                                 FreeDV API 函数

\*---------------------------------------------------------------------------*/

// 打开、关闭 ----------------------------------------------------------------

/** @brief 打开并初始化指定模式的 FreeDV 实例
 *  @param mode FreeDV 模式编号（如 FREEDV_MODE_1600、FREEDV_MODE_700D 等）
 *  @return 成功时返回 FreeDV 实例指针，失败时返回 NULL
 */
struct freedv *freedv_open(int mode);
/** @brief 使用高级选项打开并初始化指定模式的 FreeDV 实例
 *  @param mode FreeDV 模式编号
 *  @param adv 高级选项结构体指针（如交织帧数配置）
 *  @return 成功时返回 FreeDV 实例指针，失败时返回 NULL
 */
struct freedv *freedv_open_advanced(int mode, struct freedv_advanced *adv);
/** @brief 关闭 FreeDV 实例并释放其占用的资源
 *  @param freedv 要关闭的 FreeDV 实例指针
 */
void freedv_close   (struct freedv *freedv);

// 发送 -------------------------------------------------------------------

/** @brief 发送一帧：将语音采样调制为 FreeDV 信号
 *  @param freedv FreeDV 实例指针
 *  @param mod_out 输出缓冲区，存放调制后的音频采样
 *  @param speech_in 输入缓冲区，存放待发送的语音采样
 */
void freedv_tx      (struct freedv *freedv, short mod_out[], short speech_in[]);
/** @brief 发送一帧：将语音采样调制为复数形式的 FreeDV 信号
 *  @param freedv FreeDV 实例指针
 *  @param mod_out 输出缓冲区，存放调制后的复数采样
 *  @param speech_in 输入缓冲区，存放待发送的语音采样
 */
void freedv_comptx  (struct freedv *freedv, COMP  mod_out[], short speech_in[]);
/** @brief 发送一帧：将打包的语音编码比特直接调制为 FreeDV 信号
 *  @param f FreeDV 实例指针
 *  @param mod_out 输出缓冲区，存放调制后的音频采样
 *  @param packed_codec_bits 打包的语音编码比特输入
 */
void freedv_codectx (struct freedv *f, short mod_out[], unsigned char *packed_codec_bits);
/** @brief 发送一帧数据信号（不携带语音）
 *  @param f FreeDV 实例指针
 *  @param mod_out 输出缓冲区，存放调制后的音频采样
 */
void freedv_datatx  (struct freedv *f, short mod_out[]);
/** @brief 查询发送当前待发数据所需的帧数
 *  @param freedv FreeDV 实例指针
 *  @return 发送当前待发数据所需的帧数
 */
int  freedv_data_ntxframes (struct freedv *freedv);

// 接收 -------------------------------------------------------------------

/** @brief 查询下一次接收调用所需的输入采样数
 *  @param freedv FreeDV 实例指针
 *  @return 下一次解调调用所需的输入采样数
 */
int freedv_nin      (struct freedv *freedv);
/** @brief 接收一帧：解调 short 类型输入采样并输出语音
 *  @param freedv FreeDV 实例指针
 *  @param speech_out 输出缓冲区，存放解调出的语音采样
 *  @param demod_in 输入缓冲区，存放待解调的采样
 *  @return 1 表示解调出有效语音帧，0 表示无
 */
int freedv_rx       (struct freedv *freedv, short speech_out[], short demod_in[]);
/** @brief 接收一帧：解调带增益缩放的 short 类型输入采样并输出语音
 *  @param freedv FreeDV 实例指针
 *  @param speech_out 输出缓冲区，存放解调出的语音采样
 *  @param demod_in 输入缓冲区，存放待解调的采样
 *  @param gain 输入采样增益
 *  @return 1 表示解调出有效语音帧，0 表示无
 */
int freedv_shortrx  (struct freedv *freedv, short speech_out[], short demod_in[], float gain);
/** @brief 接收一帧：解调 float 类型输入采样并输出语音
 *  @param freedv FreeDV 实例指针
 *  @param speech_out 输出缓冲区，存放解调出的语音采样
 *  @param demod_in 输入缓冲区，存放待解调的采样
 *  @return 1 表示解调出有效语音帧，0 表示无
 */
int freedv_floatrx  (struct freedv *freedv, short speech_out[], float demod_in[]);
/** @brief 接收一帧：解调复数类型输入采样并输出语音
 *  @param freedv FreeDV 实例指针
 *  @param speech_out 输出缓冲区，存放解调出的语音采样
 *  @param demod_in 输入缓冲区，存放待解调的采样
 *  @return 1 表示解调出有效语音帧，0 表示无
 */
int freedv_comprx   (struct freedv *freedv, short speech_out[], COMP  demod_in[]);
/** @brief 接收一帧：解调输入采样并输出打包的语音编码比特
 *  @param freedv FreeDV 实例指针
 *  @param packed_codec_bits 输出缓冲区，存放打包的语音编码比特
 *  @param demod_in 输入缓冲区，存放待解调的采样
 *  @return 1 表示成功解调出一帧编码比特，0 表示无
 */
int freedv_codecrx  (struct freedv *freedv, unsigned char *packed_codec_bits, short demod_in[]);

// 设置参数 ------------------------------------------------------------

/** @brief 设置文本消息回调函数
 *  @param freedv FreeDV 实例指针
 *  @param rx 解码出文本字符时调用的回调函数
 *  @param tx 需要新文本字符时调用的回调函数
 *  @param callback_state 传递给回调函数的用户状态指针
 */
void freedv_set_callback_txt            (struct freedv *freedv, freedv_callback_rx rx, freedv_callback_tx tx, void *callback_state);
/** @brief 设置协议数据帧回调函数
 *  @param freedv FreeDV 实例指针
 *  @param rx 解码出协议数据帧时调用的回调函数
 *  @param tx 需要发送协议数据帧时调用的回调函数
 *  @param callback_state 传递给回调函数的用户状态指针
 */
void freedv_set_callback_protocol       (struct freedv *freedv, freedv_callback_protorx rx, freedv_callback_prototx tx, void *callback_state);
/** @brief 设置数据包收发回调函数
 *  @param freedv FreeDV 实例指针
 *  @param datarx 接收到数据包时调用的回调函数
 *  @param datatx 可以发送新数据包时调用的回调函数
 *  @param callback_state 传递给回调函数的用户状态指针
 */
void freedv_set_callback_data           (struct freedv *freedv, freedv_callback_datarx datarx, freedv_callback_datatx datatx, void *callback_state);
/** @brief 设置测试帧使能状态
 *  @param freedv FreeDV 实例指针
 *  @param test_frames 非零表示启用测试帧统计
 */
void freedv_set_test_frames		(struct freedv *freedv, int test_frames);
/** @brief 设置测试帧分集模式
 *  @param freedv FreeDV 实例指针
 *  @param test_frames_diversity 非零表示启用测试帧分集
 */
void freedv_set_test_frames_diversity	(struct freedv *freedv, int test_frames_diversity);
/** @brief 设置符号平滑选项
 *  @param freedv FreeDV 实例指针
 *  @param smooth_symbols 非零表示启用符号平滑
 */
void freedv_set_smooth_symbols		(struct freedv *freedv, int smooth_symbols);
/** @brief 设置静噪使能状态
 *  @param freedv FreeDV 实例指针
 *  @param squelch_en 非零表示启用静噪
 */
void freedv_set_squelch_en		(struct freedv *freedv, int squelch_en);
/** @brief 设置静噪信噪比门限
 *  @param freedv FreeDV 实例指针
 *  @param snr_squelch_thresh 静噪信噪比门限（dB）
 */
void freedv_set_snr_squelch_thresh	(struct freedv *freedv, float snr_squelch_thresh);
/** @brief 设置发送削波使能状态
 *  @param freedv FreeDV 实例指针
 *  @param val 非零表示启用发送信号削波
 */
void freedv_set_clip	                (struct freedv *freedv, int val);
/** @brief 设置累计总误码数
 *  @param freedv FreeDV 实例指针
 *  @param val 要设置的总误码数
 */
void freedv_set_total_bit_errors    	(struct freedv *freedv, int val);
/** @brief 设置累计总比特数
 *  @param freedv FreeDV 实例指针
 *  @param val 要设置的总比特数
 */
void freedv_set_total_bits              (struct freedv *freedv, int val);
/** @brief 设置编码后的累计总误码数
 *  @param freedv FreeDV 实例指针
 *  @param val 要设置的编码后总误码数
 */
void freedv_set_total_bit_errors_coded  (struct freedv *freedv, int val);
/** @brief 设置编码后的累计总比特数
 *  @param freedv FreeDV 实例指针
 *  @param val 要设置的编码后总比特数
 */
void freedv_set_total_bits_coded        (struct freedv *freedv, int val);
/** @brief 设置误码图样回调函数
 *  @param freedv FreeDV 实例指针
 *  @param cb 误码图样回调函数
 *  @param state 传递给回调函数的用户状态指针
 */
void freedv_set_callback_error_pattern  (struct freedv *freedv, freedv_calback_error_pattern cb, void *state);
/** @brief 设置 varicode 字符编码编号
 *  @param freedv FreeDV 实例指针
 *  @param val 要发送的 varicode 字符编号
 */
void freedv_set_varicode_code_num       (struct freedv *freedv, int val);
/** @brief 设置数据包头部内容
 *  @param freedv FreeDV 实例指针
 *  @param header 数据包头部字节内容
 */
void freedv_set_data_header             (struct freedv *freedv, unsigned char *header);
/** @brief 设置调制解调器的备用采样率
 *  @param freedv FreeDV 实例指针
 *  @param samp_rate 期望的采样率（Hz）
 *  @return 0 表示设置成功，非 0 表示该采样率不受支持
 */
int  freedv_set_alt_modem_samp_rate     (struct freedv *freedv, int samp_rate);
/** @brief 设置指定载波的发送幅度
 *  @param freedv FreeDV 实例指针
 *  @param c 载波编号
 *  @param ampl 载波幅度值
 */
void freedv_set_carrier_ampl            (struct freedv *freedv, int c, float ampl);
/** @brief 控制 700D 等同步状态机的同步方式
 *  @param freedv FreeDV 实例指针
 *  @param sync_cmd 同步控制命令（FREEDV_SYNC_UNSYNC/AUTO/MANUAL）
 */
void freedv_set_sync                    (struct freedv *freedv, int sync_cmd);
/** @brief 设置日志输出详细级别
 *  @param freedv FreeDV 实例指针
 *  @param verbosity 日志详细级别，0 表示关闭
 */
void freedv_set_verbose                 (struct freedv *freedv, int verbosity);
/** @brief 设置发送带通滤波器使能状态
 *  @param freedv FreeDV 实例指针
 *  @param val 非零表示启用发送带通滤波器
 */
void freedv_set_tx_bpf                  (struct freedv *freedv, int val);
/** @brief 设置外部 VCO 模式
 *  @param f FreeDV 实例指针
 *  @param val 非零表示使用外部 VCO 产生发送载波
 */
void freedv_set_ext_vco                 (struct freedv *f, int val);

// 获取参数 -------------------------------------------------------------------------

struct MODEM_STATS;
/** @brief 获取 FreeDV 库版本号
 *  @return 库版本号
 */
int freedv_get_version(void);
/** @brief 获取当前 FreeDV 实例的模式编号
 *  @param freedv FreeDV 实例指针
 *  @return 模式编号（如 FREEDV_MODE_1600 等）
 */
int freedv_get_mode                 (struct freedv *freedv);
/** @brief 获取调制解调器的同步状态与信噪比估计
 *  @param freedv FreeDV 实例指针
 *  @param sync 输出同步状态（非零表示已同步）
 *  @param snr_est 输出信噪比估计值（dB）
 */
void freedv_get_modem_stats         (struct freedv *freedv, int *sync, float *snr_est);
/** @brief 获取调制解调器的扩展统计信息
 *  @param freedv FreeDV 实例指针
 *  @param stats 输出的调制解调器统计信息结构体指针
 */
void freedv_get_modem_extended_stats(struct freedv *freedv, struct MODEM_STATS *stats);
/** @brief 获取测试帧使能状态
 *  @param freedv FreeDV 实例指针
 *  @return 非零表示测试帧已启用
 */
int freedv_get_test_frames	    (struct freedv *freedv);
/** @brief 获取每帧语音采样数
 *  @param freedv FreeDV 实例指针
 *  @return 每帧语音采样数
 */
int freedv_get_n_speech_samples	    (struct freedv *freedv);
/** @brief 获取调制解调器采样率
 *  @param freedv FreeDV 实例指针
 *  @return 调制解调器采样率（Hz）
 */
int freedv_get_modem_sample_rate    (struct freedv *freedv);
/** @brief 获取调制解调器符号率
 *  @param freedv FreeDV 实例指针
 *  @return 调制解调器符号率（波特）
 */
int freedv_get_modem_symbol_rate    (struct freedv *freedv);
/** @brief 获取单次解调处理的最大采样数
 *  @param freedv FreeDV 实例指针
 *  @return 最大采样数
 */
int freedv_get_n_max_modem_samples  (struct freedv *freedv);
/** @brief 获取单次解调处理的标称采样数
 *  @param freedv FreeDV 实例指针
 *  @return 标称采样数
 */
int freedv_get_n_nom_modem_samples  (struct freedv *freedv);
/** @brief 获取累计总比特数
 *  @param freedv FreeDV 实例指针
 *  @return 累计总比特数
 */
int freedv_get_total_bits	    (struct freedv *freedv);
/** @brief 获取累计总误码数
 *  @param freedv FreeDV 实例指针
 *  @return 累计总误码数
 */
int freedv_get_total_bit_errors	    (struct freedv *freedv);
/** @brief 获取编码后的累计总比特数
 *  @param freedv FreeDV 实例指针
 *  @return 编码后的累计总比特数
 */
int freedv_get_total_bits_coded     (struct freedv *freedv);
/** @brief 获取编码后的累计总误码数
 *  @param freedv FreeDV 实例指针
 *  @return 编码后的累计总误码数
 */
int freedv_get_total_bit_errors_coded(struct freedv *freedv);
/** @brief 获取调制解调器同步状态
 *  @param freedv FreeDV 实例指针
 *  @return 非零表示已同步
 */
int freedv_get_sync		    (struct freedv *freedv);
/** @brief 获取交织器的同步状态
 *  @param freedv FreeDV 实例指针
 *  @return 非零表示交织器已同步
 */
int freedv_get_sync_interleaver	    (struct freedv *freedv);
/** @brief 获取 FSK 调制解调器实例指针
 *  @param f FreeDV 实例指针
 *  @return FSK 调制解调器指针，当前模式不使用 FSK 时为 NULL
 */
struct FSK * freedv_get_fsk         (struct freedv *f);
/** @brief 获取 Codec2 语音编码器实例指针
 *  @param freedv FreeDV 实例指针
 *  @return Codec2 编码器指针，当前模式不使用 Codec2 时为 NULL
 */
struct CODEC2 *freedv_get_codec2    (struct freedv *freedv);
/** @brief 获取每帧语音编码比特数
 *  @param freedv FreeDV 实例指针
 *  @return 每帧编码比特数
 */
int freedv_get_n_codec_bits         (struct freedv *freedv);
/** @brief 获取误码图样数组的大小
 *  @param freedv FreeDV 实例指针
 *  @return 误码图样数组大小
 */
int freedv_get_sz_error_pattern     (struct freedv *freedv);
/** @brief 获取协议比特数
 *  @param freedv FreeDV 实例指针
 *  @return 每帧协议数据比特数
 */
int freedv_get_protocol_bits        (struct freedv *freedv);

#endif

#ifdef __cplusplus
}
#endif
