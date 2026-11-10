/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file widget_fkeys.c
 * @brief 底栏 F1..F5。见 widget_fkeys.h,视觉规范见 docs/ui-visual-spec.md。
 *
 *  220 ├────────┬────────┬────────┬────────┬────────┤
 *      │  MENU  │  SNAP  │ SPLIT  │ VFO A  │  TUNE  │   PANEL 底,格间 1 px 露出底色
 *  240 └────────┴────────┴────────┴────────┴────────┘
 *
 * 状态(模型层从旧调色板翻译过来):
 *  - NORMAL   主文字;
 *  - ACTIVE   青字 + 顶部 2 px 青线(功能已打开,例如 SPLIT);
 *  - ALERT    整格红底深字(TUNE 中、宏录制中 —— 都和发射有关);
 *  - DISABLED 弱字。
 */

#include "widget_fkeys.h"

#if defined(UHSDR_LVGL_UI)

#include <string.h>

#include "ui_theme.h"

#define K_GAP      1
#define K_ACCENT_H  2

static ui_fkeys_t k_main;

void UiFkeys_Init(ui_fkeys_t* k, lv_obj_t* parent)
{
    for (uint8_t i = 0; i < UI_MODEL_FBUTTON_COUNT; i++)
    {
        const int x = i * UI_FKEY_W;
        const int w = UI_FKEY_W - ((i < UI_MODEL_FBUTTON_COUNT - 1) ? K_GAP : 0);

        k->cell[i] = UiTheme_Box(parent, x, UI_Y_FKEYS, w, UI_H_FKEYS, UI_C_PANEL);

        k->accent[i] = UiTheme_Box(k->cell[i], 0, 0, w, K_ACCENT_H, UI_C_VFO);
        lv_obj_set_hidden(k->accent[i], true);

        k->label[i] = UiTheme_Label(k->cell[i], 0, 2, w, UI_C_TEXT);
        lv_obj_set_style_text_align(k->label[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_long_mode(k->label[i], LV_LABEL_LONG_CLIP);
        lv_label_set_text(k->label[i], "");
    }
}

void UiFkeys_SetKey(ui_fkeys_t* k, uint8_t i, const char* text, ui_fbtn_state_t st)
{
    if (k == NULL || i >= UI_MODEL_FBUTTON_COUNT || k->cell[i] == NULL)
    {
        return;
    }

    uint32_t bg = UI_C_PANEL;
    uint32_t fg = UI_C_TEXT;

    switch (st)
    {
    case UI_FBTN_ACTIVE:
        fg = UI_C_VFO;
        break;
    case UI_FBTN_ALERT:
        bg = UI_C_TX;
        fg = UI_C_ON_FILL_TEXT;
        break;
    case UI_FBTN_DISABLED:
        fg = UI_C_DIM;
        break;
    default:
        break;
    }

    UiTheme_BgColor(k->cell[i], bg);
    UiTheme_LabelColor(k->label[i], fg);
    UiTheme_LabelSet(k->label[i], (text != NULL) ? text : "");
    UiTheme_SetHidden(k->accent[i], st != UI_FBTN_ACTIVE);
}

void UiFkeys_Create(lv_obj_t* parent)
{
    if (k_main.cell[0] != NULL)
    {
        return;
    }
    UiFkeys_Init(&k_main, parent);
}

void UiFkeys_Update(const ui_model_t* model)
{
    if (k_main.cell[0] == NULL || model == NULL)
    {
        return;
    }

    for (uint8_t i = 0; i < UI_MODEL_FBUTTON_COUNT; i++)
    {
        const bool valid = model->fbtn_valid[i];
        UiFkeys_SetKey(&k_main, i, valid ? model->fbtn_text[i] : NULL,
                       valid ? model->fbtn_state[i] : UI_FBTN_DISABLED);
    }
}

void UiFkeys_Forget(void)
{
    memset(&k_main, 0, sizeof(k_main));
}

#endif /* UHSDR_LVGL_UI */
