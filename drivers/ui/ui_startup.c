/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file ui_startup.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "ui_startup.h"
#include "input_keys.h"
#include "screen_main.h"

bool UiDriver_SaveConfiguration();
void UiDriver_PowerDownCleanup(bool saveConfiguration);
static void UiDriver_WaitForBandMAndBandPorPWR();
bool UiDriver_LoadSavedConfigurationAtStartup();
void UiDriver_StartupScreen_LogIfProblem(bool isProblem, const char* txt);
static bool UiDriver_FirmwareVersionCheck();
static void UiDriver_FirmwareVersionUpdateConfig();
void UiDriver_StartUpScreenInit();
void UiDriver_StartUpScreenFinish();

bool UiDriver_SaveConfiguration()
{
	if (ts.configstore_in_use != CONFIGSTORE_IN_USE_FLASH && ts.configstore_in_use != CONFIGSTORE_IN_USE_I2C)
	{
		return false;       // 没有可用的配置存储,不保存
	}
	return UiConfiguration_SaveEepromValues() == 0;
}

void UiDriver_PowerDownCleanup(bool saveConfiguration)
{
	// 关闭所有电源；置高电平以禁用主稳压器
	ts.powering_down = 1;   // 表示正在执行关机

	// 硬件静音
	Codec_MuteDAC(true);  // 关机时静音

	if (saveConfiguration)
	{
		// 注意:UiDriver_SaveConfiguration() 与下面的 SaveEepromValues() 会连续写两次,
		// 这是从旧代码继承来的行为,这里没有改。
		UiDriver_SaveConfiguration();
		UiConfiguration_SaveEepromValues();     // 保存 EEPROM 数值
	}

	HAL_Delay(3000);
}

static void UiDriver_WaitForBandMAndBandPorPWR()
{
    while((((UiDriver_IsButtonPressed(BUTTON_BNDM_PRESSED)) && (UiDriver_IsButtonPressed(BUTTON_BNDP_PRESSED))) == false) && UiDriver_IsButtonPressed(BUTTON_PWR_PRESSED) == false)
    {
        HAL_Delay(20);
        Keypad_Scan();
    }
}

bool UiDriver_LoadSavedConfigurationAtStartup()
{

	bool retval = false;
	CONFIG_DEFAULTS load_mode = CONFIG_DEFAULTS_KEEP;

	if (UiDriver_IsButtonPressed(BUTTON_F1_PRESSED) && UiDriver_IsButtonPressed(BUTTON_F3_PRESSED) && UiDriver_IsButtonPressed(BUTTON_F5_PRESSED))
	{
		load_mode = CONFIG_DEFAULTS_LOAD_ALL;
	}
	else if (UiDriver_IsButtonPressed(BUTTON_F2_PRESSED) && UiDriver_IsButtonPressed(BUTTON_F4_PRESSED))
	{
		load_mode = CONFIG_DEFAULTS_LOAD_FREQ;
	}

	if(load_mode != CONFIG_DEFAULTS_KEEP)
	{
		// 确保用户知道自己正在执行的操作
		// 如果改变主意，则执行正常配置加载

		uint32_t clr_fg = White, clr_bg = Black;
		const char* top_line = "";

		switch (load_mode)
		{
		case CONFIG_DEFAULTS_LOAD_ALL:
			clr_bg = Red;
			clr_fg = White;
			top_line = "ALL DEFAULTS";
			break;
		case CONFIG_DEFAULTS_LOAD_FREQ:
			clr_bg = Yellow;
			clr_fg = Black;
			top_line = "FREQ/MODE DEFAULTS";
			break;
		default:
			break;
		}


		UiLcdHy28_LcdClear(clr_bg);							// 清空屏幕
		// 屏幕延时
		HAL_Delay(5000);

		UiDriver_WaitForBandMAndBandPorPWR();

		if(UiDriver_IsButtonPressed(BUTTON_PWR_PRESSED))
		{
			clr_bg = Black;							// 清空屏幕
			clr_fg = White;

			load_mode = CONFIG_DEFAULTS_KEEP;
			retval = false;
		}
		else
		{
			// 调用函数加载默认值，而不是 EEPROM 中的值
			retval = true;
			ts.menu_var_changed = true;
		}
		UiLcdHy28_LcdClear(clr_bg);                         // 清空屏幕
		HAL_Delay(5000);
	}

	bool load_freq_mode_defaults = false;
	bool load_eeprom_defaults = false;
	switch (load_mode)
	{
	case CONFIG_DEFAULTS_LOAD_ALL:
		load_eeprom_defaults = true;                           // 设置标志，表示将加载默认值而不是 EEPROM 中的值
		break;
	case CONFIG_DEFAULTS_LOAD_FREQ:
		load_freq_mode_defaults = true;
		break;
	default:
		break;
	}

	UiConfiguration_LoadEepromValues(load_freq_mode_defaults, load_eeprom_defaults);


	return retval;
}

