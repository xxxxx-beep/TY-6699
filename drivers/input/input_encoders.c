/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file input_encoders.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "input_encoders.h"
#include "actions_menu.h"
#include "control_band.h"
#include "control_mode.h"
#include "cb_control.h"
#include "input_e4.h"
#include "input_keys.h"
#include "decode_text.h"
#include "ui_util.h"

bool UiDriver_CheckFrequencyEncoder();
static void UiDriver_E4AdjustValue(uint8_t item, int8_t direction);
static uint8_t UiDriver_E4NextDigitalMode(uint8_t current, int8_t direction);
void UiDriver_E4StepFilterPath(int8_t direction);
static void UiDriver_E4QuickValue(uint8_t item, int8_t direction);
void UiDriver_E4HandleShortPress(void);
void UiDriver_E4HandleLongPress(void);
void UiDriver_CheckSingleEncoder(void);
void UiDriver_CheckEncoderOne();
void UiDriver_CheckEncoderTwo();
void UiDriver_CheckEncoderThree();
static bool UiDriver_IsApplicableEncoderOneMode(uint8_t mode);
static bool UiDriver_IsApplicableEncoderTwoMode(uint8_t mode);
static bool UiDriver_IsApplicableEncoderThreeMode(uint8_t mode);
static void UiDriver_ChangeEncoderMode(volatile uint8_t* mode_ptr, uint8_t num_modes, bool (*is_applicable_f)(uint8_t));
void UiDriver_ChangeEncoderOneMode();
void UiDriver_ChangeEncoderTwoMode();
void UiDriver_ChangeEncoderThreeMode();
void UiDriver_E4MenuBack(void);

#define UI_SP_SPAN_MIN_PM   125

#define UI_SP_SPAN_MAX_PM   1000

#define UI_E4_DBLCLICK_MS   350U

static uint32_t ui_e4_last_tune_press_ms;

bool UiDriver_CheckFrequencyEncoder()
{
	int 		pot_diff;
	bool		retval = false;
	int		enc_multiplier;
	static float 	enc_speed_avg = 0.0;  //保存平均后的编码器速度
	int		delta_t, enc_speed;

	pot_diff = UiDriverEncoderRead(ENCFREQ);

	if (g_app_mode == APP_MODE_CB)
	{
		// CB:旋钮每格 = 信道 ±1(回绕),没有加速;发射中/锁频时 CbControl 自己不动
		if (pot_diff != 0)
		{
			ts.lcd_activity = true;
			if (ks.button_just_pressed == false)
			{
				retval = CbControl_StepChannel(pot_diff);
			}
		}
		return retval;
	}


	if (pot_diff != 0)
	{
		delta_t = ts.audio_int_counter;  // 获取自上次编码器变化以来的节拍差
		ts.audio_int_counter = 0;		 //复位节拍计数器

		ts.lcd_activity = true;

	}
	if (pot_diff != 0 &&
			ts.txrx_mode == TRX_MODE_RX
			&& ks.button_just_pressed == false
			&& ts.frequency_lock == false)
	{
		// 仅在接收模式、未锁频时允许调谐,
		if (delta_t > 300)
		{
			enc_speed_avg = 0;    //离开快速旋转时将平均速度置 0
		}

		enc_speed = div(4000,delta_t).quot*pot_diff;  // 约每秒 4000 个节拍 -> 计算编码器速度

		if (enc_speed > 500)
		{
			enc_speed = 500;    //限制计算出的编码器速度
		}
		if (enc_speed < -500)
		{
			enc_speed = -500;
		}

		enc_speed_avg = 0.1*enc_speed + 0.9*enc_speed_avg; // 取平均以平滑编码器速度

		enc_multiplier = 1; //设置标准速度

		if (ts.flags1 & FLAGS1_DYN_TUNE_ENABLE)   // 检查动态调谐是否已由触摸屏激活
		{
		    if (!(ts.expflags1 & EXPFLAGS1_SMOOTH_DYNAMIC_TUNE))        // 平滑动态调谐关闭
			{
				if ((enc_speed_avg > 80) || (enc_speed_avg < (-80)))
				{
					enc_multiplier = 10;    // 中速旋转 -> 速度提高 10 倍
				}

				if ((enc_speed_avg > 160) || (enc_speed_avg < (-160)))
				{
					enc_multiplier = 40;    //快速旋转 -> 速度提高 100 倍
				}

				if ((enc_speed_avg > 300) || (enc_speed_avg < (-300)))
				{
					enc_multiplier = 100;    //快速旋转 -> 速度提高 100 倍
				}
			}
            else
            {
                if      ((enc_speed_avg > 350) || (enc_speed_avg < (-350)))
                {
                    enc_multiplier = 100;    // 中速旋转 -> 速度提高 100 倍
                }
                else if ((enc_speed_avg > 250) || (enc_speed_avg < (-250)))
                {
                    enc_multiplier =  50;    //快速旋转 -> 速度提高 50 倍
                }
                else if ((enc_speed_avg > 180) || (enc_speed_avg < (-180)))
                {
                    enc_multiplier =  12;    //快速旋转 -> 速度提高 12 倍
                }
                else if ((enc_speed_avg >  90) || (enc_speed_avg < (- 90)))
                {
                    enc_multiplier =   6;    //快速旋转 -> 速度提高 6 倍
                }
                else if ((enc_speed_avg >  45) || (enc_speed_avg < (- 45)))
                {
                    enc_multiplier =   3;    //快速旋转 -> 速度提高 3 倍
                }
                else if ((enc_speed_avg >  30) || (enc_speed_avg < (- 30)))
                {
                    enc_multiplier =   2;    //快速旋转 -> 速度提高 2 倍
                }
			}

			if ((df.tuning_step == 10000) && (enc_multiplier > 10))
			{
				enc_multiplier = 10;    //限制速度为 100000kHz/步
			}
			if ((df.tuning_step == 100000) && (enc_multiplier > 1))
			{
				enc_multiplier = 1;    //限制速度为 100000kHz/步
			}
		}


		// 最后转换为频率增/减量
		const uint32_t frequency_delta = df.tuning_step * enc_multiplier;
		bool frequency_limited = false;

		if(pot_diff>0)
		{
			if(df.tune_new >= RADIO_BAND_SELECT_WRAP_FREQ
					|| frequency_delta >= (RADIO_BAND_SELECT_WRAP_FREQ - df.tune_new))
			{
				df.tune_new = RADIO_BAND_SELECT_WRAP_FREQ;
				frequency_limited = true;
			}
			else
			{
				df.tune_new += frequency_delta;
			}
			//itoa(enc_speed,num,6);
			//UiSpectrumClearDisplay();			// 清除频谱示波下方的显示
			//UiLcdHy28_PrintText(110,156,num,Cyan,Black,0);
		}
		else
		{
			if(df.tune_new > RADIO_BAND_SELECT_WRAP_FREQ)
			{
				df.tune_new = RADIO_BAND_SELECT_WRAP_FREQ;
				frequency_limited = true;
			}
			else
			{
				df.tune_new = frequency_delta >= df.tune_new ? 0 : df.tune_new - frequency_delta;
			}
		}

		if (enc_multiplier != 1 && !frequency_limited)
		{
			df.tune_new = enc_multiplier*df.tuning_step * div((df.tune_new),enc_multiplier*df.tuning_step).quot;    // 保持末位数字为零
		}


        // Dedicated E4 TUN mode is restricted to the supported HF range.
        // Clamp after acceleration quantisation so a large step cannot jump
        // through the 1.8 MHz lower boundary.
        if (ui_e4_state == UI_E4_TUNING && df.tune_new < 1800000U)
        {
            df.tune_new = 1800000U;
        }

		retval = true;
	}
	return retval;
}

