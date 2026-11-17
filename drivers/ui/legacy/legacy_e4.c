/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file legacy_e4.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "legacy_e4.h"
#include "control_mode.h"
#include "input_e4.h"
#include "ui_util.h"

void UiDriver_InvalidateDisplayCaches(void);
#ifdef UI_BRD_MCHF
void UiDriver_E4MarkStatusDirtyIfOverlapped(uint16_t x, uint16_t w);
#endif
#ifdef UI_BRD_MCHF
static void UiDriver_E4FormatAdjustValue(uint8_t item, char* out, size_t out_len);
#endif
#ifdef UI_BRD_MCHF
static const char* UiDriver_E4DspModeText(uint8_t mode);
#endif
#ifdef UI_BRD_MCHF
static const char* UiDriver_E4InputText(void);
#endif
#ifdef UI_BRD_MCHF
static const char* UiDriver_E4KeyerModeText(void);
#endif
#ifdef UI_BRD_MCHF
static void UiDriver_E4FormatQuickValue(uint8_t item, char* out, size_t out_len);
#endif
#ifdef UI_BRD_MCHF
void UiDriver_E4FormatValue(uint8_t index, char* out, size_t out_len);
#endif
#ifdef UI_BRD_MCHF
static void UiDriver_E4DrawBorder(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t color, uint8_t thickness);
#endif
#ifdef UI_BRD_MCHF
static void UiDriver_E4DrawCompactRow(uint16_t y, const char* short_name, const char* value);
#endif
#ifdef UI_BRD_MCHF
static void UiDriver_E4DrawActiveRows(uint16_t y, const char* long_name, const char* value, bool quick, bool editing);
#endif
#ifdef UI_BRD_MCHF
static void UiDriver_E4BuildVisibleItems(uint8_t* visible, uint8_t visible_count, uint8_t current, uint8_t count, bool (*applicable)(uint8_t));
#endif
#ifdef UI_BRD_MCHF
static void UiDriver_E4RenderListPanel(void);
#endif
#ifdef UI_BRD_MCHF
static void UiDriver_E4RenderDSPStatus(void);
#endif
#ifdef UI_BRD_MCHF
void UiDriver_E4RenderPanel(void);
#endif
#ifdef UI_BRD_MCHF
static void UiDriver_E4StepText(char* out, size_t out_len);
#endif
#ifdef UI_BRD_MCHF
static void UiDriver_E4ClearStepMarker(void);
#endif
#ifdef UI_BRD_MCHF
static void UiDriver_E4RenderStepMarker(void);
#endif
#ifdef UI_BRD_MCHF
void UiDriver_E4RenderStatus(void);
#endif

#define SPLIT_ACTIVE_COLOUR         		Yellow      // "SPLIT"(异频)指示符激活时的颜色

#define SPLIT_INACTIVE_COLOUR           	Grey        // "SPLIT"(异频)指示符未激活时的颜色

