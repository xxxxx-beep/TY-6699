/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file ui_driver.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "ui_driver.h"
#include "control_band.h"
#include "control_mode.h"
#include "actions_radio.h"
#include "input_encoders.h"
#include "input_keys.h"
#include "ui_startup.h"
#include "measure.h"
#include "ui_timers.h"
#include "ui_util.h"

static void UiDriver_PublicsInit();
static void UiDriver_DspModeMaskInit();
void UiDriver_Init();
void UiDriver_TxRxUiSwitch(enum TRX_States_t state);
void UiDriver_Callback_AudioISR();
void UiDriver_TaskHandler_MainTasks();

uchar drv_state = 0;

static void UiDriver_PublicsInit()
{
	// 按键状态结构的初始化状态
	ks.button_id			= BUTTON_NONE;
	ks.button_pressed		= 0;
	ks.button_released		= 0;
	ks.button_processed		= 0;
	ks.debounce_time		= 0;


	// 按键自动闪烁状态
	//abst.blink_flag 		= 0;
	//abst.blink_skip 		= 0;

	// SWR 表初始化
	swrm.p_curr				= 0;
	swrm.fwd_calc			= 0;
	swrm.rev_calc			= 0;
	swrm.fwd_pwr			= 0;
	swrm.rev_pwr			= 0;
	swrm.fwd_dbm			= 0;
	swrm.rev_dbm			= 0;
	swrm.vswr			 	= 0;
	swrm.sensor_null		= SENSOR_NULL_DEFAULT;
	{
		int idx;
		for (idx = 0; idx < COUPLING_MAX; idx++)
		{
			swrm.coupling_calc[idx]    = SWR_COUPLING_DEFAULT;
		}
	}
	swrm.pwr_meter_disp		= 0;	// FWD/REV 数字功率表显示默认关闭
	swrm.pwr_meter_was_disp = 0;	// 用于指示 FWD/REV 数字功率表"曾经"显示过

	// 电源表
	pwmt.p_curr				= 0;
	pwmt.pwr_aver 			= 0;
	pwmt.undervoltage_detected = false;

}

static void UiDriver_DspModeMaskInit()
{
    // 触摸屏已移除：DSP 功能掩码恒为默认值
    ts.dsp.mode_mask=DSP_SWITCH_MODEMASK_ENABLE_DEFAULT;
}

void UiDriver_Init()
{
    // 将编码器设置为默认值
    ts.enc_one_mode     = ENC_ONE_MODE_AUDIO_GAIN;
    ts.enc_two_mode     = ENC_TWO_MODE_RF_GAIN;
    ts.enc_thr_mode     = ENC_THREE_MODE_RIT;

	// 驱动对外公开状态初始化
	UiDriver_PublicsInit();
	// 初始化频率相关的对外公开状态
	UiDriver_InitFrequency();

	Keypad_Scan();

	// 从 EEPROM 加载存储的数据,或校准触摸屏
	bool run_keytest = UiDriver_LoadSavedConfigurationAtStartup();


	if (ts.special_functions_enabled != 1)
	{
	  UiDriver_StartupScreen_LogIfProblem(AudioDriver_GetTranslateFreq() == 0,
			"WARNING:  Freq. Translation is OFF!!!\nTranslation is STRONGLY recommended!!");
	}

	// 现在执行所有需要在进入测试屏模式"之前"完成的初始化
	(void)run_keytest;


	osc->setPPM((float)ts.freq_cal/10.0);

	// 注意:这里曾经有一行
	//     df.tune_new = vfo[get_active_vfo()].band[ts.band->band_mode].dial_value;
	// 用"当前波段的 VFO 槽位值"覆盖刚恢复的频率。在旧模型里槽位与
	// EEPROM_FREQ_HIGH/LOW 通常同值,所以看不出区别;但现在频率是唯一事实来源,
	// 而槽位值会被 UiConfiguration_LimitFrequency() 按波段区间"净化"
	// (落在带外就重置为预设值),保留它会让"关机前在 14.400 / 9.500,开机回到预设值"。
	// 因此频率完全由 UiConfiguration_LoadEepromValues() 决定:
	//   显式加载默认值 → 当前波段预设值;否则 → 原样恢复上次频率(只钳位可调范围)。
	df.tune_old = 0; // 借此在主循环开始运行时强制执行一次频率变更

	ts.cw_lsb = RadioManagement_CalculateCWSidebandMode();			// 根据恢复的频率确定 CW 边带模式


	UiDriver_DspModeMaskInit();

	sd.display_offset = INIT_SPEC_AGC_LEVEL;		// 初始化显示偏移/AGC 设置

	// 复位驱动间请求标志
	ts.LcdRefreshReq	= 0;
	ts.new_band 		= ts.band->band_mode;
	df.step_new 		= df.tuning_step;

	// 额外硬件初始化
	Board_PostInit();


	UiDriver_LcdBlankingStartTimer();			// 初始化 LCD 熄屏定时
	ts.lcd_blanking_time = ts.sysclock + LCD_STARTUP_BLANKING_TIME;
	ts.low_power_shutdown_time = ts.sysclock + LOW_POWER_SHUTDOWN_DELAY_TIME;
}

