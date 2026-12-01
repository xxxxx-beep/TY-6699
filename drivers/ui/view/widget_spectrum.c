/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file widget_spectrum.c
 * @brief 主屏频谱与瀑布。见 widget_spectrum.h。
 *
 *   142 ┌────────────────────────────────────────────────┐
 *       │-3k      -2k      -1k   ▼  +1k      +2k     +3k │  kHz 刻度(顶部小字)
 *       │ ┊        ┊        ┊    │░░░░░░░░░░░░┊        ┊  │  ░ 滤波器通带底色
 *       │ ┊      ╱╲┊        ┊    │░░╱╲░░░░░░░░┊        ┊  │  ─ 亮描线(通带内更亮)
 *       │╌╌╌╌╌╌╱▓▓╲╌╌╌╌╌╌╌╌╌╌╌╌╌╌│╌╱▓▓╲╌╱╲╌╌╌╌╌╌╌╌╌╌╌╌╌╌╌│  ╌ 每 10 dB 一条
 *       │~~~~~▓▓▓▓▓▓~~~~~~~~~~~~~│▓▓▓▓▓▓▓▓▓~~~~~~~~~~~~~~│  ▓ 暗填充,描线下 3 px 是过渡色
 *   218 └────────────────────────────────────────────────┘  │ 调谐线(白,CW 时在侧音处)
 *
 * 图示为默认填充画法。频谱和瀑布可以分别设定配色。
 *
 * 电平刻度(见 spectrum_src.h):以底噪为 0 dB,反比例软膝曲线把底噪压平、
 * 把信号拉开;横向网格仍是高出底噪每 10 dB 一条,位置按同一条曲线算。
 *
 * 画法:一个对象,在 DRAW_MAIN 里自己画。312 列 × (填充 + 过渡 + 描线) 如果
 * 每段都 lv_draw_rect,一帧几千个绘制任务。所以:
 *  - 先按本次刷新的条带(PARTIAL 模式下 320×20)裁剪,条带外的段直接跳过;
 *  - 相邻列裁剪后完全一样的段(同 y 范围、同颜色)合并成一个矩形 ——
 *    底噪以下整片填充在每个条带里只剩几个矩形。
 *
 * 解码条(widget_decode,y=198..217)出现时,频谱基线上移到它上面,
 * 底噪不会被盖住。
 */

#include "widget_spectrum.h"


#include <stdio.h>
#include <string.h>

#include "lvgl.h"

#include "spectrum_src.h"
#include "ui_theme.h"

/* ---------------------------------------------------------------- 版式 */

#define SP_X        UI_MARGIN
#define SP_Y        (UI_Y_SPECTRUM + 2)
#define SP_W        (UI_SCREEN_W - 2 * UI_MARGIN)
#define SP_H        (UI_H_SPECTRUM - 4)

#define SP_TOP_Y        2                               /* 电平 255 的位置 */
#define SP_BASE_FULL    (SP_H - 2)                      /* 基线:没有解码条 */
#define SP_BASE_COMPACT (UI_Y_DECODE - SP_Y - 3)        /* 基线:解码条在下面 */

/*
 * 带瀑布(DUAL)时上下分开:
 *   0..33   频谱,基线在 33
 *   34      分隔线(通带一段提亮,调谐线处一个白点)
 *   35..75  瀑布 41 行,最新的在最上面;解码条出现时只到 54(20 行)
 */
#define SP_DIV_Y          34
#define SP_BASE_DUAL      (SP_DIV_Y - 1)
#define SP_WF_TOP         (SP_DIV_Y + 1)
#define SP_WF_BOT_FULL    (SP_H - 1)
#define SP_WF_BOT_COMPACT (UI_Y_DECODE - SP_Y - 2)

/*
 * FFT 输出是"未搬移"的顺序:0 号是直流,1..127 正频率,129..255 负频率。
 * 显示中心 128 个频点(±64):12 kHz 采样下是 ±3 kHz,48 kHz 下是 ±12 kHz。
 */
