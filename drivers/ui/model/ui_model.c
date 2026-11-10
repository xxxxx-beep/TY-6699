/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file ui_model.c
 * @brief 界面模型层实现。见 ui_model.h 的分层说明。
 *
 * 已知的分层欠账:本文件仍然 include ui_driver.h,因为 is_splitmode()、
 * is_vfo_b() 这类"状态判定"函数眼下还住在 ui_driver.c 里。它们本来就是
 * 纯读状态的谓词,应该搬进这一层;等 P2.4 接输入时一并处理,现在先记账。
 */

#include "ui_model.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "uhsdr_board.h"
#include "ui_driver.h"
#include "ui_lcd_hy28.h"
#include "radio_management.h"
#include "uhsdr_rtc.h"
#include "audio_driver.h"
#include "audio_filter.h"
#include "cw_decoder.h"
#include "ui_menu.h"
#include "ui_spectrum_src.h"

/* 异频(SPLIT)指示符激活/未激活时的颜色 —— 从 ui_driver.c 搬过来,
   因为唯一的使用者 UiModel_GetFButtonLabel() 现在住在这里 */
#define SPLIT_ACTIVE_COLOUR         Yellow
#define SPLIT_INACTIVE_COLOUR       Grey

/** 最近一次刷新出来的那一帧,供视图层直接取用。 */
static ui_model_t ui_model_latest;

/* ------------------------------------------------------------ 内部工具 */

/**
 * @brief 从宏定义重新生成按键标签的缩写。
 *
 * 注意这确实会写 ts.keyer_mode.cap[] —— 这是旧代码就有的行为(标签缓存),
 * 不是这次新引入的副作用。保留原样是为了让旧渲染器和将来的视图看到同一份文字。
 */
static void ui_model_update_macro_keyer_label(int8_t macro_idx)
{
    if (macro_idx < KEYER_BUTTONS)
    {
        // 从宏的起始部分生成按键标签
        uint8_t* pmacro = (uint8_t *)ts.keyer_mode.macro[macro_idx];
        int cap_idx = 0;
        for (; *pmacro != '\0' && cap_idx < KEYER_CAP_LEN; pmacro++ )
        {
            char lc = *pmacro >' ' ? *pmacro : '_';

            if (lc< 0x80) // 保持在 ASCII 范围内
            {
                ts.keyer_mode.cap[macro_idx][cap_idx++] = lc;
            }
        }
        ts.keyer_mode.cap[macro_idx][cap_idx] = '\0';
    }
}

/**
 * @brief 取宏按键(电键记忆按键)的标签文本与颜色。
 * @return 宏按键功能激活时返回 true
 */
static bool ui_model_macro_keyer_active(int8_t macro_idx, const char** cap_p, uint32_t* color_p)
{
    bool retval = ts.keyer_mode.active;
    if (retval)
    {
        if (ts.keyer_mode.button_recording == macro_idx)
        {
            *cap_p = "REC";
            *color_p = Red;
        }
        else
        {
            ui_model_update_macro_keyer_label(macro_idx);
            if (ts.keyer_mode.cap[macro_idx][0] == '\0')
            {
                *cap_p = "empty";
                *color_p = Yellow;
            }
            else
            {
                *cap_p = (char*) ts.keyer_mode.cap[macro_idx];
                *color_p = White;
            }
        }
    }

    return retval;
}

/* -------------------------------------------------------------- 取数实现 */