static void UiDriver_E4AdjustValue(uint8_t item, int8_t direction)
{
    const int32_t step = direction < 0 ? -1 : 1;
    switch ((UiE4AdjustId)item)
    {
    case E4_ADJ_AF_GAIN:
        ts.rx_gain[RX_AUDIO_SPKR].value = change_and_limit_uint(ts.rx_gain[RX_AUDIO_SPKR].value, step, 0, ts.rx_gain[RX_AUDIO_SPKR].max);
        break;
    case E4_ADJ_RF_GAIN:
        if (ts.dmod_mode == DEMOD_FM)
            ts.fm_sql_threshold = change_and_limit_uint(ts.fm_sql_threshold, step, 0, FM_SQUELCH_MAX);
        else
        {
            agc_wdsp_conf.thresh = change_and_limit_int(agc_wdsp_conf.thresh, step, -20, 120);
            AudioDriver_AgcWdsp_Set();
        }
        break;
    case E4_ADJ_RIT:
        ts.rit_value = change_and_limit_int(ts.rit_value, step, MIN_RIT_VALUE, MAX_RIT_VALUE);
        ts.dial_moved = true;
        UiDriver_FrequencyUpdateLOandDisplay(false);
        break;
    case E4_ADJ_INPUT_GAIN:
    {
        const uint16_t min = ts.tx_audio_source == TX_AUDIO_MIC ? MIC_GAIN_MIN : LINE_GAIN_MIN;
        const uint16_t max = ts.tx_audio_source == TX_AUDIO_MIC ? MIC_GAIN_MAX : LINE_GAIN_MAX;
        ts.tx_gain[ts.tx_audio_source] = change_and_limit_uint(ts.tx_gain[ts.tx_audio_source], step, min, max);
        if (ts.tx_audio_source == TX_AUDIO_MIC) Codec_SwitchMicTxRxMode(ts.txrx_mode);
        else if (ts.txrx_mode == TRX_MODE_TX) Codec_LineInGainAdj(ts.tx_gain[ts.tx_audio_source]);
        break;
    }
    case E4_ADJ_TX_COMP:
        ts.tx_comp_level = change_and_limit_int(ts.tx_comp_level, step, TX_AUDIO_COMPRESSION_MIN, TX_AUDIO_COMPRESSION_MAX);
        AudioManagement_CalcTxCompLevel();
        break;
    case E4_ADJ_NB_LEVEL:
        ts.dsp.nb_setting = change_and_limit_uint(ts.dsp.nb_setting, step, 0, MAX_NB_SETTING);
        break;
    case E4_ADJ_NR_LEVEL:
    {
        int nr_step = DSP_NR_STRENGTH_STEP;
        if (ts.dsp.nr_strength >= 190 || ts.dsp.nr_strength <= 10) nr_step = 1;
        ts.dsp.nr_strength = change_and_limit_uint(ts.dsp.nr_strength, step * nr_step, DSP_NR_STRENGTH_MIN, DSP_NR_STRENGTH_MAX);
        if (ts.dsp.nr_strength == 189) ts.dsp.nr_strength = 185;
        if (ts.dsp.nr_strength == 11) ts.dsp.nr_strength = 15;
        nr_params.alpha = 0.799f + ((float32_t)ts.dsp.nr_strength / 1000.0f);
        break;
    }
    case E4_ADJ_BASS:
        if (ts.txrx_mode == TRX_MODE_TX) ts.dsp.tx_bass_gain = change_and_limit_int(ts.dsp.tx_bass_gain, step, MIN_TX_BASS, MAX_TX_BASS);
        else ts.dsp.bass_gain = change_and_limit_int(ts.dsp.bass_gain, step, MIN_BASS, MAX_BASS);
        AudioDriver_SetProcessingChain(ts.dmod_mode, false);
        break;
    case E4_ADJ_TREBLE:
        if (ts.txrx_mode == TRX_MODE_TX) ts.dsp.tx_treble_gain = change_and_limit_int(ts.dsp.tx_treble_gain, step, MIN_TX_TREBLE, MAX_TX_TREBLE);
        else ts.dsp.treble_gain = change_and_limit_int(ts.dsp.treble_gain, step, MIN_TREBLE, MAX_TREBLE);
        AudioDriver_SetProcessingChain(ts.dmod_mode, false);
        break;
    case E4_ADJ_NOTCH_FREQ:
        ts.dsp.notch_frequency = change_and_limit_int(ts.dsp.notch_frequency, step * 5, MIN_PEAK_NOTCH_FREQ, (int32_t)UiDriver_E4PeakMaxFrequency());
        AudioDriver_SetProcessingChain(ts.dmod_mode, false);
        break;
    case E4_ADJ_PEAK_FREQ:
        ts.dsp.peak_frequency = change_and_limit_int(ts.dsp.peak_frequency, step * 5, MIN_PEAK_NOTCH_FREQ, (int32_t)UiDriver_E4PeakMaxFrequency());
        AudioDriver_SetProcessingChain(ts.dmod_mode, false);
        break;
    case E4_ADJ_CW_SPEED:
        ts.cw_keyer_speed = change_and_limit_uint(ts.cw_keyer_speed, step, CW_KEYER_SPEED_MIN, CW_KEYER_SPEED_MAX);
        CwGen_SetSpeed();
        break;
    case E4_ADJ_SIDETONE:
        ts.cw_sidetone_gain = change_and_limit_uint(ts.cw_sidetone_gain, step, 0, SIDETONE_MAX_GAIN);
        Codec_TxSidetoneSetgain(ts.txrx_mode);
        break;
    case E4_ADJ_RTTY_SPEED:
        rtty_ctrl_config.speed_idx = change_and_limit_int(rtty_ctrl_config.speed_idx, step, 0, RTTY_SPEED_NUM - 1);
        Rtty_Modem_Init(ts.samp_rate);
        break;
    case E4_ADJ_RTTY_SHIFT:
        rtty_ctrl_config.shift_idx = change_and_limit_int(rtty_ctrl_config.shift_idx, step, 0, RTTY_SHIFT_NUM - 1);
        Rtty_Modem_Init(ts.samp_rate);
        break;
    case E4_ADJ_PSK_SPEED:
        psk_ctrl_config.speed_idx = change_and_limit_int(psk_ctrl_config.speed_idx, step, 0, PSK_SPEED_NUM - 1);
        Psk_Modem_Init(ts.samp_rate);
        break;
    case E4_ADJ_CB_REGION:
        CbControl_StepRegion((int8_t)step);
        break;
    default:
        break;
    }
    ts.menu_var_changed = true;
}