void UiDriver_TxRxUiSwitch(enum TRX_States_t state)
{
	static uchar enc_one_mode =     ENC_ONE_MODE_AUDIO_GAIN;  // 进入发射时保存编码器的模式
	static uchar enc_two_mode =     ENC_TWO_MODE_RF_GAIN;    // 进入发射时保存编码器的模式
	static uchar enc_three_mode =   ENC_THREE_MODE_CW_SPEED;    // 进入发射时保存编码器的模式


	{
		if(state == TRX_STATE_RX_TO_TX)
		{


			if((ts.flags1 & FLAGS1_TX_AUTOSWITCH_UI_DISABLE) == false)                // 如果启用了发射/接收自动切换
			{
				// 将与编码器一相关的显示更改为发射模式(例如侧音增益或压缩电平)
				enc_one_mode = ts.enc_one_mode;
				enc_two_mode = ts.enc_two_mode;
				enc_three_mode = ts.enc_thr_mode;

				// 我们根据当前选择的模式重新配置编码器,
				// 目前这仅与 CW 相关
				if (ts.dmod_mode == DEMOD_CW)
				{
					ts.enc_one_mode = ENC_ONE_MODE_ST_GAIN;
					ts.enc_thr_mode = ENC_THREE_MODE_CW_SPEED;
				}
				else if (ts.dmod_mode == DEMOD_DIGI && ts.digital_mode == DigitalMode_BPSK)
				{
					ts.enc_one_mode = ENC_ONE_MODE_ST_GAIN;
					ts.enc_thr_mode = ENC_THREE_MODE_PSK_SPEED;
				}
				else // 对于所有其他模式,我们激活压缩器设置和输入增益控制
				{
					ts.enc_one_mode = ENC_ONE_MODE_CMP_LEVEL;
					ts.enc_thr_mode = ENC_THREE_MODE_INPUT_CTRL;
				}
			}

			// 强制重新显示编码器框和数值

			// 如果需要向操作员提示与发射模式相关的信息
			// (例如 PA 未正确配置),我们在此时执行。
		}
		else if (state == TRX_STATE_TX_TO_RX)
		{

			if((ts.flags1 & FLAGS1_TX_AUTOSWITCH_UI_DISABLE) == false)                // 如果启用了发射/接收自动切换
			{
				ts.enc_one_mode = enc_one_mode;
				ts.enc_two_mode = enc_two_mode;
				ts.enc_thr_mode = enc_three_mode;
			}

			// 强制重新显示编码器框和数值
		}
	}

	if((ts.menu_mode))              // 当我们处于(或曾处于)菜单模式时更新菜单
	{
		UiMenu_RenderMenu(MENU_RENDER_ONLY);
	}
}

