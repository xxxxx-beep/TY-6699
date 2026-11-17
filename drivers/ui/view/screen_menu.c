/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file screen_menu.c
 * @brief LVGL 菜单屏。见 screen_menu.h,视觉规范见 docs/ui-visual-spec.md 第 7 节。
 *
 *     0 ┌ 14.074.000 [USB][20m] ▮▮▮▮▮▮▮▯▯▯▯▯▯▯ [RX] ┐  摘要条:调 MIC/ALC 时也看得到电平
 *    22 │ MENU › Standard Menu                12/37 │  面包屑 + 位置
 *    42 │ LSB/USB Auto Select                   ON  │
 *       │▌AGC WDSP Mode                        MED  │  焦点行:深青底 + 左侧青条
 *       │ AGC WDSP Slope                      35dB ▐│  8 行 × 22 px,隔行底纹
 *       │ …                                        │  右侧 3 px 滚动指示
 *   218 │                                          │
 *   220 ├ EXIT │ PREV │ NEXT │ DEFLT │ TUNE ───────┤  F1..F5(实体键位不变)
 *   240 └──────────────────────────────────────────┘
 *
 * 编辑(E4 MENU_SET):焦点行的值变成琥珀实底 + 深字,左侧青条变琥珀,其余不动。
 *
 * 行对象是固定 8 行复用的:换页、滚动只改文字和颜色,不建不删对象。
 */

#include "screen_menu.h"


#include <stdio.h>
#include <string.h>

#include "lvgl.h"

#include "ui_theme.h"
#include "widget_fkeys.h"
#include "widget_freq.h"

/* ---------------------------------------------------------------- 版式 */

#define S_FREQ_X        6
#define S_MODE_X        96
#define S_MODE_W        44
#define S_BAND_X        144
#define S_BAND_W        36
#define S_BAR_X         186
#define S_BAR_UNITS     33
#define S_BAR_PITCH     3
#define S_BAR_SEG_W     2
#define S_BAR_SEG_H     8
#define S_BAR_S9        17
#define S_TRX_W         28
#define S_TRX_X         (UI_SCREEN_W - UI_MARGIN - S_TRX_W)

#define H_TEXT_X        6
#define H_SEP_X         50
#define H_TITLE_X       64
#define H_POS_W         72

#define R_LABEL_X       10
#define R_VALUE_PAD     6
#define R_VALUE_H       18
#define R_VALUE_RIGHT   4       /* 值的右边离行尾 */
#define R_GAP           8       /* 标签与值之间至少留这么多 */
#define R_SWATCH        10
#define R_ACCENT_W      3

/* ---------------------------------------------------------------- 状态 */

typedef struct
{
    lv_obj_t* bg;
    lv_obj_t* accent;
    lv_obj_t* label;
    lv_obj_t* value;
    lv_obj_t* swatch;

    /* 上一次画成什么样:全一样就整行跳过 */
    bool          valid;
    ui_menu_row_t shown;
    bool          focus;
    bool          editing;
    bool          zebra;
} MenuRow;

typedef struct
{
    bool    tx;
    bool    clip;
    uint8_t lit;
    uint8_t zone;
} MenuBar;

static lv_obj_t*  menu_scr;
/** 空屏已建、控件还没铺(见 menu_new_screen 的说明)。 */
static bool       menu_built;

static lv_obj_t*  s_freq_hi;
static lv_obj_t*  s_freq_lo;
static lv_obj_t*  s_mode;
static lv_obj_t*  s_band;
static lv_obj_t*  s_bar;
static lv_obj_t*  s_trx;
static MenuBar    s_bar_state;

static lv_obj_t*  h_root;
static lv_obj_t*  h_sep;
static lv_obj_t*  h_title;
static lv_obj_t*  h_pos;

static MenuRow    rows[UI_MENU_ROWS];
static lv_obj_t*  sc_track;
static lv_obj_t*  sc_thumb;
static ui_fkeys_t fkeys;

/* ---------------------------------------------------------------- 工具 */

static void set_bg_opa(lv_obj_t* o, lv_opa_t opa)
{
    if (lv_obj_get_style_bg_opa(o, 0) != opa)
    {
        lv_obj_set_style_bg_opa(o, opa, 0);
    }
}

