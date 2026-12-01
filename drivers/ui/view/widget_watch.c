/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file widget_watch.c
 * @brief 守听界面:整屏 3D 瀑布。见 widget_watch.h。
 *
 *     0 ┌──────────────────────────────────────────────┐
 *       │14.074.000                              [RX]  │  左上角:频率(中号)+ 步进下划线
 *       │USB                                     2.4k  │          模式    右上角:收发、滤波器
 *       │                                 [SPAN 12.0k] │  (调宽度时)
 *    90 │                  ___/\___/\__                │  ← 最远一行;两角的字压在它两侧的空白里
 *       │              ___/   \_/     \__              │  历史行:越旧越远 ——
 *       │          ___/ /\      _/\_     \___          │  越窄、越矮、越暗,收向画面上方中间
 *       │      ___/   _/  \_  _/    \_       \___      │
 *       │  ___/▓▓▓▓▓▓/▓▓▓▓▓▓\/▓▓▓▓▓▓▓▓\▓▓▓▓▓▓▓▓▓▓▓\___  │  最前一行 = 当前频谱(最宽、最亮)
 *   216 │-10k        -5k     ▲     +5k         +10k     │  刻度(按最前一行),▲ 调谐点
 *   240 └──────────────────────────────────────────────┘
 *
 * 画法("浮动地平线"):每一列从最前一行往后扫,记住这一列已经被盖到多高;
 * 后面的行只画露在这个高度以上的部分,前面的山自然挡住后面的山。
 * 像素直接写本条带的绘制缓冲(和 widget_spectrum.c 的平面瀑布同一个前提:
 * 无 OS + 单软件绘制单元,lv_draw_* 同步执行,对象背景已经先画好)。
 *
 * 数据用 ui_spectrum_src 的瀑布历史(每帧一行,256 个频点),和主屏瀑布同一份;
 * 列 → 频点按当前显示宽度现场换算,所以 E4 调宽度时整座"山"一起缩放。
 *
 * 地形随 Waterfall Palette 切换,近亮远暗。最前沿用频谱配色。
 */

#include "widget_watch.h"


#include <stdio.h>
#include <math.h>
#include <string.h>

#include "lvgl.h"

#include "spectrum_src.h"
#include "ui_theme.h"

#if LV_USE_OS != LV_OS_NONE || LV_DRAW_SW_DRAW_UNIT_CNT != 1
#error "widget_watch 直接写绘制缓冲,依赖无 OS + 单绘制单元的同步执行;换配置要改成图片任务"
#endif

/* ---------------------------------------------------------------- 版式 */

#define WT_X            UI_MARGIN
#define WT_Y            0           /* 整屏:文字压在远处山峰两侧的空角上 */
#define WT_W            (UI_SCREEN_W - 2 * UI_MARGIN)
#define WT_H            (UI_SCREEN_H - WT_Y)

#define WT_ROWS         24          /* 画几行历史(≤ SP_WF_ROWS);8 帧/秒下约 3 秒 */
#define WT_HORIZON      (-40)       /* 透视消失线(局部 y);在屏幕上方,地面一直铺到 y≈87 */
#define WT_BASE         214         /* 最前一行的基线(局部 y) */
#define WT_AMP          130         /* 最前一行满刻度的高度(px) */
/*
 * 最远一行横向缩到 1/2。缩得少,远处的地面就宽:远处多看到的那一截是显示宽度以外的
 * 频率(默认宽度下 FFT 本来就有两倍),两侧不再是空三角。
 */
#define WT_FAR_INV      2.0f
/* 高度随距离缩得比宽度慢(s^0.7 而不是 s):远处的山也够高,填满画面上方中间 */
#define WT_AMP_EXP      0.7f
/* 深度步数 = 最前到最远地面基线的像素数(每步上移 1 px):214 - (-40 + 254/2) + 1 */
#define WT_STEPS        128

/*
 * 高度场横向覆盖最前一行的 2 倍宽(列号 u ∈ [-W/2, 3W/2)),每 2 列取一个样
 * —— 内存和原来一样;2 px 一个样仍比一个 FFT 频点细(默认宽度下一个频点 2.4 px)。
 */
#define WT_HF_N         WT_W
#define WT_U_MIN        (-(WT_W / 2))
#define WT_FLOOR        40          /* 瀑布电平这一档以下算"平地",底噪不起伏成草 */
#define WT_SPAN_DEF_PM  500

#define WT_TXT_X        8           /* 两角文字离屏幕边的距离 */
#define WT_CHIP_Y       46          /* SPAN 小块(右上角,滤波器下面) */
#define WT_STEP_Y       26         /* 频率下面步进下划线的 y(屏幕坐标) */

#define WT_CHIP_X1     (WT_W - 74) /* 调宽度时的 SPAN 小块(局部) */
#define WT_CHIP_X2      (WT_W - 3)

/* ---------------------------------------------------------------- 配色 */

#define WT_C_BG         0x060A0F
#define WT_C_TICK       0x2A4458
#define WT_C_LABEL      UI_C_DIM
#define WT_C_MARK       UI_C_TEXT

/*
 * 地形明暗(亮度 0..255,再查 wt_lut 成颜色):
 *   亮度 = 远近压暗 × (底色 + 高度 × H + 纵向坡 × S + 横向坡 × X)
 *   纵向坡:往远处是上坡 → 正对观察者,亮;横向坡:迎着左上方的光,亮。
 */