static uint8_t UiDriver_E4NextDigitalMode(uint8_t current, int8_t direction)
{
    uint8_t mode = current;
    for (uint8_t tries = 0; tries < DigitalMode_Num_Modes; tries++)
    {
        mode = direction > 0 ? (uint8_t)((mode + 1U) % DigitalMode_Num_Modes) : (uint8_t)((mode + DigitalMode_Num_Modes - 1U) % DigitalMode_Num_Modes);
        if (digimodes[mode].enabled) return mode;
    }
    return current;
}

void UiDriver_E4StepFilterPath(int8_t direction)
{
    AudioFilter_NextApplicableFilterPath(PATH_ALL_APPLICABLE | (direction < 0 ? PATH_DOWN : PATH_UP),
            AudioFilter_GetFilterModeFromDemodMode(ts.dmod_mode), ts.filter_path);
    AudioDriver_SetProcessingChain(ts.dmod_mode, false);
}

static void UiDriver_E4QuickValue(uint8_t item, int8_t direction)
{
    switch ((UiE4QuickId)item)
    {
    case E4_QCK_NB:
        if (direction > 0) ts.dsp.active |= DSP_NB_ENABLE;
        else ts.dsp.active &= ~DSP_NB_ENABLE;
        break;
    case E4_QCK_DSP:
        UiDriver_UpdateDSPmode(direction > 0 ? (uint8_t)(ts.dsp.mode + 1U) : (uint8_t)(ts.dsp.mode == 0 ? DSP_SWITCH_MAX - 1 : ts.dsp.mode - 1U));
        break;
    case E4_QCK_INPUT:
        ts.tx_audio_source = direction > 0 ? (uint8_t)((ts.tx_audio_source + 1U) % TX_AUDIO_NUM) : (uint8_t)((ts.tx_audio_source + TX_AUDIO_NUM - 1U) % TX_AUDIO_NUM);
        if (ts.tx_audio_source == TX_AUDIO_MIC) Codec_SwitchMicTxRxMode(ts.txrx_mode);
        else if ((ts.tx_audio_source == TX_AUDIO_LINEIN_L || ts.tx_audio_source == TX_AUDIO_LINEIN_R) && ts.txrx_mode == TRX_MODE_TX) Codec_LineInGainAdj(ts.tx_gain[ts.tx_audio_source]);
        break;
    case E4_QCK_MACRO:
        ts.keyer_mode.active = direction > 0;
        break;
    case E4_QCK_KEYER_MODE:
        ts.cw_keyer_mode = direction > 0 ? (uint8_t)((ts.cw_keyer_mode + 1U) % (CW_KEYER_MODE_ULTIMATE + 1U)) : (uint8_t)((ts.cw_keyer_mode + CW_KEYER_MODE_ULTIMATE) % (CW_KEYER_MODE_ULTIMATE + 1U));
        break;
    case E4_QCK_DIGITAL_MODE:
        ts.digital_mode = UiDriver_E4NextDigitalMode(ts.digital_mode, direction);
        UiDriver_ToggleDigitalMode();
        break;
    case E4_QCK_FILTER:
        // 与 BW 键共用同一实现,保证步进粒度完全一致
        UiDriver_E4StepFilterPath(direction);
        break;
    case E4_QCK_DYNAMIC_TUNE:
        if (direction > 0) ts.flags1 |= FLAGS1_DYN_TUNE_ENABLE;
        else ts.flags1 &= ~FLAGS1_DYN_TUNE_ENABLE;
        break;
    default:
        break;
    }
    ts.menu_var_changed = true;
}

