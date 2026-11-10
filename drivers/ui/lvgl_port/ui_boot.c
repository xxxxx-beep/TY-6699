/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file ui_boot.c
 * @brief LVGL 启动画面(只管画;取数在 ui_boot_probe.c)。
 *
 * 版式(320x240),配色与组件见 docs/ui-visual-spec.md:
 *
 *     0 ┌──────────────────────────────────────────┐
 *       │ HF SDR                          [FW 1.0.0]│  页眉面板 PANEL
 *       │ 6699 SDR                                  │  型号 Montserrat 28
 *    56 ╞══════════════════════════════════════════╡  2 px 青色强调线
 *    66 │ SELF TEST                        7 passed │  小节标题 + 计数
 *    84 │▒RAM           128 KB               [ OK ]▒│  日志:每行 20 px,
 *       │ Display       ST7789V SPI 0x7789   [ OK ] │  偶数行带底纹,
 *       │▒Config        internal flash       [ OK ]▒│  视口 6 行,
 *       │ …                                         │  超出自动上滚
 *   212 │ ▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬░░░░░░░░░░░░░░░░░░░ │  进度条 3 px
 *   220 │ power on self test                        │  底部状态
 *   240 └──────────────────────────────────────────┘
 *
 * 状态用徽章(彩底深字)而不是单个符号:OK 绿、FAIL 红、INFO 青。
 */

#include "ui_boot.h"

#ifdef UHSDR_LVGL_BOOT

#include <stdio.h>

#include "lvgl.h"

#include "lv_port.h"
#include "ui_lcd_hy28.h"
#include "ui_theme.h"
#include "uhsdr_board.h"
#include "uhsdr_version.h"

/* ---------------------------------------------------------------- 版式 */

#define BOOT_PAD_X          10      /* 左右外边距 */

#define BOOT_HDR_H          56      /* 页眉面板高度 */
#define BOOT_EYEBROW_Y      8
#define BOOT_TITLE_Y        20
#define BOOT_ACCENT_H       2

#define BOOT_SECTION_Y      65

#define BOOT_LOG_X          6
#define BOOT_LOG_Y          84
#define BOOT_LOG_W          (UI_SCREEN_W - 2 * BOOT_LOG_X)
#define BOOT_ROW_H          20
#define BOOT_LOG_ROWS       6
#define BOOT_LOG_H          (BOOT_ROW_H * BOOT_LOG_ROWS)    /* 正好 6 行,不留半行 */
#define BOOT_LOG_MAX_ROWS   16      /* 再多也没有意义,防止内存池被吃光 */

#define BOOT_ROW_NAME_X     6
#define BOOT_ROW_NAME_W     100     /* 最长的名称 "TCXO sensor" 约 101 px(14 号) */
#define BOOT_ROW_VAL_X      108
#define BOOT_ROW_VAL_W      150     /* 最长的值 "ST7789V SPI 0x7789" 约 150 px */
#define BOOT_ROW_BADGE_W    42
#define BOOT_ROW_BADGE_X    (BOOT_LOG_W - BOOT_ROW_BADGE_W - 4)

#define BOOT_BAR_X          BOOT_PAD_X
#define BOOT_BAR_Y          212
#define BOOT_BAR_W          (UI_SCREEN_W - 2 * BOOT_PAD_X)
#define BOOT_BAR_H          3

#define BOOT_FOOT_Y         220

/** 进度条按"预计这么多行"折算,正常板子上是 9~10 行。 */
#define BOOT_LOG_EXPECTED   10

/* ---------------------------------------------------------------- 状态 */

static lv_obj_t* boot_scr;
static lv_obj_t* boot_log_view;
static lv_obj_t* boot_bar_fill;
static lv_obj_t* boot_foot;
static lv_obj_t* boot_count;

static uint8_t boot_log_rows;
static uint8_t boot_fail_rows;
static bool    boot_ready;

/* ---------------------------------------------------------------- 工具 */

