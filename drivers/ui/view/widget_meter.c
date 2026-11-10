/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file widget_meter.c
 * @brief 主屏电平表。见 widget_meter.h,视觉规范见 docs/ui-visual-spec.md。
 *
 * 一行 22 px(y = 40..61),接收和发射共用同一块地方:
 *
 *   接收:      1   3   5   7   9  +20 +40 +60
 *            S ▮▮▮▮▮▮▮▮▮▮▮▮▮▮▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯     -85 dBm
 *
 *   发射:   PO ▮▮▮▮▮▮▮▮▮▮▮▮▮▮▮▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯      5.0 W
 *          SWR ▮▮▮▮▮▮▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯
 *
 * 33 段与旧面板的 33 个表点一一对应(S9 = 第 17 段,+20 = 21,+40 = 25,+60 = 29,
 * 对照 ui_driver.c 的 S_Meter_Cal_dbm 表)。
 *
 * 实现:**一个对象自己画**全部段和刻度(LV_EVENT_DRAW_MAIN),而不是 33×2 个小方块
 * 对象 + 十几个刻度标签。旧写法占了 LVGL 内存池里约 80 个对象;现在是 1 个画布对象
 * + 2 个读数标签。读数变了就把这一行作废重画,一行只有 22 px 高,代价可以忽略。
 *
 * 配色:亮段 S9 以内 TEXT、以上 GOOD,A/D 削波时整条 TX 红;灭段 LINE,S9 以上的
 * 灭段带一点绿 —— 不亮的时候也看得出"过了 S9 是哪一截"。发射时阈值以上的灭段
 * 带一点红,同理。
 */

#include "widget_meter.h"

#if defined(UHSDR_LVGL_UI)

#include <stdio.h>
#include <string.h>

#include "ui_theme.h"

/* ---------------------------------------------------------------- 版式 */

#define M_UNITS         33
#define M_S9_INDEX      17

#define M_LABEL_W       30          /* 左侧 "S" / "PO" / "SWR" 的宽度,右对齐 */
#define M_BAR_X         (M_LABEL_W + 2)     /* 第一段的 x */
#define M_SEG_PITCH     7
#define M_SEG_W         5
#define M_BAR_END       (M_BAR_X + (M_UNITS - 1) * M_SEG_PITCH + M_SEG_W)  /* 261 */

/* 相对本行顶部(UI_Y_METER)的 y */
#define M_RX_SCALE_Y    0
#define M_RX_SEG_Y      14
#define M_RX_SEG_H      6
#define M_TX_SEG1_Y     4
#define M_TX_SEG2_Y     14
#define M_TX_SEG_H      5

#define M_READ_X        (M_BAR_END + 1)
#define M_READ_NUM_W    30          /* "-100" */
#define M_UNIT_X        (M_READ_X + M_READ_NUM_W + 2)
#define M_UNIT_W        (UI_SCREEN_W - M_UNIT_X)    /* "dBm" 约 22 px */

/* ts.tx_meter_mode 的取值,和 hardware/uhsdr_board.h 一致(视图不引板级头) */
#define M_BOT_SWR       0
#define M_BOT_AUDIO     1
#define M_BOT_ALC       2

/* ---------------------------------------------------------------- 状态 */

typedef struct
{
    bool    tx;
    bool    clip;
    uint8_t top;        /* 接收:S 段数;发射:正向功率段数 */
    uint8_t bot;        /* 发射:SWR/ALC/AUD 段数 */
    uint8_t bot_mode;
    uint8_t red_from;
} MeterState;

static lv_obj_t*  m_canvas;
static lv_obj_t*  m_read_num;
static lv_obj_t*  m_read_unit;
static MeterState m_state;
static bool       m_valid;

typedef struct
{
    uint8_t     seg;
    const char* txt;
    bool        over_s9;
} MeterTick;

static const MeterTick m_ticks_s[] =
{
    { 1, "1", false }, { 5, "3", false }, { 9, "5", false }, { 13, "7", false },
    { 17, "9", false }, { 21, "+20", true }, { 25, "+40", true }, { 29, "+60", true },
};

/* ---------------------------------------------------------------- 绘制 */

