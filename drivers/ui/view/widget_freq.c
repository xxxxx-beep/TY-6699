/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file widget_freq.c
 * @brief 主屏频率块。见 widget_freq.h,视觉规范见 docs/ui-visual-spec.md。
 *
 * 版式(屏坐标):
 *
 *   80 ┌──────────────────────────────────────────┬──────────────┐
 *      │ 14.074.000                                │  [5W]  [RX]  │  主频率:等宽数字 36 px,
 *      │     ▔▔                                    │              │  Hz 那一组用弱色
 *  122 ├──────────────────────────────────────────┴──────────────┤
 *      │ [B] 14.076.500        [XVTR]             [ E4 NAV ]     │  副行
 *  140 └─────────────────────────────────────────────────────────┘
 *
 * 右上两枚徽章和左边的 USB / 20m / RX 同一套样式(UiTheme_Badge):[功率] 只写瓦数
 * ("0.5W" / "2W" / "FULL"),不再带 PWR 标签;底色表示频率是否在业余段(蓝 / 亮黄);[RX/TX] 在它右边。九位频率(144 MHz 段)
 * 只画到 x≈191,功率徽章从 224 起,不会压到数字。
 *
 * 系统状态(电压 + RTC)在副行右端,是一行等宽小字,如 "12.2V  3: 4:32"(定宽,不跳动)。
 *
 * E4 编码器状态徽章在 RX 徽章正下方(STEP 文字已取消 —— 步进由下划线表达)。按住 E4 键时,
 * 徽章底色上会有一条从左往右填的进度条,填满即触发长按(时间同 BUTTON_HOLD_TIME)。
 *
 * E4 编码器状态徽章:
 * 写明编码器此刻管什么(见 ui_e4_mode_t)。配色沿用主题的语义:NAV/菜单浏览用 E4 卡片的青色,
 * 正在改值(SET / BW / SPAN / 菜单 SET)用琥珀,调谐用 VFO 青字。
 *
 * 步进下划线只在编码器调频率(TUNE)时显示,其余状态隐藏。
 *
 * 等宽数字(ui_font_freq36,数字一律 19 px)是这块的关键:频率一变整串不再左右抖,
 * 步进下划线也能落在固定的位置。
 */

#include "widget_freq.h"


#include <stdio.h>
#include <string.h>

#include "ui_theme.h"

/* ---------------------------------------------------------------- 版式 */

#define F_X             2                   /* 左边距压到 2 px,右侧才有地方放两列 */
#define F_Y             (UI_Y_FREQ + 7)
#define F_DIGIT_W       19                  /* 与 ui_font_freq36 的等宽数字一致 */
#define F_LINE_Y        (F_Y + 28)          /* 步进下划线 */
#define F_LINE_H        2
#define F_LINE_INSET    2

#define F_SIDE_X        UI_FREQ_SIDE_X
#define F_SIDE_W        (UI_SCREEN_W - UI_MARGIN - F_SIDE_X)

#define F_BADGE_Y       (UI_Y_FREQ + 6)
#define F_BADGE_GAP     4

#define F_TRX_W         44
#define F_TRX_X         (F_SIDE_X + F_SIDE_W - F_TRX_W)   /* 272 */
#define F_PWR_W         44                  /* "50mW" / "FULL" 约 30 px,和 RX 同宽 */
#define F_PWR_X         (F_TRX_X - F_BADGE_GAP - F_PWR_W)  /* 224 */

#define F_SUB_Y         (UI_Y_SUB + 1)

