/**
 * @file preview_cb.c
 * @brief CB 模式原型的预览场景。由 preview_main.c 在 SDR 场景之后调用。
 *
 * 流程模拟 PC13 短按:SDR 主屏 → 建 CB 屏并切过去 → 过场卡片 → 若干 CB 场景
 * → 再按一次回到 SDR(过场卡片)。
 *
 * 注意:原型里 SDR 主屏没有删(固件方案是两屏不同时存在),所以这里打印的
 * 池占用偏高,只看趋势。
 */

#include <stdio.h>
#include <string.h>

#include "lvgl.h"

#include "cb_view.h"
#include "screen_cb.h"
#include "ui_boot.h"

static ui_cb_view_t v;

static void e4_add(const char* s, const char* l, ui_category_t cat, const char* val)
{
    if (v.e4_count >= CB_E4_MAX)
    {
        return;
    }
    cb_e4_item_t* it = &v.e4[v.e4_count++];
    it->short_name = s;
    it->long_name = l;
    it->cat = cat;
    snprintf(it->value, sizeof(it->value), "%s", val);
}

static void fkeys(const char* a, const char* b, const char* c, const char* d, const char* e)
{
    const char* t[UI_MODEL_FBUTTON_COUNT] = { a, b, c, d, e };
    for (int i = 0; i < UI_MODEL_FBUTTON_COUNT; i++)
    {
        snprintf(v.fkey_text[i], sizeof(v.fkey_text[i]), "%s", t[i]);
        v.fkey_state[i] = UI_FBTN_NORMAL;
    }
}

static void neighbors(uint8_t c0, uint8_t c1, uint8_t c2, uint8_t c3, uint8_t c4,
                      uint8_t l0, uint8_t l1, uint8_t l2, uint8_t l3, uint8_t l4)
{
    const uint8_t ch[CB_NEIGHBORS] = { c0, c1, c2, c3, c4 };
    const uint8_t lv[CB_NEIGHBORS] = { l0, l1, l2, l3, l4 };
    for (int i = 0; i < CB_NEIGHBORS; i++)
    {
        v.nb[i].channel = ch[i];
        v.nb[i].level = lv[i];
    }
}

/** CEPT 40,19 号信道 FM,静噪关着,没信号。 */
static void cb_defaults(void)
{
    memset(&v, 0, sizeof(v));

    v.channel = 19;
    v.freq_hz = 27185000;
    v.region_text = "CEPT 40";
    v.mode_text = "FM";
    snprintf(v.power_text, sizeof(v.power_text), "4W");
    v.reg_b = false;
    v.other_channel = 9;
    v.other_freq_hz = 27065000;
    v.roger = false;

    v.s_seg = 3;
    v.s_text = "S1";
    v.sql_seg = 8;
    v.busy = false;

    neighbors(17, 18, 19, 20, 21, 0, 12, 0, 48, 0);

    /*
     * E4 子集:CB 下光标默认停在 SQL。顺序 DSP → 调谐 → 音频,族内连续,
     * 和 SDR 平表同一套族色。CW / RTTY / PSK / 键控 / 宏在 CB 下隐藏。
     */
    e4_add("SQL", "Squelch",      UI_CAT_DSP,   "5");
    e4_add("RFG", "RF Gain",      UI_CAT_DSP,   "35");
    e4_add("NB",  "NB Strength",  UI_CAT_DSP,   "3");
    e4_add("NB",  "Noise Blank",  UI_CAT_DSP,   "ON");
    e4_add("NR",  "NR Strength",  UI_CAT_DSP,   "5");
    e4_add("DSP", "DSP Mode",     UI_CAT_DSP,   "NR");
    e4_add("FIL", "Filter",       UI_CAT_DSP,   "6.0k");
    e4_add("SCN", "Scan",         UI_CAT_VFO,   "OFF");
    e4_add("DW",  "Dual Watch",   UI_CAT_VFO,   "OFF");
    e4_add("AFG", "Audio Gain",   UI_CAT_AUDIO, "12");
    e4_add("IN",  "Input Gain",   UI_CAT_AUDIO, "5");
    e4_add("CMP", "TX Compress",  UI_CAT_AUDIO, "4");
    e4_add("BAS", "Bass Gain",    UI_CAT_AUDIO, "-2");
    e4_add("TRB", "Treble Gain",  UI_CAT_AUDIO, "+3");
    e4_add("IN",  "TX Input",     UI_CAT_AUDIO, "MIC");
    e4_add("RGR", "Roger Beep",   UI_CAT_AUDIO, "OFF");
    v.e4_cursor = 0;

    fkeys("MENU", "METER", "FAV", "CH A", "TUNE");

    v.supply_cv = 1260;
}

static uint32_t pool_used(void)
{
    lv_mem_monitor_t mon;
    lv_mem_monitor(&mon);
    return (uint32_t)(mon.total_size - mon.free_size);
}

