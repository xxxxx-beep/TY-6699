/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file widget_decode.c
 * @brief 解码文本条 + 调谐指示。见 widget_decode.h,视觉规范见 docs/ui-visual-spec.md 第 8 节。
 *
 *  198 ┌──────────────────────────────────────────────────────────┐
 *      │ [18 WPM] ├─┼──┊▌┊──┼─┤ +40Hz  XYZ PSE K DE JA1ABC GM▏    │
 *  218 └──────────────────────────────────────────────────────────┘
 *        徽章      调谐刻度   偏差     解出的文字(最新的贴右端光标)
 *
 * 调谐刻度(旧界面那个绿色 SNAP 框,并进来了):
 *  - 中心竖线 = 拨盘频率,中间 ±10 Hz 是"对准区"(浅绿底);
 *  - 青色指针 = 载波:在右边 → 载波偏高,往上调;在左边 → 偏低,往下调;
 *    进了对准区指针变绿;超出 ±150 Hz 时指针收在端点内侧,端点画朝外的三角箭头;
 *  - 右边读数带符号:"+40Hz" / "-120Hz",对准时显示 "OK";
 *  - 1 s 内没检测到载波:只留刻度,读数 "--"。
 *
 * 文字区:CW 解码 / RTTY / BPSK 才有;AM / SAM 只有调谐指示。
 */

#include "widget_decode.h"

#if defined(UHSDR_LVGL_UI)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ui_theme.h"

#define D_X         UI_MARGIN
#define D_W         (UI_SCREEN_W - 2 * UI_MARGIN)
#define D_BADGE_W   54

#define T_X         (D_BADGE_W + 8)         /* 调谐刻度 */
#define T_W         81                      /* 奇数:正中一列就是中心线 */
#define T_HALF      (T_W / 2)
#define T_RANGE_HZ  150                     /* 刻度两端对应的偏差 */
#define T_LOCK_HZ   10                      /* 对准区半宽 */
#define T_READ_X    (T_X + T_W + 4)
#define T_READ_W    44

#define D_CARET_W   2
#define D_TEXT_X_NOSNAP (D_BADGE_W + 10)
#define D_TEXT_X_SNAP   (T_READ_X + T_READ_W + 6)

typedef struct
{
    bool    on;
    bool    valid;
    int16_t pos;        /* 指针相对中心的像素,−T_HALF..T_HALF */
    bool    locked;
    bool    pinned;
} TuneState;

static lv_obj_t* d_bar;
static lv_obj_t* d_badge;
static lv_obj_t* d_tune;
static lv_obj_t* d_read;
static lv_obj_t* d_text;
static lv_obj_t* d_caret;
static char      d_cache[UI_MODEL_DECODE_LEN];
static int32_t   d_text_x;
static TuneState d_tune_state;

/* ---------------------------------------------------------------- 调谐刻度 */

static int16_t hz_to_px(int32_t hz)
{
    if (hz > T_RANGE_HZ)
    {
        hz = T_RANGE_HZ;
    }
    if (hz < -T_RANGE_HZ)
    {
        hz = -T_RANGE_HZ;
    }
    /* 四舍五入到最近的像素 */
    const int32_t num = hz * T_HALF;
    return (int16_t)((num >= 0) ? (num + T_RANGE_HZ / 2) / T_RANGE_HZ
                                : (num - T_RANGE_HZ / 2) / T_RANGE_HZ);
}

static void t_rect(lv_layer_t* layer, int32_t x, int32_t y, int32_t w, int32_t h, lv_color_t c)
{
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = c;
    d.bg_opa   = LV_OPA_COVER;

    const lv_area_t a = { x, y, x + w - 1, y + h - 1 };
    lv_draw_rect(layer, &d, &a);
}

/** 端点三角箭头(钉住时):朝外,告诉人"还在更远处"。 */
static void t_arrow(lv_layer_t* layer, int32_t tip_x, int32_t cy, int dir, lv_color_t c)
{
    for (int i = 0; i < 4; i++)
    {
        const int32_t x = tip_x - dir * i;
        t_rect(layer, x, cy - i, 1, 2 * i + 1, c);
    }
}