/* 系统状态(电压 + RTC):副行右端,和左边的 B 频率同一行 */
#define F_SYS_CHARS     14                  /* "12.2V" + 空格 + " 3: 4:32" */
#define F_SYS_CHAR_W    6                   /* ui_font_e4chip12 的字宽(等宽) */
#define F_SYS_W         (F_SYS_CHARS * F_SYS_CHAR_W)               /* 84 */
#define F_SYS_X         (UI_SCREEN_W - UI_MARGIN - F_SYS_W)        /* 整块右端对齐到右边距 */
#define F_SYS_Y         (F_SUB_Y + 1)                              /* 行高 13,在 16 px 的副行里居中 */
#define F_SUPPLY_FLOOR_CV 500       /* 与 UiDriver_HandleVoltage 的 VOLTAGE_MEASUREMENT_FLOOR 一致 */
#define F_E4_W          84                  /* 最长 "STEP100kHz" 约 75 px;"MNU NAV" 约 50 px */
#define F_E4_X          (F_SIDE_X + F_SIDE_W - F_E4_W)   /* 右端与 RX 徽章对齐 */
#define F_HOLD_SHOW_PM  250                 /* 按住超过 ~170 ms 才出进度:普通点按(80~150 ms)不闪 */
#define F_E4_Y          (F_BADGE_Y + UI_BADGE_H + 2)               /* RX 徽章(下沿 y=102)和副行(y=123)之间的 21 px 空档里居中 */

/* ---------------------------------------------------------------- 状态 */

static lv_obj_t* f_hi;          /* "14.074" */
static lv_obj_t* f_lo;          /* ".000"  —— Hz 一组,弱色 */
static lv_obj_t* f_line;        /* 步进下划线 */
static lv_obj_t* f_trx;         /* RX / TX 徽章 */
static lv_obj_t* f_pwr;
static lv_obj_t* f_other_tag;   /* "A" / "B" */
static lv_obj_t* f_other;
static lv_obj_t* f_xvtr;
static lv_obj_t* f_e4base;       /* E4 状态徽章:底色(圆角) */
static lv_obj_t* f_e4fill;       /* 长按进度填充,盖在底色上、文字下 */
static lv_obj_t* f_e4mode;       /* E4 状态徽章:文字(背景透明) */
static int       f_hold_w;       /* 当前填充宽度(px),0 = 隐藏 */
static lv_obj_t* f_sys;          /* "12.2V  3: 4:32"(定宽 14 字符) */

static char      f_cache[24];
static uint32_t  f_step_cache;
static bool      f_lock_cache;
static bool      f_valid;
static bool      f_line_ok;      /* 下划线的位置算好了(有步进、没锁频) */
static bool      f_line_shown;

/* ---------------------------------------------------------------- 工具 */

/** @brief 把 Hz 写成 "14.074.000"(每三位一个点)。HF 远小于 2^32,不用 %llu。 */
void UiFreq_FormatHz(uint64_t hz, char* out, size_t out_len)
{
    if (out_len < 4)
    {
        return;
    }

    const uint32_t f = (hz > 0xFFFFFFFFULL) ? 0xFFFFFFFFUL : (uint32_t)hz;
    char raw[12];
    const int n = snprintf(raw, sizeof(raw), "%lu", (unsigned long)f);

    size_t o = 0;
    for (int i = 0; i < n && o + 2 < out_len; i++)
    {
        if (i > 0 && ((n - i) % 3) == 0)
        {
            out[o++] = '.';
        }
        out[o++] = raw[i];
    }
    out[o] = '\0';
}

/** @brief 步进 → 从右往左第几位数字(1 Hz = 0,1 kHz = 3 …);0 表示没有步进。 */
static int step_digit(uint32_t step_hz)
{
    if (step_hz == 0)
    {
        return -1;
    }

    int k = 0;
    while (step_hz >= 10U)
    {
        step_hz /= 10U;
        k++;
    }
    return k;
}

/** @brief 把下划线放到第 k 位数字下面(k 从右数,0 = 个位)。只算位置;显不显示由 UiFreq_Update 决定。 */
static bool place_step_line(const char* txt, size_t hi_len, int k)
{
    const int len = (int)strlen(txt);
    const int idx = len - 1 - (k + k / 3);      /* 跳过数字之间的点 */

    if (k < 0 || idx < 0)
    {
        return false;
    }

    lv_obj_t* lbl = ((size_t)idx < hi_len) ? f_hi : f_lo;
    const uint32_t pos = ((size_t)idx < hi_len) ? (uint32_t)idx : (uint32_t)(idx - (int)hi_len);

    lv_point_t p;
    lv_label_get_letter_pos(lbl, pos, &p);

    lv_obj_set_x(f_line, lv_obj_get_x(lbl) + p.x + F_LINE_INSET);
    return true;
}

