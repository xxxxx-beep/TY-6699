/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file ui_timers.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "ui_timers.h"

void UiDriver_LcdBlankingStartTimer();
static void UiDriver_LcdBlankingProcessTimer();
void UiDriver_LcdBlankingStealthSwitch();
void UiDriver_TimeScheduler();
bool UiDriver_TimerIsExpired(SysClockTimers sct,uint32_t now, uint32_t divider);
void UiDriver_TimerRewind(SysClockTimers sct,uint32_t now, uint32_t divider);
bool UiDriver_TimerExpireAndRewind(SysClockTimers sct,uint32_t now, uint32_t divider);
void UiDriver_BacklightDimHandler();

void UiDriver_LcdBlankingStartTimer()
{
	if(ts.lcd_backlight_blanking & LCD_BLANKING_ENABLE)     // LCD 熄屏功能是否已启用?
	{
		uint32_t ltemp = (ulong)(ts.lcd_backlight_blanking & LCD_BLANKING_TIMEMASK);      // 获取 LCD 熄屏时间设置
		ltemp *= 100;       // 乘算转换为以 1/10 秒为单位
		ts.lcd_blanking_time = ltemp + ts.sysclock;     // 计算 LCD 应关闭的未来时间点
		ts.lcd_blanking_flag = false;       // 清除标志使 LCD 点亮
	}
}

static void   UiDriver_LcdBlankingProcessTimer()
{
	// 处理 LCD 自动熄屏
	if(ts.lcd_backlight_blanking & LCD_BLANKING_ENABLE)      // LCD 自动熄屏是否已启用?
	{
		if(ts.sysclock > ts.lcd_blanking_time)      // 时间是否已到、LCD 是否应熄屏?
		{
			ts.lcd_blanking_flag = true;             // 是 - 熄灭 LCD
		}
		else                                        // 时间未到
		{
			ts.lcd_blanking_flag = false;             // 点亮 LCD
		}
	}
	else                                  // 自动熄屏未启用
	{
		ts.lcd_blanking_flag = false;               // 此情况下始终保持 LCD 点亮
	}
}

void UiDriver_LcdBlankingStealthSwitch()
{
	if(ts.lcd_backlight_blanking & LCD_BLANKING_ENABLE)
	{         // 是 - 最高位已置位,表示"静默"(背光定时关闭)模式?
		ts.lcd_backlight_blanking &= ~LCD_BLANKING_ENABLE;
	} // 是 - 清除该位,关闭"静默"模式
	else
	{
		if(ts.lcd_backlight_blanking & LCD_BLANKING_TIMEMASK)    // 位未置位且定时时间设置为非零?
		{
			ts.lcd_backlight_blanking |= LCD_BLANKING_ENABLE;       // 置位最高位以激活"静默"模式
		}
	}
}

