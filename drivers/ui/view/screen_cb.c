/**
 * @file screen_cb.c
 * @brief CB 模式整屏(原型)。见 screen_cb.h。
 *
 * 骨架沿用 SDR 主屏:顶部 E4 条、徽章行、主读数块、电平表、底栏 F1..F5 位置不变,
 * 只把"频率"换成"信道号",频谱区换成邻近信道条。
 *
 *     0 ┌──────────────────────────────────────────┐
 *       │▌SQUELCH  5 │ RFG │ NB  │ NB  │ NR       │  E4 选项条(CB 子集)          40
 *    40 │[CB][CEPT 40][FM]   [SCAN][DW][RGR][FAV][LOCK]│  徽章行                  20
 *    60 │┌────────────────────────────────────────┐│
 *       ││CH  ▄▄▄  ▄▄▄        [EMG][BUSY]  [ RX ] ││
 *       ││A  █   ██   █         27.185  MHz        ││  主读数:七段信道号 + 频率  100
 *       ││    ▀▀▀  ▀▀▀      B 09 27.065   PWR 4W  ││
 *   160 │S ▮▮▮▮▮▮▮▮▮▮▯▯┃▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯     S7   │  S 表 + 静噪门限标记          26
 *   186 │ [17] [18] [ 19 ] [20] [21]               │  邻近信道 + 活动条             34
 *   220 │ MENU │ METER │ FAV │ CH A │ TUNE         │  F1..F5                        20
 *   240 └──────────────────────────────────────────┘
 *
 * 绘制约束(和固件一致):LV_DRAW_SW_COMPLEX 关,没有三角形、圆角、渐变。
 * 七段数码管的六角形端头靠 5 层逐级收窄的矩形叠出来。
 */

#include "screen_cb.h"

#include <stdio.h>
#include <string.h>

#include "ui_theme.h"
#include "widget_fkeys.h"

/* ---------------------------------------------------------------- 配色 */

/** 模式专用色:只用于"当前是 CB 模式"的标识(徽章、过场卡片),不作他用。随主题变,见 ui_theme.c。 */
#define CB_C_APP        (ui_pal.cb_app)
/** SDR 模式的标识色:中性浅色,SDR 是"默认"模式。 */
#define SDR_C_APP       UI_C_TEXT

/** 七段数码管未点亮段的残影色:和面板只差一点点。 */
#define CB_C_SEG_GHOST  (ui_pal.seg_ghost)

/* ---------------------------------------------------------------- 版式 */

#define Y_E4        0
#define H_E4        40
#define Y_STAT      40
#define Y_HERO      60
#define H_HERO      100
#define Y_METER     160
#define H_METER     26
#define Y_NB        186
#define H_NB        34

/* 七段数码管 */
#define SEG_X       38
#define SEG_Y       (Y_HERO + 10)
#define SEG_DW      44          /* 单个数字宽 */
#define SEG_DH      80          /* 单个数字高 */
#define SEG_T       10          /* 笔画粗(偶数) */
#define SEG_GAP     12          /* 两位数字之间 */
#define SEG_W       (2 * SEG_DW + SEG_GAP)

/* 右栏 */
#define R_X         150
#define R_BADGE_Y   (Y_HERO + 8)
#define R_FREQ_Y    (Y_HERO + 30)
#define R_SUB_Y     (Y_HERO + 76)

/* S 表 */
#define M_X0        26          /* 左侧标签 "PO" 要 22 px,否则会折行画出框外 */
#define M_SEG_W     6
#define M_PITCH     8
#define M_BAR_Y     4
#define M_BAR_H     9
#define M_TICK_Y    12          /* 刻度字 12..25,不超出对象底边(H_METER = 26) */
#define M_W         (M_X0 + CB_METER_SEGS * M_PITCH + 10)   /* 右边多留 10 px 给 "+60" */
#define M_S9_SEG    18          /* 每个 S 单位 2 段;第 18 段 = S9 */

/* E4 条:和 SDR 的 widget_e4_bar 同一套几何(离边 4 px,格子 44 宽),设备状态不在这里 */
#define E4_SLOTS    4
#define E4_CARD_X   4
#define E4_CARD_W   118
#define E4_ITEM_Y   4
#define E4_ITEM_H   32
#define E4_CHIP_W   44
#define E4_CHIP_GAP 4
#define E4_CHIP_X0  (UI_SCREEN_W - 4 - E4_SLOTS * E4_CHIP_W - (E4_SLOTS - 1) * E4_CHIP_GAP)
/* 电压没有读数的门限,与 SDR 副行 widget_freq.c 的 F_SUPPLY_FLOOR_CV 一致 */
#define E4_SUPPLY_FLOOR_CV 500

/* 邻近信道 */
#define NB_CELL_W   58
#define NB_CELL_GAP 5
#define NB_X0       ((UI_SCREEN_W - CB_NEIGHBORS * NB_CELL_W - (CB_NEIGHBORS - 1) * NB_CELL_GAP) / 2)
#define NB_CELL_H   30
#define NB_TRACK_W  44

/* 徽章行旗标:只显示开着的,从右往左排 */
#define FLAG_N      5
#define FLAG_GAP    4

static const int16_t flag_w[FLAG_N] = { 38, 26, 32, 30, 38 };   /* SCAN DW RGR FAV LOCK */

