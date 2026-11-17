/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file control_mode.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "control_mode.h"
#include "control_band.h"
#include "cb_state.h"

void UiDriver_ToggleDigitalMode();
void UiDriver_FrequencyUpdateLOandDisplay(bool full_update);
void UiDriver_SetSplitMode(bool mode_active);
void UiDriver_SetSpectrumMode(SpectrumMode_t mode);
SpectrumMode_t UiDriver_GetSpectrumMode();
void UiDriver_SetDemodMode(uint8_t new_mode);
void UiDriver_ChangeToNextDemodMode(bool select_alternative_mode);
uint32_t UiDriver_GetActiveDSPFunctions();
static bool UiDriver_IsDspModePermitted(dsp_mode_t dsp_mode);
void UiDriver_UpdateDSPmode(uint8_t new_dsp_mode);

void UiDriver_ToggleDigitalMode()
{
	if (ts.digital_mode != DigitalMode_None)
	{
		// 已设置有效的数字模式,但可能尚未激活
		if (ts.dmod_mode != DEMOD_DIGI)
		{
			if (RadioManagement_IsApplicableDemodMode(DEMOD_DIGI))
			{
				// 如果从 SSB 切换过来,这将切换到相应的边带,
				// 否则将选择自动确定的默认边带(自动 LSB/USB 开启)或先前使用的边带。
				if (is_ssb(ts.dmod_mode))
				{
					ts.digi_lsb = RadioManagement_LSBActive(ts.dmod_mode);
				}
				RadioManagement_SetDemodMode(DEMOD_DIGI);
			}
		}
	}
	else
	{
		if (ts.dmod_mode == DEMOD_DIGI)
		{
			// 当前处于数字模式,但实际的数字模式为
			// None,即现在要切回模拟模式
			RadioManagement_SetDemodMode(ts.digi_lsb?DEMOD_LSB:DEMOD_USB);
		}
	}
}

void UiDriver_FrequencyUpdateLOandDisplay(bool full_update)
{
	if(is_splitmode())
	{
		// 异频(SPLIT)模式
		UiDriver_UpdateFrequency(false,UFM_SMALL_TX);
		UiDriver_UpdateFrequency(false,UFM_SMALL_RX);
	}
	else
	{
		UiDriver_UpdateFrequency(false,UFM_AUTOMATIC);
	}
	// Frequency redraws can erase the marker, especially when SPLIT changes
	// between the large and small layouts. Restore the single E4 marker last.
}

void Control_SetSplit(bool mode_active)
{
	if(mode_active)      // 是否要启用异频(SPLIT)模式?
	{
		ts.vfo_mem_mode |= VFO_MEM_MODE_SPLIT;      // 是 - 置位最高位以激活 SPLIT
	}
	else // 不处于异频(SPLIT)模式?
	{
		ts.vfo_mem_mode &= ~VFO_MEM_MODE_SPLIT; // 是 - 清除最高位以关闭 SPLIT
	}
	//
	UiDriver_FrequencyUpdateLOandDisplay(true);
}

void UiDriver_SetSplitMode(bool mode_active)
{
	Control_SetSplit(mode_active);
}

void UiDriver_SetSpectrumMode(SpectrumMode_t mode)
{
    ts.flags1 = (ts.flags1 & ~(FLAGS1_SCOPE_ENABLED | FLAGS1_WFALL_ENABLED)) |(mode << 7);
}

SpectrumMode_t UiDriver_GetSpectrumMode()
{
    return (ts.flags1 & (FLAGS1_SCOPE_ENABLED | FLAGS1_WFALL_ENABLED))  >> 7;
}

