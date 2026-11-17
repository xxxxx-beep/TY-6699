/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file actions_dsp.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "actions_dsp.h"
#include "control_mode.h"
#include "cb_state.h"
#include "input_encoders.h"
#include "ui_util.h"

void UiAction_ChangeToNextDspMode();
void UiAction_ChangeFilterBW();
void UiAction_ToggleDspEnable();
void UiAction_ChangeRxFilterOrFmToneBurst();
void UiAction_ToggleNoiseblanker();

void UiAction_ChangeToNextDspMode()
{
	if(ts.dmod_mode != DEMOD_FM)	  // 仅非 FM 模式允许选择或更改 DSP
	{
		//
		// 我认为应改为使用计数器
		// 我们想在这里切换什么：
		// NR 开/关		ts.dsp.active |= DSP_NR_ENABLE;	 // 	ts.dsp.active &= ~DSP_NR_ENABLE;
		// NOTCH 开/关		ts.dsp.active |= DSP_NOTCH_ENABLE; // 	ts.dsp.active &= ~DSP_NOTCH_ENABLE;
		// 手动陷波		ts.dsp.active |= DSP_MNOTCH_ENABLE
		// 低音				ts.bass // 始终为"开"，增益范围 -20 到 +20 dB，"关" = 0dB
		// 高音			ts.treble // 始终为"开"，增益范围 -20 到 +20 dB，"关" = 0dB

		UiDriver_UpdateDSPmode(ts.dsp.mode + 1);
	}
}

void UiAction_ChangeFilterBW()
{
	if (g_app_mode == APP_MODE_CB)
	{
		return;		// CB:带宽由模式固定,不让用户调
	}
	if(!ts.tune)
	{
		// mcHF/RS-918:短按 BW 键 = 带宽向上调整一档。
		// 步进粒度与 E4 编码器 FILTER 项完全一致(共用 UiDriver_E4StepFilterPath),
		// 即"按一次键 == 编码器转一格"。
		// 菜单模式下不响应:滤波器选择交给菜单的 "Filter Selection" 页面。
		if (ts.menu_mode)
		{
			return;
		}
		UiDriver_E4StepFilterPath(1);
		// 切换滤波器
		// 因滤波器变化而重新初始化，包括显示更新
	}
}

void UiAction_ToggleDspEnable()
{
	if(ts.dmod_mode != DEMOD_FM)			// FM 模式下不允许更改模式
	{
		if(is_dsp_nr()|| is_dsp_notch() || is_dsp_mnotch() || is_dsp_mpeak())					// 是否有 DSP 功能处于活动状态？
		{
			ts.dsp.active_toggle = ts.dsp.active;	// 保存设置以备日后切换

			ts.dsp.active &= ~(DSP_NR_ENABLE | DSP_NOTCH_ENABLE |DSP_MNOTCH_ENABLE | DSP_MPEAK_ENABLE);				// 关闭 NR 与陷波

			ts.enc_two_mode = ENC_TWO_MODE_RF_GAIN;
		}
		else		// 陷波与 NR 均未活动
		{
			if(ts.dsp.active_toggle != 0xff)		// 此保存变量是否曾被使用？
			{
				ts.dsp.active = ts.dsp.active_toggle;	// 是——加载该值
			}
		}
		AudioDriver_SetProcessingChain(ts.dmod_mode, false);	// 更新 DSP 设置
	}
}

void UiAction_ChangeRxFilterOrFmToneBurst()
{
	if (g_app_mode == APP_MODE_CB)
	{
		return;		// CB:没有带宽调节,也没有 FM 亚音突发
	}
	// mcHF/RS-918 没有 E1~E3:原方案"长按置 filter_path_change,再由
	// UiDriver_CheckEncoderThree() 调带宽"在此板上完全不可用
	// (UiDriver_CheckSingleEncoder() 取代了 ENC1/2/3 的轮询)。
	//
	// 现改为:长按把 E4 编码器切成"只调带宽"模式,再次长按退出并回到
	// 进入前的 E4 状态与选中项 —— ui_e4_state / ui_e4_cursor
	// 在 BW 模式期间不会被任何代码修改,因此"其他选项
	// 不动、退出后回到原本选项"是结构性保证,无需保存-恢复。
	const bool was_bw_mode = ui_e4_bw_mode;
	if (ui_e4_bw_mode)
	{
		// 再次长按 = 退出。此处刻意不判 ts.tune,避免在 BW 模式中
		// 打开 TUNE 后长按失效而卡在 BW 模式。
		ui_e4_bw_mode = false;
	}
	else if((!ts.tune) && (ts.txrx_mode == TRX_MODE_RX) && (!ts.menu_mode))
	{
		ui_e4_bw_mode = true;
	}
	else if((ts.txrx_mode == TRX_MODE_TX) && (ts.dmod_mode == DEMOD_FM))
	{
		if(ts.fm_tone_burst_mode != FM_TONE_BURST_OFF)	 	// 音频脉冲模式是否已启用？
		{
			ads.fm_conf.tone_burst_active = 1;					// 激活音频脉冲
			ts.fm_tone_burst_timing = ts.sysclock + FM_TONE_BURST_DURATION;	// 设置音频脉冲的持续时间/时序
		}
	}
	if (ui_e4_bw_mode != was_bw_mode)
	{
		// 面板内容与 BW 模式无关(选项不移动),因此只刷新状态栏("BW ADJ")
		// 与 FILTER 框(橙底高亮),不整块重绘 E4 面板以免闪烁。
	}
}

void UiAction_ToggleNoiseblanker()
{
	ts.dsp.active ^= DSP_NB_ENABLE;	// 切换是否显示 DSP 或 NB
}