/* E4 状态徽章:紧跟模式徽章,占 E4 条右下方的空白;旗标太多挤到它时让位(隐藏) */
#define E4S_X       (UI_MARGIN + 94 + 34 + 6)
#define E4S_W       60
#define E4S_HOLD_SHOW_PM 250    /* 和 SDR 一致:按住超过 ~170 ms 才出进度 */

/* 设备状态:紧跟 E4 状态徽章右边,同一行;旗标排到它右端以内就让位(隐藏) */
#define S_SYS_X     (E4S_X + E4S_W + 6)
#define S_SYS_W     66          /* " 9.8V  3:04" 11 字符 × 6 px(12 px 等宽) */

/* 颜色存调色板字段的地址(UI_C_* 随主题变,不是常量),用时取值 */
static const struct
{
    const char*     text;
    const uint32_t* bg;
    const uint32_t* fg;
    const uint32_t* fill;
} e4s_style[UI_E4_MODE_COUNT] = {
    [UI_E4_MODE_NAV]      = { "E4 NAV", &UI_C_FOCUS_BG, &UI_C_FOCUS_TEXT,   &UI_C_HOLD_CYAN },
    [UI_E4_MODE_SET]      = { "E4 SET", &UI_C_FOCUS_BG, &UI_C_FOCUS_TEXT,   &UI_C_HOLD_CYAN },
    [UI_E4_MODE_TUNE]     = { "E4 CH",  &UI_C_RAISED,   &UI_C_VFO,          &UI_C_HOLD_DARK },   /* 旋钮 = 选信道 */
    [UI_E4_MODE_BW]       = { "BW ADJ", &UI_C_ADJ,      &UI_C_ON_FILL_TEXT, &UI_C_HOLD_AMBER },
    [UI_E4_MODE_SPAN]     = { "SPAN",   &UI_C_ADJ,      &UI_C_ON_FILL_TEXT, &UI_C_HOLD_AMBER },
    [UI_E4_MODE_MENU_NAV] = { "MNU NAV", &UI_C_FOCUS_BG, &UI_C_FOCUS_TEXT,  &UI_C_HOLD_CYAN },
    [UI_E4_MODE_MENU_SET] = { "MNU SET", &UI_C_ADJ,      &UI_C_ON_FILL_TEXT, &UI_C_HOLD_AMBER },
};

/* ---------------------------------------------------------------- 状态 */

typedef struct
{
    lv_obj_t* scr;

    /* E4 */
    lv_obj_t* e4_card;
    lv_obj_t* e4_name;
    lv_obj_t* e4_value;
    lv_obj_t* e4_chip[E4_SLOTS];
    lv_obj_t* e4_chip_short[E4_SLOTS];
    lv_obj_t* e4_chip_val[E4_SLOTS];
    lv_obj_t* sys;          /* 状态行:E4 状态徽章右侧的电压 + 时间 */

    /* 徽章行 */
    lv_obj_t* b_app;
    lv_obj_t* b_region;
    lv_obj_t* b_mode;
    lv_obj_t* b_flag[FLAG_N];
    lv_obj_t* b_e4base;     /* E4 状态徽章:底色 → 长按进度填充 → 文字(和 SDR 的 widget_freq 同一套) */
    lv_obj_t* b_e4fill;
    lv_obj_t* b_e4mode;
    int16_t   e4_hold_w;

    /* 主读数 */
    lv_obj_t* seg;
    lv_obj_t* reg_badge;
    lv_obj_t* b_emg;
    lv_obj_t* b_busy;
    lv_obj_t* b_trx;
    lv_obj_t* freq;
    lv_obj_t* freq_unit;
    lv_obj_t* sub_badge;
    lv_obj_t* sub_text;
    lv_obj_t* pwr_val;

    /* S 表 */
    lv_obj_t* meter;
    lv_obj_t* m_read;

    /* 邻近信道 */
    lv_obj_t* nb_cell[CB_NEIGHBORS];
    lv_obj_t* nb_num[CB_NEIGHBORS];
    lv_obj_t* nb_fill[CB_NEIGHBORS];

    ui_fkeys_t fk;

    /* 自绘对象的状态缓存(变了才置脏) */
    uint8_t  seg_ch;
    uint32_t seg_color;
    bool     m_tx;
    uint8_t  m_lit;
    uint8_t  m_sql;
    bool     m_sql_adj;
    bool     m_busy;
} CbScreen;

static CbScreen cb;

/* ---------------------------------------------------------------- 工具 */

static void cb_rect(lv_layer_t* layer, int32_t x, int32_t y, int32_t w, int32_t h, lv_color_t c)
{
    if (w <= 0 || h <= 0)
    {
        return;
    }
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = c;
    d.bg_opa   = LV_OPA_COVER;

    const lv_area_t a = { x, y, x + w - 1, y + h - 1 };
    lv_draw_rect(layer, &d, &a);
}

static void cb_text(lv_layer_t* layer, int32_t x, int32_t y, int32_t w, const char* txt,
                    lv_color_t c, lv_text_align_t align)
{
    lv_draw_label_dsc_t d;
    lv_draw_label_dsc_init(&d);
    d.font  = UI_FONT_TINY;
    d.color = c;
    d.align = align;
    d.text  = txt;      /* 只传静态串:绘制任务稍后才执行 */

    const lv_area_t a = { x, y, x + w - 1, y + 13 };
    lv_draw_label(layer, &d, &a);
}

static bool cb_is_numeric(const char* s)
{
    if (s == NULL || *s == '\0')
    {
        return false;
    }
    for (; *s != '\0'; s++)
    {
        if (!((*s >= '0' && *s <= '9') || *s == '+' || *s == '-' || *s == '.' || *s == ' '))
        {
            return false;
        }
    }
    return true;
}