static void tune_draw_cb(lv_event_t* e)
{
    lv_layer_t* layer = lv_event_get_layer(e);
    lv_area_t   co;
    lv_obj_get_coords(d_tune, &co);

    const TuneState* s = &d_tune_state;
    const int32_t cx = co.x1 + T_HALF;
    const int32_t cy = co.y1 + UI_H_DECODE / 2;

    const lv_color_t c_line = lv_color_hex(UI_C_LINE);
    const lv_color_t c_dim  = lv_color_hex(UI_C_DIM);
    const lv_color_t c_good = lv_color_hex(UI_C_GOOD);
    const lv_color_t c_vfo  = lv_color_hex(UI_C_VFO);

    /* 对准区 */
    const int16_t lock_px = hz_to_px(T_LOCK_HZ);
    t_rect(layer, cx - lock_px, cy - 5, 2 * lock_px + 1, 11,
           lv_color_mix(c_good, lv_color_hex(UI_C_RAISED), LV_OPA_30));

    /* 基线 + 刻度:±50、±100、±150 Hz */
    t_rect(layer, co.x1, cy, T_W, 1, c_line);
    for (int hz = 50; hz <= T_RANGE_HZ; hz += 50)
    {
        const int16_t p = hz_to_px(hz);
        const int32_t h = (hz == T_RANGE_HZ) ? 9 : 5;
        t_rect(layer, cx + p, cy - h / 2, 1, h, c_dim);
        t_rect(layer, cx - p, cy - h / 2, 1, h, c_dim);
    }

    /* 中心线 = 拨盘频率 */
    t_rect(layer, cx, cy - 7, 1, 15, c_dim);

    if (s->valid == false)
    {
        return;
    }

    const lv_color_t c_ptr = s->locked ? c_good : c_vfo;

    if (s->pinned)
    {
        /* 超量程:指针往里收 6 px,端点画朝外的箭头 —— "还在更远处" */
        const int dir = (s->pos > 0) ? 1 : -1;
        t_rect(layer, cx + dir * (T_HALF - 6) - 1, cy - 7, 3, 15, c_ptr);
        t_arrow(layer, cx + dir * T_HALF, cy, dir, c_vfo);
    }
    else
    {
        t_rect(layer, cx + s->pos - 1, cy - 7, 3, 15, c_ptr);
    }
}

/* ---------------------------------------------------------------- 文字 */

/** 末尾那段放得进 max_w 的文字从哪个字节开始(只处理 ASCII,解码器只出 ASCII)。 */
static size_t tail_start(const char* s, int32_t max_w)
{
    const lv_font_t* font = UI_FONT_SMALL;
    size_t n = strlen(s);
    int32_t w = 0;

    while (n > 0)
    {
        const uint32_t next = (s[n] != '\0') ? (uint8_t)s[n] : 0;
        w += lv_font_get_glyph_width(font, (uint8_t)s[n - 1], next);
        if (w > max_w)
        {
            break;
        }
        n--;
    }
    return n;
}

static void update_text(const ui_model_t* model, int32_t text_x)
{
    const bool show = model->decode_on;
    UiTheme_SetHidden(d_text, show == false);
    UiTheme_SetHidden(d_caret, show == false);
    if (show == false)
    {
        return;
    }

    if (strcmp(d_cache, model->decode_text) == 0 && d_text_x == text_x)
    {
        return;
    }
    snprintf(d_cache, sizeof(d_cache), "%s", model->decode_text);
    d_text_x = text_x;

    const int32_t max_w = D_W - text_x - 6 - D_CARET_W;
    UiTheme_LabelSet(d_text, d_cache + tail_start(d_cache, max_w));

    if (lv_obj_get_x(d_text) != text_x)
    {
        lv_obj_set_x(d_text, text_x);
    }
    lv_obj_update_layout(d_text);
    const int32_t x = text_x + lv_obj_get_width(d_text) + 1;
    if (lv_obj_get_x(d_caret) != x)
    {
        lv_obj_set_x(d_caret, x);
    }
}

