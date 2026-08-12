/*---------------------------------------------------------------------------*\

  FILE........: codec2_fdmdv.h
  AUTHOR......: David Rowe
  DATE CREATED: April 14 2012

  标称 1400 bit/s 的频分复用数字语音（FDMDV）调制解调器。
  用于在 HF SSB 信道上传输数字音频。更多信息请参阅
  README_fdmdv.txt，使用示例请参阅 fdmdv_mod.c 和
  fdmdv_demod.c。

  使用 codec2_fdmdv.h 这个名字是为了在 "make install" 之后
  保持唯一性。

  参考文献：

    [1] http://n1su.com/fdmdv/FDMDV_Docs_Rel_1_4b.pdf

\*---------------------------------------------------------------------------*/

/*
  版权所有 (C) 2012 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  分发本程序是希望它有用，但没有任何担保；甚至没有对
  适销性或特定用途适用性的默示担保。有关更多详细信息，
  请参阅 GNU 通用公共许可证。

  您应该已随本程序收到一份 GNU 宽通用公共许可证副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#ifndef __FDMDV__
#define __FDMDV__

#ifdef __cplusplus
extern "C" {
#endif

/* 为 WIN32 交叉编译设置 DLL 函数导入/导出的调用约定 */

#ifdef __CODEC2_WIN32__
#ifdef __CODEC2_BUILDING_DLL__
#define CODEC2_WIN32SUPPORT __declspec(dllexport) __stdcall
#else
#define CODEC2_WIN32SUPPORT __declspec(dllimport) __stdcall
#endif
#else
#define CODEC2_WIN32SUPPORT
#endif

#include "comp.h"
#include "modem_stats.h"

#define FDMDV_NC                      14  /* 数据载波的默认数量                                             */
#define FDMDV_NC_MAX                  20  /* 数据载波的最大数量                                             */
#define FDMDV_BITS_PER_FRAME          28  /* 20ms 帧，对应标称 1400 bit/s                                   */
#define FDMDV_NOM_SAMPLES_PER_FRAME  160  /* 调制器每帧输出样本数以及标称的每帧解调样本数                   */
                                          /* （采样率为 8000 Hz 时）                                        */
#define FDMDV_MAX_SAMPLES_PER_FRAME  200  /* 每帧解调样本数上限，按此分配存储空间                           */
#define FDMDV_SCALE                 1000  /* 转换为 16 位 short 时建议的缩放系数                            */
#define FDMDV_FCENTRE               1500  /* 中心频率，Nc/2 个载波位于其下方，Nc/2 个载波位于其上方（Hz）   */

/* 8 kHz 至 48 kHz 采样率转换 */

#define FDMDV_OS                 2                            /* 过采样率                              */
#define FDMDV_OS_TAPS_16K       48                            /* 16 kHz 下过采样滤波器的抽头数       */
#define FDMDV_OS_TAPS_8K        (FDMDV_OS_TAPS_16K/FDMDV_OS)  /* 8 kHz 下过采样滤波器的抽头数        */

/* FDMDV 状态与统计信息结构体 */

struct FDMDV;

/**
 * @brief 创建 FDMDV 调制解调器状态对象
 * @param Nc 数据载波数量
 * @return 指向新创建的 FDMDV 状态结构的指针
 */
struct FDMDV * fdmdv_create(int Nc);
/**
 * @brief 销毁 FDMDV 调制解调器并释放资源
 * @param fdmdv_state FDMDV 状态指针
 */
void           fdmdv_destroy(struct FDMDV *fdmdv_state);
/**
 * @brief 使用旧版 QPSK 符号映射（向后兼容）
 * @param fdmdv_state FDMDV 状态指针
 */
void           fdmdv_use_old_qpsk_mapping(struct FDMDV *fdmdv_state);
/**
 * @brief 返回每帧的比特数
 * @param fdmdv_state FDMDV 状态指针
 * @return 每帧比特数
 */
int            fdmdv_bits_per_frame(struct FDMDV *fdmdv_state);
/**
 * @brief 获取载波间隔
 * @param fdmdv_state FDMDV 状态指针
 * @return 载波间隔（Hz）
 */
float          fdmdv_get_fsep(struct FDMDV *fdmdv_state);
/**
 * @brief 设置载波间隔
 * @param fdmdv_state FDMDV 状态指针
 * @param fsep 载波间隔（Hz）
 */
void           fdmdv_set_fsep(struct FDMDV *fdmdv_state, float fsep);

/**
 * @brief FDMDV 调制，将一帧比特调制为 FDM 发射信号
 * @param fdmdv_state FDMDV 状态指针
 * @param tx_fdm 调制输出的 FDM 信号数组
 * @param tx_bits 待调制的输入比特数组
 * @param sync_bit 输出的同步比特
 */