/** @brief 单行、超长省略的标签。 */
static lv_obj_t* boot_label(lv_obj_t* parent, int x, int y, int w,
                            const lv_font_t* font, uint32_t color)
{
    lv_obj_t* l = UiTheme_Label(parent, x, y, w, color);

    lv_label_set_long_mode(l, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(l, font, 0);

    return l;
}

static const char* boot_status_text(UiBootStatus_t status)
{
    switch (status)
    {
    case UI_BOOT_ST_OK:
        return "OK";
    case UI_BOOT_ST_FAIL:
        return "FAIL";
    default:
        return "INFO";
    }
}

static uint32_t boot_status_color(UiBootStatus_t status)
{
    switch (status)
    {
    case UI_BOOT_ST_OK:
        return UI_C_GOOD;
    case UI_BOOT_ST_FAIL:
        return UI_C_TX;
    default:
        return UI_C_VFO;
    }
}

/** @brief 进度条设定百分比。宽度至少 1 px,免得 LVGL 把 0 宽对象当成无效。 */
static void boot_set_progress(int pct)
{
    if (pct < 0)
    {
        pct = 0;
    }
    if (pct > 100)
    {
        pct = 100;
    }

    int w = (BOOT_BAR_W * pct) / 100;
    if (w < 1)
    {
        w = 1;
    }

    lv_obj_set_width(boot_bar_fill, w);
}

static void boot_update_count(void)
{
    char buf[32];
    const unsigned passed = (unsigned)(boot_log_rows - boot_fail_rows);

    if (boot_fail_rows != 0)
    {
        snprintf(buf, sizeof(buf), "%u passed, %u failed", passed, (unsigned)boot_fail_rows);
    }
    else
    {
        snprintf(buf, sizeof(buf), "%u passed", passed);
    }

    lv_label_set_text(boot_count, buf);
    UiTheme_LabelColor(boot_count, (boot_fail_rows != 0) ? UI_C_TX : UI_C_MUTED);
}

/* ---------------------------------------------------------------- 对外 */

void UiBoot_Log(const char* name, const char* value, UiBootStatus_t status)
{
    if (!boot_ready || (boot_log_rows >= BOOT_LOG_MAX_ROWS))
    {
        return;
    }

    const int y = (int)boot_log_rows * BOOT_ROW_H;

    /* 偶数行带一层底纹,长列表里眼睛不会串行 */
    lv_obj_t* row = UiTheme_Panel(boot_log_view, 0, y, BOOT_LOG_W, BOOT_ROW_H,
                                  UI_C_PANEL, UI_RADIUS_CHIP);
    if ((boot_log_rows & 1U) != 0U)
    {
        lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
    }

    lv_obj_t* n = boot_label(row, BOOT_ROW_NAME_X, 2, BOOT_ROW_NAME_W, UI_FONT_SMALL, UI_C_MUTED);
    lv_label_set_text(n, name);

    lv_obj_t* v = boot_label(row, BOOT_ROW_VAL_X, 2, BOOT_ROW_VAL_W, UI_FONT_SMALL, UI_C_TEXT);
    lv_label_set_text(v, value);

    lv_obj_t* b = UiTheme_Badge(row, BOOT_ROW_BADGE_X, (BOOT_ROW_H - UI_BADGE_H) / 2, BOOT_ROW_BADGE_W);
    UiTheme_BadgeSet(b, boot_status_text(status), boot_status_color(status), UI_C_ON_FILL_TEXT);

    boot_log_rows++;
    if (status == UI_BOOT_ST_FAIL)
    {
        boot_fail_rows++;
    }

    boot_update_count();
    boot_set_progress(((int)boot_log_rows * 100) / BOOT_LOG_EXPECTED);

    /* 新行滚进视口:行数还没填满时不会动,填满之后每加一行上滚一行 */
    lv_obj_scroll_to_view(row, LV_ANIM_OFF);
    lv_refr_now(NULL);
}

void UiBoot_Init(void)
{
    if (boot_ready)
    {
        return;
    }

    UiLvgl_Init();
    UiLvgl_DisplayInit();

    boot_log_rows  = 0;
    boot_fail_rows = 0;

    /*
     * 背景刻意用纯色而不是渐变。LVGL 9.6 的软件渲染器在 PARTIAL 模式下画
     * 带 bg_grad 的大对象时,不会把渐变真正铺进每一块刷新区域 —— 结果是
     * 缓冲区里上一条带的内容留在原地,屏幕上一片重影(与 SPI 速率无关)。
     */
    boot_scr = lv_obj_create(NULL);
    lv_obj_remove_style_all(boot_scr);
    lv_obj_set_scrollable(boot_scr, false);
    lv_obj_set_style_bg_opa(boot_scr, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(boot_scr, lv_color_hex(UI_C_BG), 0);
    lv_screen_load(boot_scr);

    /* --- 页眉面板 + 强调线 --- */
    UiTheme_Box(boot_scr, 0, 0, UI_SCREEN_W, BOOT_HDR_H, UI_C_PANEL);
    UiTheme_Box(boot_scr, 0, BOOT_HDR_H, UI_SCREEN_W, BOOT_ACCENT_H, UI_C_VFO);

    lv_obj_t* series = boot_label(boot_scr, BOOT_PAD_X, BOOT_EYEBROW_Y, 200, UI_FONT_TINY, UI_C_VFO);
    lv_label_set_text(series, TRX_NAME);
    lv_obj_set_style_text_letter_space(series, 2, 0);

    lv_obj_t* title = boot_label(boot_scr, BOOT_PAD_X, BOOT_TITLE_Y, 220, UI_FONT_LARGE, UI_C_TEXT);
    lv_label_set_text(title, TRX_MODEL_NAME);

    lv_obj_t* version = UiTheme_Badge(boot_scr, 0, BOOT_EYEBROW_Y - 1, 0);
    UiTheme_BadgeSet(version, "FW " UHSDR_VER_MAJOR "." UHSDR_VER_MINOR "." UHSDR_VER_RELEASE,
                     UI_C_RAISED, UI_C_MUTED);
    lv_obj_align(version, LV_ALIGN_TOP_RIGHT, -BOOT_PAD_X, BOOT_EYEBROW_Y - 1);

    /* --- 小节标题 + 计数 --- */
    lv_obj_t* section = boot_label(boot_scr, BOOT_PAD_X, BOOT_SECTION_Y, 150, UI_FONT_TINY, UI_C_DIM);
    lv_label_set_text(section, "SELF TEST");
    lv_obj_set_style_text_letter_space(section, 2, 0);

    boot_count = boot_label(boot_scr, UI_SCREEN_W - BOOT_PAD_X - 150, BOOT_SECTION_Y, 150,
                            UI_FONT_TINY, UI_C_MUTED);
    lv_obj_set_style_text_align(boot_count, LV_TEXT_ALIGN_RIGHT, 0);
    lv_label_set_text(boot_count, "");

    /* --- 日志视口 --- */
    boot_log_view = lv_obj_create(boot_scr);
    lv_obj_remove_style_all(boot_log_view);
    lv_obj_set_pos(boot_log_view, BOOT_LOG_X, BOOT_LOG_Y);
    lv_obj_set_size(boot_log_view, BOOT_LOG_W, BOOT_LOG_H);
    lv_obj_set_scroll_dir(boot_log_view, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(boot_log_view, LV_SCROLLBAR_MODE_OFF);

    /* --- 进度条 --- */
    lv_obj_t* track = UiTheme_Box(boot_scr, BOOT_BAR_X, BOOT_BAR_Y, BOOT_BAR_W, BOOT_BAR_H, UI_C_RAISED);
    boot_bar_fill = UiTheme_Box(track, 0, 0, 1, BOOT_BAR_H, UI_C_VFO);

    /* --- 底部状态 --- */
    boot_foot = boot_label(boot_scr, BOOT_PAD_X, BOOT_FOOT_Y, UI_SCREEN_W - 2 * BOOT_PAD_X,
                           UI_FONT_SMALL, UI_C_MUTED);
    lv_label_set_text(boot_foot, "power on self test");

    boot_ready = true;

    /* 前两条现在就已经能读到:RAM 在 Board_RamSizeDetection 里探过,
       显示屏在 Board_InitMinimal 里探过 */
    UiBoot_LogRam();
    UiBoot_LogDisplay();

    /* 第一屏画完再开背光,避免面板初始内容闪一下 */
    lv_refr_now(NULL);
    UiLcdHy28_BacklightEnable(true);
}

void UiBoot_Finish(bool ok, const char* msg, uint32_t hold_ms)
{
    if (!boot_ready)
    {
        return;
    }

    boot_set_progress(100);
    UiTheme_BgColor(boot_bar_fill, ok ? UI_C_GOOD : UI_C_TX);
    lv_label_set_text(boot_foot, msg);
    UiTheme_LabelColor(boot_foot, ok ? UI_C_GOOD : UI_C_TX);
    lv_refr_now(NULL);

    HAL_Delay(hold_ms);
}

bool UiBoot_IsActive(void)
{
    return boot_ready;
}

void UiBoot_Release(void)
{
    if (!boot_ready)
    {
        return;
    }

    boot_ready    = false;
    boot_log_view = NULL;
    boot_bar_fill = NULL;
    boot_foot     = NULL;
    boot_count    = NULL;

    /* 整棵树一起删:日志行都是 boot_scr 的子孙,删屏就是删全部 */
    if (boot_scr != NULL)
    {
        lv_obj_delete(boot_scr);
        boot_scr = NULL;
    }
}

#else /* UHSDR_LVGL_BOOT */

/*
 * 没有 LVGL 启动画面时这些函数必须仍然可调用,调用方不必到处写 #ifdef。
 * 这里刻意什么都不做,旧文本启动画面会照常绘制。
 */

void UiBoot_Init(void)
{
}

void UiBoot_Log(const char* name, const char* value, UiBootStatus_t status)
{
    (void)name;
    (void)value;
    (void)status;
}

void UiBoot_Finish(bool ok, const char* msg, uint32_t hold_ms)
{
    (void)ok;
    (void)msg;
    (void)hold_ms;
}

bool UiBoot_IsActive(void)
{
    return false;
}

void UiBoot_Release(void)
{
}

#endif /* UHSDR_LVGL_BOOT */
