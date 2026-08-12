/*---------------------------------------------------------------------------*\

  FILE........: codec2_cohpsk.h
  AUTHOR......: David Rowe
  DATE CREATED: March 2015

  实现相干 PSK 频分复用（FDM）调制解调器的函数。

\*---------------------------------------------------------------------------*/

/*
  版权所有 (C) 2015 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  分发本程序是希望它有用，但没有任何担保；甚至没有对
  适销性或特定用途适用性的默示担保。有关更多详细信息，
  请参阅 GNU 通用公共许可证。

  您应该已随本程序收到一份 GNU 宽通用公共许可证副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#ifndef __CODEC2_COHPSK__
#define __CODEC2_COHPSK__

#define COHPSK_BITS_PER_FRAME         56              /* 目前为硬编码 */
#define COHPSK_NC                      7              /* 目前为硬编码 */
#define COHPSK_NOM_SAMPLES_PER_FRAME 600
#define COHPSK_MAX_SAMPLES_PER_FRAME 625
#define COHPSK_RS                     75
#define COHPSK_FS                   7500              /* 注意，这是一个奇特的取值，
                                                         目的是获得整数
                                                         过采样率 */
#define COHPSK_CLIP       6.5                         /* 对 Nc*Nc=14 进行硬限幅以降低 PAPR */

#include "comp.h"
#include "modem_stats.h"

struct COHPSK;

extern const int test_bits_coh[];

/**
 * @brief 创建相干 PSK 调制解调器状态对象
 * @return 指向新创建的 COHPSK 状态结构的指针
 */
struct COHPSK *cohpsk_create(void);
/**
 * @brief 销毁相干 PSK 调制解调器并释放资源
 * @param coh COHPSK 状态指针
 */
void cohpsk_destroy(struct COHPSK *coh);
/**
 * @brief 相干 PSK 调制，将比特序列调制为 FDM 发射信号
 * @param cohpsk COHPSK 状态指针
 * @param tx_fdm 调制输出的 FDM 信号数组
 * @param tx_bits 待调制的输入比特数组
 * @param nbits 输入比特数
 */
void cohpsk_mod(struct COHPSK *cohpsk, COMP tx_fdm[], int tx_bits[], int nbits);
/**
 * @brief 对 FDM 发射信号进行限幅以降低峰均比
 * @param tx_fdm 待限幅的 FDM 信号数组
 * @param clip_thresh 限幅门限
 * @param n 样本数
 */
void cohpsk_clip(COMP tx_fdm[], float clip_thresh, int n);
/**
 * @brief 相干 PSK 解调
 * @param cohpsk COHPSK 状态指针
 * @param rx_bits 解调输出的软比特数组
 * @param sync 输出的同步状态（非零表示已同步）
 * @param rx_fdm 接收的 FDM 信号数组
 * @param nin_frame 输出下一帧需要处理的样本数
 */
void cohpsk_demod(struct COHPSK *cohpsk, float rx_bits[], int *sync, COMP rx_fdm[], int *nin_frame);
/**
 * @brief 获取解调器的统计信息
 * @param cohpsk COHPSK 状态指针
 * @param stats 输出的调制解调器统计结构
 */
void cohpsk_get_demod_stats(struct COHPSK *cohpsk, struct MODEM_STATS *stats);
/**
 * @brief 设置详细日志输出级别
 * @param coh COHPSK 状态指针
 * @param verbose 详细程度级别
 */
void cohpsk_set_verbose(struct COHPSK *coh, int verbose);
/**
 * @brief 获取用于测试的发射比特
 * @param coh COHPSK 状态指针
 * @param rx_bits 输出的测试比特数组
 */
void cohpsk_get_test_bits(struct COHPSK *coh, int rx_bits[]);
/**
 * @brief 将接收的测试比特送入误码统计
 * @param coh COHPSK 状态指针
 * @param state 测试状态机状态指针
 * @param error_pattern 输出的错误图样数组
 * @param bit_errors 输出的误码数
 * @param rx_bits 接收比特数组
 * @param channel 信道编号
 */
void cohpsk_put_test_bits(struct COHPSK *coh, int *state, short error_pattern[],
                          int *bit_errors, char rx_bits[], int channel);
/**
 * @brief 返回错误图样数组的大小
 * @return 错误图样元素个数
 */
int cohpsk_error_pattern_size(void);
/**
 * @brief 设置当前帧号
 * @param coh COHPSK 状态指针
 * @param frame 帧号
 */
void cohpsk_set_frame(struct COHPSK *coh, int frame);
/**
 * @brief 对接收 FDM 信号进行频偏校正（频移）
 * @param rx_fdm_fcorr 频偏校正后的输出信号数组
 * @param rx_fdm 输入的接收 FDM 信号数组
 * @param foff 估计的频偏（Hz）
 * @param Fs 采样率（Hz）
 * @param foff_phase_rect 频偏校正相位累加器状态
 * @param nin 要处理的样本数
 */
void fdmdv_freq_shift_coh(COMP rx_fdm_fcorr[], COMP rx_fdm[], float foff, float Fs,
                          COMP *foff_phase_rect, int nin);

/**
 * @brief 设置频偏估计模式
 * @param coh COHPSK 状态指针
 * @param used_simple_mode 非零表示使用简单频偏估计模式
 */
void cohpsk_set_freq_est_mode(struct COHPSK *coh, int used_simple_mode);

/* 用于在分集合并之前访问高位和低位比特 */

/**
 * @brief 获取分集合并前的低位接收软比特
 * @param coh COHPSK 状态指针
 * @return 低位接收软比特数组指针
 */
float *cohpsk_get_rx_bits_lower(struct COHPSK *coh);
/**
 * @brief 获取分集合并前的高位接收软比特
 * @param coh COHPSK 状态指针
 * @return 高位接收软比特数组指针
 */
float *cohpsk_get_rx_bits_upper(struct COHPSK *coh);
/**
 * @brief 设置指定载波的幅度（用于测试）
 * @param coh COHPSK 状态指针
 * @param c 载波索引
 * @param ampl 载波幅度
 */
void cohpsk_set_carrier_ampl(struct COHPSK *coh, int c, float ampl);

#endif
