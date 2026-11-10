/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file screen_main.c
 * @brief LVGL 主屏。见 screen_main.h。
 *
 * 纵向分配(频谱优先,见 docs/ui-visual-spec.md 与 ui_theme.h 的 UI_Y_* 常量):
 *
 *     0 ┌──────────────────────────────────────────┐
 *       │ [RIT OFFSET +120] [AGC] [IN] [CMP] [NB]  │  E4 选项条        widget_e4_bar
 *    40 │ S ▮▮▮▮▮▮▮▮▮▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯▯     -85 dBm  │  电平表           widget_meter
 *    62 │ [USB][20m][VFO A][SPLIT][LOCK]  [FIL 2.4k]│  状态徽章         widget_status
 *    80 │ 14.074.000                  [RX]  PWR  5W│  主频率
 *   122 │ [B] 14.076.500              STEP  1kHz  │  副行             widget_freq
 *   140 │ ┌──────────────────────────────────────┐ │
 *       │ │          频谱 / 瀑布(P4 占位)          │ │  本文件
 *   198 │ │ [18 WPM] CQ CQ DE …   (只在解码时出现) │ │  widget_decode
 *   220 ├────────┬────────┬────────┬────────┬────────┤
 *       │  MENU  │  SNAP  │ SPLIT  │ VFO A  │  TUNE  │  F1..F5           widget_fkeys
 *   240 └────────┴────────┴────────┴────────┴────────┘
 *
 * 菜单打开时整屏换成 screen_menu.c,主屏的对象全部删掉(把 LVGL 池子让出来),
 * 菜单关闭时重建。
 */

#include "screen_main.h"

#if defined(UHSDR_LVGL_UI)

#include "screen_menu.h"

#include "lvgl.h"

#include "ui_boot.h"
#include "ui_lcd_hy28.h"
#include "ui_model.h"
#include "ui_theme.h"
#include "widget_decode.h"
#include "widget_e4_bar.h"
#include "widget_fkeys.h"
#include "widget_freq.h"
#include "widget_meter.h"
#include "widget_status.h"
#include "widget_spectrum.h"
#include "widget_watch.h"

static lv_obj_t* main_scr;

/** 当前 main_scr 上铺的是守听界面(整屏 3D 瀑布)还是普通主屏。 */
static bool main_watch;

/** 开机画面结束、主屏第一次建立之后为 true(之后主屏可能因菜单暂时不存在)。 */
static bool main_started;

static void main_new_screen(void)
{
    main_scr = lv_obj_create(NULL);
    lv_obj_remove_style_all(main_scr);
    lv_obj_set_scrollable(main_scr, false);
    lv_obj_set_style_bg_opa(main_scr, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(main_scr, lv_color_hex(UI_C_BG), 0);
}

static void main_widgets(void)
{
    main_watch = UiModel_Current()->watch_screen;
    if (main_watch)
    {
        /* 守听界面:只有频率、3D 瀑布(最前一行即频谱) */
        UiWatch_Create(main_scr);
        return;
    }

    UiE4Bar_Create(main_scr);
    UiMeter_Create(main_scr);
    UiStatus_Create(main_scr);
    UiFreq_Create(main_scr);
    UiSpectrum_View_Create(main_scr);
    UiDecode_Create(main_scr);
    UiFkeys_Create(main_scr);
}

/**
 * @brief 菜单打开期间把主屏整个删掉。
 *
 * 主屏 + 菜单屏同时存在时,宿主机预览里池子用到 88%(固件 32 KB 的池子按比例
 * 同样吃紧)。菜单期间主屏本来就看不见,删掉重建只多花一次建对象的时间。
 */
static void main_teardown(void)
{
    lv_obj_delete(main_scr);
    main_scr = NULL;

    UiE4Bar_Forget();
    UiMeter_Forget();
    UiStatus_Forget();
    UiFreq_Forget();
    UiFkeys_Forget();
    UiDecode_Forget();
    UiSpectrum_View_Forget();
    UiWatch_Forget();
}

/**
 * @brief 主屏 ↔ 守听界面:换一块新屏铺另一套控件。
 *
 * 和菜单进出同一个顺序:先建空屏并切过去,再删旧屏(两套控件不同时占池子),
 * 最后铺新控件。
 */
static void main_switch_layout(void)
{
    lv_obj_t* old = main_scr;

    main_new_screen();
    lv_screen_load(main_scr);

    lv_obj_t* keep = main_scr;
    main_scr = old;
    main_teardown();
    main_scr = keep;

    main_widgets();
}

void UiScreenMain_Create(void)
{
    if (main_scr != NULL)
    {
        /* 已经有屏了:只把整屏重画一遍(按键测试等场景退出时) */
        lv_obj_invalidate(main_scr);
        lv_refr_now(NULL);
        return;
    }
    if (main_started)
    {
        /* 菜单打开期间主屏被删掉了;菜单关闭时 UiScreenMain_Task() 会重建 */
        return;
    }

    main_new_screen();

    /* 先切过去再拆开机画面 —— 反过来会先删掉当前活动屏幕 */
    lv_screen_load(main_scr);
    UiBoot_Release();

    main_widgets();
    main_started = true;

    /* 先按当前快照填一遍,第一帧就是完整的,而不是空壳 */
    UiScreenMain_Task();

    /* 第一帧画完再开背光,避免面板上闪一下半成品 */
    lv_refr_now(NULL);
    UiLcdHy28_BacklightEnable(true);
}

void UiScreenMain_Task(void)
{
    if (main_started == false)
    {
        return;
    }

    const ui_model_t* model = UiModel_Current();

    /* LVGL 菜单屏(P3)打开时由它接管整屏:先切到空菜单屏,再拆主屏,最后铺菜单控件 */
    if (model->menu.open)
    {
        UiScreenMenu_Prepare();
        if (main_scr != NULL)
        {
            main_teardown();
        }
        UiScreenMenu_Task(model);
        return;
    }

    if (main_scr == NULL)
    {
        /*
         * 菜单刚关:先把空屏建出来并切过去,再删菜单屏,最后才铺控件。
         *
         * 顺序不能颠倒:菜单屏和主屏的控件同时在池子里是全程最吃紧的一刻
         * (宿主机预览里两屏并存占 88%)。先删菜单屏能把这口气省下来,
         * 否则 lv_obj_create() 在池子边上有概率返回 NULL,后面解引用就 HardFault。
         */
        main_new_screen();
        lv_screen_load(main_scr);
        UiScreenMenu_Close();
        main_widgets();
    }
    else
    {
        UiScreenMenu_Close();
        if (model->watch_screen != main_watch)
        {
            main_switch_layout();
        }
    }

    if (main_watch)
    {
        UiWatch_Update(model);
        return;
    }

    UiE4Bar_Update(&model->e4);
    UiMeter_Update(model);
    UiStatus_Update(model);
    UiFreq_Update(model);
    UiFkeys_Update(model);
    UiDecode_Update(model);
    UiSpectrum_View_Update(model);
}

bool UiScreenMain_IsCreated(void)
{
    return main_scr != NULL;
}

#else /* UHSDR_LVGL_UI */

void UiScreenMain_Create(void)
{
}

void UiScreenMain_Task(void)
{
}

bool UiScreenMain_IsCreated(void)
{
    return false;
}

#endif /* UHSDR_LVGL_UI */