const float S_Meter_Cal[S_Meter_Cal_Size] =
{
		14.1,	    //1.41,	        //1, S0.5, 3dB
		20,		    //2,		    //2, S1, 6dB
		28.1,	    //2.81,	        //3, S1.5, 9dB
		30,		    //3,		    //4, S2, 12dB
		56.2,	    //5.62,	        //5, S2.5, 15dB
		79.4,	    //7.94,	        //6, S3, 18dB
		112.2,	    //11.22,	    //7, S3.5, 21dB
		158.5,	    //15.85,	    //8, S4, 24dB
		223.9,	    //22.39,	    //9, S4.5, 27dB
		316.3,	    //31.63,	    //10, S5, 30dB
		446.7,	    //44.67,	    //11, S5.5, 33dB
		631,	    //63.10,	    //12, S6, 36dB
		891.3,	    //89.13,	    //13, S6.5, 39dB
		1258.9,	    //125.89,	    //14, S7, 42dB
		1778.3,	    //177.83,	    //15, S7.5, 45dB
		2511.9,	    //251.19,	    //16, S8, 48dB
		3548.1,	    //354.81,	    //17, S8.5, 51dB
		5011.9,	    //501.19,	    //18, S9, 54dB
		8912.5,	    //891.25,	    //19, +5, 59dB
		15848.9,	//1584.89,	    //20, +10, 64dB
		28183.8,	//2818.38,	    //21, +15, 69dB
		50118.7,	//5011.87,	    //22, +20, 74dB
		89125.1,	//8912.51,	    //23, +25, 79dB
		158489.3,	//15848.93,	    //24, +30, 84dB
		281838.2,	//28183.82,	    //25, +35, 89dB
		501187.2,	//50118.72,	    //26, +40, 94dB
		891250.9,	//89125.09,	    //27, +45, 99dB
		1585893.2,	//158489.32,	//28, +50, 104dB
		2818382.9,	//281838.29,	//29, +55, 109dB
		5011872.3,	//501187.23,	//30, +60, 114dB
		8912509.4,	//891250.94,	//31, +65, 119dB
		15848931.9,	//1584893.19,	//32, +70, 124dB
		28183829.3,	//2818382.93	//33, +75, 129dB
};

#ifdef UI_BRD_MCHF
#define E4_STATUS_TEXT_MAX         16U
#endif

#ifdef UI_BRD_MCHF
static uint16_t ui_e4_status_x = 0;
#endif

#ifdef UI_BRD_MCHF
static uint16_t ui_e4_status_w = 0;
#endif

#ifdef UI_BRD_MCHF
static bool     ui_e4_status_dirty = true;      ///< 状态框是否需要强制重画
#endif

#ifdef UI_BRD_MCHF
static char     ui_e4_status_text[E4_STATUS_TEXT_MAX];
#endif

void UiDriver_InvalidateDisplayCaches(void)
{
    for (uint32_t i = 0; i < UFD_CACHE_SLOTS; i++)
    {
        ufd_cache[i].valid = false;
    }
    ui_memlabel_valid = false;
#ifdef UI_BRD_MCHF
    ui_e4_status_dirty = true;
#endif
}

#ifdef UI_BRD_MCHF
void UiDriver_E4MarkStatusDirtyIfOverlapped(uint16_t x, uint16_t w)
{
    if (w != 0U && ui_e4_status_w != 0U
            && x < (uint16_t)(ui_e4_status_x + ui_e4_status_w)
            && (uint16_t)(x + w) > ui_e4_status_x)
    {
        ui_e4_status_dirty = true;
    }
}
#endif

