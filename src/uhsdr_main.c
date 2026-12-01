/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **                基于 STM32 的 SDR 收发信机的功能强大的固件                         **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  文件名:                                                                        **
 **  描述:                                                                          **
 **  最后修改:                                                                      **
 **  许可:		GNU GPLv3                                                            **
 ************************************************************************************/

// 公共部分
#include "uhsdr_board.h"
#include "uhsdr_display.h"
#include <stdio.h>
//#include "uhsdr_rtc.h"
//#include "ui_spectrum.h"

#include "ui_configuration.h"
#include "config_storage.h"

// 串行 EEPROM 驱动
#include "uhsdr_hw_i2c.h"
#include "uhsdr_hw_i2s.h"
//#include "uhsdr_hmc1023.h"

// 音频驱动
#include "drivers/audio/audio_driver.h"
#include "drivers/audio/audio_isr_hooks.h"
#include "drivers/input/input_isr.h"
//#include "drivers/audio/audio_management.h"
#include "drivers/audio/cw/cw_gen.h"
//#include "drivers/audio/audio_nr.h"

// CAT 控制驱动
//#include "drivers/cat/cat_driver.h"

// 用户界面驱动
#include "drivers/ui/ui_driver.h"
#include "drivers/ui/ui_frontend.h"
#include "drivers/ui/lvgl_port/lv_port.h"
#include "drivers/ui/model/ui_model.h"
#include "stack_watermark.h"
#include "drivers/spectrum/spectrum_src.h"
//#include "drivers/ui/menu/ui_menu.h"
//#include "drivers/ui/oscillator/osc_interface.h"
//#include "drivers/ui/oscillator/osc_si5351a.h"
//#include "drivers/ui/oscillator/osc_si570.h"
#include "drivers/audio/codec/codec.h"
#include "misc/profiling.h"
#include "uhsdr_canary.h"
//#include "audio_agc.h"
// 键盘驱动
// #include "keyb_driver.h"

// 杂项
//#include "drivers/audio/softdds/softdds.h"

#include "uhsdr_flash.h" // 仅用于 EEPROM_START_ADDRESS
#include "drivers/control/radio_management.h"
#include "drivers/control/cb_control.h"




/**
 * @brief GPIO 外部中断回调函数,处理手键桨和 PTT 按键输入
 *
 * @param GPIO_Pin 触发中断的 GPIO 引脚标识
 */
void HAL_GPIO_EXTI_Callback (uint16_t GPIO_Pin)
{
    if (ts.paddles_active != false)
    {
        switch(GPIO_Pin)
        {
        case BUTTON_PWR:
            break;
        case PADDLE_DAH:
            // 呼叫处理程序
            if (Board_PttDahLinePressed() && RadioManagement_IsTxDisabledBy(TX_DISABLE_RXMODE) == false)
            {  // PTT 线是否为低电平?是否不是纯接收模式
                RadioManagement_Request_TxOn();     // 是 - 仅在此情况下才激活 PTT!(例如防止硬件缺陷导致误触发 PTT!)
                if(ts.dmod_mode == DEMOD_CW || is_demod_rtty() || is_demod_psk() || ts.cw_text_entry)
                {
                    CwGen_DahIRQ();     // 是 - 进入 CW 状态机
                }
            }
            break;
        case PADDLE_DIT:
        case PADDLE_DIT2:
            if((ts.dmod_mode == DEMOD_CW || is_demod_rtty() || is_demod_psk() || ts.cw_text_entry) && Board_DitLinePressed())
            {
                if (ts.cw_keyer_mode != CW_KEYER_MODE_STRAIGHT)
                {
                    RadioManagement_Request_TxOn();
                }
                CwGen_DitIRQ();
            }
            break;
        }
    }
}

/**
 * @brief 检测是否使用了特殊引导加载程序并据此配置部分设置
 *
 * 仅用于调试和测试目的
 */
