/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file legacy_encoders.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "legacy_encoders.h"
#include "control_mode.h"
#include "legacy_desktop.h"
#include "legacy_e4.h"
#include "ui_util.h"

void UiDriver_DrawFButtonLabel(uint8_t button_num, const char* label, uint32_t label_color);
void UiDriver_EncoderDisplay(const uint8_t row, const uint8_t column, const char *label, bool encoder_active, const char temp[5], uint32_t color);
void UiDriver_EncoderDisplaySimple(const uint8_t column, const uint8_t row, const char *label, bool encoder_active, ulong value);
void UiDriver_DisplayEncoderOneMode();
void UiDriver_DisplayEncoderTwoMode();
void UiDriver_DisplayEncoderThreeMode();
void UiDriver_DisplayAfGain(bool encoder_active);
void UiDriver_DisplaySidetoneGain(bool encoder_active);
void UiDriver_DisplayCmpLevel(bool encoder_active);
void UiDriver_DisplayDSPMode(bool encoder_active);
void UiDriver_DisplayKeyerSpeed(bool encoder_active);
void UiDriver_DisplayRttySpeed(bool encoder_active);
void UiDriver_DisplayPskSpeed(bool encoder_active);
void UiDriver_DisplayRttyShift(bool encoder_active);
void UiDriver_DisplayLineInModeAndGain(bool encoder_active);
void UiDriver_DisplayRfGain(bool encoder_active);
uint32_t UiDriver_GetNBColor();
void UiDriver_DisplayNoiseBlanker(bool encoder_active);
void UiDriver_DisplayTone(bool encoder_active);
void UiDriver_DisplayRit(bool encoder_active);

#define BOTTOM_BAR_LABEL_W (56)

#define POS_BOTTOM_BAR_F1_offset 2

void UiDriver_DrawFButtonLabel(uint8_t button_num, const char* label, uint32_t label_color)
{
	//UiLcdHy28_PrintTextCentered(BOTTOM_BAR_F1_X + (button_num - 1)*(POS_BOTTOM_BAR_BUTTON_W+2), POS_BOTTOM_BAR_F1_Y, BOTTOM_BAR_LABEL_W, label,
	UiLcdHy28_PrintTextCentered(ui_layout_current->BOTTOM_BAR.x+POS_BOTTOM_BAR_F1_offset + (button_num - 1)*(ui_layout_current->BOTTOM_BAR.w+2), ui_layout_current->BOTTOM_BAR.y, BOTTOM_BAR_LABEL_W, label,
			label_color, Black, 0);
}

void UiDriver_EncoderDisplay(const uint8_t row, const uint8_t column, const char *label, bool encoder_active,
		const char temp[5], uint32_t color)
{

	uint32_t label_color = encoder_active?Black:Grey1;

	// 激活元素的最大可见性
	uint32_t bg_color = encoder_active?Orange:Grey;
	uint32_t brdr_color = encoder_active?Orange:Grey;

	if(ui_layout_current->ENCODER_MODE==MODE_HORIZONTAL)
	{
		UiLcdHy28_DrawEmptyRect(ui_layout_current->ENCODER_IND.x + ENC_COL_W *2 * column + row *ENC_COL_W+column*Xspacing, ui_layout_current->ENCODER_IND.y , ENC_ROW_H - 2, ENC_COL_W - 2, brdr_color);
		UiLcdHy28_PrintTextCentered((ui_layout_current->ENCODER_IND.x + 1 + ENC_COL_W * 2 * column + row *ENC_COL_W+column*Xspacing), (ui_layout_current->ENCODER_IND.y + 1),ENC_COL_W - 3, label,
				label_color, bg_color, 0);
		UiLcdHy28_PrintTextRight((ui_layout_current->ENCODER_IND.x + ENC_COL_W - 4 + ENC_COL_W * 2 * column+ row *ENC_COL_W+column*Xspacing), (ui_layout_current->ENCODER_IND.y + 1 + ENC_ROW_2ND_OFF), temp,
				color, Black, 0);
	}
	else
	{
		UiLcdHy28_DrawEmptyRect(ui_layout_current->ENCODER_IND.x + ENC_COL_W * column, ui_layout_current->ENCODER_IND.y + row * ENC_ROW_H, ENC_ROW_H - 2, ENC_COL_W - 2, brdr_color);
		UiLcdHy28_PrintTextCentered((ui_layout_current->ENCODER_IND.x + 1 + ENC_COL_W * column), (ui_layout_current->ENCODER_IND.y + 1 + row * ENC_ROW_H),ENC_COL_W - 3, label,
				label_color, bg_color, 0);
		UiLcdHy28_PrintTextRight((ui_layout_current->ENCODER_IND.x + ENC_COL_W - 4 + ENC_COL_W * column), (ui_layout_current->ENCODER_IND.y + 1 + row * ENC_ROW_H + ENC_ROW_2ND_OFF), temp,
				color, Black, 0);
	}

}