#ifdef UI_BRD_MCHF
static void UiDriver_E4FormatAdjustValue(uint8_t item, char* out, size_t out_len)
{
    switch ((UiE4AdjustId)item)
    {
    case E4_ADJ_AF_GAIN:
        snprintf(out, out_len, "%u", ts.rx_gain[RX_AUDIO_SPKR].value);
        break;
    case E4_ADJ_RF_GAIN:
        snprintf(out, out_len, "%d", ts.dmod_mode == DEMOD_FM ? ts.fm_sql_threshold : agc_wdsp_conf.thresh);
        break;
    case E4_ADJ_RIT:
        snprintf(out, out_len, "%+d", ts.rit_value);
        break;
    case E4_ADJ_INPUT_GAIN:
        if (ts.tx_audio_source == TX_AUDIO_MIC)
            snprintf(out, out_len, "MIC %u", ts.tx_gain[ts.tx_audio_source]);
        else if (ts.tx_audio_source == TX_AUDIO_LINEIN_L)
            snprintf(out, out_len, "L-L %u", ts.tx_gain[ts.tx_audio_source]);
        else if (ts.tx_audio_source == TX_AUDIO_LINEIN_R)
            snprintf(out, out_len, "L-R %u", ts.tx_gain[ts.tx_audio_source]);
        else
            snprintf(out, out_len, "EXT");
        break;
    case E4_ADJ_TX_COMP:
        if (ts.tx_comp_level == TX_AUDIO_COMPRESSION_MIN) snprintf(out, out_len, "OFF");
        else if (ts.tx_comp_level == TX_AUDIO_COMPRESSION_MAX) snprintf(out, out_len, "CUS");
        else snprintf(out, out_len, "%d", ts.tx_comp_level);
        break;
    case E4_ADJ_NB_LEVEL:
        snprintf(out, out_len, "%u", ts.dsp.nb_setting);
        break;
    case E4_ADJ_NR_LEVEL:
        snprintf(out, out_len, "%u", ts.dsp.nr_strength);
        break;
    case E4_ADJ_BASS:
        snprintf(out, out_len, "%d", ts.txrx_mode == TRX_MODE_TX ? ts.dsp.tx_bass_gain : ts.dsp.bass_gain);
        break;
    case E4_ADJ_TREBLE:
        snprintf(out, out_len, "%d", ts.txrx_mode == TRX_MODE_TX ? ts.dsp.tx_treble_gain : ts.dsp.treble_gain);
        break;
    case E4_ADJ_NOTCH_FREQ:
        snprintf(out, out_len, "%lu", ts.dsp.notch_frequency);
        break;
    case E4_ADJ_PEAK_FREQ:
        snprintf(out, out_len, "%lu", ts.dsp.peak_frequency);
        break;
    case E4_ADJ_CW_SPEED:
        snprintf(out, out_len, "%u WPM", ts.cw_keyer_speed);
        break;
    case E4_ADJ_SIDETONE:
        snprintf(out, out_len, "%u", ts.cw_sidetone_gain);
        break;
    case E4_ADJ_RTTY_SPEED:
        snprintf(out, out_len, "%s", rtty_speeds[rtty_ctrl_config.speed_idx].label);
        break;
    case E4_ADJ_RTTY_SHIFT:
        snprintf(out, out_len, "%s", rtty_shifts[rtty_ctrl_config.shift_idx].label);
        break;
    case E4_ADJ_PSK_SPEED:
        snprintf(out, out_len, "%s", psk_speeds[psk_ctrl_config.speed_idx].label);
        break;
    default:
        snprintf(out, out_len, "-");
        break;
    }
}
#endif

#ifdef UI_BRD_MCHF
static const char* UiDriver_E4DspModeText(uint8_t mode)
{
    static const char* const names[DSP_SWITCH_MAX] = { "OFF", "NR", "A-NOT", "NR+NOT", "M-NOT", "PEAK" };
    return mode < DSP_SWITCH_MAX ? names[mode] : "?";
}
#endif

#ifdef UI_BRD_MCHF
static const char* UiDriver_E4InputText(void)
{
    static const char* const names[TX_AUDIO_NUM] = { "MIC", "LINE-L", "LINE-R", "DIG", "DIG-IQ" };
    return ts.tx_audio_source < TX_AUDIO_NUM ? names[ts.tx_audio_source] : "?";
}
#endif

#ifdef UI_BRD_MCHF
static const char* UiDriver_E4KeyerModeText(void)
{
    static const char* const names[] = { "IAMB-B", "IAMB-A", "STRAIGHT", "ULTIM" };
    return ts.cw_keyer_mode <= CW_KEYER_MODE_ULTIMATE ? names[ts.cw_keyer_mode] : "?";
}
#endif

