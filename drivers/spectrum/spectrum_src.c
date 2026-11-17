/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file spectrum_src.c
 * @brief 频谱数据源:IQ 环形缓冲 + 256 点 FFT。见 spectrum_src.h。
 *
 * 链路:
 *   音频中断 AudioDriver_SpectrumCopyIqBuffers()
 *     → SpectrumSrc_CaptureIq()      只做搬运,写环形缓冲
 *     → 主循环 SpectrumSrc_Tick()    凑够 256 个复数就 FFT
 *     → SpectrumSrc_Bins()           256 个 0..255 的电平
 *
 * 为什么不等旧频谱引擎:它把 FFT、对数换算和逐点写屏缠在一起,还直接往面板
 * 写像素。这里只取"算",画的部分交给视图层。
 *
 * 刻度:以**底噪的平均值**为基准,不以峰值为基准。
 *   旧做法是"峰值往下 28 dB",结果没有强信号时噪声里最高的那点成了顶,
 *   整片底噪被撑满屏幕,看上去是一堵墙。现在把 256 个频点的 dB 取算术平均
 *   当底噪,高出底噪的 dB 数再过一条反比例软膝曲线
 *   (SpectrumSrc_DbToLevel):底噪附近被压平贴基线,信号处按 dB 拉开,
 *   没有硬门槛。
 *
 * 平均:单次 256 点 FFT 每个频点会抖 ±5 dB,所以每个频点的 dB 值做指数平均
 *   (SP_AVG_ALPHA)。底噪本身再慢一档平滑,免得网格跟着跳。
 *
 * 缓冲放在 CCM(CPU 专用):FFT 只读不 DMA,主 SRAM 那一侧一个字节都不占。
 */

#include "spectrum_src.h"


#include <string.h>

#include "arm_math.h"
#include "arm_const_structs.h"
#include "uhsdr_board.h"
#include "audio_driver.h"       /* ads、sc */
#include "cw_decoder.h"         /* cw_decoder_config.snap_enable */
#include "radio_state.h"
#include "psk.h"                /* PSK_OFFSET、PSK_SNAP_RANGE */

/** 环形缓冲:256 个复数,交错存 I/Q。 */
static float32_t sp_ring[2 * SP_FFT_LEN] __MCHF_SPECIALMEM;
static volatile uint32_t sp_wr;         /**< 写指针(浮点下标,偶数) */
static volatile uint32_t sp_ready;      /**< 已写入的复数个数,上限 SP_FFT_LEN */

/** FFT 工作区(原地运算)。 */
static float32_t sp_fft[2 * SP_FFT_LEN] __MCHF_SPECIALMEM;
static float32_t sp_mag[SP_FFT_LEN] __MCHF_SPECIALMEM;
static float32_t sp_db[SP_FFT_LEN] __MCHF_SPECIALMEM;      /**< 本帧原始 dB(抓图脚本也读它) */
static float32_t sp_avg_db[SP_FFT_LEN] __MCHF_SPECIALMEM;  /**< 平均后的 dB */

static uint8_t  sp_bins[SP_BINS];
static uint32_t sp_seq;

/** 瀑布历史(环形,sp_wf_head 是最新一行);CPU 专用,放 CCM。44 × 256 = 11 KB */
static uint8_t  sp_wf[SP_WF_ROWS][SP_BINS] __MCHF_SPECIALMEM;
static uint32_t sp_wf_head;
static uint32_t sp_wf_count;
static uint32_t sp_rate_hz = 12000u;    /**< 本帧的采样率;抓图脚本按符号名读它 */
static volatile uint32_t sp_cap_rate;   /**< 中断那一侧正在写的采样率 */
static float32_t sp_floor_db;
static bool      sp_primed;             /**< 平均器已经有第一帧 */

/** 每个频点的指数平均系数:越小越稳,越大越跟手。8 帧/秒下 0.4 约 0.3 s 收敛。 */
#define SP_AVG_ALPHA      0.4f
/** 底噪的平滑系数:比频点慢,免得网格和底噪一起抖。 */
#define SP_FLOOR_ALPHA    0.2f
/*
 * 底噪参考点 = 本帧 256 个频点(已各自指数平均过)的算术平均,再做一次慢速
 * 指数平滑。不取分位数、不取峰值:平均值把所有频点都算进去,强信号只占
 * 少数几格,抬不动整体,开销也只有一次累加。
 */