static void set_x(lv_obj_t* o, int32_t x)
{
    if (lv_obj_get_x(o) != x)
    {
        lv_obj_set_x(o, x);
    }
}

static void set_w(lv_obj_t* o, int32_t w)
{
    if (lv_obj_get_style_width(o, 0) != w)
    {
        lv_obj_set_width(o, w);
    }
}

static void set_y_h(lv_obj_t* o, int32_t y, int32_t h)
{
    if (lv_obj_get_y(o) != y)
    {
        lv_obj_set_y(o, y);
    }
    if (lv_obj_get_style_height(o, 0) != h)
    {
        lv_obj_set_height(o, h);
    }
}

/* ---------------------------------------------------------- 摘要条电平 */

static void bar_draw_cb(lv_event_t* e)
{
    lv_layer_t* layer = lv_event_get_layer(e);
    lv_area_t   co;
    lv_obj_get_coords(s_bar, &co);

    const lv_color_t c_off  = lv_color_hex(UI_C_LINE);
    const lv_color_t c_text = lv_color_hex(UI_C_TEXT);
    const lv_color_t c_tx   = lv_color_hex(UI_C_TX);
    const lv_color_t c_good = lv_color_hex(UI_C_GOOD);
    const lv_color_t c_zone = s_bar_state.tx ? c_tx : c_good;
    const lv_color_t c_ghost = lv_color_mix(c_zone, c_off, LV_OPA_20);

    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_opa = LV_OPA_COVER;

    const int32_t y = co.y1 + (UI_MENU_H_SUMMARY - S_BAR_SEG_H) / 2;

    for (uint8_t i = 0; i < S_BAR_UNITS; i++)
    {
        const bool in_zone = (s_bar_state.zone != 0) && (i >= s_bar_state.zone);

        if (s_bar_state.clip)
        {
            d.bg_color = (i < s_bar_state.lit) ? c_tx : c_off;
        }
        else if (i < s_bar_state.lit)
        {
            d.bg_color = in_zone ? c_zone : c_text;
        }
        else
        {
            d.bg_color = in_zone ? c_ghost : c_off;
        }

        const int32_t x = co.x1 + i * S_BAR_PITCH;
        const lv_area_t a = { x, y, x + S_BAR_SEG_W - 1, y + S_BAR_SEG_H - 1 };
        lv_draw_rect(layer, &d, &a);
    }
}

/* ---------------------------------------------------------------- 建屏 */

static void create_summary(lv_obj_t* scr)
{
    UiTheme_Box(scr, 0, UI_MENU_Y_SUMMARY, UI_SCREEN_W, UI_MENU_H_SUMMARY, UI_C_PANEL);

    const int ty = UI_MENU_Y_SUMMARY + 3;
    const int by = UI_MENU_Y_SUMMARY + (UI_MENU_H_SUMMARY - UI_BADGE_H) / 2;

    s_freq_hi = UiTheme_Label(scr, S_FREQ_X, ty, LV_SIZE_CONTENT, UI_C_TEXT);
    lv_label_set_text(s_freq_hi, "");
    s_freq_lo = UiTheme_Label(scr, S_FREQ_X, ty, LV_SIZE_CONTENT, UI_C_MUTED);
    lv_label_set_text(s_freq_lo, "");

    s_mode = UiTheme_Badge(scr, S_MODE_X, by, S_MODE_W);
    s_band = UiTheme_Badge(scr, S_BAND_X, by, S_BAND_W);

    s_bar = lv_obj_create(scr);
    lv_obj_remove_style_all(s_bar);
    lv_obj_set_pos(s_bar, S_BAR_X, UI_MENU_Y_SUMMARY);
    lv_obj_set_size(s_bar, S_BAR_UNITS * S_BAR_PITCH, UI_MENU_H_SUMMARY);
    lv_obj_add_event_cb(s_bar, bar_draw_cb, LV_EVENT_DRAW_MAIN, NULL);
    memset(&s_bar_state, 0, sizeof(s_bar_state));

    s_trx = UiTheme_Badge(scr, S_TRX_X, by, S_TRX_W);
}

