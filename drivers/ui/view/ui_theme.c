/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file ui_theme.c
 * @brief 视图层的通用控件构造与调色板。见 ui_theme.h。
 *
 * 开机画面也用这些构造函数
 * —— UI 打开时 BOOT 一定是开的。
 */

#include "ui_theme.h"


#include <string.h>

/* ---------------------------------------------------------------- 调色板 */

/*
 * 暗色:原来的配色,一个值没改。所有颜色已对齐到 RGB565 可精确表示的值。
 * 彩色实底上的字用屏幕底色(深色)。
 * 写成宏是因为 ui_pal 的初值也要用它(C 里全局变量不能拿另一个 const 对象初始化)。
 */
#define PAL_DARK_INIT                                                       \
{                                                                           \
    .bg           = 0x081018,   /* 565 (1,4,3)   */                         \
    .panel        = 0x102031,   /* 565 (2,8,6)   */                         \
    .raised       = 0x182C42,   /* 565 (3,11,8)  */                         \
    .line         = 0x293852,   /* 565 (5,14,10) */                         \
    .dim          = 0x5A6984,                                               \
    .muted        = 0x94A6BD,                                               \
    .text         = 0xEFF3FF,                                               \
                                                                            \
    .mode         = 0x4A92FF,                                               \
    .band         = 0xA579FF,                                               \
    .dsp          = 0x18AE6B,                                               \
    .audio        = 0xEF8A29,                                               \
    .vfo          = 0x10B6D6,                                               \
    .tx           = 0xF7595A,                                               \
    .adj          = 0xFFB221,                                               \
    .good         = 0x39DF84,                                               \
    .offband      = 0xFFE339,   /* 亮黄,字用深色  565 (31,56,7) */          \
                                                                            \
    .on_fill_text = 0x081018,   /* = bg */                                  \
                                                                            \
    .focus_bg     = 0x103852,                                               \
    .focus_text   = 0x7BE3FF,                                               \
    .hold_cyan    = 0x1B6A8A,   /* 比徽章底亮一档,字的对比度约 3~4 : 1 */   \
    .hold_dark    = 0x0E5A73,                                               \
    .hold_amber   = 0xB87400,                                               \
                                                                            \
    /* 类别色按 0.40 压暗:"暗底 + 高饱和亮字"两头表达一族一色 */           \
    .audio_soft   = 0x633410,                                               \
    .dsp_soft     = 0x084529,                                               \
    .vfo_soft     = 0x004952,                                               \
    .mode_soft    = 0x183863,                                               \
                                                                            \
    .cb_app       = 0xEF5DAD,                                               \
    .seg_ghost    = 0x18283A,                                               \
    .seg_on_vfo   = 0x10B6D6,   /* = vfo */                                 \
    .seg_on_tx    = 0xF7595A,   /* = tx  */                                 \
                                                                            \
    .sp_bg        = 0x060A0F,                                               \
    .sp_grid      = 0x142230,                                               \
    .sp_pass      = 0x0B2131,                                               \
    .sp_pass_grid = 0x173246,   /* 比外面亮一点才看得见 */                  \
    .sp_fill      = 0x0A2F3E,                                               \
    .sp_halo      = 0x11657C,                                               \
    .sp_trace     = 0x10B6D6,   /* = vfo */                                 \
    .sp_fill_pb   = 0x0D4152,   /* 通带内整体提亮一档 */                    \
    .sp_halo_pb   = 0x1A8FAA,                                               \
    .sp_trace_pb  = 0x7BE3FF,   /* = focus_text */                          \
    .sp_div       = 0x1C3448,                                               \
    .sp_mark      = 0xEFF3FF,   /* = text */                                \
    .sp_label     = 0x5A6984,   /* = dim  */                                \
}

static const ui_palette_t k_pal_dark = PAL_DARK_INIT;

/*
 * 浅色:给强光下用。屏幕亮度有限时,深字浅底比亮字暗底更经得起环境光冲淡。
 *
 * - 中性色阶整体翻转:面板接近白,主文字接近黑;
 * - 类别色同色相压暗到能在白底上当字色读(对白底约 4.5 : 1 以上),
 *   同时也当激活徽章的实底,上面的字改用白色;
 * - 低饱和填充改成同色相的浅色调,缩写仍用同族类别色;
 * - 长按进度条的填充比所在徽章的底色深一档(暗色主题里是亮一档);
 * - 频谱 / 瀑布:曲线和信号用深色,色阶从浅底往深色走(信号越强越深)。
 *
 * 对比度是按 WCAG 公式算过的:正文字 ≥ 4.5 : 1;只做装饰的残影 / 网格允许更低。
 */