#define WT_SHADE_BASE   40
#define WT_SHADE_H      210         /* /256 */
#define WT_SHADE_S      120         /* /256 */
#define WT_SHADE_X      10          /* /16,横向坡是逐列差,数值小,系数给大些 */
#define WT_DEPTH_FADE   120         /* 最远处压暗到 (256 - 120) / 256 */
/* 最前沿(当前频谱)高亮描边:亮线 + 线下几 px 光晕 */
#define WT_EDGE_GLOW    4
#define WT_C_EDGE       0xB8F2FF    /* 通带外亮线 */
#define WT_C_EDGE_PB    0xF4FDFF    /* 通带内亮线,近白 */
#define WT_SKIRT_DIM    110         /* 最前沿往下到基线渐暗到 x/256 */


/* ---------------------------------------------------------------- 状态 */

typedef struct
{
    int16_t  pass_lo_hz;
    int16_t  pass_hi_hz;
    int16_t  mark_hz;
    uint32_t rate_hz;
    uint16_t span_pm;
    bool     zoom_adj;
    uint8_t  palette;
    uint8_t  wf_palette;
    bool     sp_heatmap;
    bool     wf_heatmap;
    uint8_t  heatmap_cold;
    uint8_t  heatmap_hot;
} WtView;

static lv_obj_t* wt_obj;
static lv_obj_t* wt_freq;
static lv_obj_t* wt_mode;
static lv_obj_t* wt_step;
static lv_obj_t* wt_fil;
static lv_obj_t* wt_rxtx;

static uint32_t  wt_drawn_seq = 0xFFFFFFFFu;
static WtView    wt_view;
static int32_t   wt_pm = WT_SPAN_DEF_PM;

/*
 * 透视表(每个深度步一项,近 → 远):地面基线 y、满刻度高度、列缩放的倒数(Q8)、
 * 对应的历史位置(行号 × 256,带小数 —— 两行之间连续取值)、远近压暗(256 = 不压)。
 * 步长让地面基线每步上移 1 px,所以地面在屏幕上没有空隙。
 */
static bool      wt_geo_ok;
static int16_t   wt_s_yb[WT_STEPS];
static int16_t   wt_s_amp[WT_STEPS];
static int32_t   wt_s_inv_q8[WT_STEPS];
static int32_t   wt_s_age_q8[WT_STEPS];
static int16_t   wt_s_depth[WT_STEPS];
static int16_t   wt_min_top = 0;    /* 地形能到的最高点(满刻度时);再往上的条带不用算 */

/*
 * 高度场:历史行 × 列,每帧算一次(见 wt_build_field)。7.5 KB,只有 CPU 读写、
 * 不进 DMA,放 CCM(和瀑布历史一样)。视图不引板级头,这里直接写段名;
 * 宿主机预览不是 ARM,没有这个段。
 */
#if defined(__arm__)
#define WT_CCM __attribute__((section(".ccm")))
#else
#define WT_CCM
#endif
static uint8_t   wt_hf[WT_ROWS][WT_HF_N] WT_CCM;
static uint32_t  wt_hf_seq = 0xFFFFFFFFu;
static int32_t   wt_hf_pm  = -1;

/* 亮度 0..255 → RGB565(未交换字节);[0] 通带外,[1] 通带内(整体提亮一档) */
static uint16_t  wt_lut[2][256];
static uint8_t   wt_lut_palette = UINT8_MAX;
static uint8_t   wt_lut_wf_palette;

/* 最前沿描边:[通带][0] 亮线,[1..GLOW] 线下光晕(渐暗到地形颜色) */
static uint16_t  wt_edge[2][WT_EDGE_GLOW + 1];

/* 高度场样点 → 频点(未搬移顺序)与 8 位小数,只随显示宽度变;
   [wt_j_lo, wt_j_hi] 以外超出了 FFT 带宽,没有数据(不画地面) */
static int16_t   wt_off[WT_HF_N];
static uint8_t   wt_frac[WT_HF_N];
static int32_t   wt_j_lo;
static int32_t   wt_j_hi;
static int32_t   wt_map_pm = -1;

/* ---------------------------------------------------------------- 预计算 */

static uint16_t rgb565(uint32_t rgb)
{
    return (uint16_t)((((rgb >> 16) & 0xF8) << 8) | (((rgb >> 8) & 0xFC) << 3) | ((rgb & 0xFF) >> 3));
}

static uint32_t lerp_rgb(uint32_t a, uint32_t b, int32_t t, int32_t n)
{
    uint32_t out = 0;
    for (int k = 0; k < 3; k++)
    {
        const int32_t sh = 16 - 8 * k;
        const int32_t ca = (int32_t)((a >> sh) & 0xFF);
        const int32_t cb = (int32_t)((b >> sh) & 0xFF);
        out |= (uint32_t)(ca + ((cb - ca) * t) / n) << sh;
    }
    return out;
}

