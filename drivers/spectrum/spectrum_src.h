/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file spectrum_src.h
 * @brief 频谱的数据源:音频中断里收集 IQ,主循环里做 FFT,输出 256 个频点的电平。
 *
 * 属于核心层:只出数据,不碰 LVGL,也不画任何像素。界面层拿
 * SpectrumSrc_Bins() 去画。本头不得包含 drivers/ui/ 下任何文件。
 *
 * 为什么不用旧频谱引擎(ui_spectrum.c):它把 FFT、对数换算、瀑布缓冲、
 * 逐点写屏全缠在一起,而且直接往面板写。这里只保留"取数"这一半。
 */

#ifndef SPECTRUM_SRC_H
#define SPECTRUM_SRC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SP_FFT_LEN   256        /**< FFT 点数(= IQ 采样缓冲的复数个数) */
#define SP_BINS      SP_FFT_LEN /**< 输出频点数,和 FFT 输出一一对应 */

/**
 * @brief 从音频中断里调:把一块 IQ 样本写进环形缓冲。
 *
 * 中断里只做搬运,不做 FFT —— FFT 在主循环的 SpectrumSrc_Tick() 里跑。
 *
 * @param rate_hz 这批样本的采样率:窄滤波器是抽取后的 12 kHz,宽滤波器是 48 kHz。
 */
void SpectrumSrc_CaptureIq(const float* i_buf, const float* q_buf, uint32_t n, uint32_t rate_hz);

/**
 * @brief 主循环里调(建议 8~10 Hz):够了 256 个复数就做一次 FFT。
 *
 * 结果写进 SpectrumSrc_Bins(),并把 SpectrumSrc_Seq() 加一。
 */
void SpectrumSrc_Tick(void);

/*
 * 电平刻度:以底噪为 0 dB,x = 某频点高出底噪的 dB 数。
 * 不设硬门槛,而是用"反比例软膝"曲线把底噪压平、把信号拉开:
 *
 *     f(x) = x - K + K² / (x + K)        (x > 0;x ≤ 0 记 0)
 *
 *   - 靠近 0 时 f ≈ x²/(2K) 贴着基线(斜率为 0),噪声起伏被压成一条平线;
 *   - x 远大于 K 时 f ≈ x - K,斜率趋于 1,信号之间的差距按 dB 原样拉开;
 *   - 中间平滑过渡(K²/(x+K) 这一项是反比例),没有台阶、没有"过线才出现"。
 *
 * 然后把 f(SP_TOP_DB) 映射到 255。K 越大,底噪压得越平,信号起跳越晚。
 */
#define SP_KNEE_DB          8       /* 膝点 K(dB):底噪起伏在这个量级内被压平 */
#define SP_TOP_DB           44      /* 高出底噪多少 dB 顶到满高 */

/** @brief 高出底噪 x_db 分贝 → 电平 0..255(浮点,未取整)。频谱与网格共用这一条。 */
static inline float SpectrumSrc_DbToLevel(float x_db)
{
    const float k   = (float)SP_KNEE_DB;
    const float top = (float)SP_TOP_DB - k + (k * k) / ((float)SP_TOP_DB + k);

    if (x_db <= 0.0f)
    {
        return 0.0f;
    }

    const float v = (x_db - k + (k * k) / (x_db + k)) * (255.0f / top);

    return (v > 255.0f) ? 255.0f : v;
}

/** @brief 最近一帧的 256 个频点电平(0..255),刻度见上。 */
const uint8_t* SpectrumSrc_Bins(void);

/** @brief 帧序号,界面用它判断要不要重画。 */
uint32_t SpectrumSrc_Seq(void);

/*
 * 瀑布历史:每出一帧频谱就推一行,存 256 个频点的电平(不存像素)。
 */
#define SP_WF_ROWS          44      /* 历史行数(≥ 界面里瀑布最高的行数) */
#define SP_WF_BELOW_DB      6
#define SP_WF_RANGE_DB      48

/**
 * @brief 第 age 行瀑布(0 = 最新)。还没攒到那么多行时返回 NULL。
 */
const uint8_t* SpectrumSrc_WfRow(uint32_t age);

/**
 * @brief 告诉数据源当前滤波器通带(相对拨盘频率,Hz;LSB 为负,AM/SAM 对称)。
 *
 * 载波估计(SNAP)只在通带里找峰。由界面模型层每帧更新。
 */
void SpectrumSrc_SetPassband(int32_t lo_hz, int32_t hi_hz);

/** @brief 这一帧 FFT 用的采样率(Hz)。 */
uint32_t SpectrumSrc_RateHz(void);

/**
 * @brief 某段频带内的最大电平(0..255,刻度同 SpectrumSrc_Bins)。
 *
 * @param lo_hz,hi_hz 频带,相对 DC(= 拨盘频率)的 Hz。超出 ±奈奎斯特的部分被裁掉,
 *                    裁完没剩就返回 0。
 * @param notch_hz    不为 0 时,跳过它附近 ±3 个频点(本振泄漏落在 -平移频率处,
 *                    宽带取样时会混进邻道)。
 */
uint8_t SpectrumSrc_BandLevel(int32_t lo_hz, int32_t hi_hz, int32_t notch_hz);

#ifdef __cplusplus
}
#endif

#endif /* SPECTRUM_SRC_H */