const char* UiModel_GetDemodModeText(void)
{
    // 创建解码模式(USB/LSB/AM/FM/CW)
    switch(ts.dmod_mode)
    {
    case DEMOD_USB:
        return "USB";
    case DEMOD_LSB:
        return "LSB";
    case DEMOD_SAM:
        if(ads.sam_sideband == SAM_SIDEBAND_LSB)
        {
            return "SAM-L";
        }
        if (ads.sam_sideband == SAM_SIDEBAND_USB)
        {
            return "SAM-U";
        }
#ifdef USE_TWO_CHANNEL_AUDIO
        if (ads.sam_sideband == SAM_SIDEBAND_STEREO)
        {
            return "SAM-S";
        }
#endif
        return "SAM";
    case DEMOD_AM:
        return "AM";
    case DEMOD_FM:
        return RadioManagement_FmDevIs5khz() ? "FM-W" : "FM-N";
    case DEMOD_CW:
        return ts.cw_lsb?"CW-L":"CW-U";
    case DEMOD_DIGI:
        switch(ts.digital_mode)
        {
        case DigitalMode_RTTY:
            return ts.digi_lsb?"RT-L":"RT-U";
        case DigitalMode_BPSK:
            return ts.digi_lsb?"PSK-L":"PSK-U";
        default:
            return ts.digi_lsb?"DI-L":"DI-U";
        }
#ifdef USE_TWO_CHANNEL_AUDIO
    case DEMOD_IQ:
        return "IQ-S";
    case DEMOD_SSBSTEREO:
        return "SSB-S";
#endif
    default:
        return "???";
    }
}

void UiModel_GetStepName(char* buf, uint32_t buf_len)
{
    static const char* stepUnitPrefix[] = { "","k","M","G","T"};

    if (buf == NULL || buf_len == 0)
    {
        return;
    }

    const int32_t pow10 = (df.tuning_step > 0) ? (int32_t)log10f(df.tuning_step) : 0;
    const int32_t digit_group = pow10/3;

    snprintf(buf, buf_len, "%d%sHz",
            (int)(df.tuning_step/exp10((digit_group)*3)),
            stepUnitPrefix[digit_group]);
}

uint64_t UiModel_GetDisplayFrequency(uint32_t dial_freq, uint16_t mode, bool* transverter)
{
    uint64_t disp_freq;

    if (transverter != NULL)
    {
        *transverter = false;
    }

    // 如果处于变频器(transverter)模式,主显示以 Blue2 颜色显示转换后的频率
    // 副显示始终显示真实的未转换频率

    if(RadioManagement_Transverter_IsEnabled() && mode != UFM_SECONDARY)        // 变频器模式已激活?
    {
        uint8_t txrx_mode = (mode == UFM_LARGE) ?
                ts.txrx_mode
                :
                (mode == UFM_SMALL_TX ? TRX_MODE_TX : TRX_MODE_RX);

        disp_freq = RadioManagement_Transverter_GetFreq(dial_freq, txrx_mode);
        // 按本振倍频缩放并加上变频器频率偏移

        if (transverter != NULL)
        {
            *transverter = true;
        }
    }
    else
    {
        disp_freq = dial_freq;
    }

    // 处理"CW 接收"模式下的频率显示偏移
    if(ts.dmod_mode == DEMOD_CW)            // 处于 CW 模式?
    {
        switch(ts.cw_offset_mode)
        {
        case CW_OFFSET_LSB_RX:  // 是 - 处于带显示偏移的 LSB 模式?
        case CW_OFFSET_USB_RX:  // 处于带显示偏移的 USB 模式?
        case CW_OFFSET_AUTO_RX: // 处于带显示偏移的"自动"模式?
            if(ts.cw_lsb)
            {
                disp_freq -= ts.cw_sidetone_freq;       // 是 - LSB - 显示频率减去侧音量
            }
            else
            {
                disp_freq += ts.cw_sidetone_freq;       // 是 - USB - 显示频率加上侧音量
            }
            break;
        }
    }

    return disp_freq;
}