static void wt_build_geo(void)
{
    if (wt_geo_ok)
    {
        return;
    }

    /*
     * 透视:历史位置 a(0 = 最新,WT_ROWS-1 = 最旧)处的缩放 s = 1 / (1 + a·k),
     * 最远处 s = 1 / WT_FAR_INV。按地面基线逐像素往上取步,反解出 s 和 a。
     */
    const float k      = (WT_FAR_INV - 1.0f) / (float)(WT_ROWS - 1);
    const float yb_far = (float)WT_HORIZON + (float)(WT_BASE - WT_HORIZON) / WT_FAR_INV;

    for (int32_t i = 0; i < WT_STEPS; i++)
    {
        const float yb  = (float)WT_BASE - (float)i * ((float)WT_BASE - yb_far) / (float)(WT_STEPS - 1);
        const float s   = (yb - (float)WT_HORIZON) / (float)(WT_BASE - WT_HORIZON);
        const float inv = 1.0f / s;
        float age = (inv - 1.0f) / k;
        if (age > (float)(WT_ROWS - 1))
        {
            age = (float)(WT_ROWS - 1);
        }

        wt_s_yb[i]     = (int16_t)(yb + 0.5f);
        wt_s_amp[i]    = (int16_t)((float)WT_AMP * powf(s, WT_AMP_EXP) + 0.5f);
        wt_s_inv_q8[i] = (int32_t)(256.0f * inv + 0.5f);
        wt_s_age_q8[i] = (int32_t)(256.0f * age + 0.5f);
        wt_s_depth[i]  = (int16_t)(256.0f - (float)WT_DEPTH_FADE * age / (float)(WT_ROWS - 1) + 0.5f);

        const int16_t peak = (int16_t)(wt_s_yb[i] - wt_s_amp[i]);
        if (i == 0 || peak < wt_min_top)
        {
            wt_min_top = peak;
        }
    }

    wt_geo_ok = true;
}

static void wt_build_colors(uint8_t palette, uint8_t wf_palette)
{
    if (wt_lut_palette == palette && wt_lut_wf_palette == wf_palette)
    {
        return;
    }

    const ui_spectrum_colors_t* colors = UiTheme_SpectrumColors(palette, UI_THEME_DARK);
    const bool use_theme = palette == UI_SP_PALETTE_THEME;
    const uint32_t edge_rgb[2] = {
        use_theme ? WT_C_EDGE : lerp_rgb(colors->waterfall[4], colors->waterfall[5], 1, 2),
        use_theme ? WT_C_EDGE_PB : colors->waterfall[5],
    };

    if (wf_palette == UI_WF_PALETTE_FOLLOW)
    {
        /* 跟随时沿用守听界面的地形色阶。 */
        static const int32_t stop_at[5] = { 0, 80, 150, 215, 255 };
        const uint32_t pass_bg = use_theme ? 0x081822 : colors->pass;
        const uint32_t stop_rgb[2][5] = {
            { WT_C_BG, colors->fill[0], colors->halo[0], colors->trace[0], colors->waterfall[4] },
            { pass_bg, colors->fill[1], colors->halo[1], colors->trace[1], colors->waterfall[5] },
        };
        for (int32_t pb = 0; pb < 2; pb++)
        {
            for (int32_t i = 0; i < 256; i++)
            {
                int32_t s = 0;
                while (s < 3 && i > stop_at[s + 1])
                {
                    s++;
                }
                wt_lut[pb][i] = rgb565(lerp_rgb(stop_rgb[pb][s], stop_rgb[pb][s + 1], i - stop_at[s],
                                                stop_at[s + 1] - stop_at[s]));
            }
        }
    }
    else
    {
        const uint32_t* wf_colors = UiTheme_WaterfallColors(wf_palette, palette, UI_THEME_DARK);
        UiTheme_BuildWaterfallLut(wt_lut[0], wf_colors);
        for (int32_t i = 0; i < 256; i++)
        {
            wt_lut[1][i] = wt_lut[0][i + (255 - i) * 24 / 255];  /* 通带内提亮 */
        }
    }
    /* 当前频谱的描边和光晕。 */
    for (int32_t pb = 0; pb < 2; pb++)
    {
        for (int32_t g = 0; g <= WT_EDGE_GLOW; g++)
        {
            wt_edge[pb][g] = rgb565(lerp_rgb(edge_rgb[pb], colors->halo[pb], (g == 0) ? 0 : g + 1,
                                             WT_EDGE_GLOW + 2));
        }
    }
    wt_lut_palette = palette;
    wt_lut_wf_palette = wf_palette;
}

static void wt_build_map(void)
{
    if (wt_map_pm == wt_pm)
    {
        return;
    }
    wt_j_lo = WT_HF_N;
    wt_j_hi = -1;
    for (int32_t j = 0; j < WT_HF_N; j++)
    {
        const int32_t u   = WT_U_MIN + 2 * j;   /* 样点 j 在最前一行的列号 */
        const int32_t pos = (int32_t)(((int64_t)(u - WT_W / 2) * wt_pm * 65536) / ((int64_t)WT_W * 1000));
        const int32_t bin = pos >> 8;            /* 向下取整(负数也对) */
        wt_off[j]  = (int16_t)((bin % SP_BINS + SP_BINS) % SP_BINS);
        wt_frac[j] = (uint8_t)(pos & 0xFF);

        /* 两个插值频点都要在 ±(N/2 - 1) 以内,过了奈奎斯特就绕到另一边去了 */
        if (bin >= -(SP_BINS / 2 - 1) && bin + 1 <= SP_BINS / 2 - 1)
        {
            wt_j_lo = LV_MIN(wt_j_lo, j);
            wt_j_hi = LV_MAX(wt_j_hi, j);
        }
    }
    wt_map_pm = wt_pm;
}

