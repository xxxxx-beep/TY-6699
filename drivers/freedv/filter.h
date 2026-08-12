/*
  Copyright (C) 2018 James C. Ahlstrom

  版权所有。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  本程序的分发是希望它对您有用，但没有任何担保；
  甚至没有对适销性或特定用途适用性的默示担保。
  有关更多详细信息，请参阅 GNU 通用公共许可证。

  您应当已随本程序收到一份 GNU 宽通用公共许可证的副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#ifndef __FILTER__
#define __FILTER__

#include <complex.h>

struct quisk_cfFilter {        // 保存 FIR 滤波器静态数据的结构体
    float * dCoefs;    // 实数滤波器系数
    complex float * cpxCoefs;   // 复数滤波器系数
    int nBuf;          // cBuf 的维数
    int nTaps;         // dSamples、cSamples、dCoefs 的维数
    int decim_index;   // 抽取时下一个样本的索引
    complex float * cSamples;   // 历史样本的存储区
    complex float * ptcSamp;    // cSamples 中下一个可用位置
    complex float * cBuf;       // 用于插值的辅助缓冲区
} ;

/**
 * @brief 对复数样本先按 interp 插值、再按 decim 抽取，实现采样率转换
 * @param cSamples 输入/输出复数样本数组（结果原地写回）
 * @param count 输入样本个数
 * @param filter FIR 滤波器结构体（实数系数）
 * @param interp 插值倍数
 * @param decim 抽取倍数
 * @return 转换后的新样本个数
 */
extern int quisk_cfInterpDecim(complex float *, int, struct quisk_cfFilter *, int, int);
/**
 * @brief 初始化一个具有复数样本、实数或复数系数的 FIR 滤波器
 * @param filter 待初始化的 FIR 滤波器结构体
 * @param coefs 实数滤波器系数数组
 * @param taps 滤波器抽头数
 */
extern void quisk_filt_cfInit(struct quisk_cfFilter *, float *, int);
/**
 * @brief 销毁 FIR 滤波器并释放其占用的全部资源
 * @param filter 待销毁的 FIR 滤波器结构体
 */
extern void quisk_filt_destroy(struct quisk_cfFilter *);
/**
 * @brief 将实数系数低通滤波器调谐为复数系数的解析 I/Q 带通滤波器
 * @param filter 待调谐的 FIR 滤波器结构体
 * @param freq 中心频率与采样率之比（归一化中心频率）
 */
extern void quisk_cfTune(struct quisk_cfFilter *, float);
/**
 * @brief 使用复数系数对复数样本进行滤波
 * @param inSamples 输入复数样本数组
 * @param outSamples 输出复数样本数组（可与输入为同一数组）
 * @param count 样本个数
 * @param filter 已调谐的 FIR 滤波器结构体（复数系数）
 */
extern void quisk_ccfFilter(complex float *, complex float *, int, struct quisk_cfFilter *);

/** 120 抽头、480 点（4 倍插值）的通用 FIR 滤波器系数表 */
extern float quiskFilt120t480[480];
/** 中心频率 750 Hz、带宽约 550 Hz 的 FIR 滤波器系数表 */
extern float filtP550S750[160];

#endif