void UiDriver_SetDemodMode(uint8_t new_mode)
{
	RadioManagement_SetDemodMode(new_mode);
#if 0
	static encoder_mode_store_t demod_modes[] =
	{
			{ ENC_ONE_MODE_AUDIO_GAIN, ENC_TWO_MODE_RF_GAIN, ENC_THREE_MODE_RIT }, // USB, LSB,(S)AM,FM,FreeDV
			{ ENC_ONE_MODE_ST_GAIN, -1, ENC_THREE_MODE_CW_SPEED }, // CW
			{ ENC_ONE_MODE_RTTY_SPEED, ENC_TWO_MODE_RTTY_SHIFT, -1 }, // RTTY
	};
#endif

	DigiModes_TxBufferReset();
	switch(ts.dmod_mode)
	{
	case DEMOD_DIGI:
	{
		switch(ts.digital_mode)
		{
		case DigitalMode_RTTY:
		    DigiModes_Set_BufferConsumer( RTTY );
			if (ts.enc_one_mode != ENC_ONE_MODE_AUDIO_GAIN)
			{
				ts.enc_one_mode = ENC_ONE_MODE_RTTY_SPEED;
			}

			if (ts.enc_two_mode != ENC_TWO_MODE_RF_GAIN)
			{
				ts.enc_two_mode = ENC_TWO_MODE_RTTY_SHIFT;
			}
			break;

		case DigitalMode_BPSK:
		    DigiModes_Set_BufferConsumer( BPSK );
			if (ts.enc_thr_mode != ENC_THREE_MODE_RIT)
			{
				ts.enc_thr_mode = ENC_THREE_MODE_PSK_SPEED;
			}
			break;
		}
	}
	break;

	case DEMOD_CW:
	{
	    DigiModes_Set_BufferConsumer( CW );
		if (ts.enc_one_mode != ENC_ONE_MODE_AUDIO_GAIN)
		{
			ts.enc_one_mode = ENC_ONE_MODE_ST_GAIN;
		}
		if (ts.enc_thr_mode != ENC_THREE_MODE_RIT)
		{
			ts.enc_thr_mode = ENC_THREE_MODE_CW_SPEED;
		}
	}
	break;
	default:
		if (ts.enc_thr_mode != ENC_THREE_MODE_RIT)
		{
			ts.enc_thr_mode = ENC_THREE_MODE_INPUT_CTRL;
		}
		break;
	}
}

void UiDriver_ChangeToNextDemodMode(bool select_alternative_mode)
{
	if (g_app_mode == APP_MODE_CB)
	{
		// CB 模式:只在该制式/信道允许的 FM、AM、SSB 里循环,和 SDR 的模式表无关
		const uint8_t reg = cb.reg_b ? CB_REG_B : CB_REG_A;
		const cb_region_t region = (cb_region_t)cb.region;
		const uint8_t ch = cb.channel[reg];
		const uint8_t cur = cb.dmod_mode[reg];
		const uint8_t next = select_alternative_mode
				? CbBand_AlternateDemod(region, ch, cur)
				: CbBand_NextDemod(region, ch, cur);
		if (next != cur || ts.dmod_mode != next)
		{
			cb.dmod_mode[reg] = next;
			UiDriver_SetDemodMode(next);
			// 功率上限随模式变(AM/FM 4 W,SSB 12 W 封顶 PA 能力),换模式后重新下发
			UiDriver_HandlePowerLevelChange(ts.band_effective, ts.power_level);
		}
		return;
	}

	uint8_t new_mode = ts.dmod_mode;	// 复制到局部变量,避免影响中断
	if (select_alternative_mode)
	{
		new_mode = RadioManagement_NextAlternativeDemodMode(new_mode);
	}
	else
	{
		new_mode = RadioManagement_NextNormalDemodMode(new_mode);
	}

	// TODO: 由于可能切换了边带或数字模式,我们始终调用此函数;
	// 如果能记住是否切换了,就可以决定是否调用。
	UiDriver_SetDemodMode(new_mode);
}

uint32_t UiDriver_GetActiveDSPFunctions()
{
	return ts.dsp.active & (DSP_NOTCH_ENABLE|DSP_NR_ENABLE|DSP_MNOTCH_ENABLE|DSP_MPEAK_ENABLE);
}