/* ---------------------------------------------------------- 七段数码管 */

/*
 * 段位:bit0..6 = a b c d e f g
 *
 *      aaa
 *     f   b
 *      ggg
 *     e   c
 *      ddd
 */
static const uint8_t seg_digit[10] =
{
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F,
};

/**
 * @brief 画一段:中心线 [l0, l1] 沿长轴,粗 SEG_T,两端是尖头。
 *
 * 用 5 层矩形叠:第 j 层厚 2(j+1)、两端各缩进 j,合起来就是两端收尖的六角形。
 */
static void seg_bar(lv_layer_t* layer, bool horiz, int32_t l0, int32_t l1, int32_t c, lv_color_t col)
{
    const int32_t half = SEG_T / 2;
    for (int32_t j = 0; j < half; j++)
    {
        const int32_t a0 = l0 + j;
        const int32_t len = (l1 - j) - a0 + 1;
        const int32_t th = 2 * (j + 1);
        if (horiz)
        {
            cb_rect(layer, a0, c - (j + 1), len, th, col);
        }
        else
        {
            cb_rect(layer, c - (j + 1), a0, th, len, col);
        }
    }
}

static void seg_draw_digit(lv_layer_t* layer, int32_t x, int32_t y, int digit,
                           lv_color_t on, lv_color_t ghost)
{
    const uint8_t bits = (digit >= 0 && digit <= 9) ? seg_digit[digit] : 0;
    const int32_t h2 = SEG_T / 2;

    /* 长轴端点:两段的尖头在角上对顶,中间留 2 px 缝 */
    const int32_t hx0 = x + h2 + 1, hx1 = x + SEG_DW - 1 - h2 - 1;
    const int32_t yt = y + h2, ym = y + SEG_DH / 2, yb = y + SEG_DH - 1 - h2;
    const int32_t xl = x + h2, xr = x + SEG_DW - 1 - h2;

    seg_bar(layer, true,  hx0, hx1, yt, (bits & 0x01) ? on : ghost);           /* a */
    seg_bar(layer, false, yt + 1, ym - 1, xr, (bits & 0x02) ? on : ghost);     /* b */
    seg_bar(layer, false, ym + 1, yb - 1, xr, (bits & 0x04) ? on : ghost);     /* c */
    seg_bar(layer, true,  hx0, hx1, yb, (bits & 0x08) ? on : ghost);           /* d */
    seg_bar(layer, false, ym + 1, yb - 1, xl, (bits & 0x10) ? on : ghost);     /* e */
    seg_bar(layer, false, yt + 1, ym - 1, xl, (bits & 0x20) ? on : ghost);     /* f */
    seg_bar(layer, true,  hx0, hx1, ym, (bits & 0x40) ? on : ghost);           /* g */
}

static void seg_draw_cb(lv_event_t* e)
{
    lv_layer_t* layer = lv_event_get_layer(e);
    lv_obj_t* obj = lv_event_get_target_obj(e);
    lv_area_t c;
    lv_obj_get_coords(obj, &c);

    const lv_color_t on = lv_color_hex(cb.seg_color);
    const lv_color_t ghost = lv_color_hex(CB_C_SEG_GHOST);

    /* 两位都显示,个位数补 0(现代 CB 机的惯例:"09") */
    seg_draw_digit(layer, c.x1, c.y1, (cb.seg_ch / 10) % 10, on, ghost);
    seg_draw_digit(layer, c.x1 + SEG_DW + SEG_GAP, c.y1, cb.seg_ch % 10, on, ghost);
}

/* ---------------------------------------------------------------- S 表 */

typedef struct
{
    uint8_t     seg;
    const char* txt;
    bool        over;
} CbTick;

static const CbTick ticks_s[] =
{
    { 2, "1", false }, { 6, "3", false }, { 10, "5", false }, { 14, "7", false },
    { 18, "9", false }, { 22, "+20", true }, { 26, "+40", true }, { 30, "+60", true },
};

static const CbTick ticks_po[] =
{
    { 7, "1W", false }, { 15, "2W", false }, { 22, "3W", false }, { 30, "4W", false },
};