void SpectrumSrc_CaptureIq(const float* i_buf, const float* q_buf, uint32_t n, uint32_t rate_hz)
{
    if (i_buf == NULL || q_buf == NULL)
    {
        return;
    }

    /* 采样率变了(换了宽/窄滤波器):环里是两种速率混着的,作废重攒 */
    if (rate_hz != sp_cap_rate)
    {
        sp_cap_rate = rate_hz;
        sp_ready = 0;
    }

    uint32_t wr = sp_wr;

    for (uint32_t k = 0; k < n; k++)
    {
        /*
         * I 放实部、Q 放虚部:这样 FFT 的正频率就是拨盘频率以上(USB 一侧)。
         * 旧引擎是 Q 实 I 虚,得到的是镜像频谱,所以它在显示时又整条翻了一次
         * (ui_spectrum.c 的 UiSpectrum_ScaleFFT 里 dest[N-1-i])。这里直接按
         * 正确的顺序放,后面不用再翻。
         */
        sp_ring[wr]     = i_buf[k];
        sp_ring[wr + 1] = q_buf[k];
        wr += 2;

        if (wr >= 2 * SP_FFT_LEN)
        {
            wr = 0;
        }
    }

    sp_wr = wr;

    if (sp_ready < SP_FFT_LEN)
    {
        sp_ready += (n < (SP_FFT_LEN - sp_ready)) ? n : (SP_FFT_LEN - sp_ready);
    }
}

/** @brief 汉宁窗:压掉两端突变,免得频谱上出现虚假的裙边。 */
static void sp_window(void)
{
    const float32_t two_pi_over_n = 2.0f * PI / (float32_t)SP_FFT_LEN;

    for (uint32_t k = 0; k < SP_FFT_LEN; k++)
    {
        const float32_t w = 0.5f - 0.5f * arm_cos_f32(two_pi_over_n * (float32_t)k);
        const float32_t i = sp_fft[2 * k];
        const float32_t q = sp_fft[2 * k + 1];

        sp_fft[2 * k]     = i * w;
        sp_fft[2 * k + 1] = q * w;
    }
}

/* ------------------------------------------------------------ 载波估计(SNAP) */

/*
 * 从旧引擎 UiSpectrum_CalculateSnap() 移植:在通带里找最强的频点,三点插值得到亚频点精度,
 * 结果写进 sc.delta_hz / sc.update_ms 给调谐指示(widget_decode)用;F2 SNAP 键置 sc.snap 后,
 * 攒满 SP_SNAP_COUNT 次估计就把拨盘调到载波上。
 *
 * 与旧实现的差别:
 *  - 本引擎的 FFT 是"未搬移"顺序,0 号 = 直流(拨盘频率),频点 k 对应 k × 频点宽度 Hz(k 取有符号),
 *    所以不再需要旧代码里"posbin + 1"的补偿和 SAM-USB 的 Lbin−1 补丁;
 *  - 只在峰值比底噪高 SP_SNAP_MIN_DB 以上才算"检测到载波"。旧代码在 AM 下连噪声里最高的点
 *    也当载波,指示永远是有效的;现在没有载波时读数是 "--";
 *  - 平滑的对象是 delta(相对拨盘的偏差),不是绝对频率 —— 旧代码的 freq_old 初值是 10 MHz,
 *    换频后要靠连续多帧才收敛回来;
 *  - 当前模式不支持 SNAP 时丢掉挂着的 sc.snap,避免之后切到 AM 时执行一次过期的跳频。
 */
#define SP_SNAP_MIN_DB   10.0f      /* 峰值需高出底噪这么多 dB 才算有载波 */
#define SP_SNAP_COUNT    6          /* 与旧引擎一致:攒 6 次估计再跳频(约 0.75 s) */
#define SP_SNAP_ALPHA    0.2f       /* delta 的指数平滑系数(同旧引擎的 0.2) */

static int32_t   sp_pass_lo_hz;
static int32_t   sp_pass_hi_hz;
static float32_t sp_snap_delta_f;
static bool      sp_snap_primed;
static uint8_t   sp_snap_cnt;

void SpectrumSrc_SetPassband(int32_t lo_hz, int32_t hi_hz)
{
    sp_pass_lo_hz = lo_hz;
    sp_pass_hi_hz = hi_hz;
}