/** 相对 DC 的 Hz → 最前一行的列号(和主屏频谱同一个换算) */
static int32_t wt_hz_to_col(int32_t hz, uint32_t rate)
{
    const int64_t num = (int64_t)hz * WT_W * 1000;
    const int64_t den = (int64_t)rate * wt_pm;
    const int64_t q   = (num >= 0) ? (num + den / 2) / den : (num - den / 2) / den;
    return (int32_t)q + WT_W / 2;
}

/* ---------------------------------------------------------------- 画 */

static bool wt_in_clip(const lv_layer_t* layer, int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    const lv_area_t* c = &layer->_clip_area;
    return x1 <= c->x2 && x2 >= c->x1 && y1 <= c->y2 && y2 >= c->y1;
}

static void wt_fill(lv_layer_t* layer, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t rgb)
{
    if (wt_in_clip(layer, x1, y1, x2, y2) == false)
    {
        return;
    }
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = lv_color_hex(rgb);
    d.bg_opa   = LV_OPA_COVER;
    const lv_area_t a = { x1, y1, x2, y2 };
    lv_draw_rect(layer, &d, &a);
}

static inline int32_t wt_sample_row(const uint8_t* row, uint32_t bin, uint32_t frac)
{
    return (row == NULL) ? 0 : (int32_t)((row[bin] * (256u - frac) + row[(bin + 1u) % SP_BINS] * frac) >> 8);
}

/**
 * 每帧一次:把历史行换算成"高度场" wt_hf[行][列](0..255,已扣掉平地门槛),
 * 横向做一次 [1 2 1] 平滑,山坡才圆润;纵向(时间)在采样时线性插值。
 * 每个条带都要用,所以缓存起来,序号/宽度没变就不重算。
 */
static void wt_build_field(void)
{
    if (wt_hf_seq == wt_drawn_seq && wt_hf_pm == wt_pm)
    {
        return;
    }
    wt_hf_seq = wt_drawn_seq;
    wt_hf_pm  = wt_pm;

    static uint8_t raw[WT_HF_N];
    for (int32_t r = 0; r < WT_ROWS; r++)
    {
        const uint8_t* row = SpectrumSrc_WfRow((uint32_t)r);
        memset(raw, 0, WT_HF_N);
        if (row != NULL)
        {
            for (int32_t j = wt_j_lo; j <= wt_j_hi; j++)
            {
                const uint32_t k = (uint32_t)wt_off[j];
                const uint32_t f = wt_frac[j];
                const int32_t  v = wt_sample_row(row, k, f);
                raw[j] = (uint8_t)((v > WT_FLOOR) ? ((v - WT_FLOOR) * 255) / (255 - WT_FLOOR) : 0);
            }
        }
        for (int32_t j = 0; j < WT_HF_N; j++)
        {
            const int32_t l  = raw[(j > wt_j_lo) ? j - 1 : j];
            const int32_t rr = raw[(j < wt_j_hi) ? j + 1 : j];
            wt_hf[r][j] = (uint8_t)((l + 2 * raw[j] + rr + 2) >> 2);
        }
    }

    /* 纵向(时间)也做一次 [1 2 1]:信号起落不是一堵墙,而是缓坡。原地做,带着上一行的原值 */
    static uint8_t prev[WT_HF_N];
    memcpy(prev, wt_hf[0], WT_HF_N);
    for (int32_t r = 1; r < WT_ROWS - 1; r++)
    {
        for (int32_t x = 0; x < WT_HF_N; x++)
        {
            const uint8_t cur = wt_hf[r][x];
            wt_hf[r][x] = (uint8_t)((prev[x] + 2 * cur + wt_hf[r + 1][x] + 2) >> 2);
            prev[x] = cur;
        }
    }
}

/** 最前一行列号 u(Q8)→ 高度场样点位置(Q8)。 */
static inline int32_t wt_u_to_j(int32_t u_q8)
{
    return (u_q8 - WT_U_MIN * 256) / 2;
}

/** 高度场在(行 r0 + af/256,样点 jq8/256)处的值:行间、样点间都线性插值。调用方保证 j+1 在范围内。 */
static inline int32_t wt_height(int32_t r0, int32_t af, int32_t jq8)
{
    const int32_t r1 = (r0 + 1 < WT_ROWS) ? r0 + 1 : r0;
    const int32_t j  = jq8 >> 8;
    const int32_t jf = jq8 & 0xFF;
    const int32_t a0 = wt_hf[r0][j] + (((wt_hf[r0][j + 1] - wt_hf[r0][j]) * jf) >> 8);
    const int32_t a1 = wt_hf[r1][j] + (((wt_hf[r1][j + 1] - wt_hf[r1][j]) * jf) >> 8);
    return a0 + (((a1 - a0) * af) >> 8);
}