#ifdef UI_BRD_MCHF
static void UiDriver_E4FormatQuickValue(uint8_t item, char* out, size_t out_len)
{
    const char* names[2] = { NULL, NULL };
    switch ((UiE4QuickId)item)
    {
    case E4_QCK_NB:
        snprintf(out, out_len, "%s", is_dsp_nb() ? "ON" : "OFF");
        break;
    case E4_QCK_DSP:
        snprintf(out, out_len, "%s", UiDriver_E4DspModeText(ts.dsp.mode));
        break;
    case E4_QCK_INPUT:
        snprintf(out, out_len, "%s", UiDriver_E4InputText());
        break;
    case E4_QCK_MACRO:
        snprintf(out, out_len, "%s", ts.keyer_mode.active ? "ON" : "OFF");
        break;
    case E4_QCK_KEYER_MODE:
        snprintf(out, out_len, "%s", UiDriver_E4KeyerModeText());
        break;
    case E4_QCK_DIGITAL_MODE:
        if (ts.digital_mode < DigitalMode_Num_Modes)
            snprintf(out, out_len, "%s", digimodes[ts.digital_mode].label);
        else
            snprintf(out, out_len, "?");
        break;
    case E4_QCK_FILTER:
        AudioFilter_GetNamesOfFilterPath(ts.filter_path, names);
        snprintf(out, out_len, "%s", names[1] != NULL ? names[1] : names[0]);
        break;
    case E4_QCK_DYNAMIC_TUNE:
        snprintf(out, out_len, "%s", (ts.flags1 & FLAGS1_DYN_TUNE_ENABLE) ? "ON" : "OFF");
        break;
    default:
        snprintf(out, out_len, "-");
        break;
    }
}
#endif

#ifdef UI_BRD_MCHF
void UiDriver_E4FormatValue(uint8_t index, char* out, size_t out_len)
{
    if (out == NULL || out_len == 0)
    {
        return;
    }

#ifdef UI_BRD_MCHF
    if (index >= (uint8_t)UI_E4_ITEM_COUNT)
    {
        out[0] = '\0';
    }
    else
    {
        const uint8_t item = UiModel_E4ItemId(index);
        if (UiModel_E4ItemIsQuick(index))
        {
            UiDriver_E4FormatQuickValue(item, out, out_len);
        }
        else
        {
            UiDriver_E4FormatAdjustValue(item, out, out_len);
        }
    }
#else
    (void)index;
    out[0] = '\0';
#endif
}
#endif

#ifdef UI_BRD_MCHF
#define E4_PANEL_X                 0U      ///< 面板左上角 X 坐标
#endif

#ifdef UI_BRD_MCHF
#define E4_PANEL_Y                 16U     ///< 面板左上角 Y 坐标
#endif

#ifdef UI_BRD_MCHF
#define E4_PANEL_FRAME_Y           15U     ///< 面板边框起始 Y 坐标 (含1px边框)
#endif

#ifdef UI_BRD_MCHF
#define E4_PANEL_W                 116U    ///< 面板宽度 (像素)
#endif

#ifdef UI_BRD_MCHF
#define E4_PANEL_ROW_H             12U     ///< 单行高度 (像素)
#endif

#ifdef UI_BRD_MCHF
#define E4_PANEL_ACTIVE_Y          (E4_PANEL_Y + 2U * E4_PANEL_ROW_H)  ///< 活动行起始 Y
#endif

#ifdef UI_BRD_MCHF
#define E4_PANEL_ACTIVE_H          (2U * E4_PANEL_ROW_H)               ///< 活动行高度 (2行)
#endif

#ifdef UI_BRD_MCHF
#define E4_ADJ_VISIBLE_COUNT       5U      ///< ADJ 模式可见行数
#endif

#ifdef UI_BRD_MCHF
#define E4_QUICK_VISIBLE_COUNT     5U      ///< QCK 模式可见行数
#endif

#ifdef UI_BRD_MCHF
#define E4_ADJ_PANEL_H             (6U * E4_PANEL_ROW_H)  ///< ADJ 面板总高度
#endif

#ifdef UI_BRD_MCHF
#define E4_QUICK_PANEL_H           (6U * E4_PANEL_ROW_H)  ///< QCK 面板总高度
#endif

#ifdef UI_BRD_MCHF
#define E4_PANEL_FRAME_H           (E4_QUICK_PANEL_H + 4U) ///< 含边框总高度
#endif

#ifdef UI_BRD_MCHF
#define E4_PANEL_CLEAR_H           E4_PANEL_FRAME_H        ///< 清屏高度
#endif