static void sp_snap_update(void)
{
    const bool am   = (ts.dmod_mode == DEMOD_AM) || (ts.dmod_mode == DEMOD_SAM);
    const bool cw   = (ts.dmod_mode == DEMOD_CW);
    const bool bpsk = (ts.dmod_mode == DEMOD_DIGI) && (ts.digital_mode == DigitalMode_BPSK);

    if (cw_decoder_config.snap_enable == false || (am || cw || bpsk) == false)
    {
        sc.snap        = false;
        sp_snap_cnt    = 0;
        sp_snap_primed = false;
        return;
    }

    /* CW 只在解码器报告有脉冲(有载波)时才估计;发射时不动 */
    if (ts.txrx_mode != TRX_MODE_RX || (cw && ads.CW_signal == false))
    {
        return;
    }

    int32_t lo = sp_pass_lo_hz;
    int32_t hi = sp_pass_hi_hz;
    if (bpsk)
    {
        lo = PSK_OFFSET - PSK_SNAP_RANGE;
        hi = PSK_OFFSET + PSK_SNAP_RANGE;
    }

    const float32_t bin_bw = (float32_t)sp_rate_hz / (float32_t)SP_FFT_LEN;
    int32_t lbin = (int32_t)lroundf((float32_t)lo / bin_bw);
    int32_t ubin = (int32_t)lroundf((float32_t)hi / bin_bw);
    const int32_t half = (int32_t)(SP_FFT_LEN / 2) - 2;     /* 留出插值要用的邻点 */

    lbin = (lbin < -half) ? -half : lbin;
    ubin = (ubin >  half) ?  half : ubin;
    if (ubin < lbin)
    {
        return;
    }

    /* 通带内最强的频点(有符号频点号 → FFT 下标取模) */
    int32_t  peak_k = lbin;
    float32_t peak  = -1.0f;
    for (int32_t k = lbin; k <= ubin; k++)
    {
        const float32_t m = sp_mag[(uint32_t)(k + SP_FFT_LEN) % SP_FFT_LEN];
        if (m > peak)
        {
            peak   = m;
            peak_k = k;
        }
    }

    const uint32_t idx = (uint32_t)(peak_k + SP_FFT_LEN) % SP_FFT_LEN;
    if (sp_db[idx] - sp_floor_db < SP_SNAP_MIN_DB)
    {
        sp_snap_primed = false;     /* 没有载波:读数回到 "--",平滑器也重新起步 */
        return;
    }

    /* 三点插值(Jacobsen & Kootsookos 2007,汉宁窗 P = 1.36),全部用线性幅度 */
    const float32_t m1  = sp_mag[(idx + SP_FFT_LEN - 1u) % SP_FFT_LEN];
    const float32_t m3  = sp_mag[(idx + 1u) % SP_FFT_LEN];
    const float32_t sum = m1 + peak + m3;
    float32_t frac = (sum > 0.0f) ? 1.36f * (m3 - m1) / sum : 0.0f;
    if (frac > 1.0f || frac < -1.0f)
    {
        frac = 0.0f;
    }

    float32_t delta = ((float32_t)peak_k + frac) * bin_bw;

    /* 旧引擎的偏移约定:CW 要让信号落在侧音上,BPSK 落在 PSK_OFFSET 上 */
    if (cw)
    {
        delta += (ts.cw_lsb ? 1.0f : -1.0f) * (float32_t)ts.cw_sidetone_freq;
    }
    else if (bpsk)
    {
        delta += ts.digi_lsb ? (float32_t)PSK_OFFSET : -(float32_t)PSK_OFFSET;
    }

    sp_snap_delta_f = sp_snap_primed ? sp_snap_delta_f + SP_SNAP_ALPHA * (delta - sp_snap_delta_f)
                                     : delta;
    sp_snap_primed = true;

    float32_t target = (float32_t)df.tune_old + sp_snap_delta_f;
    if (target < 0.0f)
    {
        target = 0.0f;
    }
    ads.snap_carrier_freq = (ulong)target;

    if (sc.snap)
    {
        if (++sp_snap_cnt >= SP_SNAP_COUNT)
        {
            df.tune_new = (ulong)(target + 0.5f);
            sp_snap_cnt = 0;
            sc.snap     = false;
        }
    }

    /* 交给模型层:显示用未平滑的 delta,和旧界面一致 */
    sc.delta_hz  = (int32_t)delta;
    sc.update_ms = HAL_GetTick();
    if (sc.update_ms == 0u)
    {
        sc.update_ms = 1u;
    }
}

