/**
 * @file preview_main.c
 * @brief 宿主机界面预览:按固件的方式(320×20 条带、PARTIAL 刷新)渲染,存成 PPM。
 *
 * 每张截图做两件事:
 *  1. 存下"增量刷新"后的画面 —— 也就是面板上真正会看到的东西;
 *  2. 再整屏作废重画一次,和第 1 步逐像素比较。两者不一致说明有残留像素
 *     (控件改了却没把旧区域置脏,或者 PARTIAL 条带没铺满),打印出差异数量。
 *
 * 场景是一串依次推进的状态,中间不重建屏幕,所以能顺带检验"值变了才改"的缓存逻辑。
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lvgl.h"

#include "lv_port.h"
#include "screen_main.h"
#include "ui_boot.h"
#include "ui_model.h"
#include "ui_theme.h"

#define W 320
#define H 240
#define BAND_H 20

extern ui_model_t preview_model;
void Preview_SetE4Value(uint8_t index, const char* value);
void PreviewCb_Run(void (*shot)(const char*), void (*enter_sdr)(void));

static uint16_t fb[H][W];
static uint16_t fb_inc[H][W];
static uint8_t  draw_buf[W * BAND_H * 2] __attribute__((aligned(4)));
static uint32_t now_ms;
static const char* out_dir = ".";
static int ghost_total;

/* ------------------------------------------------------------ 端口 */

static uint32_t tick_cb(void)
{
    return now_ms;
}

static void flush_cb(lv_display_t* disp, const lv_area_t* area, uint8_t* px)
{
    const int32_t w = lv_area_get_width(area);
    const uint16_t* src = (const uint16_t*)px;

    for (int32_t y = area->y1; y <= area->y2; y++)
    {
        memcpy(&fb[y][area->x1], src, (size_t)w * 2);
        src += w;
    }

    lv_display_flush_ready(disp);
}

void UiLvgl_Init(void)
{
    lv_init();
    lv_tick_set_cb(tick_cb);
}

