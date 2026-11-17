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


#include "screen_menu.h"
#include "screen_cb.h"

#include "lvgl.h"

#include <stdio.h>

#include "cb_view.h"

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

/** 当前 main_scr 是不是 CB 屏(此时 main_scr 就是 UiScreenCb_Create() 返回的屏)。 */
static bool main_cb;

/** 模式过场卡片显示到这个时刻(lv_tick),0 = 没有卡片。 */
static uint32_t card_until_ms;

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

/**
 * @brief 这一帧该用哪套调色板。
 *
 * 守听界面整屏就是暗色 3D 瀑布,字直接压在瀑布上,浅色主题的深字会看不见,
 * 所以它固定用暗色;其余(主屏、CB 屏、菜单)按用户的选择。
 */
static uint8_t main_theme_for(const ui_model_t* model)
{
    const bool watch = (model->menu.open == false) && (model->app_mode != 1) && model->watch_screen;
    return watch ? UI_THEME_DARK : model->theme;
}

static void main_widgets(void)
{
    main_cb = (UiModel_Current()->app_mode == 1);
    if (main_cb)
    {
        /* CB 屏自己带屏对象:main_new_screen() 建的空屏已经是 main_scr,这里换成 CB 屏 */
        lv_obj_t* empty = main_scr;
        main_scr = UiScreenCb_Create();
        lv_screen_load(main_scr);
        if (empty != NULL)
        {
            lv_obj_delete(empty);
        }
        return;
    }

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
    if (main_cb)
    {
        UiScreenCb_Destroy();   /* 内部删屏并清零 */
        main_cb = false;
    }
    else
    {
        lv_obj_delete(main_scr);
    }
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

/** PC13 切换模式后的过场卡片:两个标签 + 第二行当前信道/频段信息,显示约 1.2 s。 */
static void main_show_mode_card(const ui_model_t* model)
{
    char detail[32];

    if (model->app_mode == 1)
    {
        const ui_cb_view_t* v = UiModel_CbCurrent();
        snprintf(detail, sizeof(detail), "%s   CH %u   %s", v->region_text ? v->region_text : "",
                 (unsigned)v->channel, v->mode_text ? v->mode_text : "");
        UiModeCard_Show(UI_APP_CB, detail);
    }
    else
    {
        snprintf(detail, sizeof(detail), "%s  %s  %u.%03u", model->band_name ? model->band_name : "",
                 model->mode_text ? model->mode_text : "", (unsigned)(model->dial_freq / 1000000U),
                 (unsigned)((model->dial_freq / 1000U) % 1000U));
        UiModeCard_Show(UI_APP_SDR, detail);
    }
    card_until_ms = lv_tick_get() + 1200U;
    if (card_until_ms == 0)
    {
        card_until_ms = 1;
    }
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

    /* 存档里是浅色主题时,第一块屏就按浅色建,不要先建暗色再重建 */
    UiTheme_Select(main_theme_for(UiModel_Current()));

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

    /* 模式过场卡片到时间就收;放在最前面,菜单打开时也要收 */
    if (card_until_ms != 0 && (int32_t)(lv_tick_get() - card_until_ms) >= 0)
    {
        UiModeCard_Hide();
        card_until_ms = 0;
    }

    /*
     * 换主题(菜单里改,或进出守听界面):先换调色板,再把当前这块屏按新颜色重建。
     * 已经建好的控件不会自己变色,所以只能重建;只在真变了的那一帧做。
     */
    const bool theme_changed = UiTheme_Select(main_theme_for(model));

    /* LVGL 菜单屏(P3)打开时由它接管整屏:先切到空菜单屏,再拆主屏,最后铺菜单控件 */
    if (model->menu.open)
    {
        if (theme_changed)
        {
            UiScreenMenu_Restyle();
        }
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
        const bool want_cb = (model->app_mode == 1);
        if (theme_changed || want_cb != main_cb || (!main_cb && model->watch_screen != main_watch))
        {
            const bool mode_changed = (want_cb != main_cb);
            main_switch_layout();
            if (mode_changed)
            {
                main_show_mode_card(model);
            }
        }
    }

    if (main_cb)
    {
        UiScreenCb_Update(UiModel_CbCurrent());
        return;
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