bool UiModel_GetFButtonLabel(uint8_t button_num, const char** cap, uint32_t* color)
{
    const char* c = " ";
    uint32_t clr = White;

    switch (button_num)
    {
    case 1:
        if (ui_model_macro_keyer_active(KEYER_BUTTON_1, &c, &clr) == false)
        {
            if (!ts.menu_var_changed)
            {
                c = ts.menu_mode ? "EXIT" : "MENU";
                clr = ts.menu_mode ? Yellow : White;
            }
            else
            {
                c = ts.menu_mode ? "EXIT *" : "MENU *";
                clr = Orange;
            }
        }
        break;
    case 2:
        if (ui_model_macro_keyer_active(KEYER_BUTTON_2, &c, &clr) == false)
        {
            c = "SNAP";
            clr = White;
        }
        break;
    case 3:
        if (ui_model_macro_keyer_active(KEYER_BUTTON_3, &c, &clr) == false)
        {
            if (ts.vfo_mem_flag)            // 当前是否处于 VFO 模式?
            {
                c = "MEM";
                clr = White;    // 是 - 用颜色指示
            }
            else
            {
                clr = is_splitmode() ?
                        SPLIT_ACTIVE_COLOUR : SPLIT_INACTIVE_COLOUR;
                c = "SPLIT";
            }
        }
        break;
    case 4:
        if (ts.keyer_mode.active)
        {
            c = " "; //FIXME 此处将来会是 DEL(删除)
        }
        else
        {
            c = is_vfo_b() ? "VFO B" : "VFO A";
        }
        clr = White;
        break;
    case 5:
        clr = RadioManagement_IsTxDisabled() ? Grey1 : (ts.tune ? Red : White);
        if (ts.keyer_mode.active)
        {
            c = ts.buffered_tx ? "TXRX B" : "TXRX U";
        }
        else
        {
            c = "TUNE";
        }
        break;
    default:
        return false;
    }

    *cap = c;
    *color = clr;
    return true;
}

void UiModel_FormatPower(char* txt, size_t txt_len, uint32_t power_mW)
{
    if (power_mW == 0 )
    {
        snprintf(txt,txt_len,"FULL");
    }
    else if (power_mW < 100)
    {
        snprintf(txt,txt_len,"%ldmW",(long)power_mW);
    }
    else if (power_mW < 1000)
    {
        snprintf(txt,txt_len,"0.%ldW",(long)(power_mW/100));
    }
    else
    {
        snprintf(txt,txt_len,"%ldW",(long)(power_mW/1000));
    }
}


/* ------------------------------------------------------------ E4 选项表 */

/* 名字与类别表在 ui_model_e4.c(纯数据,宿主机预览也链接它);当前值要读状态,留在这里。 */

void UiModel_E4ItemValue(uint8_t index, char* buf, uint32_t len)
{
    if (buf == NULL || len == 0)
    {
        return;
    }

    UiDriver_E4FormatValue(index, buf, len);
}

/* ------------------------------------------------------------ 快照刷新 */

extern RTC_HandleTypeDef hrtc;

