/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file actions_radio.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "actions_radio.h"
#include "actions_menu.h"
#include "control_band.h"
#include "control_mode.h"
#include "cb_state.h"
#include "cb_control.h"
#include "input_keys.h"
#include "ui_startup.h"
#include "ui_timers.h"
#include "ui_util.h"

void UiAction_CopyVfoAB();
void UiAction_ToggleVfoAB();
void UiAction_ChangeFrequencyToNextKhz();
void UiAction_ToggleAppMode();
void UiAction_ChangeDemodMode();
void UiAction_ChangeDemodModeToAlternativeMode();
void UiAction_ChangePowerLevel();
void UiAction_ChangeAudioSource();
void UiAction_ChangeBandDownOrUp();
void UiAction_ChangeBandUpOrDown();
void UiAction_ChangeDigitalMode();
void UiAction_ChangeDynamicTuning();
void UiAction_ChangeTuningStepDownOrUp();
void UiAction_ChangeTuningStepUpOrDown();
void UiAction_ToggleTxDisable();
void UiAction_ToggleVfoMem();
void UiAction_ToggleTuneMode();
void UiAction_ToggleTxRx();
void UiAction_ToggleSplitModeOrToggleMemMode();
void UiAction_BandMinusHold();
void UiAction_BandPlusHold();
void UiAction_PowerHold();
void UiAction_StepMinusHold();
void UiAction_StepPlusHold();

void UiAction_CopyVfoAB()
{
	if (g_app_mode == APP_MODE_CB)
	{
		CbControl_CopyRegister();	// CB:把当前信道复制到另一个寄存器
		return;
	}
	// 根据情况将 VFO A = VFO B 或 VFO B = VFO A
	VfoReg* vfo_store = &vfo[is_vfo_b()? VFO_A : VFO_B].band[ts.band->band_mode];

	vfo_store->dial_value = df.tune_new;
	vfo_store->decod_mode = ts.dmod_mode;                   // 将当前激活 VFO 的设置复制到另一个 VFO
	vfo_store->digital_mode = ts.digital_mode;

	UiDriver_FrequencyUpdateLOandDisplay(true);

	if (ts.menu_mode == false)
	{
		// 清除频谱示波下方的显示内容
		HAL_Delay(3000);
		// 初始化频谱示波
	}
}

void UiAction_ToggleVfoAB()
{
	if (g_app_mode == APP_MODE_CB)
	{
		CbControl_ToggleRegister();	// CB:切信道寄存器 A/B
		return;
	}
	Control_ToggleVfoAB();
}

void Control_ToggleVfoAB(void)
{

	uint32_t old_dmod_mode = ts.dmod_mode;

	/**
	 * @warning - 下面的两个函数在最后都调用了同一个函数
	 * -> RadioManagement_SetDemodMode(),
	 * 因此应进行一些重构,以更集中的方式更好地处理模式切换...
	 */
	RadioManagement_ToggleVfoAB();
	UiDriver_SetDemodMode( ts.dmod_mode );


	// 执行频率/显示更新
	if(is_splitmode())      // 是否处于异频(SPLIT)模式?
	{
	}

	// 如有需要则更改解码模式
	if(ts.dmod_mode != old_dmod_mode)
	{
	}
	else
	{
		UiDriver_FrequencyUpdateLOandDisplay(true);
	}
}

void UiAction_ChangeFrequencyToNextKhz()
{
	df.tune_new = floor((float32_t)(df.tune_new) / 1000) * 1000;   // 将末三位设置为"0"
	UiDriver_FrequencyUpdateLOandDisplay(true);
}

void UiAction_ChangeDemodMode()
{
	if((!ts.tune) && (ts.txrx_mode == TRX_MODE_RX))	 	// 调谐模式或发射模式下不允许切换模式
	{
		UiDriver_ChangeToNextDemodMode(0);
	}
}

void UiAction_ChangeDemodModeToAlternativeMode()
{
	if((!ts.tune) && (ts.txrx_mode == TRX_MODE_RX))	 	// 调谐模式或发射模式下不允许切换模式
	{
		UiDriver_ChangeToNextDemodMode(1);
	}
}

void UiAction_ChangePowerLevel()
{
	if (g_app_mode == APP_MODE_CB)
	{
		// CB:H/L 二选一,H 档封顶在法规与 PA 能力的较小值(见 CbPower_TargetMw)
		cb.power_high = cb.power_high ? 0 : 1;
		UiDriver_HandlePowerLevelChange(ts.band_effective, ts.power_level);
		return;
	}
    uint8_t pl = ts.power_level;
    incr_wrap_uint8(&pl,0,mchf_power_levelsInfo.count-1);
	UiDriver_HandlePowerLevelChange(ts.band_effective, pl);

}