static void meter_draw_cb(lv_event_t* e)
{
    lv_layer_t* layer = lv_event_get_layer(e);
    lv_obj_t* obj = lv_event_get_target_obj(e);
    lv_area_t c;
    lv_obj_get_coords(obj, &c);

    const lv_color_t c_line  = lv_color_hex(UI_C_LINE);
    const lv_color_t c_text  = lv_color_hex(UI_C_TEXT);
    const lv_color_t c_muted = lv_color_hex(UI_C_MUTED);
    const lv_color_t c_dim   = lv_color_hex(UI_C_DIM);
    const lv_color_t c_good  = lv_color_hex(UI_C_GOOD);
    const lv_color_t c_tx    = lv_color_hex(UI_C_TX);

    const CbTick* ticks = cb.m_tx ? ticks_po : ticks_s;
    const size_t n = cb.m_tx ? sizeof(ticks_po) / sizeof(ticks_po[0])
                             : sizeof(ticks_s) / sizeof(ticks_s[0]);

    cb_text(layer, c.x1, c.y1 + M_BAR_Y - 3, M_X0 - 3, cb.m_tx ? "PO" : "S", c_muted,
            LV_TEXT_ALIGN_RIGHT);

    for (size_t i = 0; i < n; i++)
    {
        const int32_t cx = c.x1 + M_X0 + (ticks[i].seg - 1) * M_PITCH + M_SEG_W / 2;
        cb_text(layer, cx - 15, c.y1 + M_TICK_Y, 30, ticks[i].txt,
                ticks[i].over ? c_good : c_dim, LV_TEXT_ALIGN_CENTER);
    }

    for (uint8_t s = 0; s < CB_METER_SEGS; s++)
    {
        lv_color_t col;
        const bool lit = s < cb.m_lit;
        if (cb.m_tx)
        {
            col = lit ? c_tx : c_line;
        }
        else if (lit)
        {
            /* 静噪关着(没信号)时整条压暗:有读数,但"门没开" */
            const lv_color_t base = (s >= M_S9_SEG) ? c_good : c_text;
            col = cb.m_busy ? base : lv_color_mix(base, c_line, LV_OPA_40);
        }
        else
        {
            col = (s >= M_S9_SEG) ? lv_color_mix(c_good, c_line, LV_OPA_20) : c_line;
        }
        cb_rect(layer, c.x1 + M_X0 + s * M_PITCH, c.y1 + M_BAR_Y, M_SEG_W, M_BAR_H, col);
    }

    /* 静噪门限:段与段之间的一根竖线,调的时候变琥珀 */
    if (!cb.m_tx && cb.m_sql > 0)
    {
        const int32_t x = c.x1 + M_X0 + cb.m_sql * M_PITCH - 2;
        const lv_color_t mk = cb.m_sql_adj ? lv_color_hex(UI_C_ADJ) : c_muted;
        cb_rect(layer, x - 1, c.y1 + M_BAR_Y - 3, 2, M_BAR_H + 6, mk);
        cb_rect(layer, x - 2, c.y1 + M_BAR_Y - 3, 4, 2, mk);   /* 顶端小帽,找得到 */
    }
}

/* ---------------------------------------------------------------- 创建 */