static void create_header(lv_obj_t* scr)
{
    const int y = UI_MENU_Y_HEADER;

    h_root = UiTheme_Label(scr, H_TEXT_X, y + 4, 40, UI_C_DIM);
    lv_obj_set_style_text_font(h_root, UI_FONT_TINY, 0);
    lv_obj_set_style_text_letter_space(h_root, 1, 0);
    lv_label_set_text(h_root, "MENU");

    h_sep = UiTheme_Label(scr, H_SEP_X, y + 4, 12, UI_C_DIM);
    lv_obj_set_style_text_font(h_sep, UI_FONT_TINY, 0);
    lv_label_set_text(h_sep, LV_SYMBOL_RIGHT);

    h_title = UiTheme_Label(scr, H_TITLE_X, y + 2,
                            UI_SCREEN_W - UI_MARGIN - H_POS_W - H_TITLE_X, UI_C_TEXT);
    lv_label_set_text(h_title, "");

    h_pos = UiTheme_Label(scr, UI_SCREEN_W - UI_MARGIN - H_POS_W, y + 4, H_POS_W, UI_C_MUTED);
    lv_obj_set_style_text_font(h_pos, UI_FONT_TINY, 0);
    lv_obj_set_style_text_align(h_pos, LV_TEXT_ALIGN_RIGHT, 0);
    lv_label_set_text(h_pos, "");

    UiTheme_Box(scr, UI_MARGIN, y + UI_MENU_H_HEADER - 1, UI_SCREEN_W - 2 * UI_MARGIN, 1,
                UI_C_LINE);
}

static void create_rows(lv_obj_t* scr)
{
    for (uint8_t i = 0; i < UI_MENU_ROWS; i++)
    {
        MenuRow* r = &rows[i];
        memset(r, 0, sizeof(*r));

        r->bg = UiTheme_Panel(scr, UI_MARGIN, UI_MENU_Y_LIST + i * UI_MENU_ROW_H,
                              UI_MENU_ROW_W, UI_MENU_ROW_H, UI_C_BG, UI_RADIUS_CHIP);

        r->accent = UiTheme_Panel(r->bg, 0, 0, R_ACCENT_W, UI_MENU_ROW_H, UI_C_VFO, 1);
        lv_obj_set_hidden(r->accent, true);

        r->label = UiTheme_Label(r->bg, R_LABEL_X, (UI_MENU_ROW_H - 16) / 2,
                                 UI_MENU_ROW_W - R_LABEL_X, UI_C_TEXT);
        lv_label_set_text(r->label, "");

        r->value = lv_label_create(r->bg);
        lv_obj_remove_style_all(r->value);
        lv_obj_set_pos(r->value, UI_MENU_ROW_W - R_VALUE_RIGHT, (UI_MENU_ROW_H - R_VALUE_H) / 2);
        lv_obj_set_size(r->value, LV_SIZE_CONTENT, R_VALUE_H);
        lv_obj_set_style_text_font(r->value, UI_FONT_SMALL, 0);
        lv_obj_set_style_text_color(r->value, lv_color_hex(UI_C_TEXT), 0);
        lv_obj_set_style_pad_hor(r->value, R_VALUE_PAD, 0);
        lv_obj_set_style_pad_top(r->value, 1, 0);
        lv_obj_set_style_radius(r->value, UI_RADIUS_CHIP, 0);
        lv_obj_set_style_bg_color(r->value, lv_color_hex(UI_C_ADJ), 0);
        lv_obj_set_style_bg_opa(r->value, LV_OPA_TRANSP, 0);
        lv_label_set_text(r->value, "");

        r->swatch = UiTheme_Panel(r->bg, 0, (UI_MENU_ROW_H - R_SWATCH) / 2, R_SWATCH, R_SWATCH,
                                  UI_C_TEXT, 2);
        lv_obj_set_style_border_width(r->swatch, 1, 0);
        lv_obj_set_style_border_color(r->swatch, lv_color_hex(UI_C_LINE), 0);
        lv_obj_set_hidden(r->swatch, true);
    }

    const int track_y = UI_MENU_Y_LIST + 2;
    const int track_h = UI_MENU_ROWS * UI_MENU_ROW_H - 4;
    sc_track = UiTheme_Panel(scr, UI_MENU_SCROLL_X, track_y, UI_MENU_SCROLL_W, track_h,
                             UI_C_RAISED, 1);
    sc_thumb = UiTheme_Panel(sc_track, 0, 0, UI_MENU_SCROLL_W, 12, UI_C_MUTED, 1);
}