void UiDriver_E4HandleShortPress(void)
{
    if (ui_e4_zoom_mode)
    {
        ui_e4_zoom_mode = false;        // 再按一下:回到调谐
        return;
    }
    if (ui_e4_bw_mode)
    {
        // BW 调节模式期间 E4 按键不参与状态机,避免改动 ui_e4_state 而
        // 破坏"其他选项不动、退出后回到原本选项"。退出请再长按 BW 键。
        return;
    }
    if (UiDriver_IsWatchScreen())
    {
        // 守听界面:短按只换调谐步进,不碰 E4 选项条的状态
        UiDriver_ChangeTuningStep(false);
        return;
    }
    switch (ui_e4_state)
    {
    case UI_E4_NAV:
        ui_e4_state = UI_E4_SET;
        break;
    case UI_E4_SET:
        ui_e4_state = UI_E4_NAV;
        break;
    case UI_E4_TUNING:
        // 双击进入频谱宽度调节:第二下落在窗口内时,撤销第一下已经做的步进切换
        if (ui_e4_last_tune_press_ms != 0U
                && (HAL_GetTick() - ui_e4_last_tune_press_ms) <= UI_E4_DBLCLICK_MS)
        {
            ui_e4_last_tune_press_ms = 0U;
            UiDriver_ChangeTuningStep(true);
            ui_e4_zoom_mode = true;
            break;
        }
        ui_e4_last_tune_press_ms = HAL_GetTick() | 1U;
        // E4 TUN 模式下,大字频率的调谐位数按"高位 -> 低位"顺序切换:
        // 每次短按把调谐步进减小一档,频率下方的白色下划线就从最高位往
        // 最低位方向移动(普通模式下为 100k -> 10k -> 1k -> 100 -> 10 -> 1 -> 回绕到 100k;
        // 变频器模式下还会经过 1M / 10M)。
        // 注意:这里只改 E4 短按的行为,UiDriver_ChangeTuningStep() 函数本身
        // 以及 STEP+/STEP- 按键、菜单里的调用语义都保持原样,不要顺手改成 true。
        UiDriver_ChangeTuningStep(false);
        break;
    case UI_E4_MENU_NAV:
        if (UiMenu_CurrentItemIsGroup()) UiMenu_ActivateCurrentItem();
        else if (UiMenu_CurrentItemIsEditable())
        {
            ui_e4_state = UI_E4_MENU_SET;
            UiMenu_SetCursorEditing(true);
        }
        break;
    case UI_E4_MENU_SET:
        ui_e4_state = UI_E4_MENU_NAV;
        ts.menu_var = 0;
        UiMenu_SetCursorEditing(false);
        break;
    }
}

void UiDriver_E4HandleLongPress(void)
{
    if (ts.menu_mode)
    {
        return;
    }
    if (UiDriver_IsWatchScreen() && ui_e4_bw_mode == false)
    {
        // 守听界面:长按在"调频率"和"调显示宽度"之间来回切
        ui_e4_zoom_mode = !ui_e4_zoom_mode;
        return;
    }
    if (ui_e4_zoom_mode)
    {
        ui_e4_zoom_mode = false;        // 长按也能退出
        return;
    }
    if (ui_e4_bw_mode)
    {
        // 同上:E4 长按在 BW 调节模式期间被拦截(否则会跳到 TUNING 而丢失 BW 模式)
        return;
    }
    if (ui_e4_state == UI_E4_TUNING)
        ui_e4_state = UI_E4_NAV;
    else
        ui_e4_state = UI_E4_TUNING;
}

