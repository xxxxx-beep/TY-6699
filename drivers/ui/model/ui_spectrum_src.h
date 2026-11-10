/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file ui_spectrum_src.h
 * @brief 频谱的数据源:音频中断里收集 IQ,主循环里做 FFT,输出 256 个频点的电平。
 *
 * 属于模型层:只出数据,不碰 LVGL,也不画任何像素。视图层拿
 * UiSpectrumSrc_Bins() 去画。
 *
 * 为什么不用旧频谱引擎(ui_spectrum.c):它把 FFT、对数换算、瀑布缓冲、
 * 逐点写屏全缠在一起,而且直接往面板写。这里只保留"取数"这一半,
 * 26 行 FFT + 一行归一化,不拉那 2100 行。
 */

#ifndef __UI_SPECTRUM_SRC_H
#define __UI_SPECTRUM_SRC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SP_FFT_LEN   256        /**< FFT 点数(= IQ 采样缓冲的复数个数) */
#define SP_BINS      SP_FFT_LEN /**< 输出频点数,和 FFT 输出一一对应 */

/**
 * @brief 从音频中断里调:把一块 IQ 样本写进环形缓冲。
 *
 * 中断里只做搬运,不做 FFT —— FFT 在主循环的 UiSpectrumSrc_Tick() 里跑。
 *
 * @param rate_hz 这批样本的采样率:窄滤波器是抽取后的 12 kHz,宽滤波器是 48 kHz。
 *                视图按它换算 Hz → 像素,传错了通带和刻度会差几倍。
 */
void UiSpectrumSrc_CaptureIq(const float* i_buf, const float* q_buf, uint32_t n, uint32_t rate_hz);

/**
 * @brief 主循环里调(建议 8~10 Hz):够了 256 个复数就做一次 FFT。
 *
 * 结果写进 UiSpectrumSrc_Bins(),并把 UiSpectrumSrc_Seq() 加一。
 */
void UiSpectrumSrc_Tick(void);

/*
 * 电平刻度:底噪整块压在基线以下,屏幕只显示"站起来的"信号。
 *
 *   底噪(各频点 dB 的算术平均,慢速平滑)         → 参考 0 dB
 *   参考 + SP_NOISE_GUARD_DB(噪声上沿)            → 0(不画)
 *   再往上 SP_RANGE_DB                            → 255
 *
 * 为什么留 SP_NOISE_GUARD_DB:单个频点的噪声会抖 ±5 dB,平均值到噪声上沿
 * 还有十来 dB。不抬高门槛的话,这层毛边会占掉屏幕下部,把真正的信号压得看不清。
 *
 * 视图据此画 dB 网格:每 10 dB 是 SP_LEVEL_PER_10DB 个电平单位。
 */
#define SP_NOISE_GUARD_DB   8       /* 底噪上沿到显示门槛的余量(dB) */
#define SP_RANGE_DB         36      /* 门槛往上到满高 */
#define SP_LEVEL_PER_10DB   ((255 * 10) / SP_RANGE_DB)

/** @brief 最近一帧的 256 个频点电平(0..255),刻度见上。 */
const uint8_t* UiSpectrumSrc_Bins(void);

/** @brief 帧序号,视图层用它判断要不要重画。 */
uint32_t UiSpectrumSrc_Seq(void);

/*
 * 瀑布历史:每出一帧频谱就推一行,存 256 个频点的电平(不存像素),
 * 视图按当前显示宽度现场映射到列 —— 改宽度后历史行也跟着对齐。
 *
 * 瀑布的刻度和频谱不同:频谱把底噪整块压到 0,瀑布要能看见底噪的纹理
 * 和刚冒头的弱信号,所以零点放在底噪下面 SP_WF_BELOW_DB,往上
 * SP_WF_RANGE_DB 到 255。底噪大约落在 255 × BELOW / RANGE 附近。
 */
#define SP_WF_ROWS          44      /* 历史行数(≥ 视图里瀑布最高的行数) */
#define SP_WF_BELOW_DB      6
#define SP_WF_RANGE_DB      48

/**
 * @brief 第 age 行瀑布(0 = 最新)。还没攒到那么多行时返回 NULL。
 * 和 UiSpectrumSrc_Seq() 同步更新:序号变了,所有行整体往后挪一格。
 */
const uint8_t* UiSpectrumSrc_WfRow(uint32_t age);

/**
 * @brief 告诉数据源当前滤波器通带(相对拨盘频率,Hz;LSB 为负,AM/SAM 对称)。
 *
 * 载波估计(SNAP)只在通带里找峰。由模型层每帧更新,和 sp_pass_lo_hz/hi_hz 同值。
 * 估计结果写进 sc.delta_hz / sc.update_ms,F2 SNAP 键置的 sc.snap 也在这里消费。
 */
void UiSpectrumSrc_SetPassband(int32_t lo_hz, int32_t hi_hz);

/** @brief 这一帧 FFT 用的采样率(Hz),视图据此把 Hz 换成像素。窄滤波器 12 kHz,宽滤波器 48 kHz。 */
uint32_t UiSpectrumSrc_RateHz(void);

#ifdef __cplusplus
}
#endif

#endif /* __UI_SPECTRUM_SRC_H */