void UiDriver_EncoderDisplaySimple(const uint8_t column, const uint8_t row, const char *label, bool encoder_active,
		ulong value)
{

	char temp[5];
	uint32_t color = encoder_active?White:Grey;

	snprintf(temp,5," %2lu",value);
	UiDriver_EncoderDisplay(column, row, label, encoder_active,
			temp, color);
}

void UiDriver_DisplayEncoderOneMode()
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
	return;
#endif

	// 上方框
	UiDriver_DisplayAfGain(ts.enc_one_mode == ENC_ONE_MODE_AUDIO_GAIN);

	// 下方框
	switch(ts.enc_one_mode)
	{
	case ENC_ONE_MODE_RTTY_SPEED:
		UiDriver_DisplayRttySpeed(1);
		break;
	case ENC_ONE_MODE_ST_GAIN:
		UiDriver_DisplaySidetoneGain(1);
		break;
	case ENC_ONE_MODE_CMP_LEVEL:
		UiDriver_DisplayCmpLevel(1);
		break;
	default:
        // 下方框未激活时显示的内容
        if ( RadioManagement_UsesTxSidetone())
        {
            UiDriver_DisplaySidetoneGain( false );
            if ( is_demod_rtty())
            {
                UiDriver_DisplayRttySpeed( false );
            }
        }
        else
        {
            UiDriver_DisplayCmpLevel( false );
        }
	}
}

void UiDriver_DisplayEncoderTwoMode()
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
	return;
#endif


	uint8_t inactive = ts.menu_mode?0:1;
	// 用于进入菜单模式后禁用所有活动显示
	switch(ts.enc_two_mode)
	{
	case ENC_TWO_MODE_RF_GAIN:
		UiDriver_DisplayRfGain(inactive);
		UiDriver_DisplayNoiseBlanker(0);
		UiDriver_DisplayDSPMode(0);
		break;
	case ENC_TWO_MODE_SIG_PROC:
		UiDriver_DisplayRfGain(0);
		//		UiDriver_DisplayNoiseBlanker(inactive);
		UiDriver_DisplayNoiseBlanker(1);
		UiDriver_DisplayDSPMode(0);
		break;
	case ENC_TWO_MODE_PEAK_F:
	case ENC_TWO_MODE_NOTCH_F:
	case ENC_TWO_MODE_NR:
		UiDriver_DisplayRfGain(0);
		UiDriver_DisplayNoiseBlanker(0);
		UiDriver_DisplayDSPMode(inactive);
		break;
	case ENC_TWO_MODE_BASS_GAIN:
		UiDriver_DisplayDSPMode(0);
		UiDriver_DisplayTone(inactive);
		break;
	case ENC_TWO_MODE_TREBLE_GAIN:
		UiDriver_DisplayDSPMode(0);
		UiDriver_DisplayTone(inactive);
		break;
	case ENC_TWO_MODE_RTTY_SHIFT:
		UiDriver_DisplayRfGain(0);
		UiDriver_DisplayDSPMode(0);
		UiDriver_DisplayRttyShift(1);
		break;
	default:
		UiDriver_DisplayRfGain(0);
		UiDriver_DisplayNoiseBlanker(0);
		UiDriver_DisplayDSPMode(0);
		break;
	}

}