void Main_DetectSpecialBootloader()
{
    // 检测特殊引导加载程序版本字符串的例程,用于启用调试或开发功能
    char out[14];
    for(uint8_t* begin = (uint8_t*)0x8000000; begin < (uint8_t*)EEPROM_START_ADDRESS-8; begin++)
    {
        if (memcmp("Version: ",begin,9) == 0)
        {
            snprintf(out,13, "%s", &begin[9]);
            for (uint8_t i=1; i<13; i++)
            {
                if (out[i] == '\0')
                {
                    if (out[i-1] == 'a')
                    {
                        ts.special_functions_enabled = 1;
                    }
                    if (out[i-1] == 's')
                    {
                        ts.special_functions_enabled = 2;
                    }
                    break;
                }
            }
            break;
        }
    }
}

/**
 * @brief 初始化收发信机状态结构体 ts 中所有需要非零初值的成员
 *
 * 凡是在配置加载之前就被使用、或者不会从持久化配置中加载的成员,
 * 都应在此处初始化。
 * 已由其他初始化函数在使用前完成初始化的变量不应在此重复初始化。
 * 为避免混淆,我们尽量让每个变量只被初始化一次。
 */
void TransceiverStateInit(void)
{
    // 始终需要的默认值
    ts.txrx_mode 		= TRX_MODE_RX;				// 以接收模式启动
    ts.samp_rate		= IQ_SAMPLE_RATE;			// 设置采样率

    //配置已加载: ts.band		  		= BAND_MODE_20;			// 波段来自 eeprom
    ts.rx_temp_mute		= false;					// 用于波段切换期间静音音频
    ts.filter_band		= FILTER_BAND_UNKNOWN;	// 用于指示带通滤波器选择,以便选取功率检测器系数
    ts.dmod_mode 		= DEMOD_USB;				// 解调器模式
    //配置已加载: ts.rx_gain[RX_AUDIO_SPKR].value = AUDIO_GAIN_DEFAULT;
    ts.rx_gain[RX_AUDIO_DIG].value		= DIG_GAIN_DEFAULT;

    //配置已加载:ts.rx_gain[RX_AUDIO_SPKR].max	= MAX_VOLUME_DEFAULT;		// 设置最大音量默认值
    ts.rx_gain[RX_AUDIO_DIG].max   =  DIG_GAIN_MAX;			// 设置最大音量默认值

    ts.rx_gain[RX_AUDIO_SPKR].active_value = 1;			// 该变量被当前激活的接收音频处理函数使用
    ts.rx_gain[RX_AUDIO_DIG].active_value = 1;			// 该变量被当前激活的接收音频处理函数使用
    //配置已加载:ts.lineout_gain     = LINEOUT_GAIN_DEFAULT;
    //配置已加载:ts.rf_codec_gain	= DEFAULT_RF_CODEC_GAIN_VAL;		// 设置默认射频增益(0 = 最低,8 = 最高,9 = "自动")
    ts.rit_value		= 0;					// RIT 值

    //配置已加载:ts.cw_sidetone_gain			= DEFAULT_SIDETONE_GAIN;	// 侧音增益

    //配置已加载:ts.cw_keyer_mode		= CW_KEYER_MODE_IAM_B;			// CW 电键模式
    //配置已加载:ts.cw_keyer_speed		= CW_KEYER_SPEED_DEFAULT;			// CW 电键速度
    //配置已加载:ts.cw_sidetone_freq	= CW_SIDETONE_FREQ_DEFAULT;		// CW 侧音与发射偏移频率
    //配置已加载:ts.cw_paddle_reverse	= 0;					// 手键桨默认不交换
    //配置已加载:ts.cw_rx_delay		= CW_TX2RX_DELAY_DEFAULT;			// 发->收切换延迟
    //配置已加载:ts.cw_keyer_weight        = CW_KEYER_WEIGHT_DEFAULT;

    ts.audio_spkr_unmute_delay_count		= VOICE_TX2RX_DELAY_DEFAULT;			// 发->收切换延迟

    ts.tune_freq		= 0;

    ts.menu_mode		= 0;					// 菜单模式
    ts.menu_item		= 0;					// 菜单项选择
    ts.menu_var			= 0;					// 菜单项变更变量
    ts.menu_var_changed	        = 0;				// 为 TRUE 时表示某个菜单变量已更改,需要保存到 EEPROM

    //无需初始化?使用前已设置? ts.tx_mic_boost             = MIC_BOOST_DEFAULT;		// 无额外增益,假定为驻极体麦克风

    //配置已加载:ts.tx_audio_source	= TX_AUDIO_MIC;				// 默认音源为麦克风
    //无需初始化,使用前已设置: ts.tx_mic_gain_mult	= MIC_GAIN_DEFAULT;			// 麦克风增益的实际工作值

    //配置已加载:ts.tx_gain[TX_AUDIO_MIC]		= MIC_GAIN_DEFAULT;	// 默认线路增益
    //配置已加载:ts.tx_gain[TX_AUDIO_LINEIN_L]	= LINE_GAIN_DEFAULT;	// 默认线路增益
    ts.tx_gain[TX_AUDIO_LINEIN_R]	= LINE_GAIN_DEFAULT;	// 默认线路增益
    ts.tx_gain[TX_AUDIO_DIG]		= LINE_GAIN_DEFAULT;	// 默认线路增益
    ts.tx_gain[TX_AUDIO_DIGIQ]		= LINE_GAIN_DEFAULT;	// 默认线路增益

    ts.tune				= false;				// 复位调谐标志

    //无需初始化,使用前已设置:ts.tx_power_factor	= 0.50;					// 发射功率系数

    //配置已加载:ts.pa_bias			= PA_BIAS_DEFAULT;		// 默认使用尽可能低的电压
    //配置已加载:ts.pa_cw_bias		= PA_BIAS_DEFAULT;			// 默认使用尽可能低的电压(非零值为 CW 模式设置单独的偏置)
    //配置已加载:ts.freq_cal			= 0;				// 频率校准初始设置
    //配置已加载:ts.power_level		= PA_LEVEL_DEFAULT;			// 设置详见 uhsdr_board.h

    ts.powering_down	= 0;						// 为 TRUE 时表示正在关机

    //配置已加载:ts.xverter_mode		= 0;					// 为 TRUE 时表示变频模式有效(例如显示频率加偏移)
    //配置已加载:ts.xverter_offset	= 0;					// 变频模式下的频率偏移量(加到显示频率上)

    // 这不会被 LCD 功能复位,必须由外部启用/禁用

    //配置已加载:ts.demod_mode_disable			= 0;		// 为 TRUE 时表示要禁用某个特定模式

    //配置已加载:ts.tx_meter_mode	= METER_SWR;

    //配置已加载:ts.alc_decay		= ALC_DECAY_DEFAULT;			// ALC 衰减(释放)默认值
    //无需初始化,使用前已设置:ts.alc_decay_var	= ALC_DECAY_DEFAULT;			// ALC 衰减(释放)默认值
    //配置已加载:ts.alc_tx_postfilt_gain		= ALC_POSTFILT_GAIN_DEFAULT;	// 滤波后附加增益默认值(用于语音处理/ALC)
    //无需初始化,使用前已设置ts.alc_tx_postfilt_gain_var	= ALC_POSTFILT_GAIN_DEFAULT;	// 滤波后附加增益默认值(用于语音处理/ALC)
    //配置已加载:ts.tx_comp_level	= 0;					// 0=手动调节释放时间/ALC 前增益,>=1: 由该参数计算得出

    ts.freq_step_config		= 0;				// 同时禁用频率下方的标记线和 STEP 按钮互换功能

    ts.lcd_backlight_brightness = 0;			// = 0 表示最大亮度
    ts.lcd_backlight_blanking = 0;				// MSB = 1 表示自动关闭背光,低半字节保存自动关闭的秒数
    //配置已加载:ts.low_power_config = LOW_POWER_THRESHOLD_DEFAULT; // 电压值需加上 LOW_POWER_THRESHOLD_OFFSET

    ts.tune_step		= 0;					// 用于长按改变步进大小的模式
    ts.frequency_lock	= 0;					// 为 TRUE 时表示频率旋钮已锁定

    //配置已加载:ts.tx_disable		= TX_DISABLE_OFF;	    // > 0 时表示禁用发射机
    //配置已加载:ts.flags1			= 0;					// 用于保存各个独立状态标志,存储在 EEPROM 位置 "EEPROM_FLAGS1"
    //配置已加载:ts.flags2			= 0;					// 用于保存各个独立状态标志,存储在 EEPROM 位置 "EEPROM_FLAGS2"
    ts.sysclock			= 0;					// 设备开机后从零开始计数,长期精确为 100 Hz。该计数

    // 永远不会复位,用于某些事件的计时。
    ts.version_number_release	= 0;			// 版本号发布位 - 用于检测固件变更
    ts.version_number_major = 0;				// 版本号构建位 - 用于检测固件变更
    //配置已加载:ts.cw_offset_mode	= CW_OFFSET_USB_RX;		// CW 偏移模式(USB、LSB 等)
    ts.cw_lsb			= false;				// 为 TRUE 时表示 CW 工作在 LSB 模式的标志
    //配置已加载:ts.iq_freq_mode		= FREQ_IQ_CONV_MODE_DEFAULT;					// 用于设置/配置 I/Q 频率/变频模式
    //配置已加载:ts.lsb_usb_auto_select	= 0;				// 保存以 10 MHz 为界自动选择 LSB/USB 的设置
    ts.last_tuning		= 0;					// 当使用 SPI LCD 显示接口时,该计时器用于暂停频谱示波器更新
    ts.lcd_blanking_time = 0;					// 保存到达该时间后 LCD 熄屏(如果启用了熄屏功能)的系统时间
    ts.lcd_blanking_flag = 0;					// 为 TRUE 时,LCD 完全熄屏(例如背光关闭)
    ts.lcd_activity = false;					// 核心层置位,界面层消费后清零
    ts.xvtr_adjust_flag = 0;					// 正在调整变频偏移量时置为 TRUE
    //配置已加载:ts.vfo_mem_mode = 0;						// 用于记录 VFO/存储模式(0 = VFO "A" = 向后兼容)
    //配置已加载:ts.voltmeter_calibrate	= POWER_VOLTMETER_CALIBRATE_DEFAULT;	// 电压表校准常数

    // 频谱通用设置
    //配置已加载:ts.spectrum_filter      = SPECTRUM_FILTER_DEFAULT;  // 频谱示波器默认滤波强度
    //配置已加载:ts.spectrum_centre_line_colour = SPEC_COLOUR_GRID_DEFAULT;      // 示波器网格中心线的颜色
    //配置已加载:ts.spectrum_freqscale_colour    = SPEC_COLOUR_SCALE_DEFAULT;        // 频谱示波器底部频率刻度的默认颜色
    //配置已加载:ts.spectrum_db_scale = DB_DIV_10;               // 默认为 10dB/格
    //配置已加载:ts.spectrum_size    = SPECTRUM_SIZE_DEFAULT;        // 瀑布图大小的调整
    //配置已加载:ts.spectrum_agc_rate   = SPECTRUM_SCOPE_AGC_DEFAULT;       // 加载频谱示波器 AGC 速率的默认值

    // 示波器界面设置
    //配置已加载:ts.scope_trace_colour   = SPEC_COLOUR_TRACE_DEFAULT;        // 频谱示波器迹线的默认颜色
    //配置已加载:ts.scope_grid_colour    = SPEC_COLOUR_GRID_DEFAULT;     // 频谱示波器网格的默认颜色
    //配置已加载:ts.scope_speed      = SPECTRUM_SCOPE_SPEED_DEFAULT;     // 频谱示波器更新的默认速率
    ts.scope_scheduler = 0;             // 用于调度下次频谱更新的计时器

    //配置已加载:ts.waterfall.speed  = WATERFALL_SPEED_DEFAULT;      // 瀑布图更新的默认速度
    //配置已加载:ts.waterfall.color_scheme = WATERFALL_COLOR_DEFAULT;		// 瀑布图显示的配色方案
    //配置已加载:ts.waterfall.vert_step_size = WATERFALL_STEP_SIZE_DEFAULT;	// 瀑布图显示的步进大小
    //配置已加载:ts.waterfall.contrast = WATERFALL_CONTRAST_DEFAULT;		// 瀑布图显示的对比度设置
    ts.waterfall.scheduler=0;

//    ts.fft_window_type = FFT_WINDOW_DEFAULT;			// FFT 窗函数类型

    ts.txrx_switch_audio_muting_timing = 0;					// 按下 PTT 时用于静音发射音频的计时值,用于抑制 "咔嗒" 声或 "噗" 声
    ts.audio_dac_muting_timer = 0;					// 按下 PTT 时用于静音发射音频的计时器,用于抑制 "咔嗒" 声或 "噗" 声
    ts.audio_dac_muting_flag = 0;					// 为 TRUE 时,PTT/抬键后音频将被静音

    //配置已加载:ts.filter_disp_colour = FILTER_DISP_COLOUR_DEFAULT;
    ts.vfo_mem_flag = 0;						// 为 TRUE 时,存储模式启用
    ts.mem_disp = 0;						// 为 TRUE 时,存储显示启用
    //配置已加载:ts.fm_subaudible_tone_gen_select = 0;				// 用于索引亚音音频生成表的查找表("音番号")(0 对应 "禁用亚音")
    //配置已加载:ts.fm_tone_burst_mode = 0;					// 这是亚音突发(tone burst)信号发生器的设置
    ts.fm_tone_burst_timing = 0;					// 用于对亚音突发信号持续时间计时
    //配置已加载:ts.fm_sql_threshold = FM_SQUELCH_DEFAULT;			// 静噪门限
    //配置已加载:ts.fm_subaudible_tone_det_select = 0;				// 用于索引亚音检测表的查找表("音番号")(0 对应 "禁用亚音")

    ts.ser_eeprom_type = 0;						// 串行 EEPROM 不存在
    ts.configstore_in_use = CONFIGSTORE_IN_USE_FLASH;					// 串行 EEPROM 未使用

    ts.display = &mchf_display;

    ts.show_debug_info = false;					// 不在 LCD 上显示坐标
    //配置已加载:ts.tune_power_level = 0;					// 以全功率调谐
    //配置已加载:ts.xlat = 0;							// 0 = 上报基准频率,1 = 上报 xlat 频率;
    ts.audio_int_counter = 0;					// 测试 DL2FW
    ts.cat_band_index =255;						// 尚未收到 CAT 命令


    ts.s_meter = 1;                         // S 表配置,0 = 传统方式,1 = 基于 dBm,2 = 基于 dBm/Hz
    //配置已加载:ts.display_dbm = 0;                     // dBm 显示样式,0=关闭,1= dBm,2= dBm/Hz
    ts.ui_theme = 0;                        // 暗色;随后由配置覆盖(EEPROM_UI_THEME)。ts 在 CCM 不清零,必须先给值
    ts.spectrum_style = UI_SP_STYLE_DEFAULT;
    ts.spectrum_palette = UI_SP_PALETTE_DEFAULT;
    ts.waterfall_palette = UI_WF_PALETTE_FOLLOW;
    ts.spectrum_heatmap = 0;
    ts.waterfall_heatmap = 0;
    ts.heatmap_cold = UI_HEATMAP_COLD_DEFAULT;
    ts.heatmap_hot = UI_HEATMAP_HOT_DEFAULT;
    //    ts.dBm_count = 0;                     // 计时器启动
    //配置已加载:ts.tx_filter = 0;                       // 用户选择的发射滤波器
    //配置已加载: ts.iq_auto_correction = 1;              // 禁用/启用 IQ 自动校正

    ts.twinpeaks_tested = TWINPEAKS_WAIT;

    //配置已加载:ts.dbm_constant = 0;

    ts.i2c_speed[I2C_BUS_1] = I2C1_SPEED_DEFAULT; // Si570, MCP9801
    ts.i2c_speed[I2C_BUS_2] = I2C2_SPEED_DEFAULT; // Codec, EEPROM

    ts.keyer_mode.active = false;
    ts.keyer_mode.button_recording = KEYER_BUTTON_NONE;
    for (int idx = 0; idx<KEYER_BUTTONS; idx++)
    {

    	ts.keyer_mode.macro[idx][0] = '\0';
    	strcpy((char *) ts.keyer_mode.cap[idx], "BTN");

    }
    ts.buffered_tx = false;
    ts.cw_text_entry = false;

    ts.debug_si5351a_pllreset = 2;		//以 "IQ 分频器复位" 方式启动

    ts.vswr_protection_threshold = 1; // 关闭

    //配置已加载:ts.expflags1 = 0; // 用于保存调试/专家菜单中选项的标志,存储在 EEPROM 位置 "EEPROM_EXPFLAGS1"

    ts.band_effective = NULL; // 这是一个无效的波段编号,会触发波段名称和实际功率的重新显示
}