static const ui_palette_t k_pal_light =
{
    .bg           = 0xDEE3EA,
    .panel        = 0xF7F9FC,
    .raised       = 0xE2E7EE,
    .line         = 0xB5BECA,
    .dim          = 0x535E6D,   /* 原 0x7B8594 在格子底上只有 4.4 : 1,压暗到 ≥ 4.5 */
    .muted        = 0x4A5563,
    .text         = 0x080C10,

    .mode         = 0x1A55C0,
    .band         = 0x6B3FC9,
    .dsp          = 0x066538,
    .audio        = 0x9A4300,
    .vfo          = 0x006A82,
    .tx           = 0xB81C1C,
    .adj          = 0x9A5A00,
    .good         = 0x066B35,
    .offband      = 0x8C6E00,   /* 深芥黄:白字要读得清,只能往暗处走 */

    .on_fill_text = 0xFFFFFF,

    .focus_bg     = 0xCDE6F0,
    .focus_text   = 0x005A70,
    .hold_cyan    = 0x9CCFE0,
    .hold_dark    = 0xB8D6E0,
    .hold_amber   = 0x7A4600,

    /* 淡底比原来更浅,让同族的深色缩写有足够对比 */
    .audio_soft   = 0xFBE9DA,
    .dsp_soft     = 0xD9F2E4,
    .vfo_soft     = 0xD4EEF4,
    .mode_soft    = 0xDCE8FA,

    .cb_app       = 0xC2307E,
    /* 七段:亮段要一眼读得出数字;不亮段只留一点残影,别和亮段混在一起 */
    .seg_ghost    = 0xCBD3DE,
    .seg_on_vfo   = 0x006A82,
    .seg_on_tx    = 0xB81C1C,

    .sp_bg        = 0xF7F9FC,   /* = panel */
    .sp_grid      = 0xD3DBE5,
    .sp_pass      = 0xE3EEF8,
    .sp_pass_grid = 0xBFCBD9,
    .sp_fill      = 0xBFDDEA,
    .sp_halo      = 0x6FA9C0,
    .sp_trace     = 0x00657A,
    .sp_fill_pb   = 0x9ECFE0,
    .sp_halo_pb   = 0x2F86A0,
    .sp_trace_pb  = 0x003A4D,
    .sp_div       = 0xB5BECA,
    .sp_mark      = 0x080C10,
    .sp_label     = 0x4A5563,
};

ui_palette_t ui_pal = PAL_DARK_INIT;

static uint8_t pal_active = UI_THEME_DARK;

bool UiTheme_Select(uint8_t theme)
{
    if (theme >= UI_THEME_COUNT)
    {
        theme = UI_THEME_DARK;
    }
    if (theme == pal_active)
    {
        return false;
    }

    ui_pal     = (theme == UI_THEME_LIGHT) ? k_pal_light : k_pal_dark;
    pal_active = theme;
    return true;
}

uint8_t UiTheme_Active(void)
{
    return pal_active;
}

/* ---------------------------------------------------------------- 控件 */

lv_obj_t* UiTheme_Box(lv_obj_t* parent, int x, int y, int w, int h, uint32_t color)
{
    lv_obj_t* o = lv_obj_create(parent);

    lv_obj_remove_style_all(o);
    lv_obj_set_scrollable(o, false);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);

    return o;
}

lv_obj_t* UiTheme_Panel(lv_obj_t* parent, int x, int y, int w, int h, uint32_t color, int radius)
{
    lv_obj_t* o = UiTheme_Box(parent, x, y, w, h, color);
    lv_obj_set_style_radius(o, radius, 0);
    return o;
}

lv_obj_t* UiTheme_Label(lv_obj_t* parent, int x, int y, int w, uint32_t color)
{
    lv_obj_t* l = lv_label_create(parent);

    lv_obj_remove_style_all(l);
    lv_obj_set_pos(l, x, y);
    lv_obj_set_size(l, w, LV_SIZE_CONTENT);
    lv_obj_set_style_text_font(l, UI_FONT_SMALL, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    /* 界面里全是单行文字:放不下就裁掉,绝不折行压到下一行的控件上 */
    if (w != LV_SIZE_CONTENT)
    {
        lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
    }

    return l;
}

lv_obj_t* UiTheme_Badge(lv_obj_t* parent, int x, int y, int w)
{
    lv_obj_t* b = lv_label_create(parent);

    lv_obj_remove_style_all(b);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, (w > 0) ? w : LV_SIZE_CONTENT, UI_BADGE_H);
    lv_obj_set_style_text_font(b, UI_FONT_TINY, 0);
    lv_obj_set_style_text_align(b, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_radius(b, UI_RADIUS_CHIP, 0);
    /* 定宽徽章不要水平内边距(文字居中,内边距只会挤掉字);随文字的才要 */
    lv_obj_set_style_pad_hor(b, (w > 0) ? 0 : UI_BADGE_PAD, 0);
    lv_label_set_long_mode(b, LV_LABEL_LONG_CLIP);
    lv_obj_set_style_pad_top(b, 1, 0);     /* Montserrat 12 行高 15,16 高的框里下压 1 px 才居中 */
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(b, lv_color_hex(UI_C_RAISED), 0);
    lv_obj_set_style_text_color(b, lv_color_hex(UI_C_DIM), 0);
    lv_label_set_text(b, "");

    return b;
}

void UiTheme_LabelSet(lv_obj_t* label, const char* text)
{
    if (label == NULL || text == NULL)
    {
        return;
    }

    const char* cur = lv_label_get_text(label);
    if (cur != NULL && strcmp(cur, text) == 0)
    {
        return;
    }

    lv_label_set_text(label, text);
}

void UiTheme_LabelColor(lv_obj_t* label, uint32_t color)
{
    if (label == NULL)
    {
        return;
    }

    const lv_color_t want = lv_color_hex(color);
    if (lv_color_eq(lv_obj_get_style_text_color(label, 0), want) == false)
    {
        lv_obj_set_style_text_color(label, want, 0);
    }
}

void UiTheme_BgColor(lv_obj_t* obj, uint32_t color)
{
    if (obj == NULL)
    {
        return;
    }

    const lv_color_t want = lv_color_hex(color);
    if (lv_color_eq(lv_obj_get_style_bg_color(obj, 0), want) == false)
    {
        lv_obj_set_style_bg_color(obj, want, 0);
    }
}

void UiTheme_SetHidden(lv_obj_t* obj, bool hidden)
{
    if (obj == NULL || lv_obj_is_hidden(obj) == hidden)
    {
        return;
    }

    lv_obj_set_hidden(obj, hidden);
}

void UiTheme_BadgeSet(lv_obj_t* badge, const char* text, uint32_t bg, uint32_t fg)
{
    UiTheme_LabelSet(badge, text);
    UiTheme_BgColor(badge, bg);
    UiTheme_LabelColor(badge, fg);
}