#ifdef UI_BRD_MCHF
#define E4_PANEL_FONT              0U      ///< 面板字体 (8x12 粗体等宽)
#endif

#ifdef UI_BRD_MCHF
static bool ui_e4_step_marker_drawn = false;
#endif

#ifdef UI_BRD_MCHF
static uint16_t ui_e4_marker_x = 0;
#endif

#ifdef UI_BRD_MCHF
static uint16_t ui_e4_marker_y = 0;
#endif

#ifdef UI_BRD_MCHF
static uint16_t ui_e4_marker_width = 0;
#endif

#ifdef UI_BRD_MCHF
static bool ui_e4_marker_split = false;
#endif

#ifdef UI_BRD_MCHF
static void UiDriver_E4DrawBorder(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t color, uint8_t thickness)
{
    for (uint8_t inset = 0; inset < thickness && (uint16_t)(inset * 2U) < w && (uint16_t)(inset * 2U) < h; inset++)
    {
        UiLcdHy28_DrawEmptyRect(x + inset, y + inset, h - (uint16_t)(inset * 2U) - 1U,
                w - (uint16_t)(inset * 2U) - 1U, color);
    }
}
#endif

#ifdef UI_BRD_MCHF
static void UiDriver_E4DrawCompactRow(uint16_t y, const char* short_name, const char* value)
{
    UiLcdHy28_DrawFullRect(E4_PANEL_X, y, E4_PANEL_ROW_H, E4_PANEL_W, Black);
    UiLcdHy28_PrintText(E4_PANEL_X + 3U, y + 1U, short_name, Grey2, Black, E4_PANEL_FONT);
    UiLcdHy28_PrintTextRight(E4_PANEL_X + E4_PANEL_W - 3U, y + 1U, value, Grey2, Black, E4_PANEL_FONT);
}
#endif

#ifdef UI_BRD_MCHF
static void UiDriver_E4DrawActiveRows(uint16_t y, const char* long_name, const char* value, bool quick, bool editing)
{
    const uint32_t value_bg = editing ? Orange : Black;
    const uint32_t value_fg = editing ? Black : White;
    const uint16_t name_x = E4_PANEL_X + (quick ? 16U : 3U);
    const uint16_t name_w = E4_PANEL_W - (quick ? 19U : 6U);

    // Navigation highlights the center name row throughout the complete E4
    // list. Editing keeps the current full two-row orange selection. Draw the
    // thick center border before the glyphs so it cannot cut off their tops.
    UiLcdHy28_DrawFullRect(E4_PANEL_X, y, E4_PANEL_ROW_H, E4_PANEL_W, Orange);
    UiLcdHy28_DrawFullRect(E4_PANEL_X, y + E4_PANEL_ROW_H, E4_PANEL_ROW_H, E4_PANEL_W, value_bg);
    UiDriver_E4DrawBorder(E4_PANEL_X, y, E4_PANEL_W, E4_PANEL_ACTIVE_H, Orange, 3U);
    if (quick)
    {
        UiLcdHy28_PrintText(E4_PANEL_X + 4U, y + 1U, "Q", Black, Orange, E4_PANEL_FONT);
    }
    UiLcdHy28_PrintTextCentered(name_x, y + 1U, name_w, long_name, Black, Orange, E4_PANEL_FONT);
    UiLcdHy28_PrintTextCentered(E4_PANEL_X + 3U, y + E4_PANEL_ROW_H + 1U, E4_PANEL_W - 6U,
            value, value_fg, value_bg, E4_PANEL_FONT);

    // The value row's background/text repaint can cover the lower edge of the
    // center selection frame. Restore only that edge after the glyphs; doing a
    // second full border pass would clip the top of the center name again.
    UiLcdHy28_DrawStraightLineDouble(E4_PANEL_X,
            y + E4_PANEL_ACTIVE_H - 1U, E4_PANEL_W, LCD_DIR_HORIZONTAL, Orange);
}
#endif