void UiDriver_Callback_AudioISR()
{
    static uint32_t tcount = 0;

    // 执行 LCD 背光 PWM 亮度功能
    UiDriver_BacklightDimHandler();

    tcount+= SAMPLES_PER_DMA_CYCLE;        // 累加本次 DMA 周期内经过的采样数
    if(tcount >= SAMPLES_PER_CENTISECOND)  // 已积累足够表示 0.01 秒的采样？
    {
        tcount -= SAMPLES_PER_CENTISECOND;  // 是——减去这些采样数
        ts.sysclock++;  // 此时钟长期来看精确地以 100 Hz 更新
    }

    // 键盘提示音的计时是否已到？
    if(ts.beep_timing > 0)
    {
        ts.beep_timing--;
    }

    if(ts.scope_scheduler)      // 若非零则更新线程定时器
    {
        ts.scope_scheduler--;
    }

    if(ts.waterfall.scheduler)      // 若非零则更新线程定时器
    {
        ts.waterfall.scheduler--;
    }

    if(ts.audio_spkr_unmute_delay_count)        // 此处以 1.5 kHz 更新——用于计算 TX->RX 的延时
    {
        ts.audio_spkr_unmute_delay_count--;
    }

    /* 键盘去抖计数与按键取样已移到 Input_IsrTick()(drivers/input/input_isr.c),
       由 AudioIsrHooks 在本回调之前调用。 */
}