/**
 * @brief 编码器状态 → 徽章文字与配色(fill = 长按进度条的填充色)。
 *
 * E4 SET 的"调值"状态已经由顶部选项条的琥珀卡片表达,这里不再重复,和 NAV 同色;
 * 琥珀只留给顶部选项条之外的"正在改"(BW ADJ / SPAN / MNU SET)。
 * 颜色存的是调色板字段的地址(UI_C_* 随主题变,不是常量),用时取值。
 */
static const struct
{
    const char*     text;
    const uint32_t* bg;
    const uint32_t* fg;
    const uint32_t* fill;
} k_e4_mode_style[UI_E4_MODE_COUNT] = {
    [UI_E4_MODE_NAV]      = { "E4 NAV", &UI_C_FOCUS_BG, &UI_C_FOCUS_TEXT,  &UI_C_HOLD_CYAN },
    [UI_E4_MODE_SET]      = { "E4 SET", &UI_C_FOCUS_BG, &UI_C_FOCUS_TEXT,  &UI_C_HOLD_CYAN },
    [UI_E4_MODE_TUNE]     = { NULL,     &UI_C_RAISED,   &UI_C_VFO,         &UI_C_HOLD_DARK },   /* 文字随步进变化,见 UiFreq_Update */
    [UI_E4_MODE_BW]       = { "BW ADJ", &UI_C_ADJ,      &UI_C_ON_FILL_TEXT, &UI_C_HOLD_AMBER },  /* 长按被吞,不会出进度 */
    [UI_E4_MODE_SPAN]     = { "SPAN",   &UI_C_ADJ,      &UI_C_ON_FILL_TEXT, &UI_C_HOLD_AMBER },
    [UI_E4_MODE_MENU_NAV] = { "MNU NAV", &UI_C_FOCUS_BG, &UI_C_FOCUS_TEXT,  &UI_C_HOLD_CYAN },
    [UI_E4_MODE_MENU_SET] = { "MNU SET", &UI_C_ADJ,      &UI_C_ON_FILL_TEXT, &UI_C_HOLD_AMBER },
};

/* ---------------------------------------------------------------- 对外 */

void UiFreq_Create(lv_obj_t* parent)
{
    if (f_hi != NULL)
    {
        return;
    }

    /* --- 主频率 --- */
    f_hi = UiTheme_Label(parent, F_X, F_Y, LV_SIZE_CONTENT, UI_C_TEXT);
    lv_obj_set_style_text_font(f_hi, UI_FONT_FREQ, 0);
    lv_label_set_text(f_hi, "");

    f_lo = UiTheme_Label(parent, F_X, F_Y, LV_SIZE_CONTENT, UI_C_MUTED);
    lv_obj_set_style_text_font(f_lo, UI_FONT_FREQ, 0);
    lv_label_set_text(f_lo, "");

    f_line = UiTheme_Panel(parent, F_X, F_LINE_Y, F_DIGIT_W - 2 * F_LINE_INSET, F_LINE_H,
                           UI_C_VFO, 1);
    UiTheme_SetHidden(f_line, true);

    /* --- 右上:功率 + 收发,同一套徽章样式 --- */
    f_pwr = UiTheme_Badge(parent, F_PWR_X, F_BADGE_Y, F_PWR_W);
    f_trx = UiTheme_Badge(parent, F_TRX_X, F_BADGE_Y, F_TRX_W);

    /* --- 副行 --- */
    f_other_tag = UiTheme_Badge(parent, UI_MARGIN, F_SUB_Y, 20);
    f_other = UiTheme_Label(parent, UI_MARGIN + 26, F_SUB_Y, 110, UI_C_MUTED);
    lv_label_set_text(f_other, "");

    f_xvtr = UiTheme_Badge(parent, 150, F_SUB_Y, 42);
    UiTheme_BadgeSet(f_xvtr, "XVTR", UI_C_BAND, UI_C_ON_FILL_TEXT);
    lv_obj_set_hidden(f_xvtr, true);

    /* --- 副行右端:系统状态,电压 + RTC --- */
    f_sys = UiTheme_Label(parent, F_SYS_X, F_SYS_Y, F_SYS_W, UI_C_MUTED);
    lv_obj_set_style_text_font(f_sys, UI_FONT_E4CHIP, 0);   /* 等宽:位置固定 */
    lv_label_set_text(f_sys, "");

    /* --- RX 徽章下方:E4 编码器状态 --- */
    /* 三层,自下而上:底色 → 进度填充 → 文字。文字在填充上面,不会被半透明盖住 */
    f_e4base = UiTheme_Panel(parent, F_E4_X, F_E4_Y, F_E4_W, UI_BADGE_H, UI_C_RAISED, UI_RADIUS_CHIP);
    f_e4fill = UiTheme_Panel(parent, F_E4_X, F_E4_Y, 1, UI_BADGE_H, UI_C_HOLD_CYAN, UI_RADIUS_CHIP);
    UiTheme_SetHidden(f_e4fill, true);
    f_e4mode = UiTheme_Badge(parent, F_E4_X, F_E4_Y, F_E4_W);
    lv_obj_set_style_bg_opa(f_e4mode, LV_OPA_TRANSP, 0);
    f_hold_w = 0;

    f_valid        = false;
    f_line_ok      = false;
    f_line_shown   = false;     /* 上面刚建好的下划线是隐藏的 */
}