void UiDriver_DisplayEncoderThreeMode()
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
	return;
#endif

	// 上方框
	UiDriver_DisplayRit(ts.enc_thr_mode == ENC_THREE_MODE_RIT);

	// 下方框
	switch(ts.enc_thr_mode)
	{
	case ENC_THREE_MODE_CW_SPEED:
		UiDriver_DisplayKeyerSpeed(1);
		break;
	case ENC_THREE_MODE_PSK_SPEED:
		UiDriver_DisplayPskSpeed(1);
		break;
	case ENC_THREE_MODE_INPUT_CTRL:
		UiDriver_DisplayLineInModeAndGain(1);
		break;
	default:
        // 定义下方框未被主动选中时显示的内容
		if (ts.dmod_mode == DEMOD_CW)
		{
			UiDriver_DisplayKeyerSpeed(0);
		}
		else if (ts.dmod_mode == DEMOD_DIGI && ts.digital_mode == DigitalMode_BPSK)
		{
			UiDriver_DisplayPskSpeed(0);
		}
		else
		{
			UiDriver_DisplayLineInModeAndGain(0);
		}
		break;

	}
}

void UiDriver_DisplayAfGain(bool encoder_active)
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
	return;
#endif

	UiDriver_EncoderDisplaySimple(0,0,"AFG", encoder_active, ts.rx_gain[RX_AUDIO_SPKR].value);
}

void UiDriver_DisplaySidetoneGain(bool encoder_active)
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
	return;
#endif

	UiDriver_EncoderDisplaySimple(1,0,"STG", encoder_active, ts.cw_sidetone_gain);
}

void UiDriver_DisplayCmpLevel(bool encoder_active)
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
	return;
#endif

	ushort 	color = encoder_active?White:Grey;
	char	temp[5];
	const char* outs;

	if (ts.tx_comp_level == TX_AUDIO_COMPRESSION_MIN)
	{
		outs ="OFF";
	}
    else if(ts.tx_comp_level < TX_AUDIO_COMPRESSION_MAX)   // 除最高值外显示所有数值
	{
		snprintf(temp,5," %02d",ts.tx_comp_level);
		outs = temp;
	}
	else
	{
        color = Yellow; // 自定义值——使用黄色
		outs ="CUS";
	}

	UiDriver_EncoderDisplay(1,0,"CMP" , encoder_active, outs, color);
}

void UiDriver_DisplayDSPMode(bool encoder_active)
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
	return;
#endif

	uint32_t clr = White;
	uint32_t clr_val = White;

	char val_txt[7] = { 0x0 };
	bool txt_is_value = false;
	const char* txt[2] = { "DSP", NULL };

	//uint32_t dsp_functions_active = ts.dsp.active & (DSP_NOTCH_ENABLE|DSP_NR_ENABLE|DSP_MNOTCH_ENABLE|DSP_MPEAK_ENABLE);
	uint32_t dsp_functions_active =UiDriver_GetActiveDSPFunctions();


	switch (dsp_functions_active)
	{
	case 0: // 全部关闭
		clr = Grey2;
		txt[1] = "OFF";
		break;
	case DSP_NR_ENABLE:
		txt[0] = "NR";
		snprintf(val_txt,7,"%5u", ts.dsp.nr_strength);
		txt[1] = val_txt;
		txt_is_value = true;
		break;
	case DSP_NOTCH_ENABLE:
		txt[1] = "A-NOTCH";
		break;
	case DSP_NOTCH_ENABLE|DSP_NR_ENABLE:
	txt[0] = "NR+NOTC";
	snprintf(val_txt,7,"%5u", ts.dsp.nr_strength);
	txt[1] = val_txt;
	txt_is_value = true;
	break;
	case DSP_MNOTCH_ENABLE:
		txt[0] = "M-NOTCH";
		snprintf(val_txt,7,"%5lu", ts.dsp.notch_frequency);
		txt[1] = val_txt;
		txt_is_value = true;
		break;
	case DSP_MPEAK_ENABLE:
		txt[0] = "PEAK";
		snprintf(val_txt,7,"%5lu", ts.dsp.peak_frequency);
		txt[1] = val_txt;
		txt_is_value = true;
		break;
    default: // DSP 功能组合不受支持，当前显示错误
		clr = Grey2;
		txt[1] = "ERROR";
		break;
	}

	UiDriver_LeftBoxDisplay(0,txt[0],encoder_active,txt[1],clr,clr_val,txt_is_value);
}