void UiDriver_TaskHandler_MainTasks()
{

	uint32_t now = ts.sysclock;

	// 核心层只置"有操作"标志,由界面层重置熄屏定时器。
	if (ts.lcd_activity)
	{
		ts.lcd_activity = false;
		UiDriver_LcdBlankingStartTimer();
	}

	//        HAL_GetTick()/10;
	RadioManagement_TxRxSwitching_Disable();
	CatDriver_HandleProtocol();
	RadioManagement_TxRxSwitching_Enable();

	// 高优先级任务由 PendSV 执行(USE_PENDSV_FOR_HIGHPRIO_TASKS 恒定义),主循环不再调用

    MX_USB_HOST_Process();

	// 下方所有调用均基于 10 毫秒的 SYSCLOCK 时钟
	if (UiDriver_TimerExpireAndRewind(SCTimer_ENCODER_KEYS,now,1))
	{
		// 10ms have elapsed.
		// 现在处理那些需要以 100 Hz 频率定期处理的事件
		// 切记要尽量简短，因为这里除
		// 下方所有其他处理之外还会执行此处代码。
	    RadioManagement_TxRxSwitching_Disable();
		UiDriver_CheckSingleEncoder();
		UiDriver_KeyboardProcessOldClicks();
		UiDriver_CbPttTick();
		UiAction_CbBandRepeatTick();
		RadioManagement_UpdatePowerAndVSWR();
		RadioManagement_TxRxSwitching_Enable();
		if (ts.twinpeaks_tested == TWINPEAKS_CODEC_RESTART)
		{
		    Codec_RestartI2S();
		    ts.twinpeaks_tested = TWINPEAKS_WAIT;
		}
        UiDriver_HandleUSB_Keyboard();
	}


	/*
	 * 刷新界面模型快照。
	 *
	 * P2.1 阶段还没有消费者(旧渲染器仍然自己取数),这一步的意义是让取数
	 * 路径真正跑起来:它和屏上看到的东西走的是同一批函数,一旦有偏差,
	 * 后面对比快照和旧界面就能立刻发现,而不是等新界面写出来再排查。
	 *
	 * 放在这里是因为它每轮主循环执行一次(约 12~25Hz),而下面那段代码
	 * 的节拍不确定。开销是两次 snprintf 加一次 log10f,在 20Hz 上可以忽略。
	 */
	UiModel_Tick();

	// 预计下方代码大约每 40～80 毫秒执行一次。
	// 两次调用之间的确切时间未知，并随不同的
	// 显示选项（瀑布/示波器、DSP 设置等）而变化
	// 不要在此处放置间隔小于 100 毫秒且/或需要非常规律调用间隔的内容
	// 应放在此处。
	if(UiDriver_TimerIsExpired(SCTimer_MAIN,now,1))            // 若未到执行此任务的时间则退出
	{
		switch(drv_state)
		{
		case STATE_S_METER:
		    // 我们更新所有表头（发射或接收）每秒不超过 25 次
			if (UiDriver_TimerExpireAndRewind(SCTimer_SMETER,now,4))
			{
	            Measure_TxMeters();
	            Measure_IqAndSmeter();
				Measure_SMeterLevel();

			}
			break;
		case STATE_HANDLE_POWERSUPPLY:
			Board_HandlePowerDown();

			if (UiDriver_TimerExpireAndRewind(SCTimer_VOLTAGE,now,8))
			{
				Measure_Voltage();

				if (pwmt.undervoltage_detected == true) {
					if (UiDriver_TimerExpireAndRewind(SCTimer_LEDBLINK, now, 64)) {
						Board_GreenLed(LED_STATE_TOGGLE);
					}
				}
			}
			break;
		case STATE_LO_TEMPERATURE:
			if (UiDriver_TimerExpireAndRewind(SCTimer_LODRIFT,now,64))
			{
				Measure_LoTemperature();
				// 音频中断负载的累计值定期清零(原来只用于在旧屏幕上画 L%%,旧界面已移除)
				profileTimedEventReset(ProfileAudioInterrupt);
			}
			break;
		case STATE_TASK_CHECK:
		    RadioManagement_TxRxSwitching_Disable();
			UiDriver_TimeScheduler();
			RadioManagement_TxRxSwitching_Enable();
			// 处理收发切换间校准值与音量控制的实时更新
			break;
		case STATE_UPDATE_FREQUENCY:
			/* 此处处理更改频率的请求，
			 * 可能是刻度频率变化，也可能是温度变化引起的
			 *  */
			if((df.tune_old != df.tune_new))
			{
			    RadioManagement_TxRxSwitching_Disable();
				UiDriver_FrequencyUpdateLOandDisplay(false);
				RadioManagement_TxRxSwitching_Enable();
			}
			else if (df.temp_factor_changed  || ts.tune_freq != ts.tune_freq_req)
			{
				// 此处处理刻度频率不变、但
				// 本振调谐频率需要调整，例如 CW 模式下或本振温度变化时
			    RadioManagement_TxRxSwitching_Disable();
				RadioManagement_ChangeFrequency(false,df.tune_new, ts.txrx_mode);
				RadioManagement_TxRxSwitching_Enable();
			}
			else {
			    // 此处处理收发切换（发转收或收转发）的情况
			    // 会改变所显示频率的情形。目前仅在
			    // 变频模式且 tx_offset != rx_offset 且非
			    // 异频模式时才会如此。
			    static uint8_t last_seen_txrx_mode = TRX_MODE_RX;
			    if (ts.txrx_mode != last_seen_txrx_mode)
			    {
                    last_seen_txrx_mode = ts.txrx_mode;
                    if (RadioManagement_Transverter_IsEnabled()
                            && is_splitmode() == false
                            && ts.xverter_offset_tx != 0 // 已启用发射偏移
                            && ts.xverter_offset != ts.xverter_offset_tx) // 且不等于接收偏移
                    {
                        RadioManagement_TxRxSwitching_Disable();
                        UiDriver_FrequencyUpdateLOandDisplay(false);
                        RadioManagement_TxRxSwitching_Enable();
                    }
			    }
			}
			break;
		case STATE_PROCESS_KEYBOARD:
			UiDriver_HandleKeyboard();
			break;
		default:
			break;

		}
		if (drv_state < STATE_MAX)
		{
			// 前进到下一状态
			drv_state++;
		}
		else
		{
			UiDriver_TimerRewind(SCTimer_MAIN,now,1);
			// 状态回绕到第一个状态
			drv_state = 0;
		}
	}
}