static bool startUpError = false;

void UiDriver_StartupScreen_LogIfProblem(bool isProblem, const char* txt)
{
	if (isProblem)
	{
		(void)txt;
		startUpError = true;
	}
}

static uint16_t fw_version_number_major = 0;    // 保存新的固件版本

static uint16_t fw_version_number_release = 0;

static uint16_t fw_version_number_minor = 0;

static bool UiDriver_FirmwareVersionCheck()
{

	fw_version_number_major = atoi(UHSDR_VER_MAJOR);    // 保存新的固件版本
	fw_version_number_release = atoi(UHSDR_VER_RELEASE);
	fw_version_number_minor = atoi(UHSDR_VER_MINOR);

	return ((ts.version_number_major != fw_version_number_major) || (ts.version_number_release != fw_version_number_release) || (ts.version_number_minor != fw_version_number_minor));        // 是——检查是否有新版本
}

static void UiDriver_FirmwareVersionUpdateConfig()
{

	if (UiDriver_FirmwareVersionCheck())
	{
		ts.version_number_major = fw_version_number_major;    // 保存新的固件版本
		ts.version_number_release = fw_version_number_release;
		ts.version_number_minor = fw_version_number_minor;

	}
}

void UiDriver_StartUpScreenInit()
{
	/* LCD 检测/初始化原来在 Board_InitMinimal() 里,属于界面层职责,
	   移到界面启动路径。Board_InitFull() 依赖 ts.display->use_spi,
	   因此必须在这之前完成。 */
	UiLcdHy28_Init();

	/* LVGL 启动画面接管时,清屏、版式、背光都在 UiBoot_Init() 里完成,
	   之后每推进一个初始化阶段由 mchfMain() 调一次 UiBoot_Stage()。 */
	UiBoot_Init();
}