// #include "Trace.h"
// 开机

/**
 * @brief mcHF 收发信机主函数
 *
 * 完成全部硬件与软件初始化,随后进入收发信机主循环。
 *
 * @return 正常情况下不会返回;异常退出时返回 0
 */
int mchfMain(void)
{

    // 设置收发信机默认状态
    TransceiverStateInit();

     Board_RamSizeDetection();

#ifdef TESTCPLUSPLUS
    test_call_cpp();
#endif



    // 硬件初始化
    Board_InitMinimal();
    // 显示 Logo 和硬件信息(这一步会建立 LVGL 启动画面)
    UiFrontend_StartupBegin();

    if (ts.display->display_type != DISPLAY_NONE)
    {
        // TODO: 对未检测到的显示屏给出更好的提示
        Board_GreenLed(LED_STATE_ON);
    }

    Board_InitFull();

    ConfigStorage_Init();
    UiFrontend_LogConfig();

    Main_DetectSpecialBootloader();

    UiFrontend_Init();


#ifdef STM32F4
    // 现在我们用配置的速度设置重新初始化 I2C 总线。加载 EEPROM 时始终使用默认速度!
    // 我们只能在 STM32F4 上这样做,因为我们无法
    // 通过 HAL 以可移植的方式方便地修改 STM32F7/H7 的速度
    UhsdrHw_I2C_ChangeSpeed(&hi2c1);
    UhsdrHw_I2C_ChangeSpeed(&hi2c2);
#endif

	profileTimedEventInit();

#ifdef USE_HMC1023
    hmc1023_init();
#endif

    // 音频 ISR 钩子:输入节拍必须先于界面回调,保证去抖时序与迁移前一致
    AudioIsrHooks_Register(Input_IsrTick);
    AudioIsrHooks_Register(UiDriver_Callback_AudioISR);

    // 音频软件初始化
    AudioDriver_Init();

    // 音频驱动硬件初始化
    ts.codec_present = Codec_Reset(ts.samp_rate) == HAL_OK;
    UiFrontend_LogCodec();

    UiFrontend_LogProblem(ts.codec_present == false,
            "Audiocodec WM8731 NOT detected!");

    const char* bl_version = Board_BootloaderVersion();
    UiFrontend_LogBootloader(bl_version);

    UiFrontend_LogProblem(
            (bl_version[0] == '1' || bl_version[0] == '2' || bl_version[0] == '3' || bl_version[0] == '4')  && bl_version[1] == '.',

                "Upgrade bootloader to 5.0.1 or newer");

    AudioFilter_SetDefaultMemories();


    ts.rx_gain[RX_AUDIO_SPKR].value_old = 0;		// 强制更新音量控制


    // 上次关机在 CB 模式:在界面第一帧之前就切到 CB 的信道与模式
    CbControl_BootRestore();

    UiFrontend_StartupEnd();

    // 初始化所请求的解调模式
    // 并相应地更新屏幕显示
    UiDriver_SetDemodMode(ts.dmod_mode);

    // 最后,启动 DMA 传输让一切运转起来
    UhsdrHwI2s_Codec_StartDMA();


    // 现在启用手键桨/PTT,即外部输入
    ts.paddles_active = true;

    Board_RedLed(LED_STATE_OFF);


    // 收发信机主循环
    for(;;)
    {
        // LVGL 的定时器与刷新(未启用 LVGL 时是空函数)
        UiLvgl_TaskHandler();

        // 用户界面事件处理
        UiDriver_TaskHandler_MainTasks();

        // 栈高水位:每秒扫一次,读数用调试器看(见 src/stack_watermark.c)
        {
            static uint32_t sw_last_ms;

            const uint32_t now = HAL_GetTick();

            if ((uint32_t)(now - sw_last_ms) >= 1000u)
            {
                sw_last_ms = now;
                StackWatermark_Scan();
            }

            // 频谱:约 8 Hz 做一次 256 点 FFT(见 drivers/ui/model/ui_spectrum_src.c)
            static uint32_t sp_last_ms;

            if ((uint32_t)(now - sp_last_ms) >= 120u)
            {
                sp_last_ms = now;
                SpectrumSrc_Tick();
            }
        }
    }
    return 0;
}