void UiDriver_DisplayKeyerSpeed(bool encoder_active)
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
	return;
#endif

	uint16_t 	color = encoder_active?White:Grey;
	const char* txt;
	char  txt_buf[5];

	txt = "WPM";
	snprintf(txt_buf,5,"%3d",ts.cw_keyer_speed);

	UiDriver_EncoderDisplay(1,2,txt, encoder_active, txt_buf, color);
}

void UiDriver_DisplayRttySpeed(bool encoder_active)
{
	uint16_t  color = encoder_active?White:Grey;
	UiDriver_EncoderDisplay(1,0,"BD", encoder_active, rtty_speeds[rtty_ctrl_config.speed_idx].label, color);
}

void UiDriver_DisplayPskSpeed(bool encoder_active)
{
	uint16_t  color = encoder_active?White:Grey;
	UiDriver_EncoderDisplay(1,2,"PSK", encoder_active, psk_speeds[psk_ctrl_config.speed_idx].label, color);
}

void UiDriver_DisplayRttyShift(bool encoder_active)
{
	uint16_t  color = encoder_active?White:Grey;
	UiDriver_EncoderDisplay(1,1,"SFT", encoder_active, rtty_shifts[rtty_ctrl_config.shift_idx].label, color);
}

void UiDriver_DisplayLineInModeAndGain(bool encoder_active)
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
	return;
#endif

	ushort 	color = encoder_active?White:Grey;
	const char* txt;
	char  txt_buf[5];

	bool gain_external_control = false;
	// 为 true 时增益由外部控制，ENC3 编码器不执行操作。

	switch (ts.tx_audio_source)
	{
	case TX_AUDIO_MIC:
		txt = "MIC";
		break;
	case TX_AUDIO_LINEIN_L:										// 线路增益
		txt = "L>L";
		break;
	case TX_AUDIO_LINEIN_R:										// 线路增益
		txt = "L>R";
		break;
	case TX_AUDIO_DIG:										// 线路增益
		txt = "DIG";
		gain_external_control = true;
		break;
	case TX_AUDIO_DIGIQ:
		txt = "DIQ";
		gain_external_control = true;
		break;
	default:
		txt = "???";
	}

	if (gain_external_control == true)
	{
		snprintf(txt_buf,5,"EXT");
	}
	else
	{
		snprintf(txt_buf,5,"%3d",ts.tx_gain[ts.tx_audio_source]);
	}

	UiDriver_EncoderDisplay(1,2,txt, encoder_active, txt_buf, color);
}

void UiDriver_DisplayRfGain(bool encoder_active)
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
	return;
#endif

	uint32_t color = encoder_active?White:Grey;

	char	temp[5];
	const char* label = "???";
	long value;
	if(ts.dmod_mode != DEMOD_FM) // 非 FM
	{
		label = "AGC";
		value = agc_wdsp_conf.thresh;
	}
    else // FM 使用静噪
	{
		label = "SQL";
		value = ts.fm_sql_threshold;
	}
	snprintf(temp,5," %02ld",value);

	UiDriver_EncoderDisplay(0,1,label, encoder_active, temp, color);

}

