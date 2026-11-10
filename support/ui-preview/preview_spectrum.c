/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file preview_spectrum.c
 * @brief 宿主机预览用的频谱数据源替身。
 *
 * 固件里这份数据来自 ui_spectrum_src.c(音频中断收 IQ + 256 点 FFT),
 * 那需要 CMSIS DSP 和板级头文件,宿主机编不了。这里按固件同一套电平刻度
 * (底噪 + 余量以下 = 0,往上每 10 dB = SP_LEVEL_PER_10DB)造一帧"像样的" 20 m 频谱:
 *   - 底噪整块贴基线(0);
 *   - USB 通带里一路 SSB 话音(宽、起伏);
 *   - 负频率一侧几路 FT8 那种 50 Hz 窄峰;
 *   - +700 Hz 一个 CW 载波(CW 场景的调谐线正好落在它上面)。
 */

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include "ui_spectrum_src.h"

#define RATE_HZ 12000   /* 窄滤波器下采集点就是抽取后的 12 kHz */

static uint8_t  bins[SP_BINS];
static uint32_t seq;
static uint32_t rng = 12345u;

static uint32_t prng(void)
{
    rng = rng * 1103515245u + 12345u;
    return (rng >> 16) & 0x7FFFu;
}

/** 相对 DC 的 Hz → FFT 输出下标(未搬移顺序)。 */
static int hz_bin(int hz)
{
    const int k = (int)lround((double)hz * SP_BINS / RATE_HZ);
    return (k + SP_BINS) % SP_BINS;
}

static void put_db(int hz, double db)
{
    const int k = hz_bin(hz);
    /* db 是"高出底噪多少",先扣掉显示门槛(与固件同一套刻度) */
    double rel = db - SP_NOISE_GUARD_DB;
    double v = (rel > 0.0) ? rel * SP_LEVEL_PER_10DB / 10.0 : 0.0;
    if (v > 255.0)
    {
        v = 255.0;
    }
    if (v > bins[k])
    {
        bins[k] = (uint8_t)v;
    }
}

static void fill_once(void)
{
    if (seq != 0)
    {
        return;
    }

    /* 底噪:整块压在门槛以下,屏幕上贴基线不显示 */
    for (int i = 0; i < SP_BINS; i++)
    {
        bins[i] = 0;
    }

    /* SSB 话音:300..2600 Hz,低频强、高频弱,带点起伏 */
    for (int hz = 300; hz <= 2600; hz += 47)
    {
        const double env = 26.0 - (hz - 300) * 0.008;
        put_db(hz, env + ((double)(prng() % 600) / 100.0) - 3.0);
    }

    /* FT8:几路窄峰,三点宽 */
    static const int ft8[][2] = { { -2600, 24 }, { -2150, 18 }, { -1720, 31 }, { -1250, 12 }, { -800, 21 } };
    for (unsigned k = 0; k < sizeof(ft8) / sizeof(ft8[0]); k++)
    {
        put_db(ft8[k][0], ft8[k][1]);
        put_db(ft8[k][0] - 47, ft8[k][1] - 9);
        put_db(ft8[k][0] + 47, ft8[k][1] - 9);
    }

    /* CW 载波 */
    put_db(700, 38);
    put_db(653, 22);
    put_db(747, 22);

    seq = 1;
}

const uint8_t* UiSpectrumSrc_Bins(void)
{
    fill_once();
    return bins;
}

uint32_t UiSpectrumSrc_Seq(void)
{
    fill_once();
    return seq;
}

/* ------------------------------------------------------------ 瀑布历史 */

static uint8_t wf[SP_WF_ROWS][SP_BINS];
static bool    wf_ok;

/** db 是"高出底噪多少",按固件瀑布刻度换算后取大 */
static void wf_put(uint8_t* row, int hz, double db)
{
    const int k = hz_bin(hz);
    double v = (db + SP_WF_BELOW_DB) * 255.0 / SP_WF_RANGE_DB;
    if (v < 0.0)
    {
        v = 0.0;
    }
    if (v > 255.0)
    {
        v = 255.0;
    }
    if (v > row[k])
    {
        row[k] = (uint8_t)v;
    }
}

/*
 * 造 44 行"像样的"历史(age 0 = 最新):
 *   底噪带随机纹理;FT8 按 15 s 时隙(这里约 12 行)成块出现、停下;
 *   SSB 话音按音节断续;CW 载波按点划键控。
 */
static void wf_fill_once(void)
{
    if (wf_ok)
    {
        return;
    }
    wf_ok = true;

    static const int ft8[][2] = { { -2600, 24 }, { -2150, 18 }, { -1720, 31 }, { -1250, 12 }, { -800, 21 } };
    static const char key[] = "1110111010001010100011101110111000";   /* 点划,1 = 按下 */

    for (int age = 0; age < SP_WF_ROWS; age++)
    {
        uint8_t* row = wf[age];
        for (int k = 0; k < SP_BINS; k++)
        {
            /* 底噪:±4 dB 抖动 */
            const double n = ((double)(prng() % 800) / 100.0) - 4.0;
            double v = (n + SP_WF_BELOW_DB) * 255.0 / SP_WF_RANGE_DB;
            row[k] = (uint8_t)((v < 0.0) ? 0.0 : v);
        }

        const int slot = age / 12;
        for (unsigned s = 0; s < sizeof(ft8) / sizeof(ft8[0]); s++)
        {
            if (((unsigned)slot + s) % 2u == 0u && age % 12 != 11)
            {
                wf_put(row, ft8[s][0], ft8[s][1]);
                wf_put(row, ft8[s][0] + 47, ft8[s][1] - 8);
            }
        }

        if ((prng() % 10) < 6)
        {
            for (int hz = 300; hz <= 2600; hz += 47)
            {
                const double env = 24.0 - (hz - 300) * 0.008;
                wf_put(row, hz, env + ((double)(prng() % 800) / 100.0) - 6.0);
            }
        }

        if (key[age % (int)(sizeof(key) - 1)] == '1')
        {
            wf_put(row, 700, 36);
            wf_put(row, 653, 18);
            wf_put(row, 747, 18);
        }
    }
}

const uint8_t* UiSpectrumSrc_WfRow(uint32_t age)
{
    wf_fill_once();
    return (age < SP_WF_ROWS) ? wf[age] : NULL;
}

uint32_t UiSpectrumSrc_RateHz(void)
{
    return RATE_HZ;
}

void UiSpectrumSrc_CaptureIq(const float* i_buf, const float* q_buf, uint32_t n, uint32_t rate_hz)
{
    (void)i_buf;
    (void)q_buf;
    (void)n;
    (void)rate_hz;
}

void UiSpectrumSrc_Tick(void)
{
    fill_once();
}