static void update_tune(const ui_model_t* model)
{
    TuneState t;
    memset(&t, 0, sizeof(t));
    t.on    = model->snap_on;
    t.valid = model->snap_on && model->snap_valid;
    if (t.valid)
    {
        const int32_t d = model->snap_delta_hz;
        t.pos    = hz_to_px(d);
        t.locked = abs(d) <= T_LOCK_HZ;
        t.pinned = abs(d) > T_RANGE_HZ;
    }

    UiTheme_SetHidden(d_tune, t.on == false);
    UiTheme_SetHidden(d_read, t.on == false);

    if (memcmp(&t, &d_tune_state, sizeof(t)) != 0)
    {
        d_tune_state = t;
        lv_obj_invalidate(d_tune);
    }
    if (t.on == false)
    {
        return;
    }

    char read[12];
    uint32_t c = UI_C_TEXT;
    if (t.valid == false)
    {
        snprintf(read, sizeof(read), "--");
        c = UI_C_DIM;
    }
    else if (t.locked)
    {
        snprintf(read, sizeof(read), "OK");
        c = UI_C_GOOD;
    }
    else
    {
        snprintf(read, sizeof(read), "%+dHz", (int)model->snap_delta_hz);
    }
    UiTheme_LabelSet(d_read, read);
    UiTheme_LabelColor(d_read, c);
}

/* ---------------------------------------------------------------- 对外 */

void UiDecode_Create(lv_obj_t* parent)
{
    if (d_bar != NULL)
    {
        return;
    }

    d_bar = UiTheme_Panel(parent, D_X, UI_Y_DECODE, D_W, UI_H_DECODE, UI_C_RAISED, UI_RADIUS_PANEL);

    d_badge = UiTheme_Badge(d_bar, 3, (UI_H_DECODE - UI_BADGE_H) / 2, D_BADGE_W);

    d_tune = lv_obj_create(d_bar);
    lv_obj_remove_style_all(d_tune);
    lv_obj_set_pos(d_tune, T_X, 0);
    lv_obj_set_size(d_tune, T_W, UI_H_DECODE);
    lv_obj_add_event_cb(d_tune, tune_draw_cb, LV_EVENT_DRAW_MAIN, NULL);

    d_read = UiTheme_Label(d_bar, T_READ_X, (UI_H_DECODE - 15) / 2, T_READ_W, UI_C_TEXT);
    lv_obj_set_style_text_font(d_read, UI_FONT_TINY, 0);
    lv_obj_set_style_text_align(d_read, LV_TEXT_ALIGN_RIGHT, 0);
    lv_label_set_text(d_read, "");

    d_text = UiTheme_Label(d_bar, D_TEXT_X_NOSNAP, (UI_H_DECODE - 16) / 2, LV_SIZE_CONTENT,
                           UI_C_TEXT);
    lv_label_set_text(d_text, "");

    d_caret = UiTheme_Box(d_bar, D_TEXT_X_NOSNAP, 4, D_CARET_W, UI_H_DECODE - 8, UI_C_MODE);

    lv_obj_set_hidden(d_bar, true);
    d_cache[0] = '\0';
    d_text_x = -1;
    memset(&d_tune_state, 0, sizeof(d_tune_state));
}

void UiDecode_Update(const ui_model_t* model)
{
    if (d_bar == NULL || model == NULL)
    {
        return;
    }

    const bool show = model->decode_on || model->snap_on;
    UiTheme_SetHidden(d_bar, show == false);
    if (show == false)
    {
        return;
    }

    /* --- 左边徽章 --- */
    if (model->cw_wpm_on)
    {
        char wpm[12];
        if (model->cw_wpm > 0)
        {
            snprintf(wpm, sizeof(wpm), "%u WPM", (unsigned)model->cw_wpm);
            UiTheme_BadgeSet(d_badge, wpm, UI_C_MODE, UI_C_ON_FILL_TEXT);
        }
        else
        {
            UiTheme_BadgeSet(d_badge, "-- WPM", UI_C_PANEL, UI_C_DIM);
        }
    }
    else
    {
        UiTheme_BadgeSet(d_badge, (model->mode_text != NULL) ? model->mode_text : "",
                         UI_C_PANEL, UI_C_MODE);
    }

    update_tune(model);
    update_text(model, model->snap_on ? D_TEXT_X_SNAP : D_TEXT_X_NOSNAP);
}

void UiDecode_Forget(void)
{
    d_bar = NULL;
}

#endif /* UHSDR_LVGL_UI */