void UiDriver_CheckSingleEncoder(void)
{
    if (ui_e4_bw_mode)
    {
        // BW 调节模式(由 BW 键长按进入):编码器只改变带宽,
        // 不移动任何 E4 选项,也不参与调谐/菜单。
        // 注意:本分支必须放在下面的 UI_E4_TUNING 分支之前 —— 从调谐模式
        // 直接长按 BW 进入时 ui_e4_state 仍是 UI_E4_TUNING,若顺序颠倒,
        // 编码器会继续调谐而不是调带宽。
        const int32_t bw_diff = UiDriverEncoderRead(ENCFREQ);
        if (bw_diff == 0)
        {
            return;
        }
        ts.lcd_activity = true;
        UiDriver_E4StepFilterPath(UiDriver_E4Direction(bw_diff));
        // 更新带宽显示、频谱带宽条、FILTER 框以及 E4 面板(选项本身不变,
        // 只是各行的数值可能随模式/参数变化),无需额外调用 RenderStatus。
        return;
    }

    if (ui_e4_zoom_mode)
    {
        // 频谱宽度调节:每格改 ~10%(至少 1‰),顺时针变宽;连续量,不分档
        const int32_t zd = UiDriverEncoderRead(ENCFREQ);
        if (zd != 0)
        {
            ts.lcd_activity = true;
            int32_t pm = ui_sp_span_pm;
            const int32_t n = (zd > 0) ? zd : -zd;
            for (int32_t i = 0; i < n; i++)
            {
                const int32_t d = (pm / 10 > 1) ? pm / 10 : 1;
                pm += (zd > 0) ? d : -d;
            }
            if (pm < UI_SP_SPAN_MIN_PM) { pm = UI_SP_SPAN_MIN_PM; }
            if (pm > UI_SP_SPAN_MAX_PM) { pm = UI_SP_SPAN_MAX_PM; }
            ui_sp_span_pm = (uint16_t)pm;
        }
        return;
    }

    // 守听界面没有选项条:不管 ui_e4_state 是什么,转动都是调频率
    if (ui_e4_state == UI_E4_TUNING || UiDriver_IsWatchScreen())
    {
        // Drain movement while PC4 is held so it cannot be applied after the
        // short/long press event has been delivered.
        if (UiDriver_IsButtonPressed(BUTTON_E4_SWITCH_PRESSED))
        {
            (void)UiDriverEncoderRead(ENCFREQ);
            return;
        }
        UiDriver_CheckFrequencyEncoder();
        return;
    }

    const int32_t pot_diff = UiDriverEncoderRead(ENCFREQ);
    if (pot_diff == 0) return;
    ts.lcd_activity = true;
    if (UiDriver_IsButtonPressed(BUTTON_E4_SWITCH_PRESSED)) return;

    const int8_t direction = UiDriver_E4Direction(pot_diff);
    switch (ui_e4_state)
    {
    case UI_E4_NAV:
        ui_e4_cursor = UiDriver_E4NextApplicable(ui_e4_cursor, direction,
                UI_E4_ITEM_COUNT, UiDriver_E4ItemApplicable);
        break;
    case UI_E4_SET:
    {
        // 平表里两种项的行为不同:参数项改数值,快捷功能项切开关/换选项。
        // 光标是显示位置,先映射到枚举值再分派。
        const uint8_t item = UiModel_E4ItemId(ui_e4_cursor);
        if (UiModel_E4ItemIsQuick(ui_e4_cursor))
        {
            UiDriver_E4QuickValue(item, direction);
        }
        else
        {
            UiDriver_E4AdjustValue(item, direction);
        }
        break;
    }
    case UI_E4_TUNING:
        return;
    case UI_E4_MENU_NAV:
        UiMenu_RenderChangeItem(pot_diff);
        break;
    case UI_E4_MENU_SET:
        UiMenu_RenderChangeItemValue(pot_diff);
        break;
    }
}

void UiDriver_CheckEncoderOne()
{
	int32_t pot_diff = UiDriverEncoderRead(ENC1);

	if (pot_diff)
	{
		int8_t pot_diff_step = pot_diff < 0?-1:1;

		ts.lcd_activity = true;
		// 采取相应操作
		switch(ts.enc_one_mode)
		{
		case ENC_ONE_MODE_RTTY_SPEED:
			// 转换为音频增益增/减
			rtty_ctrl_config.speed_idx = change_and_limit_int(rtty_ctrl_config.speed_idx,pot_diff_step,0,RTTY_SPEED_NUM-1);
			Rtty_Modem_Init(ts.samp_rate);
			break;
			// 更新音频音量
		case ENC_ONE_MODE_AUDIO_GAIN:
			ts.rx_gain[RX_AUDIO_SPKR].value = change_and_limit_uint(ts.rx_gain[RX_AUDIO_SPKR].value,pot_diff_step,0,ts.rx_gain[RX_AUDIO_SPKR].max);
			break;
		case ENC_ONE_MODE_ST_GAIN:
			ts.cw_sidetone_gain = change_and_limit_uint(ts.cw_sidetone_gain,pot_diff_step,0,SIDETONE_MAX_GAIN);

			// 仅当当前模式中侧音设置会产生效果时才进行设置
            // TODO: 如果当前模式不支持侧音，是否应禁用更改，或以不同方式显示该框？
            // 当前模式中侧音不受支持。
			if (RadioManagement_UsesTxSidetone())
			{
			    Codec_TxSidetoneSetgain(ts.txrx_mode);
			}
			break;
		case ENC_ONE_MODE_CMP_LEVEL:
			ts.tx_comp_level = change_and_limit_int(ts.tx_comp_level,pot_diff_step,TX_AUDIO_COMPRESSION_MIN,TX_AUDIO_COMPRESSION_MAX);
			AudioManagement_CalcTxCompLevel();		// 计算压缩等级选择所需的数值
			// 更新屏幕显示
			break;
		default:
			break;
		}
	}
}

