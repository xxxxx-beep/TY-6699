/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file widget_status.c
 * @brief 状态徽章行。见 widget_status.h,视觉规范见 docs/ui-visual-spec.md。
 *
 *   62 │ [USB ] [20m] [VFO A] [SPLIT] [FIL 2.4k  150~2550]│
 *
 * 规则:
 *  - 色相 = 类别:模式蓝、频段紫、VFO/SPLIT 青、滤波器绿;
 *  - 开关类(SPLIT)关掉时**不隐藏**,只是变成 RAISED 底 + DIM 字 ——
 *    徽章永远在原位,这一行不会因为开关而左右跳;
 *  - 每个徽章固定宽度,"USB"→"SAM-L" 这类文字变长也不会把后面的挤走。
 */

#include "widget_status.h"

#if defined(UHSDR_LVGL_UI)

#include <stdio.h>

#include "ui_theme.h"

#define S_Y         (UI_Y_STATUS + 1)

#define S_MODE_X    UI_MARGIN
#define S_MODE_W    48              /* "SAM-L" / "SSB-S" 最宽 */
#define S_BAND_X    (S_MODE_X + S_MODE_W + 4)
#define S_BAND_W    40              /* "160m" */
#define S_VFO_X     (S_BAND_X + S_BAND_W + 4)
#define S_VFO_W     46
#define S_SPLIT_X   (S_VFO_X + S_VFO_W + 4)
#define S_SPLIT_W   44
#define S_FIL_X     (S_SPLIT_X + S_SPLIT_W + 4)
#define S_FIL_W     (UI_SCREEN_W - UI_MARGIN - S_FIL_X)

static lv_obj_t* s_mode;
static lv_obj_t* s_band;
static lv_obj_t* s_vfo;
static lv_obj_t* s_split;
static lv_obj_t* s_fil;

/** @brief 开关类徽章:开 = 类别色实底,关 = 暗格子(原位不动)。 */
static void s_toggle(lv_obj_t* b, const char* txt, bool on, uint32_t cat)
{
    UiTheme_BadgeSet(b, txt, on ? cat : UI_C_RAISED, on ? UI_C_ON_FILL_TEXT : UI_C_DIM);
}

void UiStatus_Create(lv_obj_t* parent)
{
    if (s_mode != NULL)
    {
        return;
    }

    s_mode  = UiTheme_Badge(parent, S_MODE_X,  S_Y, S_MODE_W);
    s_band  = UiTheme_Badge(parent, S_BAND_X,  S_Y, S_BAND_W);
    s_vfo   = UiTheme_Badge(parent, S_VFO_X,   S_Y, S_VFO_W);
    s_split = UiTheme_Badge(parent, S_SPLIT_X, S_Y, S_SPLIT_W);
    s_fil   = UiTheme_Badge(parent, S_FIL_X,   S_Y, S_FIL_W);
}

void UiStatus_Update(const ui_model_t* model)
{
    if (s_mode == NULL || model == NULL)
    {
        return;
    }

    UiTheme_BadgeSet(s_mode, (model->mode_text != NULL) ? model->mode_text : "",
                     UI_C_MODE, UI_C_ON_FILL_TEXT);
    UiTheme_BadgeSet(s_band, (model->band_name != NULL) ? model->band_name : "",
                     UI_C_BAND, UI_C_ON_FILL_TEXT);

    /* VFO 不是开关,永远有值:暗底 + 青字,免得和 SPLIT 的"开"(青色实底)混在一起 */
    UiTheme_BadgeSet(s_vfo, model->vfo_b ? "VFO B" : "VFO A", UI_C_RAISED, UI_C_VFO);

    s_toggle(s_split, "SPLIT", model->split, UI_C_VFO);

    /* 带宽名 + 通带边界(Hz,取绝对值,小的在前);双边带模式显示 +/-半宽。
       锁频不再占徽章,频率数字变暗本身就是锁定提示。
       注意写 "+/-" 而不是 "±":内置 Montserrat 只收了 0x20-0x7F、0xB0(°)和 0x2022,
       没有 0xB1(±),写进去会画成缺字占位框(AM 下曾经出现)。徽章里别用非 ASCII 字符。 */
    char fil[32];
    const char* fname = (model->filter_text != NULL) ? model->filter_text : "";
    int lo = model->sp_pass_lo_hz;
    int hi = model->sp_pass_hi_hz;
    if (lo < 0 && hi > 0)
    {
        snprintf(fil, sizeof(fil), "FIL %s  +/-%d", fname, hi);
    }
    else
    {
        if (lo < 0 || hi < 0)
        {
            const int t = -lo;
            lo = -hi;
            hi = t;
        }
        snprintf(fil, sizeof(fil), "FIL %s  %d~%d", fname, lo, hi);
    }
    /* 带宽调节模式:底部填成同色系实底,字翻成深色,和 E4 条的"正在调值"一个语言 */
    if (model->filter_adjusting)
    {
        UiTheme_BadgeSet(s_fil, fil, UI_C_DSP, UI_C_ON_FILL_TEXT);
    }
    else
    {
        UiTheme_BadgeSet(s_fil, fil, UI_C_RAISED, UI_C_DSP);
    }
}

void UiStatus_Forget(void)
{
    s_mode = NULL;
}

#endif /* UHSDR_LVGL_UI */