#define SP_SPAN_DEF_PM  500     /* 默认显示一半带宽(±64 频点),可由 E4 双击调 */

#define SP_HALO_H       3       /* 描线下面的过渡色厚度 */
#define SP_BAR_STEP     4       /* 每组 3 px 宽,间隔 1 px */
#define SP_CHIP_X1      (SP_W - 74)     /* 调宽度时的 SPAN 小块,相对频谱区左边 */
#define SP_CHIP_X2      (SP_W - 3)

/* ---------------------------------------------------------------- 配色 */

#define SP_C_BG         (ui_pal.sp_bg)
#define SP_C_GRID       (ui_pal.sp_grid)
#define SP_C_DIV        (ui_pal.sp_div)

#define SP_C_MARK       (ui_pal.sp_mark)
#define SP_C_LABEL      (ui_pal.sp_label)


/* ---------------------------------------------------------------- 状态 */

/** 除了频谱数据之外,决定画面的东西;变了就要重画。 */
typedef struct
{
    int16_t  pass_lo_hz;
    int16_t  pass_hi_hz;
    int16_t  mark_hz;
    bool     compact;
    uint32_t rate_hz;
    uint16_t span_pm;       /* 显示宽度,千分比 */
    bool     zoom_adj;
    bool     waterfall;
    uint8_t  style;
    uint8_t  palette;
    uint8_t  wf_palette;
    bool     heatmap;
    bool     wf_heatmap;
    uint8_t  heatmap_cold;
    uint8_t  heatmap_hot;
} SpView;

static lv_obj_t* sp_obj;
static uint32_t  sp_drawn_seq = 0xFFFFFFFFu;
static SpView    sp_view;
static int32_t   sp_cur_pm = SP_SPAN_DEF_PM;   /* 本次绘制用的宽度 */

/* ---------------------------------------------------------------- 合并绘制 */

/**
 * 一种段的"正在累积"的矩形。新来的一列如果紧挨着、y 范围和颜色都一样,就并进来;
 * 否则先把累积的画掉再开始新的。
 */
typedef struct
{
    lv_layer_t* layer;
    lv_area_t   clip;
    bool        open;
    int32_t     x1;
    int32_t     x2;
    int32_t     y1;
    int32_t     y2;
    uint32_t    rgb;
} SpRun;

/** a 和本次刷新的条带有没有交集。lv_draw_rect 自己不判断,条带外的也会建任务。 */
static bool in_clip(const lv_layer_t* layer, int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    const lv_area_t* c = &layer->_clip_area;
    return x1 <= c->x2 && x2 >= c->x1 && y1 <= c->y2 && y2 >= c->y1;
}