void UiDriver_CheckEncoderTwo()
{
	int32_t pot_diff = UiDriverEncoderRead(ENC2);

	if (pot_diff != 0)
	{
        ts.lcd_activity = true;

		if(ts.menu_mode)
		{
			UiMenu_RenderChangeItem(pot_diff);
		}
		else
		{
			int8_t pot_diff_step = pot_diff < 0?-1:1;


			if(ts.txrx_mode == TRX_MODE_RX)
			{

                // 用于陷波和峰值的动态编码器速度
                static float    enc_speed_avg = 0.0;  // 保持平均编码器速度
				int     delta_t, enc_speed;
				float32_t   enc_multiplier;

                delta_t = ts.audio_int_counter;  // 获取自上次编码器变化以来的计时差
                ts.audio_int_counter = 0;        // 重置计时器

				if (delta_t > 300)
				{
                    enc_speed_avg = 0;    // 离开快速转动时将平均速度设为 0
				}

                enc_speed = div(4000,delta_t).quot*pot_diff;  // 约每秒 4000 个计时单位 -> 计算编码器速度。

				if (enc_speed > 500)
				{
                    enc_speed = 500;    // 限制计算出的编码器速度
				}
				if (enc_speed < -500)
				{
					enc_speed = -500;
				}

                enc_speed_avg = 0.1*enc_speed + 0.9*enc_speed_avg; // 对速度取平均以平滑编码器

                enc_multiplier = 1; // 设置标准速度

                if (!(ts.expflags1 & EXPFLAGS1_SMOOTH_DYNAMIC_TUNE))        // 平滑动态调谐已关闭
				{
					if ((enc_speed_avg > 80) || (enc_speed_avg < (-80)))
					{
                        enc_multiplier = 10;    // 中速转动 -> 速度提高 10 倍
                    }
                    if ((enc_speed_avg > 150) || (enc_speed_avg < (-150)))
                    {
                        enc_multiplier = 30;    // 快速转动 -> 速度提高 30 倍
                    }
                    if ((enc_speed_avg > 300) || (enc_speed_avg < (-300)))
                    {
                        enc_multiplier = 100;    // 快速转动 -> 速度提高 100 倍
					}
				}
                else
                {
                    if      ((enc_speed_avg > 350) || (enc_speed_avg < (-350)))
                    {
                        enc_multiplier = 100;    // 中速转动 -> 速度提高 100 倍
                    }
                    else if ((enc_speed_avg > 250) || (enc_speed_avg < (-250)))
                    {
                        enc_multiplier =  50;    // 快速转动 -> 速度提高 50 倍
                    }
                    else if ((enc_speed_avg > 180) || (enc_speed_avg < (-180)))
                    {
                        enc_multiplier =  12;    // 快速转动 -> 速度提高 12 倍
                    }
                    else if ((enc_speed_avg >  90) || (enc_speed_avg < (- 90)))
                    {
                        enc_multiplier =   6;    // 快速转动 -> 速度提高 6 倍
                    }
                    else if ((enc_speed_avg >  45) || (enc_speed_avg < (- 45)))
                    {
                        enc_multiplier =   3;    // 快速转动 -> 速度提高 3 倍
                    }
                    else if ((enc_speed_avg >  30) || (enc_speed_avg < (- 30)))
                    {
                        enc_multiplier =   2;    // 快速转动 -> 速度提高 2 倍
                    }
				}

                // 用于陷波和峰值
				float32_t MAX_FREQ = 5000.0;

				if (ts.filters_p->sample_rate_dec == RX_DECIMATION_RATE_24KHZ)
				{
					MAX_FREQ = 10000.0;
				}
				else if (ts.filters_p->sample_rate_dec == RX_DECIMATION_RATE_12KHZ)
				{
					MAX_FREQ = 5000.0;
				}



				switch(ts.enc_two_mode)
				{
				case ENC_TWO_MODE_RTTY_SHIFT:
					rtty_ctrl_config.shift_idx = change_and_limit_int(rtty_ctrl_config.shift_idx,pot_diff_step,0,RTTY_SHIFT_NUM-1);
					Rtty_Modem_Init(ts.samp_rate);
					break;
				case ENC_TWO_MODE_RF_GAIN:
                    if(ts.dmod_mode != DEMOD_FM)	 	// 当前不是 FM？更改射频增益
					{

							agc_wdsp_conf.thresh = change_and_limit_int(agc_wdsp_conf.thresh,pot_diff_step,-20,120);
							AudioDriver_AgcWdsp_Set();
					}
                    else	 	// 当前为 FM——更改静噪设置
					{
						ts.fm_sql_threshold = change_and_limit_uint(ts.fm_sql_threshold,pot_diff_step,0,FM_SQUELCH_MAX);
					}

					// 更新屏幕显示
					break;

                    // 更新 DSP/NB 设置
                case ENC_TWO_MODE_SIG_PROC:
                        // 信号处理器设置
                        // 这是 AGC 设置或噪声抑制器设置
                        if(is_dsp_nb()) // 噪声抑制器已启用（ts.nb_setting > 0）
						{
							ts.dsp.nb_setting = change_and_limit_uint(ts.dsp.nb_setting,pot_diff_step,0,MAX_NB_SETTING);
						}
                        else // AGC 模式设置
                        {
							//                    ts.agc_wdsp.tau_decay = change_and_limit_int(ts.agc_wdsp.tau_decay,pot_diff_step * 100,100,5000);
							agc_wdsp_conf.mode = change_and_limit_uint(agc_wdsp_conf.mode,pot_diff_step,0,5);
							agc_wdsp_conf.switch_mode = 1; // 设置标志，以便 AGC_prep 真正执行模式切换
							AudioDriver_AgcWdsp_Set();
						}
					break;
				case ENC_TWO_MODE_NR:
                    if (is_dsp_nr())        // 仅当 DSP 降噪已启用时允许调整
					{	//
				    	uint8_t nr_step = DSP_NR_STRENGTH_STEP;
				    	if(ts.dsp.nr_strength >= 190 || ts.dsp.nr_strength <= 10)
				    	{
				    		nr_step = 1;
				    	}
						ts.dsp.nr_strength = change_and_limit_uint(ts.dsp.nr_strength,pot_diff_step * nr_step,DSP_NR_STRENGTH_MIN,DSP_NR_STRENGTH_MAX);
			        	if(ts.dsp.nr_strength == 189)
			        	{
			        		ts.dsp.nr_strength = 185;
			        	}
			        	if(ts.dsp.nr_strength == 11)
			        	{
			        		ts.dsp.nr_strength = 15;
			        	}

						// 这会产生较大的噪声
						//AudioDriver_SetRxAudioProcessing(ts.dmod_mode, false);
                        // 改为执行此操作
					    nr_params.alpha = 0.799 + ((float32_t)ts.dsp.nr_strength / 1000.0);
					}
					// 信号处理器设置
					break;
				case ENC_TWO_MODE_NOTCH_F:
                    if (is_dsp_mnotch())   // 仅当陷波已启用时允许调整陷波频率
					{
						if(pot_diff < 0)
						{
							ts.dsp.notch_frequency = ts.dsp.notch_frequency - 5.0 * enc_multiplier;
						}
						if(pot_diff > 0)
						{
							ts.dsp.notch_frequency = ts.dsp.notch_frequency + 5.0 * enc_multiplier;
						}

						if(ts.dsp.notch_frequency > MAX_FREQ)
						{
							ts.dsp.notch_frequency = MAX_FREQ;
						}
						if(ts.dsp.notch_frequency < MIN_PEAK_NOTCH_FREQ)
						{
							ts.dsp.notch_frequency = MIN_PEAK_NOTCH_FREQ;
						}
						// 显示陷波频率
                        // 设置陷波滤波器实例
						AudioDriver_SetProcessingChain(ts.dmod_mode, false);
					}
					break;
				case ENC_TWO_MODE_BASS_GAIN:
					ts.dsp.bass_gain = change_and_limit_int(ts.dsp.bass_gain,pot_diff_step,MIN_BASS,MAX_BASS);
                    // 设置滤波器实例
					AudioDriver_SetProcessingChain(ts.dmod_mode, false);
					// 显示低音增益
					break;
				case ENC_TWO_MODE_TREBLE_GAIN:
					ts.dsp.treble_gain = change_and_limit_int(ts.dsp.treble_gain,pot_diff_step,MIN_TREBLE,MAX_TREBLE);
                    // 设置滤波器实例
					AudioDriver_SetProcessingChain(ts.dmod_mode, false);
					// 显示高音增益
					break;

				case ENC_TWO_MODE_PEAK_F:
                    if (is_dsp_mpeak())   // 仅当峰值滤波已启用时允许调整峰值频率
					{
						if(pot_diff < 0)
						{
							ts.dsp.peak_frequency = ts.dsp.peak_frequency - 5.0 * enc_multiplier;
						}
						if(pot_diff > 0)
						{
							ts.dsp.peak_frequency = ts.dsp.peak_frequency + 5.0 * enc_multiplier;
						}
						if(ts.dsp.peak_frequency > MAX_FREQ)
						{
							ts.dsp.peak_frequency = MAX_FREQ;
						}
						if(ts.dsp.peak_frequency < MIN_PEAK_NOTCH_FREQ)
						{
							ts.dsp.peak_frequency = MIN_PEAK_NOTCH_FREQ;
						}
                        // 设置陷波滤波器实例
						AudioDriver_SetProcessingChain(ts.dmod_mode, false);
						// 显示峰值频率
					}
					break;
				default:
					break;
				}
			}
            else { // 发射时编码器二只能调整低音和高音增益

				// 执行相应操作
				switch(ts.enc_two_mode)
				{
				case ENC_TWO_MODE_BASS_GAIN:
					ts.dsp.tx_bass_gain = change_and_limit_int(ts.dsp.tx_bass_gain,pot_diff_step,MIN_TX_BASS,MAX_TX_BASS);
                    // 设置滤波器实例
					AudioDriver_SetProcessingChain(ts.dmod_mode, false);
					// 显示低音增益
					break;
				case ENC_TWO_MODE_TREBLE_GAIN:
					ts.dsp.tx_treble_gain = change_and_limit_int(ts.dsp.tx_treble_gain,pot_diff_step,MIN_TX_TREBLE,MAX_TX_TREBLE);
                    // 设置滤波器实例
					AudioDriver_SetProcessingChain(ts.dmod_mode, false);
					// 显示高音增益
					break;
				default:
					break;
				}
			}
		}
	}
}