/** 热图取原始瀑布电平，地形的平滑和门槛只影响形状。 */
static uint8_t wt_heat_level(const uint8_t* const rows[WT_ROWS], int32_t r0, int32_t af, int32_t jq8)
{
    const int32_t j = jq8 >> 8;
    if (j < wt_j_lo || j >= wt_j_hi)
    {
        return 0;
    }
    const uint32_t start = (uint32_t)wt_off[j] * 256u + wt_frac[j];
    const uint32_t end = (uint32_t)wt_off[j + 1] * 256u + wt_frac[j + 1];
    const uint32_t span = (end + SP_BINS * 256u - start) % (SP_BINS * 256u);
    const uint32_t pos = start + (span * (uint32_t)(jq8 & 0xFF) >> 8);
    const uint32_t bin = (pos >> 8) % SP_BINS;
    const uint32_t frac = pos & 0xFFu;
    const int32_t v0 = wt_sample_row(rows[r0], bin, frac);
    const int32_t v1 = wt_sample_row(rows[LV_MIN(r0 + 1, WT_ROWS - 1)], bin, frac);
    return (uint8_t)(v0 + (((v1 - v0) * af) >> 8));
}

/** 保留强弱色相，只减小亮度。scale 为 0..256。 */
static uint16_t wt_dim_heat_color(uint16_t color, uint32_t scale)
{
    const uint32_t r = ((color >> 11) * scale + 128) >> 8;
    const uint32_t g = (((color >> 5) & 0x3F) * scale + 128) >> 8;
    const uint32_t b = ((color & 0x1F) * scale + 128) >> 8;
    return (uint16_t)((r << 11) | (g << 5) | b);
}

/**
 * 地形本体("voxel space" 式的逐列光线步进):
 * 每一列从近往远走 WT_STEPS 步,每步在深度上连续前进(不是一行一行跳),
 * 取高度场插值出的高度,露在已画部分之上的就画,上下两步之间按亮度渐变 ——
 * 地面是一整张连续曲面,前后山峰平滑过渡,不是几条叠起来的线。
 * 像素直接写缓冲(前提见文件头)。
 */