void UiFreq_Update(const ui_model_t* model)
{
    if (f_hi == NULL || model == NULL)
    {
        return;
    }

    /* --- 主频率:拆成"前面"和"Hz 一组"两段 --- */
    char txt[24];
    UiFreq_FormatHz(model->disp_freq, txt, sizeof(txt));

    if (f_valid == false || strcmp(f_cache, txt) != 0 || f_step_cache != model->step_hz
            || f_lock_cache != model->freq_lock)
    {
        snprintf(f_cache, sizeof(f_cache), "%s", txt);
        f_step_cache = model->step_hz;
        f_lock_cache = model->freq_lock;

        const size_t len    = strlen(txt);
        const size_t hi_len = (len > 4) ? len - 4 : len;
        char hi[24];
        memcpy(hi, txt, hi_len);
        hi[hi_len] = '\0';

        UiTheme_LabelSet(f_hi, hi);
        UiTheme_LabelSet(f_lo, txt + hi_len);

        /* 锁频时整串变弱:看得清,但一眼知道"转了也不会动" */
        UiTheme_LabelColor(f_hi, model->freq_lock ? UI_C_MUTED : UI_C_TEXT);
        UiTheme_LabelColor(f_lo, model->freq_lock ? UI_C_DIM : UI_C_MUTED);

        lv_obj_update_layout(f_hi);
        lv_obj_set_x(f_lo, F_X + lv_obj_get_width(f_hi));
        lv_obj_update_layout(f_lo);

        f_line_ok = (model->freq_lock == false)
                 && place_step_line(txt, hi_len, step_digit(model->step_hz));
    }
    f_valid = true;

    /* --- 收发 + 功率 --- */
    if (model->tx_active)
    {
        UiTheme_BadgeSet(f_trx, "TX", UI_C_TX, UI_C_ON_FILL_TEXT);
    }
    else
    {
        UiTheme_BadgeSet(f_trx, "RX", UI_C_RAISED, UI_C_MUTED);
    }
    /* 功率徽章:业余段内低饱和蓝底 + 正文字;带外亮黄底 + 深色字(提醒别在这里发射) */
    if (model->in_ham_band)
    {
        UiTheme_BadgeSet(f_pwr, model->power_text, UI_C_MODE_SOFT, UI_C_TEXT);
    }
    else
    {
        UiTheme_BadgeSet(f_pwr, model->power_text, UI_C_OFFBAND, UI_C_ON_FILL_TEXT);
    }

    /* --- E4 编码器状态:调频率时写成 "STEP100Hz"(当前步进),其余写状态名;LabelSet/配色都带相等判断,不会白刷 --- */
    const uint8_t e4mode = ((unsigned)model->e4.mode < UI_E4_MODE_COUNT) ? (uint8_t)model->e4.mode
                                                                         : (uint8_t)UI_E4_MODE_NAV;
    {
        char e4txt[16];
        const char* e4text = k_e4_mode_style[e4mode].text;

        if (e4text == NULL)
        {
            snprintf(e4txt, sizeof(e4txt), "STEP%s", model->step_text);
            e4text = e4txt;
        }
        UiTheme_LabelSet(f_e4mode, e4text);
        UiTheme_LabelColor(f_e4mode, *k_e4_mode_style[e4mode].fg);
        UiTheme_BgColor(f_e4base, *k_e4_mode_style[e4mode].bg);
        UiTheme_BgColor(f_e4fill, *k_e4_mode_style[e4mode].fill);
    }

    /* --- 长按进度条:从"开始显示"到"触发长按"线性填满;宽度没变就不动控件 --- */
    {
        const int pm = (int)model->e4.hold_pm;
        int w = 0;

        if (pm > F_HOLD_SHOW_PM)
        {
            w = (F_E4_W * (pm - F_HOLD_SHOW_PM)) / (1000 - F_HOLD_SHOW_PM);
            w = (w < 1) ? 1 : ((w > F_E4_W) ? F_E4_W : w);
        }

        if (w != f_hold_w)
        {
            f_hold_w = w;
            if (w > 0)
            {
                lv_obj_set_width(f_e4fill, w);
            }
            UiTheme_SetHidden(f_e4fill, w == 0);
        }
    }

    /* --- 步进下划线:只在"编码器正在调频率"时显示,其余状态一律隐藏 --- */
    const bool line_show = f_line_ok && (e4mode == UI_E4_MODE_TUNE);
    if (line_show != f_line_shown)
    {
        f_line_shown = line_show;
        UiTheme_SetHidden(f_line, !line_show);
    }

    /*
     * --- 系统状态:"12.2V 3:4:32"。时分秒不补零,但每段固定占 2 格、不够用空格补,
     * 再配等宽字体,所以数字和冒号的位置不随值变化。整串固定 14 个字符:
     *   电压 5(" 9.8V" / "12.2V" / "--.-V")+ 空格 1 + 时间 8(" 3: 4:32";没有 RTC 时是 8 个空格)。
     * 没有读数时电压写 --.-V(门限见 F_SUPPLY_FLOOR_CV)。
     */
    {
        char sys[F_SYS_CHARS + 4];

        if (model->supply_cv >= F_SUPPLY_FLOOR_CV)
        {
            unsigned tenths = ((unsigned)model->supply_cv + 5U) / 10U;     /* 四舍五入到 0.1 V */
            if (tenths > 999U)
            {
                tenths = 999U;
            }
            snprintf(sys, sizeof(sys), "%2u.%uV ", tenths / 10U, tenths % 10U);
        }
        else
        {
            snprintf(sys, sizeof(sys), "--.-V ");
        }

        const size_t n = strlen(sys);
        if (model->rtc_valid)
        {
            snprintf(sys + n, sizeof(sys) - n, "%2u:%2u:%2u",
                     (unsigned)model->rtc_h, (unsigned)model->rtc_m, (unsigned)model->rtc_s);
        }
        else
        {
            snprintf(sys + n, sizeof(sys) - n, "        ");
        }
        UiTheme_LabelSet(f_sys, sys);
    }

    /* --- 副行 --- */
    UiTheme_BadgeSet(f_other_tag, model->vfo_b ? "A" : "B", UI_C_RAISED, UI_C_MUTED);

    if (model->other_freq != 0)
    {
        char other[24];
        UiFreq_FormatHz(model->other_freq, other, sizeof(other));
        UiTheme_LabelSet(f_other, other);
    }
    else
    {
        UiTheme_LabelSet(f_other, "---");
    }

    UiTheme_SetHidden(f_xvtr, model->transverter == false);
}

void UiFreq_Forget(void)
{
    f_hi = NULL;
}