void UiDriver_CheckEncoderThree()
{
	int 	pot_diff;

	pot_diff = UiDriverEncoderRead(ENC3);


	if (pot_diff)
	{
		int8_t pot_diff_step = pot_diff < 0?-1:1;

        ts.lcd_activity = true;
		if (filter_path_change)
		{
			AudioFilter_NextApplicableFilterPath(PATH_ALL_APPLICABLE | (pot_diff < 0?PATH_DOWN:PATH_UP),AudioFilter_GetFilterModeFromDemodMode(ts.dmod_mode),ts.filter_path);
            // 将新滤波器保存到当前活动滤波器位置
            AudioDriver_SetProcessingChain(ts.dmod_mode, false);
            // 激活该滤波器（实际上是最后使用的、刚选中的滤波器）；

		}
		else  if(ts.menu_mode)
		{
			UiMenu_RenderChangeItemValue(pot_diff);
		}
		else
		{
			// 执行相应操作
			switch(ts.enc_thr_mode)
			{
            // 更新 RIT 值
			case ENC_THREE_MODE_RIT:
				if(ts.txrx_mode == TRX_MODE_RX)
				{
					int16_t old_rit_value = ts.rit_value;
					ts.rit_value = change_and_limit_int(ts.rit_value,pot_diff_step,MIN_RIT_VALUE,MAX_RIT_VALUE);

					ts.dial_moved = ts.rit_value != old_rit_value;

                    // 更新 RIT
					// 改变频率
					UiDriver_FrequencyUpdateLOandDisplay(false);
				}
				break;
				// 键控速度
			case ENC_THREE_MODE_CW_SPEED:
                // 转换为音频增益增减
				ts.cw_keyer_speed = change_and_limit_int(ts.cw_keyer_speed,pot_diff_step,CW_KEYER_SPEED_MIN,CW_KEYER_SPEED_MAX);
				CwGen_SetSpeed();
				break;
			case ENC_THREE_MODE_PSK_SPEED:
				psk_ctrl_config.speed_idx = change_and_limit_int(psk_ctrl_config.speed_idx,pot_diff_step,0,PSK_SPEED_NUM-1);
				DecodeText_Clear();
				Psk_Modem_Init(ts.samp_rate);
				break;
                // 更新音量
			case ENC_THREE_MODE_INPUT_CTRL:
				// 语音模式下调整音频输入增益
			{
				uint16_t gain_max = ts.tx_audio_source == TX_AUDIO_MIC?MIC_GAIN_MAX:LINE_GAIN_MAX;
				uint16_t gain_min = ts.tx_audio_source == TX_AUDIO_MIC?MIC_GAIN_MIN:LINE_GAIN_MIN;

				ts.tx_gain[ts.tx_audio_source] = change_and_limit_int(ts.tx_gain[ts.tx_audio_source],pot_diff_step,gain_min,gain_max);

				if (ts.tx_audio_source == TX_AUDIO_MIC)
				{
					Codec_SwitchMicTxRxMode(ts.txrx_mode);
				}
			}
			break;
			default:
				break;
			}
		}
	}
}