static void wt_draw_mountains(lv_layer_t* layer, int32_t x0, int32_t y0, int32_t pb_c1, int32_t pb_c2,
                              const uint16_t* terrain_heatmap, const uint16_t* edge_heatmap)
{
    lv_draw_buf_t* db = layer->draw_buf;
    const lv_color_format_t cf = (lv_color_format_t)layer->color_format;
    if (db == NULL || db->data == NULL ||
        (cf != LV_COLOR_FORMAT_RGB565 && cf != LV_COLOR_FORMAT_RGB565_SWAPPED))
    {
        return;
    }
    const bool swap = (cf == LV_COLOR_FORMAT_RGB565_SWAPPED);

    /* 画区(局部坐标) = 地形区 ∩ 本条带 */
    const lv_area_t* c = &layer->_clip_area;
    const int32_t cx1 = LV_MAX(0, c->x1 - x0);
    const int32_t cx2 = LV_MIN(WT_W - 1, c->x2 - x0);
    const int32_t cy1 = LV_MAX(0, c->y1 - y0);
    const int32_t cy2 = LV_MIN(WT_BASE, c->y2 - y0);
    if (cx1 > cx2 || cy1 > cy2)
    {
        return;
    }

    /* 整条都在地形最高点之上(两角写字的地方):一个像素都不会画,直接跳过 */
    if (cy2 < wt_min_top)
    {
        return;
    }

    wt_build_field();

    const uint8_t* rows[WT_ROWS];
    if (terrain_heatmap != NULL || edge_heatmap != NULL)
    {
        for (uint32_t age = 0; age < WT_ROWS; age++)
        {
            rows[age] = SpectrumSrc_WfRow(age);
        }
    }

    const uint32_t stride = db->header.stride;

    for (int32_t x = cx1; x <= cx2; x++)
    {
        uint8_t* col = (uint8_t*)db->data + (uint32_t)(x0 + x - layer->buf_area.x1) * 2u;

        int32_t horizon = WT_BASE + 1;      /* 这一列 y ≥ horizon 的已经画过(被近处盖住) */
        int32_t hz_lit  = -1;               /* horizon 那一点的亮度;-1 = 还没画过 */

        for (int32_t i = 0; i < WT_STEPS && horizon > cy1; i++)
        {
            /* 屏幕列 x 在这个深度对应最前一行的列号 u:以中心为轴按 1/s 拉开(可以超出 0..W) */
            const int32_t src = (WT_W / 2) * 256 + (x - WT_W / 2) * wt_s_inv_q8[i];
            const int32_t jq8 = wt_u_to_j(src);
            if (jq8 < (wt_j_lo + 1) * 256 || jq8 >= wt_j_hi * 256)
            {
                continue;                   /* 超出 FFT 带宽(或左邻样点不在):这里没有地面 */
            }
            const int32_t sc = src >> 8;    /* 只用来判断在不在通带里 */
            const int32_t r0 = wt_s_age_q8[i] >> 8;
            const int32_t af = wt_s_age_q8[i] & 0xFF;

            const int32_t h   = wt_height(r0, af, jq8);
            const int32_t top = wt_s_yb[i] - (h * wt_s_amp[i]) / 255;
            if (top >= horizon)
            {
                continue;                   /* 被近处的山挡住 */
            }

            const uint16_t* lut  = wt_lut[(sc >= pb_c1 && sc <= pb_c2) ? 1 : 0];
            int32_t lit = 0;
            int32_t step = 0;
            uint16_t heat_color = 0;
            if (terrain_heatmap != NULL)
            {
                const uint32_t shade = 64 + (uint32_t)wt_s_depth[i] * 3 / 4;
                heat_color = wt_dim_heat_color(terrain_heatmap[wt_heat_level(rows, r0, af, jq8)], shade);
            }
            else
            {
                /* 高度、朝向和距离共同决定光照。 */
                const int32_t dz = wt_height(r0, 255, jq8) - wt_height(r0, 0, jq8);
                const int32_t dx = h - wt_height(r0, af, jq8 - 128);
                lit = WT_SHADE_BASE + (h * WT_SHADE_H) / 256 + (dz * WT_SHADE_S) / 256 +
                      (dx * WT_SHADE_X) / 16;
                lit = (lit * wt_s_depth[i]) >> 8;
                lit = LV_CLAMP(0, lit, 255);

                /* 本步露出的 top..horizon-1 像素渐变到相邻表面的亮度。 */
                const int32_t lit_lo = (hz_lit >= 0) ? hz_lit : (lit * WT_SKIRT_DIM) >> 8;
                step = ((lit_lo - lit) * 256) / (horizon - top);
            }

            const int32_t ya = LV_MAX(top, cy1);
            const int32_t yz = LV_MIN(horizon - 1, cy2);
            for (int32_t y = ya; y <= yz; y++)
            {
                const int32_t b = lit + (((y - top) * step) >> 8);
                const uint16_t pcol = (terrain_heatmap != NULL) ? heat_color : lut[LV_CLAMP(0, b, 255)];
                uint16_t* px = (uint16_t*)(col + (uint32_t)(y0 + y - layer->buf_area.y1) * stride);
                *px = swap ? (uint16_t)((pcol >> 8) | (pcol << 8)) : pcol;
            }

            horizon = top;
            hz_lit  = lit;
        }

        /*
         * 最前面那一片(= 当前频谱)描一道高亮边,压在地形上面:
         *   亮线 —— 和左邻列的顶点连起来(陡坡上是一段竖线,轮廓不断);
         *   线下 WT_EDGE_GLOW px 渐暗的光晕,像迎光的棱。
         * 最前沿永远不会被挡住,所以只看这一列和左邻列,与条带怎么切无关。
         */
        /* 最前一行的 u 就是 x 本身(0..W-1),始终在高度场的中间一半里 */
        const int32_t edge_j = wt_u_to_j(x * 256);
        const int32_t top0 = wt_s_yb[0] - (wt_height(0, 0, edge_j) * wt_s_amp[0]) / 255;
        const int32_t topl = (x > 0)
            ? wt_s_yb[0] - (wt_height(0, 0, wt_u_to_j((x - 1) * 256)) * wt_s_amp[0]) / 255
            : top0;
        int32_t e1 = top0;
        int32_t e2 = top0;
        if (topl < top0)
        {
            e1 = topl + 1;
        }
        else if (topl > top0)
        {
            e2 = topl - 1;
        }
        if (e1 > e2)
        {
            e1 = e2;
        }

        const int32_t pb = (x >= pb_c1 && x <= pb_c2) ? 1 : 0;
        const int32_t gy2 = LV_MIN(e2 + WT_EDGE_GLOW, WT_BASE);
        const int32_t ya = LV_MAX(e1, cy1);
        const int32_t yz = LV_MIN(gy2, cy2);
        const uint16_t edge_color = (edge_heatmap != NULL && ya <= yz)
            ? edge_heatmap[wt_heat_level(rows, 0, 0, edge_j)] : 0;
        for (int32_t y = ya; y <= yz; y++)
        {
            const int32_t glow = LV_MAX(0, y - e2);
            const uint16_t pcol = (edge_heatmap != NULL)
                ? wt_dim_heat_color(edge_color, (uint32_t)(256 - glow * 30))
                : wt_edge[pb][glow];
            uint16_t* px = (uint16_t*)(col + (uint32_t)(y0 + y - layer->buf_area.y1) * stride);
            *px = swap ? (uint16_t)((pcol >> 8) | (pcol << 8)) : pcol;
        }
    }
}

static void wt_draw_scale(lv_layer_t* layer, int32_t x0, int32_t y0, uint32_t rate)
{
    const int32_t half_hz = (int32_t)(((int64_t)rate * wt_pm) / 2000);
    static const int32_t steps[] = { 100, 200, 500, 1000, 2000, 5000, 10000 };
    int32_t step = 10000;
    for (uint32_t si = 0; si < sizeof(steps) / sizeof(steps[0]); si++)
    {
        if (half_hz / steps[si] <= 4)
        {
            step = steps[si];
            break;
        }
    }

    lv_draw_label_dsc_t ld;
    lv_draw_label_dsc_init(&ld);
    ld.font  = UI_FONT_TINY;
    ld.color = lv_color_hex(WT_C_LABEL);

    const int32_t ty = y0 + WT_BASE + 1;

    for (int32_t hz = -(half_hz / step) * step; hz <= half_hz; hz += step)
    {
        if (hz == 0)
        {
            continue;
        }
        const int32_t c = wt_hz_to_col(hz, rate);
        if (c < 4 || c > WT_W - 5)
        {
            continue;
        }
        wt_fill(layer, x0 + c, ty, x0 + c, ty + 2, WT_C_TICK);

        char txt[12];
        if (hz % 1000 == 0)
        {
            snprintf(txt, sizeof(txt), "%+dk", (int)(hz / 1000));
        }
        else
        {
            const int32_t ah = (hz < 0) ? -hz : hz;
            snprintf(txt, sizeof(txt), "%c%d.%dk", (hz < 0) ? '-' : '+', (int)(ah / 1000), (int)(ah % 1000 / 100));
        }
        ld.text = txt;
        ld.text_local = 1;
        ld.align = LV_TEXT_ALIGN_CENTER;

        const lv_area_t ta = { x0 + c - 20, ty + 3, x0 + c + 19, ty + 17 };
        if (wt_in_clip(layer, ta.x1, ta.y1, ta.x2, ta.y2))
        {
            lv_draw_label(layer, &ld, &ta);
        }
    }
}