void UiModel_Refresh(ui_model_t* model)
{
    if (model == NULL)
    {
        return;
    }

    /* --- 频率 --- */
    model->dial_freq   = (uint32_t)df.tune_new;
    model->disp_freq   = UiModel_GetDisplayFrequency((uint32_t)df.tune_new, UFM_LARGE,
                                                     &model->transverter);
    model->freq_lock   = ts.frequency_lock;
    model->split       = is_splitmode();
    model->vfo_b       = is_vfo_b();
    model->other_freq  = 0;
    if (ts.band != NULL)
    {
        /* 另一个 VFO 在本频段存的拨盘值;0xFFFFFFFF 表示从没设过 */
        const uint32_t other = vfo[model->vfo_b ? VFO_A : VFO_B].band[ts.band->band_mode].dial_value;
        if (other != 0xFFFFFFFFUL)
        {
            model->other_freq = UiModel_GetDisplayFrequency(other, UFM_SECONDARY, NULL);
        }
    }

    /* --- 模式与频段 --- */
    model->filter_adjusting = UiDriver_E4IsBwMode();
    model->sp_span_pm = UiDriver_SpectrumSpanPm();
    model->sp_zoom_adjusting = UiDriver_E4IsZoomMode();
    {
        /* DUAL:主屏频谱下带瀑布;WFALL:整屏 3D 守听界面;SCOPE / OFF:只有频谱 */
        const SpectrumMode_t sm = UiDriver_GetSpectrumMode();
        model->sp_waterfall = (sm == SPECTRUM_DUAL);
        model->watch_screen = UiDriver_IsWatchScreen();
    }
    model->mode_text   = UiModel_GetDemodModeText();
    model->band_name   = (ts.band != NULL) ? ts.band->name : "";
    {
        /* 带外判断要用 GetBand()(带外返回通用段),不能用 ts.band(见 UiDriver_DisplayBandForFreq 的注释) */
        const BandInfo* eff = RadioManagement_GetBand(model->dial_freq);
        model->in_ham_band  = (eff != NULL) && (RadioManagement_IsGenericBand(eff) == false);
    }
    UiModel_GetStepName(model->step_text, sizeof(model->step_text));
    model->step_hz     = df.tuning_step;
    {
        const char* fnames[2] = { NULL, NULL };
        AudioFilter_GetNamesOfFilterPath(ts.filter_path, fnames);
        model->filter_text = (fnames[0] != NULL) ? fnames[0] : "";
    }

    /* --- 功率 --- */
    model->power_mw    = ts.power;
    UiModel_FormatPower(model->power_text, sizeof(model->power_text), ts.power);

    /* --- 系统状态:电压 + RTC --- */
    model->supply_cv = (pwmt.voltage > 0xFFFFU) ? 0xFFFFU : (uint16_t)pwmt.voltage;
    model->rtc_valid = ts.rtc_present;
    if (model->rtc_valid)
    {
        RTC_TimeTypeDef t;

        Rtc_GetTime(&hrtc, &t, RTC_FORMAT_BIN);   /* 只读寄存器,每帧调用也很轻 */
        model->rtc_h = t.Hours;
        model->rtc_m = t.Minutes;
        model->rtc_s = t.Seconds;
    }

    /* --- 收发与界面 --- */
    model->tx_active   = (ts.txrx_mode == TRX_MODE_TX);
    model->menu_mode   = ts.menu_mode;
#if defined(UHSDR_LVGL_UI)
    if (ts.menu_mode)
    {
        UiMenu_FillView(&model->menu);
    }
    else
    {
        model->menu.open = false;
    }
#endif

    /* --- 解码文本条(CW 解码 / RTTY / BPSK) --- */
    {
        const bool cw   = (ts.dmod_mode == DEMOD_CW) && ts.cw_decoder_enable;
        const bool digi = (ts.dmod_mode == DEMOD_DIGI)
                          && (ts.digital_mode == DigitalMode_RTTY
                              || ts.digital_mode == DigitalMode_BPSK);

        model->decode_on    = cw || digi;
        model->cw_wpm_on    = cw;
        model->cw_wpm       = cw_decoder_config.speed;
        /* 缓冲在音频中断里被写;这里整段拷一次,最坏是本帧少一个字符 */
        snprintf(model->decode_text, sizeof(model->decode_text), "%s",
                 model->decode_on ? UiDriver_TextMsgGet() : "");
    }

    /* --- 调谐指示:载波估计来自频谱 FFT(ui_spectrum.c),这里只读结果 --- */
    {
        const bool am = (ts.dmod_mode == DEMOD_AM) || (ts.dmod_mode == DEMOD_SAM);
        const bool cw = (ts.dmod_mode == DEMOD_CW);
        const bool digi = (ts.dmod_mode == DEMOD_DIGI)
                          && (ts.digital_mode == DigitalMode_RTTY
                              || ts.digital_mode == DigitalMode_BPSK);
        const uint32_t age = HAL_GetTick() - sc.update_ms;
        int32_t d = sc.delta_hz;

        if (d > 9999)  { d = 9999; }
        if (d < -9999) { d = -9999; }

        model->snap_on       = cw_decoder_config.snap_enable && (am || cw || digi);
        model->snap_valid    = model->snap_on && (sc.update_ms != 0) && (age < 1000U);
        model->snap_delta_hz = (int16_t)d;
    }

    /* --- 频谱参照物:通带与调谐线(算法同旧引擎 UiSpectrum_CalculateDisplayFilterBW) --- */
    {
        const FilterPathDescriptor* path = &FilterPathInfo[ts.filter_path];
        const int32_t width  = FilterInfo[path->id].width;
        const int32_t offset = (path->offset != 0) ? path->offset : width / 2;
        int32_t lo;
        int32_t hi;

        if (RadioManagement_UsesBothSidebands(ts.dmod_mode))
        {
            lo = -width;
            hi = width;
        }
        else if (RadioManagement_LSBActive(ts.dmod_mode))
        {
            lo = -(offset + width / 2);
            hi = -(offset - width / 2);
        }
        else
        {
            lo = offset - width / 2;
            hi = offset + width / 2;
        }

        model->sp_pass_lo_hz = (int16_t)lo;
        model->sp_pass_hi_hz = (int16_t)hi;
        UiSpectrumSrc_SetPassband(lo, hi);
        model->sp_mark_hz    = 0;
        if (ts.dmod_mode == DEMOD_CW)
        {
            model->sp_mark_hz = (int16_t)(ts.cw_lsb ? -(int32_t)ts.cw_sidetone_freq
                                                    : (int32_t)ts.cw_sidetone_freq);
        }
    }

    /* --- S 表 --- */
    model->smeter_dbm  = sm.dbm;
    model->s_count     = sm.s_count;
    model->adc_clip    = ads.adc_clip;

    /* --- 发射表(功率 / SWR / ALC / AUD) --- */
    model->tx_meter_mode = ts.tx_meter_mode;
    UiDriver_TxMeterGet(&model->tx_meter_value, &model->tx_meter_red,
                        &model->fwd_power_unit);

    /* --- E4 选项条 --- */
    model->e4.active    = UiDriver_E4IsVisible();
    model->e4.cursor    = UiDriver_E4CursorGet();
    model->e4.adjusting = UiDriver_E4IsAdjusting();
    model->e4.mode      = (ui_e4_mode_t)UiDriver_E4EncoderMode();
    model->e4.hold_pm   = UiDriver_E4HoldProgressPm();
    model->e4.count     = UiModel_E4ItemCount();
    model->e4.usable    = UiDriver_E4UsableMask();

    /* --- 底栏 --- */
    for (uint8_t i = 1; i <= UI_MODEL_FBUTTON_COUNT; i++)
    {
        const char* cap = NULL;
        uint32_t    clr = White;

        model->fbtn_valid[i - 1] = UiModel_GetFButtonLabel(i, &cap, &clr);

        if (model->fbtn_valid[i - 1])
        {
            /* 拷贝一份:cap 可能指向会被改写的宏按键标签缓冲 */
            snprintf(model->fbtn_text[i - 1], sizeof(model->fbtn_text[i - 1]), "%s", cap);
            model->fbtn_color[i - 1] = clr;

            /* 旧调色板 → 语义:红 = 发射/录制,黄橙 = 打开,灰 = 关闭/不可用 */
            ui_fbtn_state_t st = UI_FBTN_NORMAL;
            if (clr == Red)
            {
                st = UI_FBTN_ALERT;
            }
            else if (clr == Yellow || clr == Orange)
            {
                st = UI_FBTN_ACTIVE;
            }
            else if (clr == Grey || clr == Grey1)
            {
                st = UI_FBTN_DISABLED;
            }
            model->fbtn_state[i - 1] = st;
        }
        else
        {
            model->fbtn_text[i - 1][0] = '\0';
            model->fbtn_color[i - 1] = 0;
            model->fbtn_state[i - 1] = UI_FBTN_DISABLED;
        }
    }
}

const ui_model_t* UiModel_Current(void)
{
    return &ui_model_latest;
}

void UiModel_Tick(void)
{
    UiModel_Refresh(&ui_model_latest);
}