static void sp_fill(lv_layer_t* layer, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t rgb)
{
    if (in_clip(layer, x1, y1, x2, y2) == false)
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

static void run_flush(SpRun* r)
{
    if (r->open)
    {
        sp_fill(r->layer, r->x1, r->y1, r->x2, r->y2, r->rgb);
        r->open = false;
    }
}

/** 竖段 (x, y1..y2) 加进 r;先按条带裁剪,裁空了就不画。 */
static void run_add(SpRun* r, int32_t x, int32_t y1, int32_t y2, uint32_t rgb)
{
    if (y1 < r->clip.y1)
    {
        y1 = r->clip.y1;
    }
    if (y2 > r->clip.y2)
    {
        y2 = r->clip.y2;
    }
    if (y1 > y2 || x < r->clip.x1 || x > r->clip.x2)
    {
        run_flush(r);
        return;
    }

    if (r->open && x == r->x2 + 1 && y1 == r->y1 && y2 == r->y2 && rgb == r->rgb)
    {
        r->x2 = x;
        return;
    }

    run_flush(r);
    r->open = true;
    r->x1 = x;
    r->x2 = x;
    r->y1 = y1;
    r->y2 = y2;
    r->rgb = rgb;
}

/* ---------------------------------------------------------------- 换算 */

/** 相对 DC 的频率(Hz) → 列号(0..SP_W-1 之外表示不在画面里)。 */
static int32_t hz_to_col(int32_t hz, uint32_t rate)
{
    /* 列 x 对应频点 x*SPAN/W - SPAN/2,频点宽 rate/256 Hz,反过来解 x */
    const int64_t num = (int64_t)hz * SP_W * 1000;
    const int64_t den = (int64_t)rate * sp_cur_pm;
    const int64_t q   = (num >= 0) ? (num + den / 2) / den : (num - den / 2) / den;
    return (int32_t)q + SP_W / 2;
}

/** 第 x 列的电平:相邻两个频点之间线性插值,避免 2/3 px 交替的台阶。 */
static uint8_t col_level(const uint8_t* bins, int32_t x)
{
    const int32_t pos  = (int32_t)(((int64_t)(x - SP_W / 2) * sp_cur_pm * 65536) / ((int64_t)SP_W * 1000)); /* 8 位小数,相对 DC */
    const int32_t off  = pos >> 8;
    const int32_t frac = pos & 0xFF;
    const uint8_t v0   = bins[(off + SP_BINS) % SP_BINS];
    const uint8_t v1   = bins[(off + 1 + SP_BINS) % SP_BINS];

    return (uint8_t)((v0 * (256 - frac) + v1 * frac) >> 8);
}

/* ---------------------------------------------------------------- 瀑布 */

/*
 * 浮雕光照:每个像素和左边、上面(更新的一行)比较,朝左上的坡加亮、背光的坡压暗,
 * 信号看起来是从底面隆起的脊;再按"年龄"压暗,越旧越像退到远处。
 * 常规模式使用瀑布配色；热图模式则按历史电平直接着色。
 *
 * 像素太多(312 × 41),不拆成矩形任务:直接写本条带的绘制缓冲。
 * 这个工程的 LVGL 是无 OS、单个软件绘制单元,lv_draw_* 一提交就同步画完,
 * 对象自己的背景也在本回调之前画好了,所以这里写下去的像素不会被盖掉。
 */
#define WF_RELIEF_K     10      /* 光照强度:坡度 × K / 16 加到色阶上 */
#define WF_SHADOW_K     6       /* 投影深度:遮挡差 × K / 16 从色阶里减掉 */
#define WF_AGE_FADE     115    /* 最旧一行压暗到 (256 - 115) / 256 */

static uint16_t wf_lut[256];            /* 色阶 → RGB565(未交换字节) */
static const uint32_t* wf_lut_colors;
static int16_t  wf_off[SP_W];           /* 列 → 频点(未搬移顺序)与 8 位小数 */
static uint8_t  wf_frac[SP_W];
static int32_t  wf_map_pm = -1;
static uint8_t  wf_line_a[SP_W];
static uint8_t  wf_line_b[SP_W];

/** 列 → 频点映射只随显示宽度变,缓存起来(和 col_level 同一个换算)。 */
static void wf_build_map(void)
{
    if (wf_map_pm == sp_cur_pm)
    {
        return;
    }
    for (int32_t x = 0; x < SP_W; x++)
    {
        const int32_t pos = (int32_t)(((int64_t)(x - SP_W / 2) * sp_cur_pm * 65536) / ((int64_t)SP_W * 1000));
        wf_off[x]  = (int16_t)(((pos >> 8) % SP_BINS + SP_BINS) % SP_BINS);
        wf_frac[x] = (uint8_t)(pos & 0xFF);
    }
    wf_map_pm = sp_cur_pm;
}

/** 第 age 行(0 = 最新)按列插值;没有那么多历史就是 0。 */
static void wf_line(uint32_t age, uint8_t* out)
{
    const uint8_t* row = SpectrumSrc_WfRow(age);
    if (row == NULL)
    {
        memset(out, 0, SP_W);
        return;
    }
    for (int32_t x = 0; x < SP_W; x++)
    {
        const uint32_t k  = (uint32_t)wf_off[x];
        const uint32_t f  = wf_frac[x];
        const uint32_t v0 = row[k];
        const uint32_t v1 = row[(k + 1u) % SP_BINS];
        out[x] = (uint8_t)((v0 * (256u - f) + v1 * f) >> 8);
    }
}

static void wf_draw(lv_layer_t* layer, int32_t x0, int32_t y0, int32_t top, int32_t bot,
                    const uint32_t* colors, const uint16_t* heatmap)
{
    lv_draw_buf_t* db = layer->draw_buf;
    const lv_color_format_t cf = (lv_color_format_t)layer->color_format;
    if (db == NULL || db->data == NULL ||
        (cf != LV_COLOR_FORMAT_RGB565 && cf != LV_COLOR_FORMAT_RGB565_SWAPPED))
    {
        return;
    }
    const bool swap = (cf == LV_COLOR_FORMAT_RGB565_SWAPPED);

    /* 画区 = 瀑布 ∩ 本条带 */
    const lv_area_t* c = &layer->_clip_area;
    const int32_t ax1 = LV_MAX(x0, c->x1);
    const int32_t ax2 = LV_MIN(x0 + SP_W - 1, c->x2);
    const int32_t ay1 = LV_MAX(y0 + top, c->y1);
    const int32_t ay2 = LV_MIN(y0 + bot, c->y2);
    if (ax1 > ax2 || ay1 > ay2)
    {
        return;
    }

#if LV_USE_OS != LV_OS_NONE || LV_DRAW_SW_DRAW_UNIT_CNT != 1
#error "wf_draw 直接写绘制缓冲,依赖无 OS + 单绘制单元的同步执行;换配置要改成图片任务"
#endif

    wf_build_map();
    const uint32_t stride = db->header.stride;
    uint32_t age = (uint32_t)(ay1 - (y0 + top));
    if (heatmap != NULL)
    {
        /* 每个历史电平直接查色，信号颜色不受行龄或光照影响。 */
        for (int32_t ay = ay1; ay <= ay2; ay++, age++)
        {
            wf_line(age, wf_line_a);
            uint16_t* px = (uint16_t*)((uint8_t*)db->data + (uint32_t)(ay - layer->buf_area.y1) * stride) +
                           (ax1 - layer->buf_area.x1);
            for (int32_t ax = ax1; ax <= ax2; ax++)
            {
                const uint16_t p = heatmap[wf_line_a[ax - x0]];
                *px++ = swap ? (uint16_t)((p >> 8) | (p << 8)) : p;
            }
        }
        return;
    }

    if (wf_lut_colors != colors)
    {
        UiTheme_BuildWaterfallLut(wf_lut, colors);
        wf_lut_colors = colors;
    }
    const int32_t rows = bot - top + 1;
    uint8_t* up  = wf_line_a;
    uint8_t* cur = wf_line_b;

    wf_line(age, cur);
    if (age > 0)
    {
        wf_line(age - 1u, up);
    }
    else
    {
        memcpy(up, cur, SP_W);      /* 最新一行上面没有东西,不算纵向坡度 */
    }

    for (int32_t ay = ay1; ay <= ay2; ay++)
    {
        const int32_t fade = 256 - ((int32_t)age * WF_AGE_FADE) / rows;
        uint16_t* px = (uint16_t*)((uint8_t*)db->data + (uint32_t)(ay - layer->buf_area.y1) * stride) +
                       (ax1 - layer->buf_area.x1);

        for (int32_t ax = ax1; ax <= ax2; ax++)
        {
            const int32_t x  = ax - x0;
            const int32_t v  = cur[x];
            const int32_t vl = (x > 0) ? cur[x - 1] : v;
            const int32_t g  = (v - vl) + (v - (int32_t)up[x]);

            /* 投影:左上方 2~3 px 处比这里高,这里就落在它的影子里 */
            int32_t caster = (x > 2) ? cur[x - 3] : v;
            if (x > 1 && up[x - 2] > caster)
            {
                caster = up[x - 2];
            }
            const int32_t shade = (caster > v) ? (caster - v) : 0;

            int32_t lit = v + (g * WF_RELIEF_K) / 16 - (shade * WF_SHADOW_K) / 16;
            lit = (lit * fade) >> 8;
            if (lit < 0)
            {
                lit = 0;
            }
            if (lit > 255)
            {
                lit = 255;
            }

            const uint16_t p = wf_lut[lit];
            *px++ = swap ? (uint16_t)((p >> 8) | (p << 8)) : p;
        }

        /* 下一行:这一行变成"上面",再取新的一行 */
        uint8_t* t = up;
        up  = cur;
        cur = t;
        age++;
        if (ay < ay2)
        {
            wf_line(age, cur);
        }
    }
}

/* ---------------------------------------------------------------- 画 */

static void draw_grid(lv_layer_t* layer, int32_t x0, int32_t y0, int32_t base, int32_t pb_x1,
                      int32_t pb_x2, uint32_t rate, bool zoom_adj, uint32_t pass_grid)
{
    const int32_t usable = base - SP_TOP_Y;

    /* 横线:底噪往上每 10 dB 一条(底噪那条不画)。刻度是非线性的,
       线的位置要按同一条曲线算,所以越往下越挤、往上越疏 */
    for (int32_t db = 10; db <= SP_TOP_DB; db += 10)
    {
        const int32_t lvl = (int32_t)SpectrumSrc_DbToLevel((float)db);
        const int32_t y = y0 + base - (usable * lvl) / 255;

        sp_fill(layer, x0, y, x0 + SP_W - 1, y, SP_C_GRID);
        if (pb_x2 >= pb_x1)
        {
            sp_fill(layer, x0 + pb_x1, y, x0 + pb_x2, y, pass_grid);
        }
    }

    /* 竖线 + 顶部小字:挑最小的"整齐"间隔,使半跨度内不超过 4 条 */
    const int32_t half_hz = (int32_t)(((int64_t)rate * sp_cur_pm) / 2000);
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
    ld.color = lv_color_hex(SP_C_LABEL);

    for (int32_t hz = -(half_hz / step) * step; hz <= half_hz; hz += step)
    {
        if (hz == 0)
        {
            continue;       /* 中心有调谐线/DC,不再叠一条网格 */
        }

        /* 正好落在两端的(±半跨度)不画:右端那条会出界,只画左端就左右不对称 */
        const int32_t c = hz_to_col(hz, rate);
        if (c < 4 || c > SP_W - 5)
        {
            continue;
        }

        const bool in_pb = (c >= pb_x1 && c <= pb_x2);
        sp_fill(layer, x0 + c, y0 + SP_TOP_Y, x0 + c, y0 + base,
                in_pb ? pass_grid : SP_C_GRID);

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

        /* 字贴在竖线右边;最右那个放不下就贴左边 */
        const int32_t tw = 40;
        int32_t tx = x0 + c + 2;
        if (c + 2 + tw > SP_W)
        {
            tx = x0 + c - 1 - tw;
            ld.align = LV_TEXT_ALIGN_RIGHT;
        }
        else
        {
            ld.align = LV_TEXT_ALIGN_LEFT;
        }
        const lv_area_t ta = { tx, y0, tx + tw - 1, y0 + 13 };
        /* 调宽度时右上角有"SPAN"小块,压在它下面的刻度字不画 */
        const bool under_chip = zoom_adj && (ta.x2 >= SP_CHIP_X1) && (ta.x1 <= SP_CHIP_X2);
        if (under_chip == false && in_clip(layer, ta.x1, ta.y1, ta.x2, ta.y2))
        {
            lv_draw_label(layer, &ld, &ta);
        }
    }
}

static uint32_t heatmap_rgb(uint16_t rgb)
{
    const lv_color16_t color = { .red = rgb >> 11, .green = (rgb >> 5) & 0x3F, .blue = rgb & 0x1F };
    return lv_color_to_int(lv_color16_to_color(color));
}

static uint32_t heatmap_tint(uint32_t rgb, uint8_t opacity)
{
    return lv_color_to_int(lv_color_mix(lv_color_hex(rgb), lv_color_hex(SP_C_BG), opacity));
}

static void draw_bars(lv_layer_t* layer, int32_t x0, int32_t y0, int32_t base,
                      int32_t pb_x1, int32_t pb_x2, const ui_spectrum_colors_t* colors,
                      bool solid, const uint16_t* heatmap)
{
    const int32_t usable = base - SP_TOP_Y;
    const int32_t bot = y0 + base;
    const uint8_t* bins = SpectrumSrc_Bins();
    SpRun fill = { .layer = layer, .clip = layer->_clip_area };
    SpRun trace = fill;

    for (int32_t x = 0; x < SP_W; x += SP_BAR_STEP)
    {
        /* 取组内最高值,间隔处的窄峰也能显示在柱上。 */
        const int32_t end = LV_MIN(x + SP_BAR_STEP, SP_W);
        uint8_t level = 0;
        for (int32_t c = x; c < end; c++)
        {
            const uint8_t sample = col_level(bins, c);
            level = LV_MAX(level, sample);
        }

        const int32_t h = (usable * level) / 255;
        if (h == 0)
        {
            continue;
        }
        const int32_t top = bot - h;
        const int32_t bar_end = LV_MIN(x + SP_BAR_STEP - 1, end);
        const uint32_t hue = (heatmap != NULL) ? heatmap_rgb(heatmap[level]) : 0;
        if (solid)
        {
            sp_fill(layer, x0 + x, top, x0 + bar_end - 1, bot, (heatmap != NULL) ? hue : colors->trace[0]);
            continue;
        }
        const uint32_t tint = (heatmap != NULL) ? heatmap_tint(hue, 145) : 0;
        for (int32_t c = x; c < bar_end; c++)
        {
            const bool pb = c >= pb_x1 && c <= pb_x2;
            run_add(&fill, x0 + c, top + 1, bot, (heatmap != NULL) ? tint : colors->fill[pb]);
            run_add(&trace, x0 + c, top, top, (heatmap != NULL) ? hue : colors->trace[pb]);
        }
    }
    run_flush(&fill);
    run_flush(&trace);
}

static void draw_trace(lv_layer_t* layer, int32_t x0, int32_t y0, int32_t base,
                       int32_t pb_x1, int32_t pb_x2, const ui_spectrum_colors_t* colors,
                       bool filled, const uint16_t* heatmap)
{
    const int32_t usable = base - SP_TOP_Y;
    const uint8_t* bins = SpectrumSrc_Bins();

    SpRun fill  = { .layer = layer, .clip = layer->_clip_area };
    SpRun halo  = fill;
    SpRun trace = fill;

    int32_t prev_top = -1;

    for (int32_t x = 0; x < SP_W; x++)
    {
        const uint8_t lvl = col_level(bins, x);
        int32_t h = (usable * (int32_t)lvl) / 255;
        if (h < 1)
        {
            h = 1;
        }

        const int32_t top = y0 + base - h;          /* 描线所在行 */
        const int32_t bot = y0 + base;
        const bool    pb  = (x >= pb_x1 && x <= pb_x2);
        const int32_t ax  = x0 + x;
        const uint32_t hue = (heatmap != NULL) ? heatmap_rgb(heatmap[lvl]) : colors->trace[pb];

        /* 描线:和上一列连起来(上一列的顶到这一列的顶),轮廓才是连续的 */
        int32_t t1 = top;
        int32_t t2 = top;
        if (prev_top >= 0)
        {
            if (prev_top < t1)
            {
                t1 = prev_top + 1;
            }
            else if (prev_top > t2)
            {
                t2 = prev_top - 1;
            }
        }
        if (t1 > t2)
        {
            t1 = t2;
        }
        prev_top = top;

        if (filled)
        {
            /* 描线、过渡和填充互不重叠,结果才不会受条带划分影响。 */
            const int32_t halo_y1 = t2 + 1;
            const int32_t halo_y2 = LV_MIN(LV_MAX(top + SP_HALO_H, halo_y1), bot);
            run_add(&halo, ax, halo_y1, halo_y2, (heatmap != NULL) ? heatmap_tint(hue, 205) : colors->halo[pb]);
            run_add(&fill, ax, halo_y2 + 1, bot, (heatmap != NULL) ? heatmap_tint(hue, 145) : colors->fill[pb]);
        }
        run_add(&trace, ax, t1, t2, hue);
    }
    run_flush(&fill);
    run_flush(&halo);
    run_flush(&trace);
}

static void sp_draw(lv_event_t* e)
{
    lv_layer_t* layer = lv_event_get_layer(e);

    lv_area_t co;
    lv_obj_get_coords(lv_event_get_target(e), &co);

    const int32_t x0 = co.x1;
    const int32_t y0 = co.y1;
    const SpView* v = &sp_view;
    const uint8_t theme = UiTheme_Active();
    const ui_spectrum_colors_t* colors = UiTheme_SpectrumColors(v->palette, theme);
    const uint16_t* heatmap = (v->heatmap || (v->waterfall && v->wf_heatmap))
        ? UiTheme_HeatmapLut(theme, v->heatmap_cold, v->heatmap_hot) : NULL;
    const uint32_t rate = (v->rate_hz != 0u) ? v->rate_hz : 12000u;
    sp_cur_pm = (v->span_pm != 0u) ? v->span_pm : SP_SPAN_DEF_PM;
    const int32_t base = v->waterfall ? SP_BASE_DUAL : (v->compact ? SP_BASE_COMPACT : SP_BASE_FULL);

    /* 瀑布先画(直接写缓冲),后面的矩形都不和它重叠。 */
    if (v->waterfall)
    {
        const uint32_t* wf_colors = UiTheme_WaterfallColors(v->wf_palette, v->palette, theme);
        wf_draw(layer, x0, y0, SP_WF_TOP, v->compact ? SP_WF_BOT_COMPACT : SP_WF_BOT_FULL, wf_colors,
                v->wf_heatmap ? heatmap : NULL);
    }

    int32_t pb_x1 = hz_to_col(v->pass_lo_hz, rate);
    int32_t pb_x2 = hz_to_col(v->pass_hi_hz, rate);
    pb_x1 = LV_MAX(pb_x1, 0);
    pb_x2 = LV_MIN(pb_x2, SP_W - 1);
    if (v->pass_hi_hz > v->pass_lo_hz && pb_x2 >= pb_x1)
    {
        sp_fill(layer, x0 + pb_x1, y0, x0 + pb_x2, y0 + base, colors->pass);
    }
    else
    {
        pb_x1 = 1;
        pb_x2 = 0;      /* 空区间 */
    }

    if (in_clip(layer, x0, y0, x0 + SP_W - 1, y0 + base))
    {
        draw_grid(layer, x0, y0, base, pb_x1, pb_x2, rate, v->zoom_adj, colors->pass_grid);
        if (v->style == UI_SP_STYLE_BARS || v->style == UI_SP_STYLE_SOLID_BARS)
        {
            draw_bars(layer, x0, y0, base, pb_x1, pb_x2, colors, v->style == UI_SP_STYLE_SOLID_BARS,
                      v->heatmap ? heatmap : NULL);
        }
        else
        {
            draw_trace(layer, x0, y0, base, pb_x1, pb_x2, colors, v->style != UI_SP_STYLE_LINE,
                       v->heatmap ? heatmap : NULL);
        }
    }

    /* --- 调谐线(最上层):CW 在侧音处,其余在中心 --- */
    const int32_t mc = hz_to_col(v->mark_hz, rate);

    /* --- 分隔线:通带一段提亮,调谐线处一个白点;瀑布里不画调谐线,免得挡信号 --- */
    if (v->waterfall)
    {
        const int32_t dy = y0 + SP_DIV_Y;
        sp_fill(layer, x0, dy, x0 + SP_W - 1, dy, SP_C_DIV);
        if (pb_x2 >= pb_x1)
        {
            sp_fill(layer, x0 + pb_x1, dy, x0 + pb_x2, dy, colors->halo[1]);
        }
        if (mc >= 0 && mc < SP_W)
        {
            sp_fill(layer, x0 + mc, dy, x0 + mc, dy, SP_C_MARK);
        }
    }
    if (mc >= 0 && mc < SP_W)
    {
        const int32_t mx = x0 + mc;
        sp_fill(layer, mx, y0 + SP_TOP_Y, mx, y0 + base, SP_C_MARK);
        /* 顶上一个小三角,线被强信号压住时也找得到 */
        for (int32_t i = 0; i < 3; i++)
        {
            sp_fill(layer, mx - 2 + i, y0 + i, mx + 2 - i, y0 + i, SP_C_MARK);
        }
    }

    /* --- 正在调宽度:右上角琥珀小块,写出当前总宽(琥珀 = "正在调") --- */
    if (v->zoom_adj)
    {
        const int32_t span_hz = (int32_t)(((int64_t)rate * sp_cur_pm) / 1000);
        char txt[16];
        snprintf(txt, sizeof(txt), "SPAN %d.%dk", (int)(span_hz / 1000), (int)(span_hz % 1000 / 100));

        const lv_area_t ca = { x0 + SP_CHIP_X1, y0 + 2, x0 + SP_CHIP_X2, y0 + 15 };
        sp_fill(layer, ca.x1, ca.y1, ca.x2, ca.y2, UI_C_ADJ);

        if (in_clip(layer, ca.x1, ca.y1, ca.x2, ca.y2))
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

/* ---------------------------------------------------------------- 对外 */

void UiSpectrum_View_Create(lv_obj_t* parent)
{
    if (sp_obj != NULL)
    {
        return;
    }

    sp_obj = lv_obj_create(parent);
    lv_obj_remove_style_all(sp_obj);
    lv_obj_set_scrollable(sp_obj, false);
    lv_obj_set_pos(sp_obj, SP_X, SP_Y);
    lv_obj_set_size(sp_obj, SP_W, SP_H);
    lv_obj_set_style_bg_opa(sp_obj, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(sp_obj, lv_color_hex(SP_C_BG), 0);
    lv_obj_add_event_cb(sp_obj, sp_draw, LV_EVENT_DRAW_MAIN, NULL);

    sp_drawn_seq = 0xFFFFFFFFu;     /* 第一帧一定要画 */
    memset(&sp_view, 0, sizeof(sp_view));
}

void UiSpectrum_View_Update(const ui_model_t* model)
{
    if (sp_obj == NULL || model == NULL)
    {
        return;
    }

    SpView nv;
    memset(&nv, 0, sizeof(nv));
    nv.pass_lo_hz = model->sp_pass_lo_hz;
    nv.pass_hi_hz = model->sp_pass_hi_hz;
    nv.mark_hz    = model->sp_mark_hz;
    nv.compact    = model->decode_on || model->snap_on;
    nv.rate_hz    = SpectrumSrc_RateHz();
    nv.span_pm    = model->sp_span_pm;
    nv.zoom_adj   = model->sp_zoom_adjusting;
    nv.waterfall  = model->sp_waterfall;
    nv.style      = model->sp_style;
    nv.palette    = model->sp_palette;
    nv.wf_palette = model->wf_palette;
    nv.heatmap    = model->sp_heatmap;
    nv.wf_heatmap = model->wf_heatmap;
    nv.heatmap_cold = model->heatmap_cold;
    nv.heatmap_hot = model->heatmap_hot;

    const uint32_t seq = SpectrumSrc_Seq();

    if (seq != sp_drawn_seq || memcmp(&nv, &sp_view, sizeof(nv)) != 0)
    {
        sp_drawn_seq = seq;
        sp_view = nv;
        lv_obj_invalidate(sp_obj);
    }
}

void UiSpectrum_View_Forget(void)
{
    sp_obj = NULL;
    sp_drawn_seq = 0xFFFFFFFFu;
}