#ifdef UI_BRD_MCHF
static void UiDriver_E4BuildVisibleItems(uint8_t* visible, uint8_t visible_count, uint8_t current,
        uint8_t count, bool (*applicable)(uint8_t))
{
    const uint8_t center = 2U;
    visible[center] = current;
    for (uint8_t idx = center; idx > 0U; idx--)
    {
        visible[idx - 1U] = UiDriver_E4NextApplicable(visible[idx], -1, count, applicable);
    }
    for (uint8_t idx = center + 1U; idx < visible_count; idx++)
    {
        visible[idx] = UiDriver_E4NextApplicable(visible[idx - 1U], 1, count, applicable);
    }
}
#endif

#ifdef UI_BRD_MCHF
static void UiDriver_E4RenderListPanel(void)
{
    uint8_t visible[E4_ADJ_VISIBLE_COUNT];
    char value[20];

    UiDriver_E4BuildVisibleItems(visible, E4_ADJ_VISIBLE_COUNT, ui_e4_cursor,
            UI_E4_ITEM_COUNT, UiDriver_E4ItemApplicable);
    for (uint8_t row = 0; row < E4_ADJ_VISIBLE_COUNT; row++)
    {
        const uint8_t item = visible[row];
        UiDriver_E4FormatValue(item, value, sizeof(value));
        if (row == 2U)
        {
            UiDriver_E4DrawActiveRows(E4_PANEL_ACTIVE_Y, UiModel_E4ItemLong(item), value,
                    UiModel_E4ItemIsQuick(item), ui_e4_state == UI_E4_SET);
        }
        else
        {
            const uint16_t y = row < 2U
                    ? (uint16_t)(E4_PANEL_Y + row * E4_PANEL_ROW_H)
                    : (uint16_t)(E4_PANEL_ACTIVE_Y + E4_PANEL_ACTIVE_H + (row - 3U) * E4_PANEL_ROW_H);
            UiDriver_E4DrawCompactRow(y, UiModel_E4ItemShort(item), value);
        }
    }
    UiDriver_E4DrawBorder(E4_PANEL_X, E4_PANEL_FRAME_Y, E4_PANEL_W, E4_PANEL_FRAME_H, Orange, 2U);
}
#endif

#ifdef UI_BRD_MCHF
static void UiDriver_E4RenderDSPStatus(void)
{
    // 使用统一的 LEFTBOX_DSP 布局定义 (x=0, y=145, w=58, h=13)
    const UiArea_t* dsp = &ui_layout_current->LEFTBOX_DSP;

    uint32_t dsp_functions_active = UiDriver_GetActiveDSPFunctions();
    const char* mode_text = "DSP";
    uint32_t text_color = White;

    // 根据激活的 DSP 功能选择显示文本
    switch (dsp_functions_active)
    {
    case 0:
        mode_text = "DSP OFF";
        text_color = Grey2;  // 未激活时使用灰色
        break;
    case DSP_NR_ENABLE:
        mode_text = "NR";
        break;
    case DSP_NOTCH_ENABLE:
        mode_text = "A-NOTCH";
        break;
    case DSP_NOTCH_ENABLE | DSP_NR_ENABLE:
        mode_text = "NR+NOTC";
        break;
    case DSP_MNOTCH_ENABLE:
        mode_text = "M-NOTCH";
        break;
    case DSP_MPEAK_ENABLE:
        mode_text = "PEAK";
        break;
    default:
        mode_text = "ERROR";
        text_color = Grey2;
        break;
    }

    // 绘制边框（与 LeftBoxDisplay 保持一致：h-2, w-2）
    UiLcdHy28_DrawEmptyRect(dsp->x, dsp->y, dsp->h - 2, dsp->w - 2, Blue);
    // 填充背景
    UiLcdHy28_DrawFullRect(dsp->x + 1, dsp->y + 1, dsp->h - 2, dsp->w - 2, Blue);
    // 显示文本（垂直居中）
    UiLcdHy28_PrintTextCentered(dsp->x + 1, dsp->y, dsp->w - 3, mode_text,
            text_color, Blue, 0);
}
#endif