void SpectrumSrc_Tick(void)
{
    if (sp_ready < SP_FFT_LEN)
    {
        return;
    }

    /* 环形缓冲绕一圈正好是一整块,直接整块拷走。
       中断那一侧还在往里写,极小概率会抄到半新半旧的一帧 —— 那一帧频谱
       会有点毛刺,下一帧就恢复,不值得为它加双缓冲。 */
    memcpy(sp_fft, sp_ring, sizeof(sp_fft));

    sp_window();

    arm_cfft_f32(&arm_cfft_sR_f32_len256, sp_fft, 0, 1);
    arm_cmplx_mag_f32(sp_fft, sp_mag, SP_FFT_LEN);

    /* 采样率:取样点在抽取之后,窄滤波器是 12 kHz、宽滤波器是 48 kHz。
       必须用取样那一侧报上来的值,不能一律按 ads.decimated_freq 算(宽滤波器不抽取) */
    const uint32_t rate_now = (sp_cap_rate != 0u) ? sp_cap_rate : 12000u;
    if (rate_now != sp_rate_hz)
    {
        sp_wf_count = 0;        /* 频点宽度变了,旧的瀑布行对不上,清掉重攒 */
    }
    sp_rate_hz = rate_now;

    /* dB + 每个频点的指数平均 */
    for (uint32_t k = 0; k < SP_FFT_LEN; k++)
    {
        const float32_t db = 20.0f * log10f(sp_mag[k] + 1.0f);

        sp_db[k] = db;
        sp_avg_db[k] = sp_primed ? sp_avg_db[k] + SP_AVG_ALPHA * (db - sp_avg_db[k]) : db;
    }

    /* 底噪 = 平均后 256 个频点的算术平均;再慢速平滑一次,免得门槛跟着噪声跳 */
    float32_t sum = 0.0f;
    for (uint32_t k = 0; k < SP_FFT_LEN; k++)
    {
        sum += sp_avg_db[k];
    }
    const float32_t floor_now = sum / (float32_t)SP_FFT_LEN;

    sp_floor_db = sp_primed ? sp_floor_db + SP_FLOOR_ALPHA * (floor_now - sp_floor_db) : floor_now;
    sp_primed = true;

    /* 高出底噪多少 dB,过一条反比例软膝曲线(见 spectrum_src.h):底噪压平,信号拉开 */
    for (uint32_t k = 0; k < SP_FFT_LEN; k++)
    {
        sp_bins[k] = (uint8_t)SpectrumSrc_DbToLevel(sp_avg_db[k] - sp_floor_db);
    }

    /* 瀑布:新的一行,刻度见 spectrum_src.h */
    sp_wf_head = (sp_wf_head + 1u) % SP_WF_ROWS;
    if (sp_wf_count < SP_WF_ROWS)
    {
        sp_wf_count++;
    }

    const float32_t wf_zero  = sp_floor_db - (float32_t)SP_WF_BELOW_DB;
    const float32_t wf_scale = 255.0f / (float32_t)SP_WF_RANGE_DB;
    uint8_t* row = sp_wf[sp_wf_head];

    for (uint32_t k = 0; k < SP_FFT_LEN; k++)
    {
        float32_t v = (sp_avg_db[k] - wf_zero) * wf_scale;

        if (v < 0.0f)
        {
            v = 0.0f;
        }
        if (v > 255.0f)
        {
            v = 255.0f;
        }

        row[k] = (uint8_t)v;
    }

    sp_snap_update();

    sp_seq++;
}

const uint8_t* SpectrumSrc_Bins(void)
{
    return sp_bins;
}

uint32_t SpectrumSrc_Seq(void)
{
    return sp_seq;
}

const uint8_t* SpectrumSrc_WfRow(uint32_t age)
{
    if (age >= sp_wf_count)
    {
        return NULL;
    }
    return sp_wf[(sp_wf_head + SP_WF_ROWS - age) % SP_WF_ROWS];
}

uint32_t SpectrumSrc_RateHz(void)
{
    return sp_rate_hz;
}

/** Hz → 最近的频点序号(有符号,DC = 0,正频率向上) */
static int32_t sp_hz_to_bin(int32_t hz)
{
    const int64_t num = (int64_t)hz * SP_FFT_LEN;
    const int64_t den = (int64_t)sp_rate_hz;
    return (int32_t)((num >= 0) ? (num + den / 2) / den : (num - den / 2) / den);
}

uint8_t SpectrumSrc_BandLevel(int32_t lo_hz, int32_t hi_hz, int32_t notch_hz)
{
    /* 两端各留 2 个频点:靠近奈奎斯特的地方有抗混叠滤波的衰减,不算 */
    const int32_t lim = (int32_t)(SP_FFT_LEN / 2) - 2;
    int32_t b_lo = sp_hz_to_bin(lo_hz);
    int32_t b_hi = sp_hz_to_bin(hi_hz);

    if (b_lo < -lim)
    {
        b_lo = -lim;
    }
    if (b_hi > lim)
    {
        b_hi = lim;
    }
    if (b_lo > b_hi)
    {
        return 0;
    }

    const bool    has_notch = (notch_hz != 0);
    const int32_t b_notch   = has_notch ? sp_hz_to_bin(notch_hz) : 0;
    uint8_t       peak      = 0;

    for (int32_t b = b_lo; b <= b_hi; b++)
    {
        if (has_notch && b >= b_notch - 3 && b <= b_notch + 3)
        {
            continue;
        }
        const uint8_t v = sp_bins[(uint32_t)(b + SP_FFT_LEN) % SP_FFT_LEN];
        if (v > peak)
        {
            peak = v;
        }
    }
    return peak;
}