static bool UiDriver_IsApplicableEncoderOneMode(uint8_t mode)
{
	bool retval = true;
	switch(mode)
	{
	case ENC_ONE_MODE_RTTY_SPEED:
		// 仅在启用 RTTY 时切换到 RTTY 调整
		retval = is_demod_rtty();
		break;
	case ENC_ONE_MODE_ST_GAIN:
		retval = RadioManagement_UsesTxSidetone();
		break;
	case ENC_ONE_MODE_CMP_LEVEL:
		retval = ts.dmod_mode != DEMOD_CW && ts.dmod_mode != DEMOD_DIGI;
		break;
	}
	return retval;
}

static bool UiDriver_IsApplicableEncoderTwoMode(uint8_t mode)
{
	bool retval = true;
	switch(mode)
	{
	case ENC_TWO_MODE_RTTY_SHIFT:
		// 仅在启用 RTTY 时切换到 RTTY 调整
		retval = is_demod_rtty();
		break;
	case ENC_TWO_MODE_NOTCH_F:
		retval = is_dsp_mnotch();
		break;
	case ENC_TWO_MODE_PEAK_F:
		retval = is_dsp_mpeak();
		break;
	}
	return retval;
}

static bool UiDriver_IsApplicableEncoderThreeMode(uint8_t mode)
{
	bool retval = true;
	switch(mode)
	{
	case ENC_THREE_MODE_CW_SPEED:
		retval = ts.dmod_mode == DEMOD_CW;
		break;
	case ENC_THREE_MODE_PSK_SPEED:
		retval = is_demod_psk();
		break;
	case ENC_THREE_MODE_INPUT_CTRL:
		retval = ts.dmod_mode != DEMOD_DIGI || ts.digital_mode != DigitalMode_BPSK;
		//retval = ts.dmod_mode != DEMOD_DIGI || (ts.digital_mode != DigitalMode_BPSK && ts.digital_mode != DigitalMode_RTTY);
		break;
	}
	return retval;
}

static void UiDriver_ChangeEncoderMode(volatile uint8_t* mode_ptr, uint8_t num_modes, bool (*is_applicable_f)(uint8_t))
{
	if(ts.menu_mode == false)   // 仅在非菜单模式下切换
	{
		uint8_t new_enc_mode = *mode_ptr;
		do
		{
			new_enc_mode++;
			new_enc_mode %= num_modes;
		} while ((*is_applicable_f)(new_enc_mode)  == false && new_enc_mode != *mode_ptr );
		if (new_enc_mode != *mode_ptr)
		{
			*mode_ptr = new_enc_mode;   /* 显示由界面层读取状态完成,这里不再画 */
		}
	}
}

void UiDriver_ChangeEncoderOneMode()
{
	UiDriver_ChangeEncoderMode(&ts.enc_one_mode, ENC_ONE_NUM_MODES, UiDriver_IsApplicableEncoderOneMode);
}

void UiDriver_ChangeEncoderTwoMode()
{
	UiDriver_ChangeEncoderMode(&ts.enc_two_mode, ENC_TWO_NUM_MODES, UiDriver_IsApplicableEncoderTwoMode);
}

void UiDriver_ChangeEncoderThreeMode()
{
	UiDriver_ChangeEncoderMode(&ts.enc_thr_mode, ENC_THREE_NUM_MODES, UiDriver_IsApplicableEncoderThreeMode);
}

void UiDriver_E4MenuBack(void)
{
    if (ui_e4_state == UI_E4_MENU_SET)
    {
        ui_e4_state = UI_E4_MENU_NAV;
        ts.menu_var = 0;
        UiMenu_SetCursorEditing(false);
    }
    else if (UiMenu_Back() == false)
    {
        UiAction_ToggleMenuMode();
    }
}
