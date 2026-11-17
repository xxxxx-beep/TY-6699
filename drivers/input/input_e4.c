/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file input_e4.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "input_e4.h"
#include "control_mode.h"
#include "cb_state.h"
#include "ui_util.h"

bool UiDriver_E4IsVisible(void);
uint8_t UiDriver_E4CursorGet(void);
bool UiDriver_E4IsBwMode(void);
bool UiDriver_E4IsZoomMode(void);
uint16_t UiDriver_SpectrumSpanPm(void);
bool UiDriver_IsWatchScreen(void);
bool UiDriver_E4IsAdjusting(void);
uint16_t UiDriver_E4HoldProgressPm(void);
uint8_t UiDriver_E4EncoderMode(void);
int8_t UiDriver_E4Direction(int32_t pot_diff);
static bool UiDriver_E4AdjustApplicable(uint8_t item);
static bool UiDriver_E4QuickApplicable(uint8_t item);
uint8_t UiDriver_E4NextApplicable(uint8_t current, int8_t direction, uint8_t count, bool (*applicable)(uint8_t));
bool UiDriver_E4ItemApplicable(uint8_t index);
uint32_t UiDriver_E4UsableMask(void);
void UiDriver_E4EnsureSelection(void);
float32_t UiDriver_E4PeakMaxFrequency(void);

bool UiDriver_E4IsVisible(void)
{
    return (ui_e4_bw_mode == false) && (ui_e4_zoom_mode == false) && (ts.menu_mode == false)
        && ((ui_e4_state == UI_E4_NAV) || (ui_e4_state == UI_E4_SET));
}

uint8_t UiDriver_E4CursorGet(void)
{
    return ui_e4_cursor;
}

bool UiDriver_E4IsBwMode(void)
{
    return ui_e4_bw_mode;
}

bool UiDriver_E4IsZoomMode(void)
{
    return ui_e4_zoom_mode;
}

uint16_t UiDriver_SpectrumSpanPm(void)
{
    return ui_sp_span_pm;
}

bool UiDriver_IsWatchScreen(void)
{
    return (ts.menu_mode == false) && (UiDriver_GetSpectrumMode() == SPECTRUM_WATERFALL);
}

bool UiDriver_E4IsAdjusting(void)
{
    return ui_e4_state == UI_E4_SET;
}

uint16_t UiDriver_E4HoldProgressPm(void)
{
    if (ks.button_pressed == false || ks.button_id != BUTTON_E4_SWITCH_PRESSED
            || ks.debounce_check_complete == false || ks.press_hold)
    {
        return 0;
    }
    if (ts.menu_mode || ui_e4_bw_mode)
    {
        return 0;
    }

    const uint32_t t = (ks.debounce_time < BUTTON_HOLD_TIME) ? (uint32_t)ks.debounce_time : (uint32_t)BUTTON_HOLD_TIME;
    return (uint16_t)((t * 1000UL) / BUTTON_HOLD_TIME);
}

uint8_t UiDriver_E4EncoderMode(void)
{
    if (ui_e4_bw_mode)
    {
        return UI_E4_MODE_BW;
    }
    if (ui_e4_zoom_mode)
    {
        return UI_E4_MODE_SPAN;
    }
    if (UiDriver_IsWatchScreen())
    {
        return UI_E4_MODE_TUNE;
    }

    switch (ui_e4_state)
    {
    case UI_E4_SET:      return UI_E4_MODE_SET;
    case UI_E4_TUNING:   return UI_E4_MODE_TUNE;
    case UI_E4_MENU_NAV: return UI_E4_MODE_MENU_NAV;
    case UI_E4_MENU_SET: return UI_E4_MODE_MENU_SET;
    case UI_E4_NAV:
    default:             return UI_E4_MODE_NAV;
    }
}

int8_t UiDriver_E4Direction(int32_t pot_diff)
{
    return pot_diff < 0 ? -1 : 1;
}