void UiDriver_StartUpScreenFinish()
{
	const char* txp;
	char   tx[100];
	uint32_t clr, fg_clr;

	uint32_t hold_time;

	bool osc_present_problem = osc->isPresent() == false;

	UiBoot_LogOsc();
	UiDriver_StartupScreen_LogIfProblem(osc_present_problem, "Local Oscillator NOT Detected!");

	// 仅当当前 LO 需要外部温度传感器(Si570)且 TCXO 已启用时,
	// 传感器缺失才算问题。Si5351A 自带 TCXO,不需要 MCP9801,
	// 因此不得在此报告传感器错误。
	// 只有需要外部温度传感器的本振(Si570)才看 MCP9801。
	// Si5351A 自带 TCXO/晶振,固件根本不探测它 —— 没装传感器不是故障,
	// 所以既不出日志行,也不置错误。
	if(SoftTcxo_IsSupported())
	{
		const bool tcxo_needed = RadioManagement_TcxoIsEnabled();

		// 传感器装了、或者确实需要它,才值得占一行
		if(lo.sensor_present || tcxo_needed)
		{
			UiBoot_LogTcxo(lo.sensor_present);
		}

		// 只有在启用温度补偿却读不到传感器时,才算真错误
		UiDriver_StartupScreen_LogIfProblem(tcxo_needed && (lo.sensor_present == false),
				"MCP9801 Temp Sensor NOT Detected!");
	}

	if(ts.configstore_in_use == CONFIGSTORE_IN_USE_ERROR)                                   // EEPROM 初始化有问题
	{
#ifdef USE_CONFIGSTORAGE_FLASH
	    UiDriver_StartupScreen_LogIfProblem(ts.ee_init_stat != HAL_OK, "Config Flash Error");
#endif
	    if (SerialEEPROM_eepromTypeDescs[ts.ser_eeprom_type].size == 0)
	    {
	        snprintf(tx,100,"Config EEPROM: %s", SerialEEPROM_eepromTypeDescs[ts.ser_eeprom_type].name);
	        UiDriver_StartupScreen_LogIfProblem(true, tx);
	    }
	}

	if(!Si5351a_IsPresent()) {
	  bool swr_mod_missing = (HAL_ADC_GetValue(&hadc2) > MAX_VSWR_MOD_VALUE) && (HAL_ADC_GetValue(&hadc3) > MAX_VSWR_MOD_VALUE);
	  UiBoot_LogSwr(!swr_mod_missing);
	  UiDriver_StartupScreen_LogIfProblem(swr_mod_missing,
			"SWR Bridge resistor mod NOT completed!");
	}

    // 仅当理论上能够发射且未禁用发射（例如仅接收设备）时，才报告此问题
    //
    if (RadioManagement_IsTxDisabled() == false && osc_present_problem == false)
    {
        UiBoot_LogPaBias();
        bool pa_bias_problem = ts.pa_bias == 0;
        UiDriver_StartupScreen_LogIfProblem(pa_bias_problem,
              "PA Bias is 0, TX not possible");
    }

	bool fw_changed = false;

	if (UiDriver_FirmwareVersionCheck())
	{
		fw_changed = true;
		txp = "Firmware change detected!\nPlease review settings!";
		UiBoot_Log("Firmware", "version changed", UI_BOOT_ST_INFO);
		UiDriver_FirmwareVersionUpdateConfig();
	}

	if(startUpError == true)
	{
		hold_time = 15000; // 15s
		txp = "Boot Delay because of Errors or Warnings";
		clr = Red3;
		fg_clr = Black;
	}
	else if (fw_changed)
	{
		hold_time = 10000; // 10s:留出时间让用户读完版本变更提示
		txp = "...starting up normally...";
		clr =  Black;
		fg_clr = Green;
	}
	else
	{
		hold_time = 3000; // 3s
		txp = "...starting up normally...";
		clr =  Black;
		fg_clr = Green;
	}

	/* LVGL 启动画面的阶段是实时推进的,正常启动不必再干等 3 秒。 */
	(void)txp;
	(void)clr;
	(void)fg_clr;

	if (startUpError == true)
	{
		UiBoot_Finish(false, "boot delay: errors found", hold_time);
	}
	else if (fw_changed)
	{
		UiBoot_Finish(true, "firmware changed - review settings", hold_time);
	}
	else
	{
		UiBoot_Finish(true, "starting up", 1500);
	}

	/*
	 * 接管主界面。
	 *
	 * 以前这一步藏在 UiDriver_CreateDesktop() 里(它最后调 UiScreenMain_Create);
	 * 旧桌面归档后那个函数不再参与编译,于是开机画面结束后没有人建主屏,
	 * 屏上一直停在启动画面/空白。这里补上这一句 —— UiBoot_Finish() 内部
	 * 已经把 hold_time 等完了,所以现在切过去不会截断启动画面。
	 */
	UiScreenMain_Create();

}