/**
 * @brief 只建屏幕对象并切过去,不建控件。
 *
 * 菜单是"先空屏、再删主屏、最后铺控件"三步建的:两屏的控件同时占池子是全程
 * 最吃紧的一刻,板上实测会在菜单第 7、8 行和 F 键栏上分配失败(那一截直接
 * 不显示)。先切到空屏、把主屏释放掉,控件就有整块池子可用。
 */
static void menu_new_screen(void)
{
    menu_scr = lv_obj_create(NULL);
    lv_obj_remove_style_all(menu_scr);
    lv_obj_set_scrollable(menu_scr, false);
    lv_obj_set_style_bg_opa(menu_scr, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(menu_scr, lv_color_hex(UI_C_BG), 0);

    menu_built = false;
}

/** @brief 在已有的空屏上铺控件(摘要条、面包屑、8 行、底栏)。 */
static void menu_build(void)
{
    create_summary(menu_scr);
    create_header(menu_scr);
    create_rows(menu_scr);

    memset(&fkeys, 0, sizeof(fkeys));
    UiFkeys_Init(&fkeys, menu_scr);

    menu_built = true;
}

static void menu_create(void)
{
    menu_new_screen();
    menu_build();
}

void UiScreenMenu_Prepare(void)
{
    if (menu_scr != NULL)
    {
        return;
    }

    menu_new_screen();
    lv_screen_load(menu_scr);
}

/* ---------------------------------------------------------------- 更新 */

static void update_summary(const ui_model_t* m)
{
    char txt[24];
    UiFreq_FormatHz(m->disp_freq, txt, sizeof(txt));

    const size_t len    = strlen(txt);
    const size_t hi_len = (len > 4) ? len - 4 : len;
    char hi[24];
    memcpy(hi, txt, hi_len);
    hi[hi_len] = '\0';

    if (strcmp(lv_label_get_text(s_freq_hi), hi) != 0
            || strcmp(lv_label_get_text(s_freq_lo), txt + hi_len) != 0)
    {
        lv_label_set_text(s_freq_hi, hi);
        lv_label_set_text(s_freq_lo, txt + hi_len);
        lv_obj_update_layout(s_freq_hi);
        set_x(s_freq_lo, S_FREQ_X + lv_obj_get_width(s_freq_hi));
    }

    UiTheme_BadgeSet(s_mode, m->mode_text ? m->mode_text : "", UI_C_MODE, UI_C_ON_FILL_TEXT);
    UiTheme_BadgeSet(s_band, m->band_name ? m->band_name : "", UI_C_BAND, UI_C_ON_FILL_TEXT);

    if (m->tx_active)
    {
        UiTheme_BadgeSet(s_trx, "TX", UI_C_TX, UI_C_ON_FILL_TEXT);
    }
    else
    {
        UiTheme_BadgeSet(s_trx, "RX", UI_C_RAISED, UI_C_MUTED);
    }

    /* 接收:S 表;发射:SWR/ALC/AUD 那条(调 MIC/ALC 时要看的就是它) */
    MenuBar b;
    memset(&b, 0, sizeof(b));
    b.tx = m->tx_active;
    if (b.tx)
    {
        b.lit  = m->tx_meter_value;
        b.zone = m->tx_meter_red;
    }
    else
    {
        b.lit  = m->s_count;
        b.zone = S_BAR_S9 + 1;
        b.clip = m->adc_clip;
    }
    if (b.lit > S_BAR_UNITS)
    {
        b.lit = S_BAR_UNITS;
    }

    if (memcmp(&b, &s_bar_state, sizeof(b)) != 0)
    {
        s_bar_state = b;
        lv_obj_invalidate(s_bar);
    }
}

static void update_header(const ui_menu_view_t* v)
{
    const bool top = (v->depth == 0) || (v->title == NULL);

    UiTheme_SetHidden(h_root, top);
    UiTheme_SetHidden(h_sep, top);
    set_x(h_title, top ? H_TEXT_X : H_TITLE_X);
    UiTheme_LabelSet(h_title, top ? "Menu" : v->title);

    char pos[16];
    if (v->total > 0)
    {
        snprintf(pos, sizeof(pos), "%u/%u", (unsigned)(v->index + 1), (unsigned)v->total);
    }
    else
    {
        pos[0] = '\0';
    }
    UiTheme_LabelSet(h_pos, pos);
}

static uint32_t value_color(const ui_menu_row_t* row)
{
    if (row->kind == UI_MENU_ROW_INFO)
    {
        return UI_C_MUTED;
    }
    if (row->kind == UI_MENU_ROW_GROUP)
    {
        return UI_C_DIM;
    }

    switch (row->style)
    {
    case UI_MENU_VAL_INACTIVE: return UI_C_DIM;
    case UI_MENU_VAL_WARN:     return UI_C_TX;
    case UI_MENU_VAL_GOOD:     return UI_C_GOOD;
    default:                   return UI_C_TEXT;
    }
}

static bool row_same(const MenuRow* r, const ui_menu_row_t* row, bool focus, bool editing,
                     bool zebra)
{
    return r->valid
           && r->focus == focus && r->editing == editing && r->zebra == zebra
           && r->shown.kind == row->kind && r->shown.label == row->label
           && r->shown.style == row->style && r->shown.swatch_rgb == row->swatch_rgb
           && r->shown.count == row->count
           && strncmp(r->shown.value, row->value, UI_MENU_VALUE_LEN) == 0;
}

static void update_row(uint8_t i, const ui_menu_view_t* v)
{
    MenuRow* r = &rows[i];
    const ui_menu_row_t* row = &v->row[i];

    const bool empty   = (row->kind == UI_MENU_ROW_EMPTY);
    const bool focus   = (empty == false) && (i == v->cursor_row);
    const bool editing = focus && v->editing && (row->kind == UI_MENU_ROW_ITEM);
    const bool zebra   = (((v->first + i) & 1U) != 0) && (empty == false);

    if (row_same(r, row, focus, editing, zebra))
    {
        return;
    }

    r->valid   = true;
    r->shown   = *row;
    r->focus   = focus;
    r->editing = editing;
    r->zebra   = zebra;

    /* --- 底色与左侧条 --- */
    UiTheme_BgColor(r->bg, focus ? UI_C_FOCUS_BG : (zebra ? UI_C_PANEL : UI_C_BG));
    UiTheme_SetHidden(r->accent, focus == false);
    UiTheme_BgColor(r->accent, editing ? UI_C_ADJ : UI_C_VFO);

    /* --- 值 --- */
    char val[UI_MENU_VALUE_LEN + 8];
    switch (row->kind)
    {
    case UI_MENU_ROW_GROUP:
        snprintf(val, sizeof(val), "%u  " LV_SYMBOL_RIGHT, (unsigned)row->count);
        break;
    case UI_MENU_ROW_ITEM:
    case UI_MENU_ROW_INFO:
        snprintf(val, sizeof(val), "%.*s", UI_MENU_VALUE_LEN, row->value);
        break;
    default:
        val[0] = '\0';
        break;
    }

    UiTheme_LabelSet(r->value, val);
    UiTheme_LabelColor(r->value, editing ? UI_C_ON_FILL_TEXT : value_color(row));
    set_bg_opa(r->value, editing ? LV_OPA_COVER : LV_OPA_TRANSP);
    UiTheme_SetHidden(r->value, val[0] == '\0');

    int32_t value_x = UI_MENU_ROW_W - R_VALUE_RIGHT;
    if (val[0] != '\0')
    {
        lv_obj_update_layout(r->value);
        value_x -= lv_obj_get_width(r->value);
        set_x(r->value, value_x);
    }

    /* --- 色块(颜色选择项) --- */
    const bool swatch = (row->style == UI_MENU_VAL_SWATCH) && (val[0] != '\0');
    UiTheme_SetHidden(r->swatch, swatch == false);
    if (swatch)
    {
        /* 不编辑时值没有底色,色块贴着文字;编辑时让到琥珀块外面 */
        const int32_t sx = editing ? (value_x - R_SWATCH - 4)
                                   : (value_x + R_VALUE_PAD - R_SWATCH - 4);
        set_x(r->swatch, sx);
        UiTheme_BgColor(r->swatch, row->swatch_rgb);
        value_x = sx;
    }

    /* --- 标签:宽度让给值,放不下就裁 --- */
    UiTheme_LabelSet(r->label, (row->label != NULL) ? row->label : "");
    uint32_t lc = UI_C_TEXT;
    if (focus)
    {
        lc = UI_C_FOCUS_TEXT;
    }
    else if (row->kind == UI_MENU_ROW_TEXT)
    {
        lc = UI_C_MUTED;
    }
    UiTheme_LabelColor(r->label, lc);

    const int32_t avail = (val[0] != '\0') ? (value_x - R_GAP - R_LABEL_X)
                                           : (UI_MENU_ROW_W - R_LABEL_X - R_VALUE_RIGHT);
    set_w(r->label, (avail > 0) ? avail : 0);
}

static void update_scroll(const ui_menu_view_t* v)
{
    const bool need = v->total > UI_MENU_ROWS;
    UiTheme_SetHidden(sc_track, need == false);
    if (need == false)
    {
        return;
    }

    const int32_t track_h = lv_obj_get_style_height(sc_track, 0);
    int32_t h = (track_h * UI_MENU_ROWS) / v->total;
    if (h < 12)
    {
        h = 12;
    }

    const uint16_t last_first = v->total - UI_MENU_ROWS;
    const uint16_t first = (v->first > last_first) ? last_first : v->first;
    const int32_t y = ((track_h - h) * first) / last_first;

    set_y_h(sc_thumb, y, h);
}

static void update_fkeys(const ui_model_t* m)
{
    const ui_menu_view_t* v = &m->menu;
    const bool has_prev  = v->first > 0;
    const bool has_next  = (uint32_t)v->first + UI_MENU_ROWS < v->total;
    const bool editable  = v->row[v->cursor_row].kind == UI_MENU_ROW_ITEM;
    const bool tuning    = m->fbtn_state[4] == UI_FBTN_ALERT;

    UiFkeys_SetKey(&fkeys, 0, "EXIT", UI_FBTN_NORMAL);
    UiFkeys_SetKey(&fkeys, 1, "PREV", has_prev ? UI_FBTN_NORMAL : UI_FBTN_DISABLED);
    UiFkeys_SetKey(&fkeys, 2, "NEXT", has_next ? UI_FBTN_NORMAL : UI_FBTN_DISABLED);
    UiFkeys_SetKey(&fkeys, 3, "DEFLT", editable ? UI_FBTN_NORMAL : UI_FBTN_DISABLED);
    UiFkeys_SetKey(&fkeys, 4, "TUNE", tuning ? UI_FBTN_ALERT : UI_FBTN_NORMAL);
}

/* ---------------------------------------------------------------- 对外 */

void UiScreenMenu_Task(const ui_model_t* model)
{
    if (model == NULL)
    {
        return;
    }

    if (menu_scr == NULL)
    {
        menu_create();
    }
    else if (menu_built == false)
    {
        menu_build();
    }
    if (lv_screen_active() != menu_scr)
    {
        lv_screen_load(menu_scr);
    }

    const ui_menu_view_t* v = &model->menu;

    update_summary(model);
    update_header(v);
    for (uint8_t i = 0; i < UI_MENU_ROWS; i++)
    {
        update_row(i, v);
    }
    update_scroll(v);
    update_fkeys(model);
}

void UiScreenMenu_Close(void)
{
    if (menu_scr == NULL)
    {
        return;
    }

    lv_obj_delete(menu_scr);
    menu_scr = NULL;
    menu_built = false;
    memset(rows, 0, sizeof(rows));
    memset(&fkeys, 0, sizeof(fkeys));
    sc_track = NULL;
    sc_thumb = NULL;
}

bool UiScreenMenu_IsOpen(void)
{
    return menu_scr != NULL;
}

void UiScreenMenu_Restyle(void)
{
    if (menu_scr == NULL)
    {
        return;
    }

    /*
     * 换主题后整屏按新调色板重建。和主屏进出菜单同一个顺序:先切到一块空屏,
     * 再删旧菜单屏,最后建新的 —— 两套菜单控件不同时占 LVGL 池子。
     */
    lv_obj_t* blank = lv_obj_create(NULL);
    lv_obj_remove_style_all(blank);
    lv_obj_set_style_bg_opa(blank, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(blank, lv_color_hex(UI_C_BG), 0);
    lv_screen_load(blank);

    UiScreenMenu_Close();
    UiScreenMenu_Prepare();     /* 建新屏并切过去;控件由下一次 UiScreenMenu_Task 铺 */
    lv_obj_delete(blank);
}