static void m_rect(lv_layer_t* layer, int32_t x, int32_t y, int32_t w, int32_t h, lv_color_t c)
{
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = c;
    d.bg_opa   = LV_OPA_COVER;
    d.radius   = 1;

    const lv_area_t a = { x, y, x + w - 1, y + h - 1 };
    lv_draw_rect(layer, &d, &a);
}

static void m_text(lv_layer_t* layer, int32_t cx, int32_t y, int32_t w, const char* txt,
                   lv_color_t c, lv_text_align_t align)
{
    lv_draw_label_dsc_t d;
    lv_draw_label_dsc_init(&d);
    d.font  = UI_FONT_TINY;
    d.color = c;
    d.align = align;
    d.text  = txt;      /* 只传静态串:绘制任务会在稍后执行 */

    const lv_area_t a = { cx, y, cx + w - 1, y + 15 };
    lv_draw_label(layer, &d, &a);
}

/**
 * @param lit      亮几段
 * @param zone     从这一段开始算"警戒区"(0 = 无)
 * @param c_lit    警戒区之前的亮段颜色
 * @param c_zone   警戒区里的亮段颜色
 * @param c_ghost  警戒区里的灭段颜色(其余灭段一律 LINE)
 */
static void m_bar(lv_layer_t* layer, int32_t x0, int32_t y, int32_t h, uint8_t lit, uint8_t zone,
                  lv_color_t c_lit, lv_color_t c_zone, lv_color_t c_ghost)
{
    const lv_color_t c_off = lv_color_hex(UI_C_LINE);

    for (uint8_t i = 0; i < M_UNITS; i++)
    {
        const bool in_zone = (zone != 0) && (i >= zone);
        lv_color_t c;

        if (i < lit)
        {
            c = in_zone ? c_zone : c_lit;
        }
        else
        {
            c = in_zone ? c_ghost : c_off;
        }

        m_rect(layer, x0 + M_BAR_X + i * M_SEG_PITCH, y, M_SEG_W, h, c);
    }
}

static void m_draw_cb(lv_event_t* e)
{
    lv_layer_t* layer = lv_event_get_layer(e);
    lv_area_t   co;
    lv_obj_get_coords(m_canvas, &co);

    const int32_t x0 = co.x1;
    const int32_t y0 = co.y1;
    const lv_color_t c_line  = lv_color_hex(UI_C_LINE);
    const lv_color_t c_text  = lv_color_hex(UI_C_TEXT);
    const lv_color_t c_muted = lv_color_hex(UI_C_MUTED);
    const lv_color_t c_tx    = lv_color_hex(UI_C_TX);

    if (m_state.tx == false)
    {
        /* --- 接收:刻度 + S 条 --- */
        const lv_color_t c_good = lv_color_hex(UI_C_GOOD);

        for (size_t i = 0; i < sizeof(m_ticks_s) / sizeof(m_ticks_s[0]); i++)
        {
            const MeterTick* t = &m_ticks_s[i];
            const int32_t cx = x0 + M_BAR_X + t->seg * M_SEG_PITCH + M_SEG_W / 2;
            m_text(layer, cx - 15, y0 + M_RX_SCALE_Y, 30, t->txt,
                   t->over_s9 ? c_good : c_muted, LV_TEXT_ALIGN_CENTER);
        }

        m_text(layer, x0, y0 + M_RX_SEG_Y - 5, M_LABEL_W, "S", c_muted, LV_TEXT_ALIGN_RIGHT);

        if (m_state.clip)
        {
            m_bar(layer, x0, y0 + M_RX_SEG_Y, M_RX_SEG_H, m_state.top, 0, c_tx, c_tx, c_line);
        }
        else
        {
            m_bar(layer, x0, y0 + M_RX_SEG_Y, M_RX_SEG_H, m_state.top, M_S9_INDEX + 1,
                  c_text, c_good, lv_color_mix(c_good, c_line, LV_OPA_20));
        }
    }
    else
    {
        /* --- 发射:正向功率 + SWR/ALC/AUD --- */
        static const char* const bot_name[3] = { "SWR", "AUD", "ALC" };

        m_text(layer, x0, y0 + M_TX_SEG1_Y - 5, M_LABEL_W, "PO", c_muted, LV_TEXT_ALIGN_RIGHT);
        m_text(layer, x0, y0 + M_TX_SEG2_Y - 5, M_LABEL_W, bot_name[m_state.bot_mode], c_muted,
               LV_TEXT_ALIGN_RIGHT);

        m_bar(layer, x0, y0 + M_TX_SEG1_Y, M_TX_SEG_H, m_state.top, 0, c_text, c_text, c_line);
        m_bar(layer, x0, y0 + M_TX_SEG2_Y, M_TX_SEG_H, m_state.bot, m_state.red_from,
              c_text, c_tx, lv_color_mix(c_tx, c_line, LV_OPA_20));
    }
}