#ifdef UI_BRD_MCHF
void UiDriver_E4RenderPanel(void)
{
    // 仅在 320x240 分辨率且非菜单模式下渲染
    if (ui_layout_current->Size.x != 320 || ts.menu_mode)
    {
        return;
    }

    // 确保当前选择的项目有效 (处理模式切换后的无效选择)
    UiDriver_E4EnsureSelection();

    // 清除整个面板区域，防止 ADJ/QCK 切换时留下残留显示
    // 使用最大高度确保完全清除
    UiLcdHy28_DrawFullRect(E4_PANEL_X, E4_PANEL_FRAME_Y, E4_PANEL_CLEAR_H, E4_PANEL_W, Black);

    // 平表:参数项与快捷功能项混排,不再分两块面板
    UiDriver_E4RenderListPanel();

    // 在 E4 面板下方绘制 DSP 状态框 (y=145)
    // 确保 DSP 状态与面板同步更新
    UiDriver_E4RenderDSPStatus();
}
#endif

#ifdef UI_BRD_MCHF
static void UiDriver_E4StepText(char* out, size_t out_len)
{
    if (df.tuning_step >= 1000000U)
        snprintf(out, out_len, "TUN %lu MHz", df.tuning_step / 1000000U);
    else if (df.tuning_step >= 1000U)
        snprintf(out, out_len, "TUN %lu kHz", df.tuning_step / 1000U);
    else
        snprintf(out, out_len, "TUN %lu Hz", df.tuning_step);
}
#endif

#ifdef UI_BRD_MCHF
static void UiDriver_E4ClearStepMarker(void)
{
    if (!ui_e4_step_marker_drawn)
    {
        return;
    }

    // Clear only the marker that was actually drawn. The former full-width
    // cleanup crossed the large frequency display and damaged glyph rows.
    UiLcdHy28_DrawStraightLineDouble(ui_e4_marker_x, ui_e4_marker_y,
            ui_e4_marker_width, LCD_DIR_HORIZONTAL, Black);
    if (ui_e4_marker_split)
    {
        UiLcdHy28_DrawStraightLineDouble(ui_e4_marker_x, ui_e4_marker_y + 12U,
                ui_e4_marker_width, LCD_DIR_HORIZONTAL, Black);
    }
    ui_e4_step_marker_drawn = false;
    ui_e4_marker_split = false;
}
#endif

#ifdef UI_BRD_MCHF
static void UiDriver_E4RenderStepMarker(void)
{
    UiDriver_E4ClearStepMarker();
    // BW 调节模式期间编码器不再调谐,即使 ui_e4_state 仍是 TUNING
    // (从调谐模式直接长按 BW 进入)也不显示调谐位数标记。
    if (ui_e4_state != UI_E4_TUNING || ui_e4_bw_mode || ui_e4_zoom_mode || df.tuning_step == 0U)
    {
        return;
    }

    uint32_t step = df.tuning_step;
    uint8_t pow10 = 0;
    while (step > 1U && step % 10U == 0U)
    {
        step /= 10U;
        pow10++;
    }
    if (step != 1U || pow10 >= MAX_DIGITS)
    {
        return;
    }

    const bool split = is_splitmode();
    const uint16_t font_width = split ? SMALL_FONT_WIDTH : LARGE_FONT_WIDTH;
    const uint16_t x_pos = split ? ui_layout_current->TUNE_SPLIT_FREQ_X : ui_layout_current->TUNE_FREQ.x;
    // The large 16x24 glyphs end at y+23. Keep a two-pixel gap before the
    // marker so drawing or clearing it cannot nick the bottom of a digit.
    const uint16_t y_pos = split ? ui_layout_current->TUNE_FREQ.y + 12U : ui_layout_current->TUNE_FREQ.y + 26U;
    const uint16_t x_right = x_pos + 9U * font_width;
    const uint16_t group_space = 3U * font_width + font_width / 2U;
    const uint16_t line_pos = x_right - (pow10 % 3U) * font_width - (pow10 / 3U) * group_space;
    UiLcdHy28_DrawStraightLineDouble(line_pos, y_pos, font_width, LCD_DIR_HORIZONTAL, White);
    if (split)
    {
        UiLcdHy28_DrawStraightLineDouble(line_pos, ui_layout_current->TUNE_SPLIT_FREQ_Y_TX + 12U,
                font_width, LCD_DIR_HORIZONTAL, White);
    }
    ui_e4_marker_x = line_pos;
    ui_e4_marker_y = y_pos;
    ui_e4_marker_width = font_width;
    ui_e4_marker_split = split;
    ui_e4_step_marker_drawn = true;
}
#endif