void UiLvgl_DisplayInit(void)
{
    lv_display_t* d = lv_display_create(W, H);
    lv_display_set_color_format(d, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(d, draw_buf, NULL, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(d, flush_cb);
}

void UiLcdHy28_BacklightEnable(bool on)
{
    (void)on;
}

void HAL_Delay(uint32_t ms)
{
    now_ms += ms;
}

/* 固件里这些在 ui_boot_probe.c,读真实硬件;这里给示例数据 */
void UiBoot_LogRam(void)     { UiBoot_Log("RAM", "192 KB", UI_BOOT_ST_OK); }
void UiBoot_LogDisplay(void) { UiBoot_Log("Display", "ST7789V SPI 0x7789", UI_BOOT_ST_OK); }

/* ------------------------------------------------------------ 截图 */

static void write_ppm(const char* path, uint16_t (*img)[W])
{
    FILE* f = fopen(path, "wb");
    if (f == NULL)
    {
        perror(path);
        exit(1);
    }

    fprintf(f, "P6\n%d %d\n255\n", W, H);
    for (int y = 0; y < H; y++)
    {
        for (int x = 0; x < W; x++)
        {
            const uint16_t c = img[y][x];
            const uint8_t r5 = (c >> 11) & 0x1F, g6 = (c >> 5) & 0x3F, b5 = c & 0x1F;
            const uint8_t rgb[3] = {
                (uint8_t)((r5 << 3) | (r5 >> 2)),
                (uint8_t)((g6 << 2) | (g6 >> 4)),
                (uint8_t)((b5 << 3) | (b5 >> 2)),
            };
            fwrite(rgb, 1, 3, f);
        }
    }
    fclose(f);
}

static void shot(const char* name)
{
    now_ms += 50;
    lv_timer_handler();
    lv_refr_now(NULL);
    memcpy(fb_inc, fb, sizeof(fb));

    /* 整屏重画,和增量结果比较 */
    lv_obj_invalidate(lv_screen_active());
    lv_refr_now(NULL);

    int diff = 0;
    int bx1 = W, by1 = H, bx2 = -1, by2 = -1;
    for (int y = 0; y < H; y++)
    {
        for (int x = 0; x < W; x++)
        {
            if (fb[y][x] != fb_inc[y][x])
            {
                diff++;
                bx1 = (x < bx1) ? x : bx1;
                by1 = (y < by1) ? y : by1;
                bx2 = (x > bx2) ? x : bx2;
                by2 = (y > by2) ? y : by2;
            }
        }
    }
    ghost_total += diff;
    if (diff != 0)
    {
        printf("  stale box: x %d..%d  y %d..%d\n", bx1, bx2, by1, by2);
    }

    lv_mem_monitor_t mon;
    lv_mem_monitor(&mon);

    char path[512];
    snprintf(path, sizeof(path), "%s/%s.ppm", out_dir, name);
    write_ppm(path, fb_inc);

    printf("%-22s stale_px=%-6d pool_used=%u%% (%u B, host 64-bit)\n",
           name, diff, (unsigned)mon.used_pct, (unsigned)(mon.total_size - mon.free_size));
}

/* ------------------------------------------------------------ 场景 */

static void model_rx_defaults(void)
{
    ui_model_t* m = &preview_model;
    memset(m, 0, sizeof(*m));

    m->dial_freq = 14074000;
    m->disp_freq = 14074000;
    m->other_freq = 14076500;
    m->mode_text = "USB";
    m->band_name = "20m";
    m->in_ham_band = true;
    m->supply_cv = 1220;
    m->rtc_valid = true;
    m->rtc_h = 3;
    m->rtc_m = 4;
    m->rtc_s = 32;
    snprintf(m->step_text, sizeof(m->step_text), "1kHz");
    m->step_hz = 1000;
    m->filter_text = "2.4k";
    m->power_mw = 5000;
    snprintf(m->power_text, sizeof(m->power_text), "5W");
    m->smeter_dbm = -85.0f;
    m->s_count = 14;
    m->tx_meter_mode = 0;

    m->e4.active = true;
    m->e4.cursor = 0;
    m->e4.count = UiModel_E4ItemCount();
    m->e4.adjusting = false;
    m->e4.mode = UI_E4_MODE_NAV;
    m->e4.usable = 0x00FFFFFFu;     /* 预览默认:24 项全可用 */

    static const char* fk[5] = { "MENU", "SNAP", "SPLIT", "VFO A", "TUNE" };
    for (int i = 0; i < UI_MODEL_FBUTTON_COUNT; i++)
    {
        snprintf(m->fbtn_text[i], sizeof(m->fbtn_text[i]), "%s", fk[i]);
        m->fbtn_valid[i] = true;
        m->fbtn_state[i] = UI_FBTN_NORMAL;
    }
    m->fbtn_state[2] = UI_FBTN_DISABLED;    /* SPLIT 关 */

    /* USB 2.4k 通带;调谐线在中心 */
    m->sp_pass_lo_hz = 150;
    m->sp_pass_hi_hz = 2550;
    m->sp_mark_hz = 0;
    m->sp_waterfall = true;     /* 固件默认 Spectrum Type = DUAL */
    m->sp_style = UI_SP_STYLE_DEFAULT;
    m->sp_palette = UI_SP_PALETTE_DEFAULT;
    m->heatmap_cold = UI_HEATMAP_COLD_DEFAULT;
    m->heatmap_hot = UI_HEATMAP_HOT_DEFAULT;
}

static void main_task(void)
{
    UiScreenMain_Task();
}

/** CB 原型切回 SDR 时调用:建 SDR 主屏并切过去(和后面主屏场景的起点一致)。 */
static void preview_enter_sdr(void)
{
    model_rx_defaults();
    UiScreenMain_Create();
    main_task();
}

/* ------------------------------------------------------------ 菜单场景 */

typedef struct
{
    ui_menu_row_kind_t  kind;
    const char*         label;
    const char*         value;
    ui_menu_val_style_t style;
    uint32_t            rgb;
    uint16_t            count;
} PreviewRow;

#define PR_ITEM(l, v)       { UI_MENU_ROW_ITEM, l, v, UI_MENU_VAL_NORMAL, 0, 0 }
#define PR_STYLED(l, v, s)  { UI_MENU_ROW_ITEM, l, v, s, 0, 0 }
#define PR_COLOR(l, v, rgb) { UI_MENU_ROW_ITEM, l, v, UI_MENU_VAL_SWATCH, rgb, 0 }
#define PR_INFO(l, v)       { UI_MENU_ROW_INFO, l, v, UI_MENU_VAL_NORMAL, 0, 0 }
#define PR_GROUP(l, n)      { UI_MENU_ROW_GROUP, l, NULL, UI_MENU_VAL_NORMAL, 0, n }

static void menu_page(uint8_t depth, const char* title, uint16_t total, uint16_t first,
                      uint8_t cursor_row, bool editing, const PreviewRow* r, size_t n)
{
    ui_menu_view_t* v = &preview_model.menu;
    memset(v, 0, sizeof(*v));

    v->open       = true;
    v->depth      = depth;
    v->title      = title;
    v->total      = total;
    v->first      = first;
    v->cursor_row = cursor_row;
    v->index      = (uint16_t)(first + cursor_row);
    v->editing    = editing;

    for (size_t i = 0; i < n && i < UI_MENU_ROWS; i++)
    {
        v->row[i].kind       = r[i].kind;
        v->row[i].label      = r[i].label;
        v->row[i].style      = r[i].style;
        v->row[i].swatch_rgb = r[i].rgb;
        v->row[i].count      = r[i].count;
        snprintf(v->row[i].value, sizeof(v->row[i].value), "%s", r[i].value ? r[i].value : "");
    }
    preview_model.menu_mode = true;
}

static const PreviewRow pv_top[] =
{
    PR_GROUP("Standard Menu", 37),      PR_GROUP("Configuration Menu", 68),
    PR_GROUP("Display Menu", 27),       PR_GROUP("CW Mode Settings", 17),
    PR_GROUP("Filter Selection", 14),   PR_GROUP("PA Configuration", 52),
    PR_GROUP("System Info", 19),        PR_GROUP("Debug/Exper. Settings", 26),
};

static const PreviewRow pv_std[] =
{
    PR_ITEM("FM Sub Tone Det", "OFF"),
    PR_STYLED("FM Tone Burst", "OFF", UI_MENU_VAL_INACTIVE),
    PR_STYLED("FM Deviation", "5k", UI_MENU_VAL_INACTIVE),
    PR_ITEM("AGC WDSP Mode", "MED"),
    PR_ITEM("AGC WDSP Slope", "35dB"),
    PR_ITEM("AGC WDSP Decay", "250ms"),
    PR_ITEM("AGC WDSP Threshold", "-20"),
    PR_STYLED("AGC WDSP Hang enable", "ON", UI_MENU_VAL_GOOD),
};

static const PreviewRow pv_disp[] =
{
    PR_ITEM("Scope 1/Speed", "5"),
    PR_STYLED("Scope AGC Adj.", "25", UI_MENU_VAL_NORMAL),
    PR_COLOR("Scope Trace Colour", "White", 0xEFF3FF),
    PR_COLOR("Scope BW Trace Colour", "Yellow", 0xFFE000),
    PR_COLOR("Scope BW BCKgr Colour", "Blue", 0x2050FF),
    PR_COLOR("Scope Grid Colour", "Grey", 0x808080),
    PR_STYLED("Spectrum Magnify", "x16", UI_MENU_VAL_WARN),
    PR_ITEM("Spectrum Type", "Scope"),
};

static const PreviewRow pv_pa[] =
{
    PR_ITEM("Tune Power Level", "5W"),
    PR_ITEM("Tune Tone (SSB)", "Single"),
    PR_ITEM("CW PA Bias (If >0 )", "0"),
    PR_ITEM("Reduce Power on Low Bands", "ON"),
    PR_ITEM("Reduce Power on High Bands", "OFF"),
    PR_STYLED("VSWR Protect.threshold", "OFF", UI_MENU_VAL_WARN),
    PR_ITEM("PA Bias", "138"),
    PR_ITEM("160m  5W PWR Adjust", "17"),
};

static const PreviewRow pv_info[] =
{
    PR_INFO("Display", "ST7789V SPI"),
    PR_INFO("Disp. Controller", "0x7789"),
    PR_INFO("Oscillator", "Si570 (DSB)"),
    PR_INFO("SI570", "0x55 / 10.0 MHz"),
    PR_INFO("EEPROM", "24LC1025 / 128k"),
    PR_INFO("CPU", "STM32F407VG r4"),
    PR_INFO("Flash Size (kB)", "1024"),
    PR_INFO("RAM Size (kB)", "192"),
};

#define PV_N(a) (sizeof(a) / sizeof((a)[0]))

int main(int argc, char** argv)
{
    if (argc > 1)
    {
        out_dir = argv[1];
    }

    /* ---------------- 开机画面 */
    UiBoot_Init();

    UiBoot_Log("Config", "internal flash", UI_BOOT_ST_OK);
    UiBoot_Log("Codec", "WM8731", UI_BOOT_ST_OK);
    shot("01_boot_progress");

    UiBoot_Log("Bootloader", "5.0.4", UI_BOOT_ST_OK);
    UiBoot_Log("Local osc", "Si570 (DSB)", UI_BOOT_ST_OK);
    UiBoot_Log("TCXO sensor", "not found", UI_BOOT_ST_FAIL);
    UiBoot_Log("SWR bridge", "mod done", UI_BOOT_ST_OK);
    UiBoot_Log("PA bias", "138", UI_BOOT_ST_OK);
    UiBoot_Log("Firmware", "version changed", UI_BOOT_ST_INFO);
    UiBoot_Finish(false, "boot delay: errors found", 0);
    shot("02_boot_done");

    /*
     * ---------------- CB 模式原型(support/ui-preview/cb/)
     * 放在 SDR 主屏建立之前跑:固件方案里两屏不会同时存在,主屏和 CB 屏一起
     * 留在池子里会把池子吃满。场景末尾"切回 SDR"时先删 CB 屏再建主屏。
     */
    PreviewCb_Run(shot, preview_enter_sdr);

    /* ---------------- 主屏 */
    model_rx_defaults();
    UiScreenMain_Create();
    main_task();
    shot("03_main_rx");

    preview_model.filter_adjusting = true;
    main_task();
    shot("03b_main_bw_adjust");
    preview_model.filter_adjusting = false;
    main_task();

    /*
     * 不可用项跳过回归:USB 默认下 NB 强度 / NR / 陷波 / 峰值 / CW / RTTY / PSK
     * 都不适用,光标停在 AGC 时右侧应当显示 NB(开关) / DSP / FIL / RIT,
     * 而不是按位置连续排出来的 NB 强度、NR、MNT、PEK 那四个转不到的格子。
     */
    preview_model.e4.cursor = 7;                       /* AGC */
    preview_model.e4.usable = 0x00FFFFFFu
            & ~((1u << 5) | (1u << 8) | (1u << 9) | (1u << 10) | (1u << 11)
                | (1u << 17) | (1u << 18) | (1u << 19) | (1u << 20));
    main_task();
    shot("03f_e4_skip_unusable");
    preview_model.e4.usable = 0x00FFFFFFu;
    preview_model.e4.cursor = 0;
    main_task();


    preview_model.sp_span_pm = 200;
    preview_model.sp_zoom_adjusting = true;
    main_task();
    shot("03c_main_zoom_narrow");
    preview_model.sp_span_pm = 1000;
    main_task();
    shot("03d_main_zoom_full");
    preview_model.sp_zoom_adjusting = false;
    preview_model.sp_span_pm = 0;
    main_task();

    /* Spectrum Type = SCOPE:只有频谱,占满整块 */
    preview_model.sp_waterfall = false;
    main_task();
    shot("03g_main_scope_only");

    /* 预览用固定 FFT 帧,切换选项要主动重画。 */
    preview_model.sp_style = UI_SP_STYLE_BARS;
    main_task();
    shot("03g1_scope_bars");
    preview_model.sp_palette = UI_SP_PALETTE_VIOLET;
    preview_model.theme = UI_THEME_LIGHT;
    main_task();
    shot("03g2_scope_bars_violet_light");

    preview_model.sp_waterfall = true;
    preview_model.theme = UI_THEME_DARK;
    preview_model.sp_style = UI_SP_STYLE_LINE;
    preview_model.sp_palette = UI_SP_PALETTE_PHOSPHOR;
    main_task();
    shot("03g3_dual_line_phosphor");
    preview_model.sp_palette = UI_SP_PALETTE_VIOLET;
    main_task();
    shot("03g4_dual_line_violet");
    preview_model.wf_palette = UI_WF_PALETTE_THERMAL;
    main_task();
    shot("03g4a_dual_wf_thermal");
    preview_model.wf_palette = UI_WF_PALETTE_GRAY;
    main_task();
    shot("03g4b_dual_wf_gray");
    preview_model.sp_palette = UI_SP_PALETTE_PHOSPHOR;
    main_task();
    shot("03g4c_dual_wf_gray_green_trace");
    preview_model.wf_palette = UI_WF_PALETTE_THERMAL;
    preview_model.theme = UI_THEME_LIGHT;
    main_task();
    shot("03g4d_dual_wf_thermal_light");
    preview_model.sp_style = UI_SP_STYLE_FILL;
    preview_model.sp_palette = UI_SP_PALETTE_THEME;
    preview_model.wf_palette = UI_WF_PALETTE_FOLLOW;
    main_task();
    shot("03g4e_dual_light");
    preview_model.theme = UI_THEME_DARK;
    main_task();
    shot("03g5_dual_restore");

    static const struct
    {
        const char* name;
        uint8_t spectrum;
        uint8_t waterfall;
    } palettes[] = {
        { "red", UI_SP_PALETTE_RED, UI_WF_PALETTE_RED },
        { "amber", UI_SP_PALETTE_AMBER, UI_WF_PALETTE_AMBER },
        { "blue", UI_SP_PALETTE_BLUE, UI_WF_PALETTE_BLUE },
        { "thermal", UI_SP_PALETTE_THERMAL, UI_WF_PALETTE_THERMAL },
        { "gray", UI_SP_PALETTE_GRAY, UI_WF_PALETTE_GRAY },
        { "orange", UI_SP_PALETTE_ORANGE, UI_WF_PALETTE_ORANGE },
        { "gold", UI_SP_PALETTE_GOLD, UI_WF_PALETTE_GOLD },
        { "lime", UI_SP_PALETTE_LIME, UI_WF_PALETTE_LIME },
        { "teal", UI_SP_PALETTE_TEAL, UI_WF_PALETTE_TEAL },
        { "sky", UI_SP_PALETTE_SKY, UI_WF_PALETTE_SKY },
        { "indigo", UI_SP_PALETTE_INDIGO, UI_WF_PALETTE_INDIGO },
        { "magenta", UI_SP_PALETTE_MAGENTA, UI_WF_PALETTE_MAGENTA },
        { "pink", UI_SP_PALETTE_PINK, UI_WF_PALETTE_PINK },
    };
    for (size_t i = 0; i < sizeof(palettes) / sizeof(palettes[0]); i++)
    {
        char name[64];
        preview_model.sp_palette = palettes[i].spectrum;
        preview_model.wf_palette = palettes[i].waterfall;
        for (uint8_t theme = 0; theme < UI_THEME_COUNT; theme++)
        {
            preview_model.theme = theme;
            main_task();
            snprintf(name, sizeof(name), "03g6_dual_%s_%s", palettes[i].name,
                     theme == UI_THEME_LIGHT ? "light" : "dark");
            shot(name);
        }
    }
    preview_model.theme = UI_THEME_DARK;
    preview_model.sp_palette = UI_SP_PALETTE_THEME;
    preview_model.wf_palette = UI_WF_PALETTE_RED;
    main_task();
    shot("03g7_dual_red_waterfall");
    preview_model.wf_palette = UI_WF_PALETTE_FOLLOW;

    preview_model.sp_heatmap = true;
    main_task();
    shot("03g8a_dual_heatmap_spectrum");
    preview_model.sp_heatmap = false;
    preview_model.wf_heatmap = true;
    main_task();
    shot("03g8b_dual_heatmap_waterfall");
    preview_model.sp_heatmap = true;
    main_task();
    shot("03g8c_dual_heatmap_dark");
    preview_model.heatmap_cold = UI_SP_PALETTE_INDIGO;
    main_task();
    shot("03g8c1_dual_heatmap_cold");
    preview_model.heatmap_hot = UI_SP_PALETTE_GOLD;
    main_task();
    shot("03g8c2_dual_heatmap_custom_dark");
    preview_model.theme = UI_THEME_LIGHT;
    main_task();
    shot("03g8c3_dual_heatmap_custom_light");
    preview_model.heatmap_cold = UI_HEATMAP_COLD_DEFAULT;
    preview_model.heatmap_hot = UI_HEATMAP_HOT_DEFAULT;
    main_task();
    shot("03g8d_dual_heatmap_light");

    preview_model.sp_waterfall = false;
    preview_model.sp_style = UI_SP_STYLE_LINE;
    main_task();
    shot("03g8e_scope_heatmap_line");
    preview_model.sp_style = UI_SP_STYLE_BARS;
    main_task();
    shot("03g8f_scope_heatmap_bars");
    preview_model.sp_style = UI_SP_STYLE_SOLID_BARS;
    main_task();
    shot("03g8f1_scope_heatmap_solid_bars");

    preview_model.sp_waterfall = true;
    preview_model.theme = UI_THEME_DARK;
    preview_model.sp_heatmap = false;
    preview_model.wf_heatmap = false;
    main_task();
    shot("03g8f2_dual_solid_bars");
    preview_model.sp_style = UI_SP_STYLE_FILL;
    main_task();
    shot("03g8g_dual_heatmap_off");

    /* Spectrum Type = 3D WF:整屏守听界面;进、调宽度、CW、发射,再退回主屏 */
    preview_model.sp_waterfall = false;
    preview_model.watch_screen = true;
    main_task();
    shot("03h_watch_3d");
    preview_model.sp_palette = UI_SP_PALETTE_PHOSPHOR;
    main_task();
    shot("03h1_watch_3d_phosphor");
    preview_model.wf_palette = UI_WF_PALETTE_THERMAL;
    main_task();
    shot("03h1a_watch_3d_thermal");
    preview_model.sp_palette = UI_SP_PALETTE_THEME;
    preview_model.wf_palette = UI_WF_PALETTE_RED;
    main_task();
    shot("03h1b_watch_3d_red");
    preview_model.wf_palette = UI_WF_PALETTE_FOLLOW;
    main_task();
    shot("03h2_watch_3d_restore");

    preview_model.wf_heatmap = true;
    main_task();
    shot("03h2a_watch_3d_heatmap_waterfall");
    preview_model.sp_heatmap = true;
    main_task();
    shot("03h2b_watch_3d_heatmap");
    preview_model.heatmap_cold = UI_SP_PALETTE_TEAL;
    preview_model.heatmap_hot = UI_SP_PALETTE_PINK;
    main_task();
    shot("03h2b1_watch_3d_heatmap_custom");
    preview_model.heatmap_cold = UI_HEATMAP_COLD_DEFAULT;
    preview_model.heatmap_hot = UI_HEATMAP_HOT_DEFAULT;
    preview_model.wf_heatmap = false;
    main_task();
    shot("03h2c_watch_3d_heatmap_spectrum");
    preview_model.sp_heatmap = false;

    preview_model.sp_span_pm = 1000;
    preview_model.sp_zoom_adjusting = true;
    main_task();
    shot("03i_watch_zoom_full");
    preview_model.sp_span_pm = 0;
    preview_model.sp_zoom_adjusting = false;

    preview_model.mode_text = "CW-U";
    preview_model.filter_text = "500";
    preview_model.sp_pass_lo_hz = 450;
    preview_model.sp_pass_hi_hz = 950;
    preview_model.sp_mark_hz = 700;
    preview_model.disp_freq = 144300000;
    preview_model.step_hz = 100;
    snprintf(preview_model.step_text, sizeof(preview_model.step_text), "100Hz");
    preview_model.tx_active = true;
    main_task();
    shot("03j_watch_cw_tx");

    model_rx_defaults();
    main_task();
    shot("03k_watch_exit_main");

    /*
     * 长标签回归:实机 21.074.000 / 0.5W / 100Hz。
     * 短文本(5W、1kHz)看不出右侧两列挤在一起,这里专门把最长的情况固定下来。
     */
    model_rx_defaults();
    preview_model.disp_freq = 21074000;
    preview_model.other_freq = 21003000;
    preview_model.vfo_b = true;
    preview_model.filter_text = "2.7k";
    preview_model.power_mw = 500;
    snprintf(preview_model.power_text, sizeof(preview_model.power_text), "0.5W");
    preview_model.step_hz = 100;
    snprintf(preview_model.step_text, sizeof(preview_model.step_text), "100Hz");
    main_task();
    shot("03e_main_long_labels");
    model_rx_defaults();
    main_task();

    /* 转编码器到 RIT(重排后位置 15),进 SET,信号变强 */
    preview_model.e4.cursor = 15;
    preview_model.e4.adjusting = true;
    preview_model.e4.mode = UI_E4_MODE_SET;
    Preview_SetE4Value(15, "+120");
    preview_model.s_count = 22;
    preview_model.smeter_dbm = -53.0f;
    preview_model.step_hz = 100;
    snprintf(preview_model.step_text, sizeof(preview_model.step_text), "100Hz");
    main_task();
    shot("04_main_adjust_rit");

    /* 编码器调频率:步进下划线只在这一状态显示 */
    preview_model.e4.adjusting = false;
    preview_model.e4.mode = UI_E4_MODE_TUNE;
    main_task();
    shot("04b_main_tune");

    /* 最长步进文字:STEP100kHz 要装得下 */
    preview_model.step_hz = 100000;
    snprintf(preview_model.step_text, sizeof(preview_model.step_text), "100kHz");
    main_task();
    shot("04c_main_tune_100k");

    /* 长按进度:调频率 / 浏览 / 调值三种底色下的中途状态 */
    preview_model.e4.hold_pm = 600;
    main_task();
    shot("04d_hold_tune");

    preview_model.e4.mode = UI_E4_MODE_NAV;
    preview_model.e4.hold_pm = 600;
    main_task();
    shot("04e_hold_nav");

    preview_model.e4.mode = UI_E4_MODE_SET;
    preview_model.e4.adjusting = true;
    preview_model.e4.hold_pm = 950;
    main_task();
    shot("04f_hold_set_almost");

    preview_model.e4.mode = UI_E4_MODE_SPAN;
    preview_model.e4.adjusting = false;
    preview_model.e4.hold_pm = 600;
    main_task();
    shot("04g_hold_span");

    preview_model.e4.hold_pm = 0;
    preview_model.e4.mode = UI_E4_MODE_NAV;

    /* 快捷功能项、SPLIT + LOCK + VFO B、削波 */
    preview_model.e4.cursor = 23;           /* 最后一项 DIG:右边整段接回音频族 */
    preview_model.e4.adjusting = false;
    preview_model.e4.mode = UI_E4_MODE_NAV;
    preview_model.split = true;
    preview_model.freq_lock = true;
    preview_model.vfo_b = true;
    preview_model.adc_clip = true;
    preview_model.s_count = 30;
    preview_model.smeter_dbm = -13.0f;
    preview_model.mode_text = "LSB";
    preview_model.sp_pass_lo_hz = -2550;
    preview_model.sp_pass_hi_hz = -150;
    preview_model.band_name = "40m";
    preview_model.disp_freq = 7074000;
    preview_model.other_freq = 7050000;
    preview_model.step_hz = 10;
    snprintf(preview_model.step_text, sizeof(preview_model.step_text), "10Hz");
    snprintf(preview_model.fbtn_text[3], sizeof(preview_model.fbtn_text[3]), "VFO B");
    preview_model.fbtn_state[2] = UI_FBTN_ACTIVE;
    main_task();
    shot("05_main_split_lock_clip");

    /* 带外(通用段):功率徽章变亮黄底 */
    model_rx_defaults();
    preview_model.dial_freq = 9650000;
    preview_model.disp_freq = 9650000;
    preview_model.band_name = "31m";
    preview_model.in_ham_band = false;
    main_task();
    shot("05b_main_offband");

    /* 系统状态定宽:位数变化时位置不动;无读数 / 无 RTC */
    model_rx_defaults();
    preview_model.supply_cv = 983;
    preview_model.rtc_h = 12;
    preview_model.rtc_m = 34;
    preview_model.rtc_s = 56;
    main_task();
    shot("05c_main_sys_wide");

    model_rx_defaults();
    preview_model.supply_cv = 300;
    preview_model.rtc_valid = false;
    main_task();
    shot("05d_main_sys_nortc");

    /* 发射 */
    model_rx_defaults();
    preview_model.tx_active = true;
    preview_model.fwd_power_unit = 15;
    preview_model.tx_meter_mode = 0;
    preview_model.tx_meter_value = 6;
    preview_model.tx_meter_red = 13;
    preview_model.e4.cursor = 2;            /* CMP(重排后在音频族) */
    preview_model.fbtn_state[4] = UI_FBTN_ALERT;
    main_task();
    shot("06_main_tx_swr");

    preview_model.tx_meter_mode = 2;        /* ALC */
    preview_model.tx_meter_value = 18;
    preview_model.fwd_power_unit = 28;
    main_task();
    shot("07_main_tx_alc");

    /* 回到接收,变频器下的长频率、CW */
    model_rx_defaults();
    preview_model.disp_freq = 144300000;
    preview_model.other_freq = 0;
    preview_model.transverter = true;
    preview_model.mode_text = "CW-U";
    preview_model.band_name = "2m";
    preview_model.filter_text = "500";
    preview_model.sp_pass_lo_hz = 450;
    preview_model.sp_pass_hi_hz = 950;
    preview_model.sp_mark_hz = 700;
    preview_model.step_hz = 100000;
    snprintf(preview_model.step_text, sizeof(preview_model.step_text), "100kHz");
    preview_model.e4.cursor = 23;           /* 最后一项 DIG:右边整段接回音频族 */
    preview_model.s_count = 3;
    main_task();
    shot("08_main_xvtr_cw_wrap");

    /* ---------------- 解码文本条 */
    model_rx_defaults();
    preview_model.mode_text = "CW-U";
    preview_model.filter_text = "500";
    preview_model.sp_pass_lo_hz = 450;
    preview_model.sp_pass_hi_hz = 950;
    preview_model.sp_mark_hz = 700;
    preview_model.decode_on = true;
    preview_model.cw_wpm_on = true;
    preview_model.cw_wpm = 0;
    main_task();
    shot("08b_cw_decode_wait");

    preview_model.cw_wpm = 18;
    snprintf(preview_model.decode_text, sizeof(preview_model.decode_text),
             "CQ CQ CQ DE BG7XYZ BG7XYZ PSE K  BG7XYZ DE JA1ABC GM UR 599 5");
    main_task();
    shot("08c_cw_decode_long");

    /* 调谐指示:载波偏高 40 Hz */
    preview_model.snap_on = true;
    preview_model.snap_valid = true;
    preview_model.snap_delta_hz = 40;
    main_task();
    shot("08e_cw_snap_high");

    /* 偏低 85 Hz */
    preview_model.snap_delta_hz = -85;
    main_task();
    shot("08f_cw_snap_low");

    /* 对准 */
    preview_model.snap_delta_hz = 6;
    main_task();
    shot("08g_cw_snap_locked");

    /* AM:只有调谐指示,载波超出量程 */
    preview_model.decode_on = false;
    preview_model.cw_wpm_on = false;
    preview_model.mode_text = "SAM";
    preview_model.sp_pass_lo_hz = -2500;
    preview_model.sp_pass_hi_hz = 2500;
    preview_model.sp_mark_hz = 0;
    preview_model.decode_text[0] = 0;
    preview_model.snap_delta_hz = -420;
    main_task();
    shot("08h_sam_snap_pinned");

    /* AM:对称通带,FIL 徽章写 +/-半宽(曾经写 ±,内置字体没有这个字,画成缺字框) */
    model_rx_defaults();
    preview_model.mode_text = "AM";
    preview_model.filter_text = "1.4k";
    preview_model.sp_pass_lo_hz = -1400;
    preview_model.sp_pass_hi_hz = 1400;
    main_task();
    shot("08j_am_symmetric");

    /* 没检测到载波 */
    preview_model.snap_valid = false;
    main_task();
    shot("08i_sam_snap_nocarrier");
    preview_model.snap_on = false;

    preview_model.cw_wpm_on = false;
    preview_model.mode_text = "RTTY";
    snprintf(preview_model.decode_text, sizeof(preview_model.decode_text), "RYRYRY CQ TEST");
    main_task();
    shot("08d_rtty_decode");

    /* ---------------- 菜单 */
    model_rx_defaults();
    preview_model.s_count = 12;
    menu_page(0, NULL, 9, 0, 2, false, pv_top, PV_N(pv_top));
    main_task();
    shot("09_menu_top");

    menu_page(1, "Standard Menu", 37, 10, 3, false, pv_std, PV_N(pv_std));
    main_task();
    shot("10_menu_group_nav");

    menu_page(1, "Standard Menu", 37, 10, 3, true, pv_std, PV_N(pv_std));
    snprintf(preview_model.menu.row[3].value, UI_MENU_VALUE_LEN, "SLOW");
    main_task();
    shot("11_menu_edit");

    menu_page(1, "Display Menu", 27, 8, 3, true, pv_disp, PV_N(pv_disp));
    main_task();
    shot("12_menu_colors_edit");

    /* PA 菜单里按 F5 TUNE:摘要条换成发射电平,TUNE 键变红 */
    menu_page(1, "PA Configuration", 52, 0, 0, true, pv_pa, PV_N(pv_pa));
    preview_model.tx_active = true;
    preview_model.tx_meter_mode = 2;
    preview_model.tx_meter_value = 20;
    preview_model.tx_meter_red = 24;
    preview_model.fbtn_state[4] = UI_FBTN_ALERT;
    main_task();
    shot("13_menu_pa_tune");

    model_rx_defaults();
    menu_page(1, "System Info", 19, 0, 5, false, pv_info, PV_N(pv_info));
    main_task();
    shot("14_menu_sysinfo");

    /* 组的最后一页不满 8 行 */
    menu_page(1, "CW Mode Settings", 17, 16, 0, false, pv_std, 1);
    main_task();
    shot("15_menu_last_page");

    /* 退出菜单:主屏要整屏恢复,且没有残留 */
    model_rx_defaults();
    main_task();
    shot("16_menu_exit_main");

    printf("stale pixels total: %d\n", ghost_total);
    return ghost_total == 0 ? 0 : 2;
}