/* ---------------------------------------------------------------- 读数 */

static void m_update_readout(const ui_model_t* model)
{
    char num[12];

    if (model->tx_active)
    {
        /* 正向功率 0..32 段,满刻度约 10.7 W(与旧面板同一比例),显示到 0.1 W */
        const unsigned tenths = (unsigned)model->fwd_power_unit * 107U / 32U;
        snprintf(num, sizeof(num), "%u.%u", tenths / 10U, tenths % 10U);
        UiTheme_LabelSet(m_read_num, num);
        UiTheme_LabelSet(m_read_unit, "W");
    }
    else
    {
        const float d = model->smeter_dbm;
        const int dbm = (int)((d < 0.0f) ? (d - 0.5f) : (d + 0.5f));
        snprintf(num, sizeof(num), "%d", dbm);
        UiTheme_LabelSet(m_read_num, num);
        UiTheme_LabelSet(m_read_unit, "dBm");
    }

    UiTheme_LabelColor(m_read_num, (model->adc_clip && !model->tx_active) ? UI_C_TX : UI_C_TEXT);
}

/* ---------------------------------------------------------------- 对外 */

void UiMeter_Create(lv_obj_t* parent)
{
    if (m_canvas != NULL)
    {
        return;
    }

    m_canvas = lv_obj_create(parent);
    lv_obj_remove_style_all(m_canvas);
    lv_obj_set_scrollable(m_canvas, false);
    lv_obj_set_pos(m_canvas, 0, UI_Y_METER);
    lv_obj_set_size(m_canvas, M_BAR_END + 1, UI_H_METER);
    lv_obj_add_event_cb(m_canvas, m_draw_cb, LV_EVENT_DRAW_MAIN, NULL);

    m_read_num = UiTheme_Label(parent, M_READ_X, UI_Y_METER + 3, M_READ_NUM_W, UI_C_TEXT);
    lv_obj_set_style_text_align(m_read_num, LV_TEXT_ALIGN_RIGHT, 0);
    lv_label_set_text(m_read_num, "");

    m_read_unit = UiTheme_Label(parent, M_UNIT_X, UI_Y_METER + 5,
                                M_UNIT_W, UI_C_DIM);
    lv_obj_set_style_text_font(m_read_unit, UI_FONT_TINY, 0);
    lv_label_set_text(m_read_unit, "");

    m_valid = false;
}

void UiMeter_Update(const ui_model_t* model)
{
    if (m_canvas == NULL || model == NULL)
    {
        return;
    }

    MeterState s;
    memset(&s, 0, sizeof(s));
    s.tx = model->tx_active;

    if (s.tx)
    {
        s.top      = model->fwd_power_unit;
        s.bot      = model->tx_meter_value;
        s.bot_mode = (model->tx_meter_mode <= M_BOT_ALC) ? model->tx_meter_mode : M_BOT_SWR;
        s.red_from = model->tx_meter_red;
    }
    else
    {
        s.top  = model->s_count;
        s.clip = model->adc_clip;
    }

    if (s.top > M_UNITS)
    {
        s.top = M_UNITS;
    }
    if (s.bot > M_UNITS)
    {
        s.bot = M_UNITS;
    }

    if (m_valid == false || memcmp(&s, &m_state, sizeof(s)) != 0)
    {
        m_state = s;
        m_valid = true;
        lv_obj_invalidate(m_canvas);
    }

    m_update_readout(model);
}

void UiMeter_Forget(void)
{
    m_canvas = NULL;
}

#endif /* UHSDR_LVGL_UI */