#ifdef UI_BRD_MCHF
void UiDriver_E4RenderStatus(void)
{
    if (ui_layout_current->Size.x != 320)
    {
        return;
    }

    char status[E4_STATUS_TEXT_MAX];
    // BW 键长按进入的带宽调节模式优先显示,提示编码器当前只调带宽
    if (ui_e4_bw_mode)
    {
        snprintf(status, sizeof(status), "BW ADJ");
    }
    else
    {
        switch (ui_e4_state)
        {
        case UI_E4_NAV: snprintf(status, sizeof(status), "E4 NAV"); break;
        case UI_E4_SET: snprintf(status, sizeof(status), "E4 SET"); break;
        case UI_E4_TUNING: UiDriver_E4StepText(status, sizeof(status)); break;
        case UI_E4_MENU_NAV: snprintf(status, sizeof(status), "MNU NAV"); break;
        case UI_E4_MENU_SET: snprintf(status, sizeof(status), "MNU SET"); break;
        default: snprintf(status, sizeof(status), "E4"); break;
        }
    }
    // Keep the repaint cell no wider than the longest E4 status. The layout's
    // wider touch region starts 10 px inside the LSB/USB box, so clearing all of
    // it would erase the right edge of that blue box on every status refresh.
    const uint8_t status_font = 4U;
    const uint16_t status_w = UiLcdHy28_TextWidth("TUN 100 kHz", status_font);
    const uint16_t status_x = ui_layout_current->TUNE_STEP.x
            + (ui_layout_current->TUNE_STEP.w - status_w + 1U) / 2U;

    // 把状态框的屏幕范围登记出去,供频率数字重绘判断"是否画进了本框"。
    ui_e4_status_x = status_x;
    ui_e4_status_w = status_w;

    // 只有文字真的变了、或频率数字刚画进本框范围时,才擦掉重画。
    // 本函数在调谐期间会被 UiDriver_FrequencyUpdateLOandDisplay() 以 100Hz 调用,
    // 而文字只在 E4 状态 / 调谐步进变化时才变 —— 每次省下
    // DrawFullRect(15x88) + 11 个字符 ≈ 1960 像素 ≈ 3ms 的 SPI 时间。
    if (ui_e4_status_dirty || strcmp(status, ui_e4_status_text) != 0)
    {
        UiLcdHy28_DrawFullRect(status_x, ui_layout_current->TUNE_STEP.y,
                ui_layout_current->TUNE_STEP.h, status_w, Black);
        UiLcdHy28_PrintTextCentered(status_x, ui_layout_current->TUNE_STEP.y,
                status_w, status, White, Black, status_font);

        snprintf(ui_e4_status_text, sizeof(ui_e4_status_text), "%s", status);
        ui_e4_status_dirty = false;
    }

    // 调谐位数标记必须每次补画,不做去重:
    // SPLIT 模式下它画在 (TUNE_FREQ.y+12) 和 (TUNE_SPLIT_FREQ_Y_TX+12),
    // 前者正落在小字接收频率数字行内,会被频率重绘擦掉,所以这里要最后补一笔。
    // 它本身很小(双线 16x2,约 64 像素),去重省不下什么。
    UiDriver_E4RenderStepMarker();
}
#endif