static bool UiDriver_E4AdjustApplicable(uint8_t item)
{
    switch ((UiE4AdjustId)item)
    {
    case E4_ADJ_RIT:
        return ts.txrx_mode == TRX_MODE_RX;
    case E4_ADJ_INPUT_GAIN:
        return ts.tx_audio_source == TX_AUDIO_MIC || ts.tx_audio_source == TX_AUDIO_LINEIN_L || ts.tx_audio_source == TX_AUDIO_LINEIN_R;
    case E4_ADJ_TX_COMP:
        return ts.dmod_mode != DEMOD_CW && ts.dmod_mode != DEMOD_DIGI;
    case E4_ADJ_NB_LEVEL:
        return is_dsp_nb() && ts.dmod_mode != DEMOD_FM;
    case E4_ADJ_NR_LEVEL:
        return is_dsp_nr();
    case E4_ADJ_NOTCH_FREQ:
        return is_dsp_mnotch();
    case E4_ADJ_PEAK_FREQ:
        return is_dsp_mpeak();
    case E4_ADJ_CW_SPEED:
        return ts.dmod_mode == DEMOD_CW;
    case E4_ADJ_SIDETONE:
        return RadioManagement_UsesTxSidetone();
    case E4_ADJ_RTTY_SPEED:
    case E4_ADJ_RTTY_SHIFT:
        return is_demod_rtty();
    case E4_ADJ_PSK_SPEED:
        return is_demod_psk();
    case E4_ADJ_CB_REGION:
        return g_app_mode == APP_MODE_CB && ts.txrx_mode == TRX_MODE_RX;    // SDR 下不出现
    default:
        return true;
    }
}

static bool UiDriver_E4QuickApplicable(uint8_t item)
{
    switch ((UiE4QuickId)item)
    {
    case E4_QCK_NB:
        return ts.dmod_mode != DEMOD_FM;
    case E4_QCK_INPUT:
        return ts.dmod_mode != DEMOD_CW;
    case E4_QCK_FILTER:
        return !ts.tune;
    default:
        return true;
    }
}

uint8_t UiDriver_E4NextApplicable(uint8_t current, int8_t direction, uint8_t count, bool (*applicable)(uint8_t))
{
    uint8_t item = current;
    for (uint8_t tries = 0; tries < count; tries++)
    {
        item = direction > 0 ? (uint8_t)((item + 1U) % count) : (uint8_t)((item + count - 1U) % count);
        if (applicable(item))
        {
            return item;
        }
    }
    return current;
}

bool UiDriver_E4ItemApplicable(uint8_t index)
{
    if (index >= (uint8_t)UI_E4_ITEM_COUNT)
    {
        return false;
    }

    const uint8_t item = UiModel_E4ItemId(index);

    if (g_app_mode == APP_MODE_CB)
    {
        /* CB 只留:音量/增益/压缩/降噪/高低音/制式,以及 NB、DSP、输入源三个快捷项 */
        bool allowed;
        if (UiModel_E4ItemIsQuick(index))
        {
            allowed = item == E4_QCK_NB || item == E4_QCK_DSP || item == E4_QCK_INPUT;
        }
        else
        {
            allowed = item == E4_ADJ_AF_GAIN || item == E4_ADJ_RF_GAIN || item == E4_ADJ_INPUT_GAIN
                    || item == E4_ADJ_TX_COMP || item == E4_ADJ_NB_LEVEL || item == E4_ADJ_NR_LEVEL
                    || item == E4_ADJ_BASS || item == E4_ADJ_TREBLE || item == E4_ADJ_CB_REGION;
        }
        if (!allowed)
        {
            return false;
        }
    }

    return UiModel_E4ItemIsQuick(index)
            ? UiDriver_E4QuickApplicable(item)
            : UiDriver_E4AdjustApplicable(item);
}

uint32_t UiDriver_E4UsableMask(void)
{
    uint32_t mask = 0;

    for (uint8_t i = 0; i < (uint8_t)UI_E4_ITEM_COUNT; i++)
    {
        if (UiDriver_E4ItemApplicable(i))
        {
            mask |= (1UL << i);
        }
    }

    return mask;
}

void UiDriver_E4EnsureSelection(void)
{
    if (!UiDriver_E4ItemApplicable(ui_e4_cursor))
    {
        ui_e4_cursor = UiDriver_E4NextApplicable(ui_e4_cursor, 1,
                UI_E4_ITEM_COUNT, UiDriver_E4ItemApplicable);
    }
}

float32_t UiDriver_E4PeakMaxFrequency(void)
{
    return ts.filters_p != NULL && ts.filters_p->sample_rate_dec == RX_DECIMATION_RATE_24KHZ ? 10000.0f : 5000.0f;
}