void PreviewCb_Run(void (*shot)(const char*), void (*enter_sdr)(void))
{
    /* ---- PC13 短按:→ CB ---- */
    cb_defaults();
    lv_obj_t* scr = UiScreenCb_Create();
    lv_screen_load(scr);
    UiBoot_Release();       /* 开机直接进 CB(上次关机在 CB):和主屏一样,先切过去再拆开机画面 */
    UiScreenCb_Update(&v);
    printf("CB screen only (boot released): %u B of pool (host 64-bit)\n", (unsigned)pool_used());
    UiModeCard_Show(UI_APP_CB, "CEPT 40   CH 19   FM");
    shot("20_cb_switch_card");
    UiModeCard_Hide();

    /* ---- 空闲:静噪关着,S 表压暗,门限标记在 S4 ---- */
    UiScreenCb_Update(&v);
    shot("21_cb_rx_idle");

    /* ---- 有人说话:静噪打开,BUSY,邻近条当前格亮 ---- */
    v.busy = true;
    v.s_seg = 14;
    v.s_text = "S7";
    v.nb[2].level = 72;
    UiScreenCb_Update(&v);
    shot("22_cb_rx_busy");

    /* ---- E4 调静噪:卡片变琥珀,门限标记跟着走到 S8(信号在门限下,门关上) ---- */
    v.e4_adjusting = true;
    v.e4_mode = UI_E4_MODE_SET;
    v.sql_adjusting = true;
    snprintf(v.e4[0].value, sizeof(v.e4[0].value), "8");
    v.sql_seg = 16;
    v.busy = false;
    UiScreenCb_Update(&v);
    shot("23_cb_sql_adjust");

    /* ---- 发射:信道号变红,TX 徽章,PO 表 ---- */
    cb_defaults();
    v.tx = true;
    v.po_seg = 26;
    v.po_text = "3.6W";
    v.nb[2].level = 100;
    UiScreenCb_Update(&v);
    shot("24_cb_tx");

    /* ---- F4 切到 CH B = 9 号紧急信道,AM 1W,强信号 ---- */
    cb_defaults();
    v.channel = 9;
    v.freq_hz = 27065000;
    v.reg_b = true;
    v.other_channel = 19;
    v.other_freq_hz = 27185000;
    v.emergency = true;
    v.mode_text = "AM";
    snprintf(v.power_text, sizeof(v.power_text), "1W");
    v.busy = true;
    v.s_seg = 21;
    v.s_text = "S9+10";
    snprintf(v.fkey_text[3], sizeof(v.fkey_text[3]), "CH B");
    neighbors(7, 8, 9, 10, 11, 0, 0, 90, 20, 0);
    v.e4_cursor = 9;    /* E4 停在 AFG:音频族 */
    UiScreenCb_Update(&v);
    shot("25_cb_ch9_emergency_am");

    /* ---- 地区 DE 80,BND± 切到 41-80 段 ---- */
    cb_defaults();
    v.region_text = "DE 80";
    v.channel = 41;
    v.freq_hz = 26565000;
    v.other_channel = 19;
    v.other_freq_hz = 27185000;
    neighbors(39, 40, 41, 42, 43, 30, 0, 0, 0, 55);
    UiScreenCb_Update(&v);
    shot("26_cb_de80_ch41");

    /* ---- UK 27/81:扫描中 + 收藏 + 尾音 ---- */
    cb_defaults();
    v.region_text = "UK 27/81";
    v.channel = 14;
    v.freq_hz = 27731250;
    v.other_channel = 9;
    v.other_freq_hz = 27681250;
    v.scan = true;
    v.favorite = true;
    v.roger = true;
    v.busy = true;
    v.s_seg = 12;
    v.s_text = "S6";
    neighbors(12, 13, 14, 15, 16, 0, 35, 60, 0, 15);
    v.fkey_state[2] = UI_FBTN_ACTIVE;
    v.e4_cursor = 7;    /* E4 停在 SCN */
    snprintf(v.e4[7].value, sizeof(v.e4[7].value), "FAV");
    UiScreenCb_Update(&v);
    shot("27_cb_uk_scan_fav");

    /* ---- 双守 19 + 9,锁定 ---- */
    cb_defaults();
    v.dual_watch = true;
    v.lock = true;
    v.e4_cursor = 8;
    snprintf(v.e4[8].value, sizeof(v.e4[8].value), "A+B");
    UiScreenCb_Update(&v);
    shot("28_cb_dual_watch_lock");

    /*
     * ---- 再按 PC13:CB → SDR ----
     * 和固件的换屏顺序一致:先切到空屏、删 CB 屏,再铺 SDR 主屏,两屏不同时占池子。
     */
    lv_obj_t* blank = lv_obj_create(NULL);
    lv_screen_load(blank);
    UiScreenCb_Destroy();
    enter_sdr();
    lv_obj_delete(blank);
    UiModeCard_Show(UI_APP_SDR, "20m   USB   14.074");
    shot("29_sdr_switch_card");
    UiModeCard_Hide();
}