static bool UiDriver_IsDspModePermitted(dsp_mode_t dsp_mode)
{
    bool neg_retval = dsp_mode >= DSP_SWITCH_MAX;

    // CW 模式下禁止 NR 与陷波或仅陷波
    neg_retval |= ts.dmod_mode == DEMOD_CW && ( dsp_mode == DSP_SWITCH_NR_AND_NOTCH || dsp_mode == DSP_SWITCH_NOTCH);

    // AM 模式且抽取率为 2 时禁止 NR 与陷波（CPU 负载过高）
    neg_retval |= (dsp_mode == DSP_SWITCH_NR_AND_NOTCH) && (ts.dmod_mode == DEMOD_AM) && (ads.decimated_freq >= 24000);

    // 禁止使用 DSP 模式选择中未启用的模式（即用户配置为不使用但该模式可用）
    neg_retval |= (ts.dsp.mode_mask&(1<<dsp_mode)) == 0;

    // 未被禁止，因此返回 true；
    return neg_retval == false;
}

void UiDriver_UpdateDSPmode(uint8_t new_dsp_mode)
{

    // 循环检测第一个可用的 DSP 功能；如果其他功能被禁用或不允许，则切换到该功能
	for(int i=0; i < DSP_SWITCH_MAX; i++)
	{

		if (new_dsp_mode >= DSP_SWITCH_MAX)
		{
            new_dsp_mode = DSP_SWITCH_OFF; // 循环回到起点
		}

		if (UiDriver_IsDspModePermitted(new_dsp_mode))
		{
		    ts.dsp.mode = new_dsp_mode;
		    break;
		}
		else
		{
		    // 尝试下一个模式
		    new_dsp_mode++;
		}
	}


	switch (ts.dsp.mode)
	{

	case DSP_SWITCH_OFF: // 全部关闭
		ts.dsp.active =  (ts.dsp.active & ~(DSP_NR_ENABLE|DSP_NOTCH_ENABLE|DSP_MNOTCH_ENABLE|DSP_MPEAK_ENABLE));
		ts.enc_two_mode = ENC_TWO_MODE_RF_GAIN;
		break;
	case DSP_SWITCH_NR:
		ts.dsp.active =  DSP_NR_ENABLE | (ts.dsp.active & ~(DSP_NOTCH_ENABLE|DSP_MNOTCH_ENABLE|DSP_MPEAK_ENABLE));
		ts.enc_two_mode = ENC_TWO_MODE_NR;
		break;
	case DSP_SWITCH_NOTCH:
		ts.dsp.active =  DSP_NOTCH_ENABLE | (ts.dsp.active & ~(DSP_NR_ENABLE|DSP_MNOTCH_ENABLE|DSP_MPEAK_ENABLE));
		ts.enc_two_mode = ENC_TWO_MODE_RF_GAIN;
		break;
	case DSP_SWITCH_NR_AND_NOTCH:
		ts.dsp.active =  DSP_NOTCH_ENABLE | DSP_NR_ENABLE | (ts.dsp.active & ~(DSP_MNOTCH_ENABLE|DSP_MPEAK_ENABLE));
		ts.enc_two_mode = ENC_TWO_MODE_NR;
		break;
	case DSP_SWITCH_NOTCH_MANUAL:
		ts.dsp.active =  DSP_MNOTCH_ENABLE | (ts.dsp.active & ~(DSP_NR_ENABLE|DSP_NOTCH_ENABLE|DSP_MPEAK_ENABLE));
		ts.enc_two_mode = ENC_TWO_MODE_NOTCH_F;
		break;
	case DSP_SWITCH_PEAK_FILTER:
		ts.dsp.active =  DSP_MPEAK_ENABLE | (ts.dsp.active & ~(DSP_NR_ENABLE|DSP_NOTCH_ENABLE|DSP_MNOTCH_ENABLE));
		ts.enc_two_mode = ENC_TWO_MODE_PEAK_F;
		break;
	default:
		break;
	}

	ts.dsp.active_toggle = ts.dsp.active;  // 将更新保存到 "toggle" 变量中
	// 重置 DSP NR 系数
	AudioDriver_SetProcessingChain(ts.dmod_mode, true);        // 更新 DSP/滤波器设置
	// DSP 控制映射到第 2 列
}