void UiDriver_TimeScheduler()
{
	static bool	 audio_spkr_volume_update_request = true;
	static bool  audio_spkr_delayed_unmute_active = false;

	static bool old_squelch = 0;	// 用于检测静噪状态变化
	static bool old_tone_det = 0;	// 用于检测音调解码器状态变化
	static bool old_tone_det_enable = 0;	// 用于检测音调解码器启用状态变化
	static bool old_burst_active = 0;		// 用于检测亚音突发发生器状态变化
	static bool startup_done_flag = 0;
	static enum TRX_States_t last_state = TRX_STATE_RX; // 我们假定一切均
	enum TRX_States_t state;



	// 让我们判断当前是否处于稳定状态,
	// 或者这是模式切换后的首次运行
	if (ts.txrx_mode == TRX_MODE_TX)
	{
		if (last_state != TRX_STATE_TX)
		{
			state = TRX_STATE_RX_TO_TX;
		}
		else
		{
			state = TRX_STATE_TX;
		}
		last_state = TRX_STATE_TX;
	}
	else
	{
		if (last_state != TRX_STATE_RX)
		{
			state = TRX_STATE_TX_TO_RX;
		}
		else
		{
			state = TRX_STATE_RX;
		}
		last_state = TRX_STATE_RX;
	}


	/*** 接收模式 ***/
	if(ts.txrx_mode == TRX_MODE_RX)
	{
		if (state == TRX_STATE_TX_TO_RX)
		{
			audio_spkr_delayed_unmute_active = true;
		}

		if(audio_spkr_delayed_unmute_active  && ts.audio_spkr_unmute_delay_count == 0)	 	// 定时器是否已归零
		{
			audio_spkr_delayed_unmute_active = false;
			audio_spkr_volume_update_request = true;
		}



		audio_spkr_volume_update_request |= ts.rx_gain[RX_AUDIO_SPKR].value != ts.rx_gain[RX_AUDIO_SPKR].value_old;


		if( audio_spkr_volume_update_request)	 	// 正常模式下 - 正常计算音量
		{

			ts.rx_gain[RX_AUDIO_SPKR].value_old = ts.rx_gain[RX_AUDIO_SPKR].value;
			ts.rx_gain[RX_AUDIO_SPKR].active_value = 1;		// 软件增益未激活 - 设为单位增益
			if(ts.rx_gain[RX_AUDIO_SPKR].value <= CODEC_SPEAKER_MAX_VOLUME)  				// 注意:增益 > 16 时在 audio_driver.c 中通过软件调整
			{
				Codec_VolumeSpkr((ts.rx_gain[RX_AUDIO_SPKR].value));

			}
			else  	// 我们是否处于"软件放大"范围?
			{
				Codec_VolumeSpkr(CODEC_SPEAKER_MAX_VOLUME);		// 设置为固定的"最大"增益
				ts.rx_gain[RX_AUDIO_SPKR].active_value = (((float32_t)ts.rx_gain[RX_AUDIO_SPKR].value)/2.5)-5.35;	// 转换为浮点数
			}

			audio_spkr_volume_update_request = false;
		}

		// 如果静噪/亚音检测状态发生变化,则更新屏幕上的静噪/亚音检测指示("FM"模式文本)
		if((old_squelch != ads.fm_conf.squelched)
				|| (old_tone_det != ads.fm_conf.subaudible_tone_detected)
				|| (old_tone_det_enable != (bool)ts.fm_subaudible_tone_det_select))       // 静噪或亚音检测状态是否刚刚发生变化?
		{

			old_squelch = ads.fm_conf.squelched;
			old_tone_det = ads.fm_conf.subaudible_tone_detected;
			old_tone_det_enable = (bool)ts.fm_subaudible_tone_det_select;
		}
	}

	/*** 仅发射模式 ***/
	if(ts.txrx_mode == TRX_MODE_TX)
	{

		if(state == TRX_STATE_RX_TO_TX)
		{
			// 我们刚切换到发射
			if((ts.dmod_mode != DEMOD_CW))        // 我们是否刚以语音模式进入发射模式?
			{
				ads.alc_val = 1;    // 重新初始化 AGC 值
				ads.peak_audio = 0; // 清除音频表的峰值读数
			}
		}


		// 亚音突发的定时是否已到期?
		if(ts.sysclock > ts.fm_tone_burst_timing)
		{
			ads.fm_conf.tone_burst_active = 0;               // 是,关闭亚音
		}

		if(ads.fm_conf.tone_burst_active != old_burst_active)       // 静噪或亚音检测状态是否刚刚发生变化?
		{
			old_burst_active = ads.fm_conf.tone_burst_active;
		}
	}

	/*** 仅发射+接收状态切换 ***/
	// 如果我们切换了模式,部分视觉元素需要更新
	if(state == TRX_STATE_RX_TO_TX || state == TRX_STATE_TX_TO_RX)
	{
		// 现在根据变化的状态更新显示
		UiDriver_TxRxUiSwitch(state);
	}

	/*** 始终执行 ***/
	UiDriver_LcdBlankingProcessTimer();


	// 这将 DSP 的启动延迟几秒,以最大程度降低 LMS 功能被"卡住"
	// 并停止工作的可能性。

	/*** 启动延时后仅执行一次 ***/
	if( startup_done_flag == false && (ts.sysclock > DSP_STARTUP_DELAY))       // 启动后是否已经过了足够长的时间?
	{
		startup_done_flag = true;                  // 置位标志以确保此操作仅执行一次


		audio_spkr_volume_update_request = 1;      // 置位取消静音标志以强制取消音频静音 - 以防启动时处于静音状态!
		Codec_MuteDAC(false);                      // 确保取消音频静音
	}
}

uint32_t last_sysclock_seen[SCTimer_NUM];

bool UiDriver_TimerIsExpired(SysClockTimers sct,uint32_t now, uint32_t divider)
{
	return (last_sysclock_seen[sct] != now/divider);
}

void UiDriver_TimerRewind(SysClockTimers sct,uint32_t now, uint32_t divider)
{
	last_sysclock_seen[sct] = now/divider;
}

bool UiDriver_TimerExpireAndRewind(SysClockTimers sct,uint32_t now, uint32_t divider)
{
	bool retval = UiDriver_TimerIsExpired(sct, now, divider);
	if (retval) {
		UiDriver_TimerRewind(sct, now, divider);
	}
	return retval;
}

#define LCD_DIMMING_PWM_COUNTS 16

void UiDriver_BacklightDimHandler()
{
	static uchar lcd_dim = 0;
	static const uint16_t dimming_pattern_map[1 + LCD_DIMMING_LEVEL_MAX - LCD_DIMMING_LEVEL_MIN] =
	{
	        0xffff, // 16/16
	        0x3f3f, // 12/16
	        0x0f0f, // 8/16
	        0x0303, // 4/16
	        0x0101, // 2/16
	        0x0001, // 1/1
	};
    // 大多数模式产生 1500/8 = 187.5 Hz 的噪声，最低为 1500/16 = 93.75 Hz。

	static uint16_t dim_pattern = 0xffff; // 给出最大亮度

	if(!ts.lcd_blanking_flag)       // LCD 是否 *未* 熄屏？
	{
	    if (lcd_dim == 0 )
	    {
	        dim_pattern = dimming_pattern_map[ts.lcd_backlight_brightness - LCD_DIMMING_LEVEL_MIN];
	    }

	    // UiLcdHy28_BacklightEnable(lcd_dim >= dimming_map[ts.lcd_backlight_brightness - LCD_DIMMING_LEVEL_MIN]);   // 关闭或打开 LCD 背光
	    UiLcdHy28_BacklightEnable((dim_pattern & 0x001) == 1);   // 关闭或打开 LCD 背光

	    dim_pattern >>=1;
	    lcd_dim++;
	    lcd_dim %= LCD_DIMMING_PWM_COUNTS;   // 将亮度 PWM 计数限制在 0-3
	}
	else if(!ts.menu_mode)
	{ // 将熄屏 LCD——若不在菜单模式
		UiLcdHy28_BacklightEnable(false);
	}
}