uint32_t UiDriver_GetNBColor()
{
    uint32_t retval;

    if(ts.dsp.nb_setting >= NB_WARNING3_SETTING)
        retval = Red;        // 超过此值时显示红色
    else if(ts.dsp.nb_setting >= NB_WARNING2_SETTING)
        retval = Orange;     // 超过此值时显示橙色
    else if(ts.dsp.nb_setting >= NB_WARNING1_SETTING)
        retval = Yellow;     // 超过此值时显示黄色
    else
        retval = White;      // 否则显示白色

    return retval;
}

void UiDriver_DisplayNoiseBlanker(bool encoder_active)
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
	return;
#endif

	uint32_t 	color = encoder_active?White:Grey;
	char	temp[5];
	const char *label, *val_txt;
	int32_t value = 0;
//	bool is_active = false;
	//label = "NB";
	//    label = "DEC";
//#if 0
		//
        // 噪声抑制器设置显示
        //
        if(is_dsp_nb()) // 是否显示噪声抑制器
		{
			if(encoder_active)
			{
			    color = UiDriver_GetNBColor();
			}
			label = "NB";
			value = ts.dsp.nb_setting;
			snprintf(temp,5,"%3ld",(long)value);
			val_txt = temp;
		}

		else
		{
//#endif
			switch(agc_wdsp_conf.mode)
			{
			case 0:
				label = "vLO";
				break;
			case 1:
				label = "LON";
				break;
			case 2:
				label = "SLO";
				break;
			case 3:
				label = "MED";
				break;
			case 4:
				label = "FAS";
				break;
			case 5:
				label = "OFF";
				break;
			default:
				label = "???";
				break;
			}
			value = (int32_t)(agc_wdsp_conf.tau_decay[agc_wdsp_conf.mode] / 10.0);
			snprintf(temp,5,"%3ld",value);
			val_txt = temp;
		}
		UiDriver_EncoderDisplay(1,1,label, encoder_active, val_txt, color);
}

#define NOTCH_DELTA_Y (2*ENC_ROW_H)

void UiDriver_DisplayTone(bool encoder_active)
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
	return;
#endif


	// UiLcdHy28_DrawFullRect(POS_AG_IND_X, POS_AG_IND_Y + NOTCH_DELTA_Y, 16 + 12 , 112, Black);

	bool enable = (ts.enc_two_mode == ENC_TWO_MODE_BASS_GAIN);
	char temp[5];
	int bas,tre;

    if(ts.txrx_mode == TRX_MODE_TX) // 发射模式下，显示发射低音增益而不是接收低音增益！
	{
		bas = ts.dsp.tx_bass_gain;
		tre = ts.dsp.tx_treble_gain;
	}
	else
	{
		bas = ts.dsp.bass_gain;
		tre = ts.dsp.treble_gain;
	}

	snprintf(temp,5,"%3d", bas);

    // 使用 2,1 放置在现有框下方
	UiDriver_EncoderDisplay(0,1,"BAS", enable && encoder_active, temp, White);


	enable = (ts.enc_two_mode == ENC_TWO_MODE_TREBLE_GAIN);

	snprintf(temp,5,"%3d", tre);

    // 使用 2,2 放置在现有框下方
	UiDriver_EncoderDisplay(1,1,"TRB", enable && encoder_active, temp, White);

} // UiDriverDisplayBass 函数结束

void UiDriver_DisplayRit(bool encoder_active)
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
	return;
#endif

	char	temp[5];

	uint32_t color = ts.rit_value? Green : (encoder_active ? White:Grey);

	snprintf(temp,5,ts.rit_value?"%+3i":"%3i", ts.rit_value);

	UiDriver_EncoderDisplay(0,2,"RIT", encoder_active, temp, color);
}