void UiAction_ChangeAudioSource()
{
	if(ts.dmod_mode != DEMOD_CW)
	{
		incr_wrap_uint8(&ts.tx_audio_source,0,TX_AUDIO_MAX_ITEMS);

	}
}

static uint16_t cb_band_repeat_button;

/** CB:BND 键对应的信道方向(±1)。尊重"交换 BND 键"设置,与 SDR 里的波段方向一致。 */
static int8_t CbBandKeyDir(uint16_t button)
{
	const bool swap = (ts.flags1 & FLAGS1_SWAP_BAND_BTN) != 0;
	const bool up = (button == BUTTON_BNDP) ? !swap : swap;
	return up ? 1 : -1;
}

void UiAction_ChangeBandDownOrUp()
{
	if (g_app_mode == APP_MODE_CB)
	{
		CbControl_StepChannel(CbBandKeyDir(BUTTON_BNDM));	// 短按 = 信道 ±1
		return;
	}
	UiDriver_HandleBandButtons(BUTTON_BNDM);
}

void UiAction_ChangeBandUpOrDown()
{
	if (g_app_mode == APP_MODE_CB)
	{
		CbControl_StepChannel(CbBandKeyDir(BUTTON_BNDP));
		return;
	}
	UiDriver_HandleBandButtons(BUTTON_BNDP);
}

void UiAction_ChangeDigitalMode()
{
	incr_wrap_uint8(&ts.digital_mode,0,DigitalMode_Num_Modes-1);
    // 将可访问的模式限制为当前真正可用的模式
    // 当前为 FreeDV1、RTTY、BPSK
	UiDriver_ToggleDigitalMode();
}

void UiAction_ChangeDynamicTuning()
{
	if (!(ts.flags1 & FLAGS1_DYN_TUNE_ENABLE))			// 是否已关闭？？
	{
		ts.flags1 |= FLAGS1_DYN_TUNE_ENABLE;	// 则将其打开
	}
	else
	{
		ts.flags1 &= ~FLAGS1_DYN_TUNE_ENABLE;	// 则将其关闭
	}

}

void UiAction_ChangeTuningStepDownOrUp()
{
	UiDriver_ChangeTuningStep(ts.freq_step_config & FREQ_STEP_SWAP_BTN? true: false);
}

void UiAction_ChangeTuningStepUpOrDown()
{
	UiDriver_ChangeTuningStep(ts.freq_step_config & FREQ_STEP_SWAP_BTN? false: true);
}

void UiAction_ToggleTxDisable()
{
	if (g_app_mode == APP_MODE_CB)
	{
		return;		// CB:F5 是 PTT,按住超过长按时间不能顺带切 TX 禁用
	}
	if(ts.txrx_mode == TRX_MODE_RX)			// 调谐模式或发射模式下不允许切换模式
	{
		if( RadioManagement_IsTxDisabledBy(TX_DISABLE_USER) == false)
		{
			ts.tx_disable |= TX_DISABLE_USER;
		}
		else
		{
			ts.tx_disable &= ~TX_DISABLE_USER;
		}
	}
}

void UiAction_ToggleVfoMem()
{
	RadioManagement_ToggleVfoMem();
}

void UiAction_ToggleTuneMode()
{
	if (g_app_mode == APP_MODE_CB)
	{
		return;		// CB:没有 TUNE(不能在信道上发连续载波)
	}
	ts.tune = RadioManagement_Tune(!ts.tune);
	// 调谐可能临时改变功率等级
}

void UiAction_ToggleTxRx()
{
	if (g_app_mode == APP_MODE_CB)
	{
		return;		// CB:发射只走 F5 按住 PTT(UiDriver_CbPttTick)
	}
	if(ts.txrx_mode == TRX_MODE_RX)
	{
	    RadioManagement_Request_TxOn();
	}
	else
	{
	    RadioManagement_Request_TxOff();
	}
}

void UiAction_ToggleSplitModeOrToggleMemMode()
{
	if (g_app_mode == APP_MODE_CB)
	{
		CbControl_ToggleFavorite();	// CB:收藏/取消收藏当前信道
		return;
	}
	if(!ts.vfo_mem_flag)	 		// 若处于 VFO（非存储）模式则更新屏幕
	{
		UiDriver_SetSplitMode(!is_splitmode());
	}
	else	 		// 处于存储模式
	{
		// 总是清除显示
		ts.mem_disp = !ts.mem_disp;
		if (ts.mem_disp == 0 )
		{
			// 初始化频谱示波器
		}
	}
}