void           fdmdv_mod(struct FDMDV *fdmdv_state, COMP tx_fdm[], int tx_bits[], int *sync_bit);
/**
 * @brief FDMDV 解调
 * @param fdmdv_state FDMDV 状态指针
 * @param rx_bits 解调输出的比特数组
 * @param reliable_sync_bit 输出的可靠同步比特指示
 * @param rx_fdm 接收的 FDM 信号数组
 * @param nin 输入/输出的本次处理样本数（下次调用需要的样本数）
 */
void           fdmdv_demod(struct FDMDV *fdmdv_state, int rx_bits[], int *reliable_sync_bit, COMP rx_fdm[], int *nin);

/**
 * @brief 获取用于测试的发射比特
 * @param fdmdv_state FDMDV 状态指针
 * @param tx_bits 输出的测试比特数组
 */
void           fdmdv_get_test_bits(struct FDMDV *fdmdv_state, int tx_bits[]);
/**
 * @brief 返回错误图样数组的大小
 * @param fdmdv_state FDMDV 状态指针
 * @return 错误图样元素个数
 */
int            fdmdv_error_pattern_size(struct FDMDV *fdmdv_state);
/**
 * @brief 将接收的测试比特送入误码统计
 * @param f FDMDV 状态指针
 * @param sync 输出的同步状态
 * @param error_pattern 输出的错误图样数组
 * @param bit_errors 输出的误码数
 * @param ntest_bits 输出/输入的测试比特计数
 * @param rx_bits 接收比特数组
 */
void           fdmdv_put_test_bits(struct FDMDV *f, int *sync, short error_pattern[], int *bit_errors, int *ntest_bits, int rx_bits[]);

/**
 * @brief 获取解调器的统计信息
 * @param fdmdv_state FDMDV 状态指针
 * @param stats 输出的调制解调器统计结构
 */
void           fdmdv_get_demod_stats(struct FDMDV *fdmdv_state, struct MODEM_STATS *stats);

/**
 * @brief 将 8 kHz 采样率信号上采样为 16 kHz（float 版本）
 * @param out16k 输出的 16 kHz 样本数组
 * @param in8k 输入的 8 kHz 样本数组
 * @param n 输入样本数
 */
void           fdmdv_8_to_16(float out16k[], float in8k[], int n);
/**
 * @brief 将 8 kHz 采样率信号上采样为 16 kHz（short 版本）
 * @param out16k 输出的 16 kHz 样本数组
 * @param in8k 输入的 8 kHz 样本数组
 * @param n 输入样本数
 */
void           fdmdv_8_to_16_short(short out16k[], short in8k[], int n);
/**
 * @brief 将 16 kHz 采样率信号下采样为 8 kHz（float 版本）
 * @param out8k 输出的 8 kHz 样本数组
 * @param in16k 输入的 16 kHz 样本数组
 * @param n 输入样本数
 */
void           fdmdv_16_to_8(float out8k[], float in16k[], int n);
/**
 * @brief 将 16 kHz 采样率信号下采样为 8 kHz（short 版本）
 * @param out8k 输出的 8 kHz 样本数组
 * @param in16k 输入的 16 kHz 样本数组
 * @param n 输入样本数
 */
void           fdmdv_16_to_8_short(short out8k[], short in16k[], int n);

/**
 * @brief 对接收 FDM 信号进行频偏校正（频移）
 * @param rx_fdm_fcorr 频偏校正后的输出信号数组
 * @param rx_fdm 输入的接收 FDM 信号数组
 * @param foff 频偏（Hz）
 * @param foff_phase_rect 频偏校正相位累加器状态
 * @param nin 要处理的样本数
 */
void           fdmdv_freq_shift(COMP rx_fdm_fcorr[], COMP rx_fdm[], float foff, COMP *foff_phase_rect, int nin);

/* 调试/开发用函数 */

/**
 * @brief 打印各振荡器（载波）的幅度信息（调试用）
 * @param f FDMDV 状态指针
 */
void fdmdv_dump_osc_mags(struct FDMDV *f);
/**
 * @brief 仿真信道，向样本中添加指定信噪比的噪声
 * @param sig_pwr_av 信号功率平均值状态
 * @param samples 输入/输出样本数组
 * @param nin 样本数
 * @param target_snr 目标信噪比（dB）
 */
void fdmdv_simulate_channel(float *sig_pwr_av, COMP samples[], int nin, float target_snr);

#ifdef __cplusplus
}
#endif

#endif