static void wt_draw(lv_event_t* e)
{
    lv_layer_t* layer = lv_event_get_layer(e);

    lv_area_t co;
    lv_obj_get_coords(lv_event_get_target(e), &co);
    const int32_t x0 = co.x1;
    const int32_t y0 = co.y1;

    const WtView*  v    = &wt_view;
    const uint32_t rate = (v->rate_hz != 0u) ? v->rate_hz : 12000u;
    wt_pm = (v->span_pm != 0u) ? v->span_pm : WT_SPAN_DEF_PM;

    wt_build_geo();
    wt_build_colors(v->palette, v->wf_palette);
    wt_build_map();

    /* 通带(最前一行的列号;后面的行按同一组"频谱列"判断,通带像一条车道伸向远处) */
    int32_t pb_c1 = 1;
    int32_t pb_c2 = 0;
    if (v->pass_hi_hz > v->pass_lo_hz)
    {
        pb_c1 = wt_hz_to_col(v->pass_lo_hz, rate);
        pb_c2 = wt_hz_to_col(v->pass_hi_hz, rate);
    }

    const uint16_t* heatmap = (v->sp_heatmap || v->wf_heatmap)
        ? UiTheme_HeatmapLut(UI_THEME_DARK, v->heatmap_cold, v->heatmap_hot) : NULL;
    wt_draw_mountains(layer, x0, y0, pb_c1, pb_c2, v->wf_heatmap ? heatmap : NULL,
                      v->sp_heatmap ? heatmap : NULL);
    wt_draw_scale(layer, x0, y0, rate);

    /* 调谐点:最前一行基线下面一个向上的小三角 */
    const int32_t mc = wt_hz_to_col(v->mark_hz, rate);
    if (mc >= 0 && mc < WT_W)
    {
        const int32_t mx = x0 + mc;
        const int32_t my = y0 + WT_BASE + 1;
        for (int32_t i = 0; i < 4; i++)
        {
            wt_fill(layer, mx - i, my + i, mx + i, my + i, WT_C_MARK);
        }
    }

    /* 正在调宽度:右上角琥珀小块,写出总宽 */
    if (v->zoom_adj)
    {
        const int32_t span_hz = (int32_t)(((int64_t)rate * wt_pm) / 1000);
        char txt[16];
        snprintf(txt, sizeof(txt), "SPAN %d.%dk", (int)(span_hz / 1000), (int)(span_hz % 1000 / 100));

        const lv_area_t ca = { x0 + WT_CHIP_X1, y0 + WT_CHIP_Y, x0 + WT_CHIP_X2, y0 + WT_CHIP_Y + 13 };
        wt_fill(layer, ca.x1, ca.y1, ca.x2, ca.y2, UI_C_ADJ);
        if (wt_in_clip(layer, ca.x1, ca.y1, ca.x2, ca.y2))
        {
            lv_draw_label_dsc_t ld;
            lv_draw_label_dsc_init(&ld);
            ld.font  = UI_FONT_TINY;
            ld.color = lv_color_hex(UI_C_ON_FILL_TEXT);
            ld.align = LV_TEXT_ALIGN_CENTER;
            ld.text  = txt;
            ld.text_local = 1;
            lv_draw_label(layer, &ld, &ca);
        }
    }
}

/**
 * 步进下划线:放到频率字符串里对应数位下面。
 * 从末位往前数:1 Hz 是最后一位,每 3 位跳过一个点。调宽度时 E4 不调频率,藏起来。
 */
static void wt_place_step(const char* freq, uint32_t step_hz, bool zoom_adj)
{
    /* p = 步进是 10 的几次方(5 kHz 这种非整十的,落在它的最高位 5 上) */
    int32_t p = 0;
    for (uint32_t s = step_hz; s >= 10u; s /= 10u)
    {
        p++;
    }

    const int32_t len = (int32_t)strlen(freq);
    const int32_t idx = (step_hz != 0u) ? len - 1 - (p + p / 3) : -1;
    if (zoom_adj || idx < 0 || freq[idx] == '.')
    {
        UiTheme_SetHidden(wt_step, true);
        return;
    }

    /* 问标签本身这一位画在哪(含字距),比自己累加字宽可靠 */
    lv_point_t a;
    lv_point_t b;
    lv_label_get_letter_pos(wt_freq, (uint32_t)idx, &a);
    lv_label_get_letter_pos(wt_freq, (uint32_t)idx + 1u, &b);
    const int32_t x = lv_obj_get_x(wt_freq) + a.x;
    const int32_t w = (b.x > a.x) ? (b.x - a.x - 1) : 10;

    if (lv_obj_get_x(wt_step) != x)
    {
        lv_obj_set_x(wt_step, x);
    }
    if (lv_obj_get_width(wt_step) != w)
    {
        lv_obj_set_width(wt_step, w);
    }
    UiTheme_SetHidden(wt_step, false);
}

