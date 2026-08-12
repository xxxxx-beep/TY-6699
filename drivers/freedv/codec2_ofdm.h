/*---------------------------------------------------------------------------*\

  FILE........: codec2_ofdm.h
  AUTHORS.....: David Rowe & Steve Sampson
  DATE CREATED: June 2017

  调制解调器库的外部用户接口。

\*---------------------------------------------------------------------------*/

/*
  版权所有 (C) 2017 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  分发本程序是希望它有用，但没有任何担保；甚至没有对
  适销性或特定用途适用性的默示担保。有关更多详细信息，
  请参阅 GNU 通用公共许可证。

  您应该已随本程序收到一份 GNU 宽通用公共许可证副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#ifndef CODEC2_OFDM_H
#define CODEC2_OFDM_H

#ifdef __cplusplus
extern "C" {
#endif

/* 头文件包含 */
    
#include <complex.h>
#include <stdbool.h>
#include <stdint.h>
  
#include "comp.h"
#include "modem_stats.h"

/* 宏定义 */

#define OFDM_AMP_SCALE (2E5*1.1491/1.06)   /* 用于缩放到 16 位 short */
#define OFDM_CLIP (32767*0.35)             /* 实验确定的常数，用于将 PAPR 降低到约 8dB */

#define UN_SYNC      0  /* 与 ofdm_set_sync() 配合使用 */
#define AUTO_SYNC    1
#define MANUAL_SYNC  2
    
struct OFDM_CONFIG;
struct OFDM;

/* 调制解调器状态的创建与销毁 */

/**
 * @brief 创建 OFDM 调制解调器状态对象
 * @param config OFDM 配置参数指针
 * @return 指向新创建的 OFDM 状态结构的指针
 */
struct OFDM *ofdm_create(const struct OFDM_CONFIG * config);
/**
 * @brief 销毁 OFDM 调制解调器并释放资源
 * @param OFDM 状态指针
 */
void ofdm_destroy(struct OFDM *);

/* 信号处理 */

/**
 * @brief OFDM 调制，将一帧比特调制为时域发射信号
 * @param OFDM 状态指针
 * @param 调制输出的复数样本数组
 * @param 待调制的输入比特数组
 */
void ofdm_mod(struct OFDM *, COMP *, const int *);
/**
 * @brief OFDM 解调
 * @param OFDM 状态指针
 * @param 解调输出的比特数组
 * @param 接收的复数样本数组
 */
void ofdm_demod(struct OFDM *, int *, COMP *);
/**
 * @brief OFDM 解调（short 样本输入版本）
 * @param OFDM 状态指针
 * @param 解调输出的比特数组
 * @param 接收的 short 样本数组
 * @param 输入幅度缩放因子
 */
void ofdm_demod_shorts(struct OFDM *, int *, short *, float);
/**
 * @brief OFDM 同步搜索（复数样本输入）
 * @param OFDM 状态指针
 * @param 接收的复数样本数组
 * @return 找到同步返回非零值，否则返回 0
 */
int  ofdm_sync_search(struct OFDM *, COMP *);
/**
 * @brief OFDM 同步搜索（short 样本输入版本）
 * @param OFDM 状态指针
 * @param 接收的 short 样本数组
 * @param 输入幅度缩放因子
 * @return 找到同步返回非零值，否则返回 0
 */
int  ofdm_sync_search_shorts(struct OFDM *, short *, float);
/**
 * @brief OFDM 同步状态机处理
 * @param OFDM 状态指针
 * @param 解调输出的比特数组
 */
void ofdm_sync_state_machine(struct OFDM *, uint8_t *);

/* 属性获取函数 */
    
/**
 * @brief 获取默认 OFDM 配置参数
 * @return OFDM 配置参数指针
 */
struct OFDM_CONFIG *ofdm_get_config_param(void);
/**
 * @brief 获取下次解调调用需要的样本数
 * @param OFDM 状态指针
 * @return 需要的样本数
 */
int ofdm_get_nin(struct OFDM *);
/**
 * @brief 获取每帧的标称样本数
 * @return 每帧样本数
 */
int ofdm_get_samples_per_frame(void);
/**
 * @brief 获取每帧的最大样本数
 * @return 每帧最大样本数
 */
int ofdm_get_max_samples_per_frame(void);
/**
 * @brief 获取每帧的比特数
 * @return 每帧比特数
 */
int ofdm_get_bits_per_frame(void);
/**
 * @brief 获取解调器的统计信息
 * @param ofdm OFDM 状态指针
 * @param stats 输出的调制解调器统计结构
 */
void ofdm_get_demod_stats(struct OFDM *ofdm, struct MODEM_STATS *stats);

/* 选项设置函数 */

/**
 * @brief 设置详细日志输出级别
 * @param OFDM 状态指针
 * @param 详细程度级别
 */
void ofdm_set_verbose(struct OFDM *, int);
/**
 * @brief 启用/禁用定时估计
 * @param OFDM 状态指针
 * @param true 启用定时估计
 */
void ofdm_set_timing_enable(struct OFDM *, bool);
/**
 * @brief 启用/禁用频偏估计
 * @param OFDM 状态指针
 * @param true 启用频偏估计
 */
void ofdm_set_foff_est_enable(struct OFDM *, bool);
/**
 * @brief 启用/禁用相位估计
 * @param OFDM 状态指针
 * @param true 启用相位估计
 */
void ofdm_set_phase_est_enable(struct OFDM *, bool);
/**
 * @brief 手动设置频偏估计值
 * @param OFDM 状态指针
 * @param 频偏估计值（Hz）
 */
void ofdm_set_off_est_hz(struct OFDM *, float);
/**
 * @brief 设置同步模式
 * @param OFDM 状态指针
 * @param 同步模式（UN_SYNC/AUTO_SYNC/MANUAL_SYNC）
 */
void ofdm_set_sync(struct OFDM *, int);
/**
 * @brief 启用/禁用发射带通滤波器
 * @param OFDM 状态指针
 * @param true 启用发射带通滤波器
 */
void ofdm_set_tx_bpf(struct OFDM *, bool);

/**
 * @brief 打印 OFDM 调制解调器配置信息
 * @param OFDM 状态指针
 */
void ofdm_print_info(struct OFDM *);

#ifdef __cplusplus
}
#endif

#endif
