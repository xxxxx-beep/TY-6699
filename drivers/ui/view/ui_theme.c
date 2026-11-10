/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file ui_theme.c
 * @brief 视图层的通用控件构造。见 ui_theme.h。
 *
 * 开机画面(UHSDR_LVGL_BOOT)也用这些构造函数,所以守卫是 BOOT 而不是 UI
 * —— UI 打开时 BOOT 一定是开的。
 */

#include "ui_theme.h"

#if defined(UHSDR_LVGL_BOOT)

#include <string.h>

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

#endif /* UHSDR_LVGL_BOOT */