/* ---------------------------------------------------------------- 对外 */

void UiWatch_Create(lv_obj_t* parent)
{
    if (wt_obj != NULL)
    {
        return;
    }

    /* 3D 区铺满整屏;文字后建,压在它上面(LVGL 按创建顺序画) */
    wt_obj = lv_obj_create(parent);
    lv_obj_remove_style_all(wt_obj);
    lv_obj_set_scrollable(wt_obj, false);
    lv_obj_set_pos(wt_obj, WT_X, WT_Y);
    lv_obj_set_size(wt_obj, WT_W, WT_H);
    lv_obj_set_style_bg_opa(wt_obj, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(wt_obj, lv_color_hex(WT_C_BG), 0);
    lv_obj_add_event_cb(wt_obj, wt_draw, LV_EVENT_DRAW_MAIN, NULL);

    /*
     * 远处的山窄、近处的宽,画面上方两个角是空的三角:
     *   左上角 —— 频率(中号)、步进下划线、模式
     *   右上角 —— 收/发徽章、滤波器;调宽度时 SPAN 小块在它们下面
     */
    wt_freq = UiTheme_Label(parent, WT_TXT_X, 4, 150, UI_C_TEXT);
    lv_obj_set_style_text_font(wt_freq, UI_FONT_MID, 0);
    /* 调谐步进不写字:在频率对应数位下面画一道下划线(同主屏) */
    wt_step = UiTheme_Box(parent, WT_TXT_X, WT_STEP_Y, 10, 2, UI_C_VFO);
    wt_mode = UiTheme_Label(parent, WT_TXT_X, 30, 80, UI_C_MODE);

    wt_rxtx = UiTheme_Badge(parent, UI_SCREEN_W - WT_TXT_X - 36, 6, 36);
    wt_fil  = UiTheme_Label(parent, UI_SCREEN_W - WT_TXT_X - 80, 26, 80, UI_C_DSP);
    lv_obj_set_style_text_align(wt_fil, LV_TEXT_ALIGN_RIGHT, 0);

    wt_drawn_seq = 0xFFFFFFFFu;
    memset(&wt_view, 0, sizeof(wt_view));
}

void UiWatch_Update(const ui_model_t* model)
{
    if (wt_obj == NULL || model == NULL)
    {
        return;
    }

    /* 顶行文字(值没变 UiTheme_LabelSet 不会置脏) */
    char buf[24];
    const uint64_t f = model->disp_freq;
    snprintf(buf, sizeof(buf), "%u.%03u.%03u", (unsigned)(f / 1000000u), (unsigned)((f / 1000u) % 1000u),
             (unsigned)(f % 1000u));
    UiTheme_LabelSet(wt_freq, buf);
    UiTheme_LabelSet(wt_mode, (model->mode_text != NULL) ? model->mode_text : "");
    wt_place_step(buf, model->step_hz, model->sp_zoom_adjusting);
    UiTheme_LabelSet(wt_fil, (model->filter_text != NULL) ? model->filter_text : "");
    if (model->tx_active)
    {
        UiTheme_BadgeSet(wt_rxtx, "TX", UI_C_TX, UI_C_ON_FILL_TEXT);
    }
    else
    {
        UiTheme_BadgeSet(wt_rxtx, "RX", UI_C_RAISED, UI_C_MUTED);
    }

    WtView nv;
    memset(&nv, 0, sizeof(nv));
    nv.pass_lo_hz = model->sp_pass_lo_hz;
    nv.pass_hi_hz = model->sp_pass_hi_hz;
    nv.mark_hz    = model->sp_mark_hz;
    nv.rate_hz    = SpectrumSrc_RateHz();
    nv.span_pm    = model->sp_span_pm;
    nv.zoom_adj   = model->sp_zoom_adjusting;
    nv.palette    = model->sp_palette < UI_SP_PALETTE_COUNT ? model->sp_palette : UI_SP_PALETTE_THEME;
    nv.wf_palette = model->wf_palette < UI_WF_PALETTE_COUNT ? model->wf_palette : UI_WF_PALETTE_FOLLOW;
    nv.sp_heatmap = model->sp_heatmap;
    nv.wf_heatmap = model->wf_heatmap;
    nv.heatmap_cold = model->heatmap_cold;
    nv.heatmap_hot = model->heatmap_hot;

    const uint32_t seq = SpectrumSrc_Seq();
    if (seq != wt_drawn_seq || memcmp(&nv, &wt_view, sizeof(nv)) != 0)
    {
        wt_drawn_seq = seq;
        wt_view = nv;
        lv_obj_invalidate(wt_obj);
    }
}

void UiWatch_Forget(void)
{
    wt_obj  = NULL;
    wt_freq = NULL;
    wt_mode = NULL;
    wt_step = NULL;
    wt_fil  = NULL;
    wt_rxtx = NULL;
    wt_drawn_seq = 0xFFFFFFFFu;
}