/** CB:长按 BND = 快速连跳信道。POWER 组合键(熄屏/关机)优先,不被占用。 */
static bool CbBandHold(uint16_t button)
{
	if (g_app_mode != APP_MODE_CB || UiDriver_IsButtonPressed(BUTTON_PWR_PRESSED))
	{
		return false;
	}
	cb_band_repeat_button = button;
	CbControl_RepeatStart(CbBandKeyDir(button));
	return true;
}

/** 每 10 ms 调用:按键还按着就继续连跳,松开(或离开 CB)就停。 */
void UiAction_CbBandRepeatTick()
{
	if (!CbControl_RepeatActive())
	{
		return;
	}
	const uint16_t key = (cb_band_repeat_button == BUTTON_BNDM) ? BUTTON_BNDM_PRESSED : BUTTON_BNDP_PRESSED;
	if (g_app_mode != APP_MODE_CB || !UiDriver_IsButtonPressed(key))
	{
		CbControl_RepeatStop();
		return;
	}
	CbControl_RepeatTick();
}

void UiAction_BandMinusHold()
{
	if (CbBandHold(BUTTON_BNDM))
	{
		return;
	}
	if(UiDriver_IsButtonPressed(BUTTON_PWR_PRESSED))	 	// 且同时按住 POWER 按键？
	{
		UiDriver_LcdBlankingStealthSwitch();
	}
	else if(UiDriver_IsButtonPressed(BUTTON_BNDP_PRESSED))	 	// 且同时按下 BAND-UP？
	{
		if(!ts.menu_mode)	 			// 菜单模式下不要执行此操作！
		{
			UiAction_ToggleWaterfallScopeDisplay();
		}
	}
	else                                                    //skip freq -48kHz/magnify - for quick scan of band
    {
        if(ts.txrx_mode == TRX_MODE_RX)
        {
            df.tune_new -= 48000 / (1 << sd.magnify);
        }
    }
}

void UiAction_BandPlusHold()
{
	if (CbBandHold(BUTTON_BNDP))
	{
		return;
	}
	if(UiDriver_IsButtonPressed(BUTTON_BNDM_PRESSED))	 	// 且同时按下 BAND-DOWN？
	{
		if(!ts.menu_mode)	 		// 菜单模式下不要执行此操作！
		{
			UiAction_ToggleWaterfallScopeDisplay();
		}
	}
	else if(UiDriver_IsButtonPressed(BUTTON_PWR_PRESSED))	 	// 且同时按住 POWER 按键？
	{
		UiDriver_PowerDownCleanup(false); // 不保存配置
	}
	else                                                    //skip freq +48kHz/magnify - for quick scan of band
    {
        if(ts.txrx_mode == TRX_MODE_RX)
        {
            df.tune_new += 48000 / (1 << sd.magnify);
        }
    }
}

void UiAction_PowerHold()
{
	if(UiDriver_IsButtonPressed(BUTTON_BNDM_PRESSED))	 	// 是否同时按下了 BAND- 按键？
	{
		UiDriver_LcdBlankingStealthSwitch();
	}
	else
	{
		// 仅按下了 POWER 按键
		if(ts.txrx_mode == TRX_MODE_RX)  		// only allow power-off in RX mode
		{
			UiDriver_PowerDownCleanup(true);
		}
	}
}

void UiAction_StepMinusHold()
{
	if(UiDriver_IsButtonPressed(BUTTON_STEPP_PRESSED))	 	// 是否同时按下了 STEP+ 按键？
	{
		ts.frequency_lock = !ts.frequency_lock;
		// 更新频率显示
		UiDriver_FrequencyUpdateLOandDisplay(true);
	}
	else
	{
		if(!(ts.freq_step_config & FREQ_STEP_SWAP_BTN))	  // 未启用按键交换
		{
			UiDriver_PressHoldStep(0);	// decrease step size
		}
		else  		// 已启用按键交换
		{
			UiDriver_PressHoldStep(1);	// 增大步长
		}
	}
}

void UiAction_StepPlusHold()
{
	if(UiDriver_IsButtonPressed(BUTTON_STEPM_PRESSED))	 	// 是否同时按下了 STEP- 按键？
	{
		ts.frequency_lock = !ts.frequency_lock;
		// 更新频率显示
		UiDriver_FrequencyUpdateLOandDisplay(true);
	}
	else
	{
		if(!(ts.freq_step_config & FREQ_STEP_SWAP_BTN))  	// 未启用按键交换
		{
			UiDriver_PressHoldStep(1);	// 增大步长
		}
		else  		// 已启用按键交换
		{
			UiDriver_PressHoldStep(0);	// decrease step size
		}
	}
}

/** PC13 短按:SDR ↔ CB。菜单打开、发射、TUNE 时不响应(CbControl_ToggleAppMode 内部判断)。 */
void UiAction_ToggleAppMode()
{
	CbControl_ToggleAppMode();
}