static void create_e4(lv_obj_t* p)
{
    UiTheme_Box(p, 0, Y_E4, UI_SCREEN_W, H_E4, UI_C_PANEL);

    /* 和 SDR 的 widget_e4_bar 同一套:卡片 PANEL 圆角,族色竖条用左边框(跟着圆角走) */
    cb.e4_card = UiTheme_Panel(p, E4_CARD_X, Y_E4 + E4_ITEM_Y, E4_CARD_W, E4_ITEM_H,
                               UI_C_FOCUS_BG, UI_RADIUS_PANEL);
    lv_obj_set_style_border_side(cb.e4_card, LV_BORDER_SIDE_LEFT, 0);
    lv_obj_set_style_border_opa(cb.e4_card, LV_OPA_COVER, 0);
    /* 文字位置和 SDR 卡片一致:左右内边距 7,名称 y=2,数值 y=13 */
    cb.e4_name = UiTheme_Label(cb.e4_card, 7, 2, E4_CARD_W - 14, UI_C_FOCUS_TEXT);
    lv_obj_set_style_text_font(cb.e4_name, UI_FONT_TINY, 0);
    lv_label_set_long_mode(cb.e4_name, LV_LABEL_LONG_DOT);
    cb.e4_value = UiTheme_Label(cb.e4_card, 7, 13, E4_CARD_W - 14, UI_C_TEXT);
    lv_obj_set_style_text_font(cb.e4_value, UI_FONT_MID, 0);
    lv_label_set_long_mode(cb.e4_value, LV_LABEL_LONG_CLIP);

    for (int i = 0; i < E4_SLOTS; i++)
    {
        const int x = E4_CHIP_X0 + i * (E4_CHIP_W + E4_CHIP_GAP);
        cb.e4_chip[i] = UiTheme_Panel(p, x, Y_E4 + E4_ITEM_Y, E4_CHIP_W, E4_ITEM_H,
                                      UI_C_RAISED, UI_RADIUS_CHIP);

        cb.e4_chip_short[i] = UiTheme_Label(cb.e4_chip[i], 0, 1, E4_CHIP_W, UI_C_MUTED);
        lv_obj_set_style_text_font(cb.e4_chip_short[i], UI_FONT_TINY, 0);
        lv_obj_set_style_text_align(cb.e4_chip_short[i], LV_TEXT_ALIGN_CENTER, 0);

        cb.e4_chip_val[i] = UiTheme_Label(cb.e4_chip[i], 0, 17, E4_CHIP_W, UI_C_TEXT);
        lv_obj_set_style_text_align(cb.e4_chip_val[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_long_mode(cb.e4_chip_val[i], LV_LABEL_LONG_CLIP);
    }
}

static void create_status(lv_obj_t* p)
{
    const int y = Y_STAT + 2;
    cb.b_app    = UiTheme_Badge(p, UI_MARGIN, y, 26);
    cb.b_region = UiTheme_Badge(p, UI_MARGIN + 30, y, 60);
    cb.b_mode   = UiTheme_Badge(p, UI_MARGIN + 94, y, 34);

    for (int i = 0; i < FLAG_N; i++)
    {
        cb.b_flag[i] = UiTheme_Badge(p, 0, y, flag_w[i]);
    }

    /* E4 状态徽章:三层,自下而上:底色 → 进度填充 → 文字 */
    cb.b_e4base = UiTheme_Panel(p, E4S_X, y, E4S_W, UI_BADGE_H, UI_C_RAISED, UI_RADIUS_CHIP);
    cb.b_e4fill = UiTheme_Panel(p, E4S_X, y, 1, UI_BADGE_H, UI_C_HOLD_CYAN, UI_RADIUS_CHIP);
    UiTheme_SetHidden(cb.b_e4fill, true);
    cb.b_e4mode = UiTheme_Badge(p, E4S_X, y, E4S_W);
    lv_obj_set_style_bg_opa(cb.b_e4mode, LV_OPA_TRANSP, 0);
    cb.e4_hold_w = 0;

    /* 设备状态:和 E4 徽章同一行,字高 13 在 16 px 的徽章行里居中 */
    cb.sys = UiTheme_Label(p, S_SYS_X, y + 1, S_SYS_W, UI_C_MUTED);
    lv_obj_set_style_text_font(cb.sys, UI_FONT_E4CHIP, 0);
    lv_label_set_text(cb.sys, "");
}

static void create_hero(lv_obj_t* p)
{
    UiTheme_Panel(p, UI_MARGIN, Y_HERO + 2, UI_SCREEN_W - 2 * UI_MARGIN, H_HERO - 4,
                  UI_C_PANEL, UI_RADIUS_PANEL);

    lv_obj_t* ch = UiTheme_Label(p, 12, SEG_Y, 24, UI_C_MUTED);
    lv_label_set_text(ch, "CH");

    cb.reg_badge = UiTheme_Badge(p, 12, SEG_Y + 22, 20);

    cb.seg = lv_obj_create(p);
    lv_obj_remove_style_all(cb.seg);
    lv_obj_set_scrollable(cb.seg, false);
    lv_obj_set_pos(cb.seg, SEG_X, SEG_Y);
    lv_obj_set_size(cb.seg, SEG_W, SEG_DH);
    lv_obj_add_event_cb(cb.seg, seg_draw_cb, LV_EVENT_DRAW_MAIN, NULL);
    cb.seg_ch = 0xFF;

    /* 右栏第一行:EMG / BUSY / RX-TX,右对齐 */
    const int rx = UI_SCREEN_W - UI_MARGIN - 6 - 40;
    cb.b_trx  = UiTheme_Badge(p, rx, R_BADGE_Y, 40);
    cb.b_busy = UiTheme_Badge(p, rx - 4 - 40, R_BADGE_Y, 40);
    cb.b_emg  = UiTheme_Badge(p, rx - 8 - 80, R_BADGE_Y, 40);

    /* 频率:复用 SDR 主频率的 36 px 等宽数字字体 */
    cb.freq = UiTheme_Label(p, R_X, R_FREQ_Y, 128, UI_C_TEXT);
    lv_obj_set_style_text_font(cb.freq, UI_FONT_FREQ, 0);
    lv_obj_set_style_text_align(cb.freq, LV_TEXT_ALIGN_RIGHT, 0);
    cb.freq_unit = UiTheme_Label(p, R_X + 132, R_FREQ_Y + 20, 30, UI_C_MUTED);
    lv_obj_set_style_text_font(cb.freq_unit, UI_FONT_TINY, 0);
    lv_label_set_text(cb.freq_unit, "MHz");

    /* 副行:另一个信道寄存器 + 功率 */
    cb.sub_badge = UiTheme_Badge(p, R_X + 6, R_SUB_Y, 16);
    cb.sub_text = UiTheme_Label(p, R_X + 26, R_SUB_Y, 78, UI_C_MUTED);
    lv_obj_t* pwr = UiTheme_Label(p, 249, R_SUB_Y + 2, 30, UI_C_DIM);
    lv_obj_set_style_text_font(pwr, UI_FONT_TINY, 0);
    lv_label_set_text(pwr, "PWR");
    cb.pwr_val = UiTheme_Label(p, 284, R_SUB_Y, UI_SCREEN_W - UI_MARGIN - 6 - 284, UI_C_TEXT);
    lv_obj_set_style_text_align(cb.pwr_val, LV_TEXT_ALIGN_RIGHT, 0);
}

static void create_meter(lv_obj_t* p)
{
    cb.meter = lv_obj_create(p);
    lv_obj_remove_style_all(cb.meter);
    lv_obj_set_scrollable(cb.meter, false);
    lv_obj_set_pos(cb.meter, 0, Y_METER);
    lv_obj_set_size(cb.meter, M_W, H_METER);
    lv_obj_add_event_cb(cb.meter, meter_draw_cb, LV_EVENT_DRAW_MAIN, NULL);
    cb.m_lit = 0xFF;

    cb.m_read = UiTheme_Label(p, M_W, Y_METER + 1, UI_SCREEN_W - M_W - 2 - UI_MARGIN, UI_C_TEXT);
    lv_obj_set_style_text_align(cb.m_read, LV_TEXT_ALIGN_RIGHT, 0);
}

static void create_neighbors(lv_obj_t* p)
{
    for (int i = 0; i < CB_NEIGHBORS; i++)
    {
        const int x = NB_X0 + i * (NB_CELL_W + NB_CELL_GAP);
        cb.nb_cell[i] = UiTheme_Panel(p, x, Y_NB + 2, NB_CELL_W, NB_CELL_H, UI_C_PANEL, UI_RADIUS_CHIP);

        cb.nb_num[i] = UiTheme_Label(cb.nb_cell[i], 0, 3, NB_CELL_W, UI_C_MUTED);
        lv_obj_set_style_text_align(cb.nb_num[i], LV_TEXT_ALIGN_CENTER, 0);

        const int tx = (NB_CELL_W - NB_TRACK_W) / 2;
        UiTheme_Box(cb.nb_cell[i], tx, 22, NB_TRACK_W, 4, UI_C_LINE);
        cb.nb_fill[i] = UiTheme_Box(cb.nb_cell[i], tx, 22, 0, 4, UI_C_GOOD);
    }
}

lv_obj_t* UiScreenCb_Create(void)
{
    if (cb.scr != NULL)
    {
        return cb.scr;
    }

    cb.scr = lv_obj_create(NULL);
    lv_obj_remove_style_all(cb.scr);
    lv_obj_set_scrollable(cb.scr, false);
    lv_obj_set_style_bg_opa(cb.scr, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(cb.scr, lv_color_hex(UI_C_BG), 0);

    create_e4(cb.scr);
    create_status(cb.scr);
    create_hero(cb.scr);
    create_meter(cb.scr);
    create_neighbors(cb.scr);
    UiFkeys_Init(&cb.fk, cb.scr);

    return cb.scr;
}

void UiScreenCb_Destroy(void)
{
    if (cb.scr != NULL)
    {
        lv_obj_delete(cb.scr);
    }
    memset(&cb, 0, sizeof(cb));
}

/* ---------------------------------------------------------------- 刷新 */

/**
 * @brief 状态行设备状态:电压与 RTC 时间,一行。
 *
 * 电压同 SDR 副行(widget_freq.c 的 f_sys):" 9.8V" / "12.2V",没有读数写 "--.-V"。
 * 时间只到分(" 3:04"),省出宽度放进状态行;没有 RTC 时只显示电压。
 */
static void update_sys(const ui_cb_view_t* v)
{
    char volt[8];
    char buf[16];

    if (v->supply_cv >= E4_SUPPLY_FLOOR_CV)
    {
        unsigned tenths = ((unsigned)v->supply_cv + 5U) / 10U;     /* 四舍五入到 0.1 V */
        if (tenths > 999U)
        {
            tenths = 999U;
        }
        snprintf(volt, sizeof(volt), "%2u.%uV", tenths / 10U, tenths % 10U);
    }
    else
    {
        snprintf(volt, sizeof(volt), "--.-V");
    }

    if (v->rtc_valid)
    {
        snprintf(buf, sizeof(buf), "%s %2u:%02u", volt, (unsigned)v->rtc_h, (unsigned)v->rtc_m);
    }
    else
    {
        snprintf(buf, sizeof(buf), "%s", volt);
    }
    UiTheme_LabelSet(cb.sys, buf);
}

static void update_e4(const ui_cb_view_t* v)
{
    if (v->e4_count == 0)
    {
        return;
    }
    const cb_e4_item_t* cur = &v->e4[v->e4_cursor % v->e4_count];
    const uint32_t cat = UiTheme_CatColor(cur->cat);

    UiTheme_BgColor(cb.e4_card, v->e4_adjusting ? UI_C_ADJ : UI_C_FOCUS_BG);
    /* NAV:左侧 2 px 族色边框;SET:整块琥珀,边框去掉。只在真变了时改(避免每帧置脏) */
    const int32_t bw = v->e4_adjusting ? 0 : 2;
    if (lv_obj_get_style_border_width(cb.e4_card, 0) != bw)
    {
        lv_obj_set_style_border_width(cb.e4_card, bw, 0);
    }
    if (lv_color_to_u32(lv_obj_get_style_border_color(cb.e4_card, 0)) != lv_color_to_u32(lv_color_hex(cat)))
    {
        lv_obj_set_style_border_color(cb.e4_card, lv_color_hex(cat), 0);
    }
    UiTheme_LabelColor(cb.e4_name, v->e4_adjusting ? UI_C_ON_FILL_TEXT : UI_C_FOCUS_TEXT);
    UiTheme_LabelColor(cb.e4_value, v->e4_adjusting ? UI_C_ON_FILL_TEXT : UI_C_TEXT);
    /* 名称全大写做标题,和 SDR 卡片同一规则 */
    char name[24];
    size_t n = 0;
    for (const char* s = cur->long_name; s != NULL && *s != '\0' && n < sizeof(name) - 1; s++)
    {
        name[n++] = (*s >= 'a' && *s <= 'z') ? (char)(*s - 'a' + 'A') : *s;
    }
    name[n] = '\0';
    UiTheme_LabelSet(cb.e4_name, name);
    UiTheme_LabelSet(cb.e4_value, cur->value);

    for (int i = 0; i < E4_SLOTS; i++)
    {
        const cb_e4_item_t* it = &v->e4[(v->e4_cursor + 1 + i) % v->e4_count];
        UiTheme_BgColor(cb.e4_chip[i], UiTheme_CatColorSoft(it->cat));
        UiTheme_LabelColor(cb.e4_chip_short[i], UiTheme_CatColor(it->cat));
        UiTheme_LabelSet(cb.e4_chip_short[i], it->short_name);

        const bool num = cb_is_numeric(it->value) || strcmp(it->value, "ON") == 0
                         || strcmp(it->value, "OFF") == 0;
        const lv_font_t* f = num ? UI_FONT_E4NUM : UI_FONT_E4CHIP;
        if (lv_obj_get_style_text_font(cb.e4_chip_val[i], 0) != f)
        {
            lv_obj_set_style_text_font(cb.e4_chip_val[i], f, 0);
            lv_obj_set_y(cb.e4_chip_val[i], num ? 17 : 18);
        }
        UiTheme_LabelSet(cb.e4_chip_val[i], it->value);
    }
}

/** 开着的旗标从右边距往左排;关着的隐藏。返回下一个旗标的右端。 */
static int32_t flag(int i, int32_t right, const char* txt, bool on)
{
    lv_obj_t* b = cb.b_flag[i];
    UiTheme_SetHidden(b, !on);
    if (!on)
    {
        return right;
    }
    UiTheme_BadgeSet(b, txt, UI_C_VFO, UI_C_ON_FILL_TEXT);
    const int32_t x = right - flag_w[i];
    if (lv_obj_get_x(b) != x)
    {
        lv_obj_set_x(b, x);
    }
    return x - FLAG_GAP;
}

static void update_status(const ui_cb_view_t* v)
{
    UiTheme_BadgeSet(cb.b_app, "CB", CB_C_APP, UI_C_ON_FILL_TEXT);
    UiTheme_BadgeSet(cb.b_region, v->region_text ? v->region_text : "", UI_C_BAND, UI_C_ON_FILL_TEXT);
    UiTheme_BadgeSet(cb.b_mode, v->mode_text ? v->mode_text : "", UI_C_MODE, UI_C_ON_FILL_TEXT);

    int32_t r = UI_SCREEN_W - UI_MARGIN;
    r = flag(4, r, "LOCK", v->lock);
    r = flag(3, r, "FAV", v->favorite);
    r = flag(2, r, "RGR", v->roger);
    r = flag(1, r, "DW", v->dual_watch);
    r = flag(0, r, "SCAN", v->scan);

    /* E4 状态徽章:旗标排到它的右端以内就整个让位 */
    const bool e4s_show = (r + FLAG_GAP) >= (E4S_X + E4S_W + FLAG_GAP);
    UiTheme_SetHidden(cb.b_e4base, !e4s_show);
    UiTheme_SetHidden(cb.b_e4mode, !e4s_show);
    /* 设备状态排在 E4 徽章右边:旗标排到它右端以内就让位 */
    UiTheme_SetHidden(cb.sys, !((r + FLAG_GAP) >= (S_SYS_X + S_SYS_W + FLAG_GAP)));
    const unsigned m = ((unsigned)v->e4_mode < UI_E4_MODE_COUNT) ? (unsigned)v->e4_mode : (unsigned)UI_E4_MODE_NAV;
    UiTheme_LabelSet(cb.b_e4mode, e4s_style[m].text);
    UiTheme_LabelColor(cb.b_e4mode, *e4s_style[m].fg);
    UiTheme_BgColor(cb.b_e4base, *e4s_style[m].bg);
    UiTheme_BgColor(cb.b_e4fill, *e4s_style[m].fill);

    /* 长按进度:宽度没变就不动控件 */
    int w = 0;
    if (e4s_show && (int)v->e4_hold_pm > E4S_HOLD_SHOW_PM)
    {
        w = (E4S_W * ((int)v->e4_hold_pm - E4S_HOLD_SHOW_PM)) / (1000 - E4S_HOLD_SHOW_PM);
        w = (w < 1) ? 1 : ((w > E4S_W) ? E4S_W : w);
    }
    if (w != cb.e4_hold_w)
    {
        cb.e4_hold_w = (int16_t)w;
        if (w > 0)
        {
            lv_obj_set_width(cb.b_e4fill, w);
        }
        UiTheme_SetHidden(cb.b_e4fill, w == 0);
    }
}

static void update_hero(const ui_cb_view_t* v)
{
    const uint32_t col = v->tx ? ui_pal.seg_on_tx : ui_pal.seg_on_vfo;
    if (cb.seg_ch != v->channel || cb.seg_color != col)
    {
        cb.seg_ch = v->channel;
        cb.seg_color = col;
        lv_obj_invalidate(cb.seg);
    }

    UiTheme_BadgeSet(cb.reg_badge, v->reg_b ? "B" : "A", UI_C_RAISED, UI_C_VFO);

    if (v->tx)
    {
        UiTheme_BadgeSet(cb.b_trx, "TX", UI_C_TX, UI_C_ON_FILL_TEXT);
    }
    else
    {
        UiTheme_BadgeSet(cb.b_trx, "RX", UI_C_RAISED, UI_C_MUTED);
    }

    UiTheme_SetHidden(cb.b_busy, v->tx || !v->busy);
    UiTheme_BadgeSet(cb.b_busy, "BUSY", UI_C_GOOD, UI_C_ON_FILL_TEXT);
    UiTheme_SetHidden(cb.b_emg, !v->emergency);
    UiTheme_BadgeSet(cb.b_emg, "EMG", UI_C_RAISED, UI_C_TX);

    char buf[24];
    snprintf(buf, sizeof(buf), "%u.%03u", (unsigned)(v->freq_hz / 1000000U),
             (unsigned)((v->freq_hz / 1000U) % 1000U));
    UiTheme_LabelSet(cb.freq, buf);
    UiTheme_LabelColor(cb.freq, v->tx ? UI_C_TX : UI_C_TEXT);

    /* 双守时副行写 DW,其余时候是另一个寄存器 */
    UiTheme_BadgeSet(cb.sub_badge, v->reg_b ? "A" : "B", UI_C_RAISED, v->dual_watch ? UI_C_VFO : UI_C_DIM);
    snprintf(buf, sizeof(buf), "%02u  %u.%03u", (unsigned)v->other_channel,
             (unsigned)(v->other_freq_hz / 1000000U), (unsigned)((v->other_freq_hz / 1000U) % 1000U));
    UiTheme_LabelSet(cb.sub_text, buf);
    UiTheme_LabelColor(cb.sub_text, v->dual_watch ? UI_C_TEXT : UI_C_MUTED);

    UiTheme_LabelSet(cb.pwr_val, v->power_text);
}

static void update_meter(const ui_cb_view_t* v)
{
    const uint8_t lit = v->tx ? v->po_seg : v->s_seg;
    if (cb.m_tx != v->tx || cb.m_lit != lit || cb.m_sql != v->sql_seg
        || cb.m_sql_adj != v->sql_adjusting || cb.m_busy != v->busy)
    {
        cb.m_tx = v->tx;
        cb.m_lit = lit;
        cb.m_sql = v->sql_seg;
        cb.m_sql_adj = v->sql_adjusting;
        cb.m_busy = v->busy;
        lv_obj_invalidate(cb.meter);
    }

    const char* t = v->tx ? v->po_text : v->s_text;
    UiTheme_LabelSet(cb.m_read, t ? t : "");
    UiTheme_LabelColor(cb.m_read, v->tx ? UI_C_TX : (v->busy ? UI_C_TEXT : UI_C_DIM));
}

static void update_neighbors(const ui_cb_view_t* v)
{
    char buf[8];
    for (int i = 0; i < CB_NEIGHBORS; i++)
    {
        const cb_neighbor_t* n = &v->nb[i];
        const bool cur = (i == CB_NEIGHBORS / 2);
        const bool active = n->level >= 25;

        UiTheme_BgColor(cb.nb_cell[i], cur ? UI_C_VFO_SOFT : UI_C_PANEL);
        snprintf(buf, sizeof(buf), "%02u", (unsigned)n->channel);
        UiTheme_LabelSet(cb.nb_num[i], buf);
        UiTheme_LabelColor(cb.nb_num[i], cur ? UI_C_VFO : (active ? UI_C_TEXT : UI_C_DIM));

        const int32_t w = (int32_t)n->level * NB_TRACK_W / 100;
        if (lv_obj_get_width(cb.nb_fill[i]) != w)
        {
            lv_obj_set_width(cb.nb_fill[i], w);
        }
        UiTheme_BgColor(cb.nb_fill[i], v->tx && cur ? UI_C_TX : UI_C_GOOD);
    }
}

void UiScreenCb_Update(const ui_cb_view_t* v)
{
    if (cb.scr == NULL || v == NULL)
    {
        return;
    }
    update_e4(v);
    update_sys(v);
    update_status(v);
    update_hero(v);
    update_meter(v);
    update_neighbors(v);

    for (uint8_t i = 0; i < UI_MODEL_FBUTTON_COUNT; i++)
    {
        UiFkeys_SetKey(&cb.fk, i, v->fkey_text[i], v->fkey_state[i]);
    }
}

/* ---------------------------------------------------------- 过场卡片 */

#define CARD_W      240
#define CARD_H      104
#define TAB_W       96
#define TAB_H       24

static lv_obj_t* card;

void UiModeCard_Hide(void)
{
    if (card != NULL)
    {
        lv_obj_delete(card);
        card = NULL;
    }
}

static void card_tab(lv_obj_t* p, int x, const char* txt, bool active, uint32_t app)
{
    lv_obj_t* t = UiTheme_Badge(p, x, 12, TAB_W);
    lv_obj_set_height(t, TAB_H);
    lv_obj_set_style_text_font(t, UI_FONT_SMALL, 0);
    lv_obj_set_style_pad_top(t, 4, 0);
    UiTheme_BadgeSet(t, txt, active ? app : UI_C_RAISED, active ? UI_C_ON_FILL_TEXT : UI_C_DIM);
}

void UiModeCard_Show(ui_app_mode_t mode, const char* detail)
{
    UiModeCard_Hide();

    const bool is_cb = (mode == UI_APP_CB);
    const uint32_t app = is_cb ? CB_C_APP : SDR_C_APP;

    card = UiTheme_Panel(lv_layer_top(), (UI_SCREEN_W - CARD_W) / 2, (UI_SCREEN_H - CARD_H) / 2,
                         CARD_W, CARD_H, UI_C_PANEL, UI_RADIUS_PANEL);
    lv_obj_set_style_border_width(card, 2, 0);
    lv_obj_set_style_border_color(card, lv_color_hex(app), 0);
    lv_obj_set_style_border_opa(card, LV_OPA_COVER, 0);

    /* 两个页签同时出现:用户每次切换都看到"一共两种模式,现在在哪一边" */
    const int gap = 8;
    const int x0 = (CARD_W - 2 * TAB_W - gap) / 2 - 2;
    card_tab(card, x0, "SDR", !is_cb, app);
    card_tab(card, x0 + TAB_W + gap, "CB", is_cb, app);

    lv_obj_t* d = UiTheme_Label(card, 0, 46, CARD_W - 4, UI_C_TEXT);
    lv_obj_set_style_text_font(d, UI_FONT_MID, 0);
    lv_obj_set_style_text_align(d, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(d, detail ? detail : "");

    lv_obj_t* h = UiTheme_Label(card, 0, 78, CARD_W - 4, UI_C_DIM);
    lv_obj_set_style_text_font(h, UI_FONT_TINY, 0);
    lv_obj_set_style_text_align(h, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(h, "PWR  short press: SDR / CB");
}
