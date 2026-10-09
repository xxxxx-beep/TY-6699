/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **           基于 STM32 的 SDR 收发信机的功能强大的固件                                **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  文件名:                                                                         **
 **  描述:                                                                           **
 **  最近修改:                                                                       **
 **  许可:		GNU GPLv3                                                            **
 ************************************************************************************/

// 通用
#include "arm_math.h"
#include "uhsdr_board.h"
#include "profiling.h"
#include <assert.h>

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <src/uhsdr_version.h>
#include <sys/_intsup.h>
#include "hardware/uhsdr_board_config.h"
#include "ui_lcd_layouts.h"
#include "ui_menu.h"
#include "uhsdr_rtc.h"
#include "adc.h"
#include "drivers/ui/oscillator/osc_si5351a.h"
#include "audio_nr.h"
#include "uhsdr_keypad.h"
#include "serial_eeprom.h"
//#include "ui.h"
// LCD 显示
#include "ui_lcd_hy28.h"
#include "ui_spectrum.h"

#include "freedv_uhsdr.h"

// 编码器
#include "ui_rotary.h"

#include "cat_driver.h"

// 编解码器控制
#include "codec.h"

#include "audio_management.h"
#include "ui_driver.h"

#include "ui_configuration.h"
//#include "config_storage.h"

#include "cw_gen.h"
#include "uhsdr_digi_buffer.h"

#include "radio_management.h"
#include "soft_tcxo.h"

#include "rtty.h"
#include "cw_decoder.h"
#include "psk.h"

//#include "audio_convolution.h"
#include "audio_agc.h"

#define SPLIT_ACTIVE_COLOUR         		Yellow      // "SPLIT"(异频)指示符激活时的颜色
#define SPLIT_INACTIVE_COLOUR           	Grey        // "SPLIT"(异频)指示符未激活时的颜色
#define COL_PWR_IND                 		White



static void     UiDriver_CreateMainFreqDisplay();
static void     UiDriver_CreateFunctionButtons(bool full_repaint);

static void     UiDriver_CreateMeters();
static void     UiDriver_DeleteMeters();
static void 	UiDriver_DrawSMeter(ushort color);
//
static void 	UiDriver_UpdateTopMeterA(uchar val);
static void 	UiDriver_UpdateBtmMeter(float val, uchar warn);

static void 	UiDriver_InitFrequency();
//

static void     UiDriver_UpdateLcdFreq(ulong dial_freq,ushort color,ushort mode);
static bool 	UiDriver_IsButtonPressed(ulong button_num);
static void		UiDriver_TimeScheduler();				// 同时处理音频增益,以及从发射返回接收时的音频切换
static void 	UiDriver_ChangeToNextDemodMode(bool select_alternative_mode);
static void 	UiDriver_ChangeBand(bool is_up);
static bool 	UiDriver_CheckFrequencyEncoder();

static void     UiDriver_DisplayBand(const BandInfo* band);
static void     UiDriver_DisplayBandForFreq(uint32_t freq);

static void     UiDriver_DisplayEncoderOneMode();
static void     UiDriver_DisplayEncoderTwoMode();
static void     UiDriver_DisplayEncoderThreeMode();

static void 	UiDriver_DisplayNoiseBlanker(bool encoder_active);
static void 	UiDriver_DisplayDSPMode(bool encoder_active);
static void 	UiDriver_DisplayTone(bool encoder_active);
static void 	UiDriver_DisplayRit(bool encoder_active);
static void     UiDriver_DisplayAfGain(bool encoder_active);
static void     UiDriver_DisplayRfGain(bool encoder_active);
static void     UiDriver_DisplaySidetoneGain(bool encoder_active);
static void     UiDriver_DisplayCmpLevel(bool encoder_active);
static void     UiDriver_DisplayKeyerSpeed(bool encoder_active);
static void     UiDriver_DisplayLineInModeAndGain(bool encoder_active);

static void     UiDriver_DisplayMemoryLabel();


static void 	UiDriver_DisplayModulationType();
static void 	UiDriver_DisplayPowerLevel();
static void     UiDriver_DisplayTemperature(int temp);
static void     UiDriver_DisplayVoltage();

static void 	UiDriver_HandleSMeter();
static void 	UiDriver_HandleTXMeters();
static bool     UiDriver_HandleVoltage();

#if 0
static void 	UiDriverUpdateLoMeter(uchar val,uchar active);
#endif
static void     UiDriver_CreateVoltageDisplay();

static void 	UiDriver_HandleLoTemperature();


static bool	    UiDriver_LoadSavedConfigurationAtStartup();
static bool	    UiDriver_TouchscreenCalibration();

static void     UiDriver_PowerDownCleanup(bool saveConfiguration);

static void UiDriver_HandlePowerLevelChange(const BandInfo* band, uint8_t power_level);
static void UiDriver_HandleBandButtons(uint16_t button);

static void UiDriver_KeyTestScreen();

static bool UiDriver_SaveConfiguration();

static void UiDriver_DisplayRttySpeed(bool encoder_active);
static void UiDriver_DisplayRttyShift(bool encoder_active);
static void UiDriver_DisplayPskSpeed(bool encoder_active);


// 编码器一
typedef enum {
    ENC_ONE_MODE_AUDIO_GAIN  = 0,
    ENC_ONE_MODE_RTTY_SPEED,
    ENC_ONE_MODE_ST_GAIN,
    ENC_ONE_MODE_CMP_LEVEL,
    ENC_ONE_NUM_MODES
} EncoderOneModes;
//
// 编码器二
typedef enum {
    ENC_TWO_MODE_RF_GAIN =      0,
    ENC_TWO_MODE_RTTY_SHIFT,
    ENC_TWO_MODE_SIG_PROC,
    ENC_TWO_MODE_NR,
    ENC_TWO_MODE_NOTCH_F,
    ENC_TWO_MODE_PEAK_F,
    ENC_TWO_MODE_BASS_GAIN,
    ENC_TWO_MODE_TREBLE_GAIN,
    ENC_TWO_NUM_MODES
} EncoderTwoModes;
//
// 编码器三
typedef enum {
    ENC_THREE_MODE_RIT =            0,
    ENC_THREE_MODE_CW_SPEED,
    ENC_THREE_MODE_INPUT_CTRL,
    ENC_THREE_MODE_PSK_SPEED,
    ENC_THREE_NUM_MODES
} EncoderThreeModes;


// 调谐步进
const ulong tune_steps[T_STEP_MAX_STEPS] =
{
		T_STEP_1HZ,
		T_STEP_10HZ,
		T_STEP_100HZ,
		T_STEP_1KHZ,
		T_STEP_10KHZ,
		T_STEP_100KHZ,
		T_STEP_1MHZ,
		T_STEP_10MHZ
};


// 以下是基于每个 S 单位 6 dB、S-9 以上每 10 dB 刻度 10 dB 的 S 表校准
// 其中的数值为线性增益值,而非对数值,零信号电平从 1 开始
// 共有 33 个条目,每个条目对应 S 表上的一个点
#define	S_Meter_Cal_Size	33	// 下表的条目数
const float S_Meter_Cal[S_Meter_Cal_Size] =
{
		14.1,	    //1.41,	        //1, S0.5, 3dB
		20,		    //2,		    //2, S1, 6dB
		28.1,	    //2.81,	        //3, S1.5, 9dB
		30,		    //3,		    //4, S2, 12dB
		56.2,	    //5.62,	        //5, S2.5, 15dB
		79.4,	    //7.94,	        //6, S3, 18dB
		112.2,	    //11.22,	    //7, S3.5, 21dB
		158.5,	    //15.85,	    //8, S4, 24dB
		223.9,	    //22.39,	    //9, S4.5, 27dB
		316.3,	    //31.63,	    //10, S5, 30dB
		446.7,	    //44.67,	    //11, S5.5, 33dB
		631,	    //63.10,	    //12, S6, 36dB
		891.3,	    //89.13,	    //13, S6.5, 39dB
		1258.9,	    //125.89,	    //14, S7, 42dB
		1778.3,	    //177.83,	    //15, S7.5, 45dB
		2511.9,	    //251.19,	    //16, S8, 48dB
		3548.1,	    //354.81,	    //17, S8.5, 51dB
		5011.9,	    //501.19,	    //18, S9, 54dB
		8912.5,	    //891.25,	    //19, +5, 59dB
		15848.9,	//1584.89,	    //20, +10, 64dB
		28183.8,	//2818.38,	    //21, +15, 69dB
		50118.7,	//5011.87,	    //22, +20, 74dB
		89125.1,	//8912.51,	    //23, +25, 79dB
		158489.3,	//15848.93,	    //24, +30, 84dB
		281838.2,	//28183.82,	    //25, +35, 89dB
		501187.2,	//50118.72,	    //26, +40, 94dB
		891250.9,	//89125.09,	    //27, +45, 99dB
		1585893.2,	//158489.32,	//28, +50, 104dB
		2818382.9,	//281838.29,	//29, +55, 109dB
		5011872.3,	//501187.23,	//30, +60, 114dB
		8912509.4,	//891250.94,	//31, +65, 119dB
		15848931.9,	//1584893.19,	//32, +70, 124dB
		28183829.3,	//2818382.93	//33, +75, 129dB
};

// 如果 S 表基于 FFT / dBm 计算
const float S_Meter_Cal_dbm[S_Meter_Cal_Size] =
{
		// dBm 与 S 值的对应关系
		-124.0,	// S0.5
		-121.0,	// S1
		-118.0,	// S1.5
		-115.0,	// S2
		-112.0,	// S2.5
		-109.0,	// S3
		-106.0,	// S3.5
		-103.0,	// S4
		-100.0,	// S4.5
		-97.0,	// S5
		-94.0,	// S5.5
		-91.0,	// S6
		-88.0,	// S6.5
		-85.0,	// S7
		-82.0,	// S7.5
		-79.0,	// S8
		-76.0,	// S8.5
		-73.0,	// S9
		-68.0,	// S9+5
		-63.0,	// +10
		-58.0,	// +15
		-53.0,	// +20
		-48.0,	// +25
		-43.0,	// +30
		-38.0,	// +35
		-33.0,	// +40
		-28.0,	// +45
		-23.0,	// +50
		-18.0,	// +55
		-13.0,	// +60
		-8.0,	// +65
		-3.0,	// +70
		2.0,    // +75
};

BandRegs vfo[VFO_MAX];

// ------------------------------------------------
// 键盘状态
__IO KeypadState				ks;

// ------------------------------------------------
// 电源表
PowerMeter					pwmt;


// ------------------------------------------------

uchar drv_state = 0;
ui_driver_mode_t ui_driver_state = { .dmod_mode = 255, .digital_mode = 255 }; // 如此初始化,以便在启动时检测到变化
bool filter_path_change = false;

/**
 * @defgroup DisplayIncrementalRefresh 屏幕增量刷新
 * @brief 只重画真正变化的屏幕元素,不把 SPI 带宽浪费在没变的内容上
 *
 * ## 为什么需要
 *
 * 本机 ST7789 屏走 SPI2:APB1 = 42MHz,SPI_BAUDRATEPRESCALER_4 => SCK = 10.5MHz,
 * 16bit/像素 => 1.52us/像素,约 0.66M 像素/秒。整屏 320x240 推一遍要 117ms。
 *
 * 而频率数字(9 位大字 + 3 个小数点,GL_Font16x24_8b_Square 单元 16x24 = 384 像素)
 * 一次就要约 4600 像素 ≈ 7ms,副频率 + 内存标签 + E4 状态框再叠约 5.5ms,
 * 合计约 12.5ms —— 却被 STATE_UPDATE_FREQUENCY 以 100Hz(每 10ms)调用。
 * 主循环于是长期堵在往屏上推像素,表现为转旋钮时明显的迟滞。
 *
 * 这里把"上一次真正画到屏上的内容"缓存下来,只重画变化的部分。
 * 1kHz 步进调谐通常只有 1 位数字变化,单次刷新的像素量从约 4600 降到约 384。
 *
 * ## 使用约定(改动前务必读完)
 *
 * 1. 任何"整屏清屏/整体重画"之后必须调用 UiDriver_InvalidateDisplayCaches(),
 *    否则元素会停在旧内容上不刷新。目前唯一入口是 UiDriver_CreateDesktop()
 *    (开机画面、按键测试、触摸校准最终都汇聚到它)。
 * 2. 缓存的键包含屏幕坐标与字体,所以 SPLIT 切换、大小字切换、频率字体设置
 *    变化都会自动判为"几何变化"并整槽重画。
 * 3. 只重画变化字符之所以安全,是因为实测各字体的字符单元互不重叠:
 *    GL_Font16x24_8b_Square 所有符号宽度 <= 15,Spacing = 1,单元宽 16,
 *    正好等于布局步进 TextWidth("0") = 16;'.' 宽 4(单元 5),而组间距
 *    group_space - 3*font_width = 8 像素,也放得下。
 *    GL_Font8x12_bold 是 1bit 字体,绘制单元宽 = cf->Width,步进 = Width + Spacing,
 *    只会更宽。若以后更换字体,必须重新确认这一点。
 * @{
 */

/**
 * @brief 频率数字增量重绘缓存
 *
 * 槽位由 (x, y, 字体) 唯一确定,对应屏幕上的一块频率数字区。
 * 本机 320x240 布局下同时存在的槽位:
 *   - 普通模式的大字频率 (TUNE_FREQ)
 *   - 副频率 (TUNE_SFREQ)
 *   - SPLIT 模式的小字接收频率 (TUNE_SPLIT_FREQ_X, TUNE_FREQ_Y)
 *   - SPLIT 模式的小字发射频率 (TUNE_SPLIT_FREQ_X, TUNE_SPLIT_FREQ_Y_TX)
 * 共 4 个,与 UFD_CACHE_SLOTS 一致。
 */
#define UFD_CACHE_SLOTS 4                           ///< 缓存的显示槽位数
#define UFD_DOT_NUM     3                           ///< 小数点个数(每 3 位数字一组)
#define UFD_GLYPH_NUM   (MAX_DIGITS + UFD_DOT_NUM)  ///< 每槽缓存条目数:3 个小数点 + MAX_DIGITS 位数字

typedef struct
{
    bool     valid;                 ///< 该槽位缓存是否有效
    uint32_t x;                     ///< 缓存键:显示区基准 X(UiDriver_UpdateFreqDisplay 的 pos_x_loc)
    uint32_t y;                     ///< 缓存键:显示区基准 Y
    uint8_t  font;                  ///< 缓存键:字体编号
    char     ch[UFD_GLYPH_NUM];     ///< 上次真正画到屏上的字符(顺序:先小数点,后数字)
    uint16_t clr[UFD_GLYPH_NUM];    ///< 上次真正画到屏上的颜色(前导零是用 Black 画 '0' 抹掉的,颜色必须一起比较)
} ufd_cache_t;

static ufd_cache_t ufd_cache[UFD_CACHE_SLOTS];

/**
 * @brief 内存标签(Bnd20m / CAT)增量重绘缓存
 *
 * 标签内容是 ts.band / ts.cat_band_index 的纯函数,只在换波段时才变,
 * 但原本每次频率刷新(100Hz)都要重画 8 个字符(约 768 像素 ≈ 1.2ms)。
 */
static char     ui_memlabel_text[12];
static uint16_t ui_memlabel_clr = 0;
static bool     ui_memlabel_valid = false;

#ifdef UI_BRD_MCHF
/**
 * @brief E4 状态文本最大长度
 *
 * 定义在这里(而不是 E4 面板那一组常量里)是因为增量刷新缓存也要用它。
 */
#define E4_STATUS_TEXT_MAX         16U

/**
 * @brief E4 状态文字框的屏幕范围,由 UiDriver_E4RenderStatus() 登记
 *
 * 副频率显示(320x240 下为 TUNE_SFREQ = 236,80,小字 8x12)与状态框右边缘
 * 有 3 像素重叠,所以频率数字一旦真的重画进这个范围,状态框就必须跟着补画,
 * 否则会被啃掉一角。宽度为 0 表示尚未登记(或非 320x240 布局),此时不做判定。
 */
static uint16_t ui_e4_status_x = 0;
static uint16_t ui_e4_status_w = 0;
static bool     ui_e4_status_dirty = true;      ///< 状态框是否需要强制重画

/** @brief 状态框当前显示的文字,用于判断是否真的需要重画 */
static char     ui_e4_status_text[E4_STATUS_TEXT_MAX];
#endif

/**
 * @brief 使全部显示增量刷新缓存失效,下次调用将整块重画
 *
 * 只在屏幕被整体清空/整体重画之后调用,否则元素会停在旧内容上不刷新。
 */
static void UiDriver_InvalidateDisplayCaches(void)
{
    for (uint32_t i = 0; i < UFD_CACHE_SLOTS; i++)
    {
        ufd_cache[i].valid = false;
    }
    ui_memlabel_valid = false;
#ifdef UI_BRD_MCHF
    ui_e4_status_dirty = true;
#endif
}

#ifdef UI_BRD_MCHF
/**
 * @brief 频率数字重画到 E4 状态框范围时,标记状态框需要补画
 *
 * @param x 本次重画的字符单元左边界
 * @param w 字符单元宽度
 */
static void UiDriver_E4MarkStatusDirtyIfOverlapped(uint16_t x, uint16_t w)
{
    if (w != 0U && ui_e4_status_w != 0U
            && x < (uint16_t)(ui_e4_status_x + ui_e4_status_w)
            && (uint16_t)(x + w) > ui_e4_status_x)
    {
        ui_e4_status_dirty = true;
    }
}
#endif

/** @} */ // end of DisplayIncrementalRefresh group

#ifdef UI_BRD_MCHF
/**
 * @defgroup E4_Core E4 编码器核心控制
 * @brief MCHF 板单编码器用户界面核心逻辑
 *
 * E4 编码器系统是 mcHF/RS-918 设备的主要用户交互方式，
 * 通过单个编码器实现参数调整和快捷功能访问。
 * @{
 */

/**
 * @brief E4 编码器控制状态枚举
 *
 * 定义 E4 编码器的所有可能状态，状态机根据当前状态
 * 决定显示内容和编码器行为。
 */
typedef enum
{
    UI_E4_ADJ_NAV = 0,  ///< ADJ 导航模式：浏览可调整参数列表
    UI_E4_ADJ_SET,      ///< ADJ 设置模式：调整当前选中参数的值
    UI_E4_QCK_NAV,      ///< QCK 导航模式：浏览快捷功能列表
    UI_E4_QCK_SET,      ///< QCK 设置模式：调整当前快捷功能的值
    UI_E4_TUNING,       ///< 调谐模式：调整频率
    UI_E4_MENU_NAV,     ///< 菜单导航模式：浏览菜单
    UI_E4_MENU_SET      ///< 菜单设置模式：调整菜单项值
} UiE4ControlState;

/** @brief 当前 E4 编码器状态 */
static UiE4ControlState ui_e4_state = UI_E4_ADJ_NAV;

/** @brief 当前选中的 ADJ 参数索引 */
static uint8_t ui_e4_adjust_item = 0;

/** @brief 当前选中的 QCK 功能索引 */
static uint8_t ui_e4_quick_item = 0;

/**
 * @brief BW 键长按后进入的"只调带宽"模式标志
 *
 * 为 true 时 E4 编码器只调整接收滤波器带宽(路径),不移动任何 E4 选项。
 * 该标志与 ui_e4_state / ui_e4_adjust_item / ui_e4_quick_item 完全独立:
 * 进入和退出都不修改这些变量,因此"其他选项不动、退出后回到原本选项"
 * 是结构性保证,而不是靠保存-恢复实现。
 *
 * 由 BW 键(BUTTON_G4_PRESSED)长按切换,见 UiAction_ChangeRxFilterOrFmToneBurst()。
 * 不写入 EEPROM:重启后回到普通状态。
 */
static bool ui_e4_bw_mode = false;

/* E4 核心函数声明 */
static void UiDriver_E4RenderPanel(void);      ///< 渲染 E4 主面板
static void UiDriver_E4RenderStatus(void);     ///< 渲染 E4 状态指示
static void UiDriver_E4HandleShortPress(void); ///< 处理编码器短按
static void UiDriver_E4HandleLongPress(void);  ///< 处理编码器长按
static void UiDriver_CheckSingleEncoder(void); ///< 检查单编码器输入
static void UiDriver_E4RenderStepMarker(void); ///< 渲染调谐步进标记

/** @} */ // end of E4_Core group
#endif

/**
 * @brief 检查触摸点是否位于有效操作区域内
 * @param tr_p 指向待检查区域的指针
 * @return 触摸点在区域内返回 true
 */
bool UiDriver_CheckTouchRegion(const UiArea_t* tr_p)
{
	return ((ts.tp->hr_x <= (tr_p->x+tr_p->w)) &&
				(ts.tp->hr_x >= (tr_p->x)) &&
				(ts.tp->hr_y <= (tr_p->y+tr_p->h))) &&
				(ts.tp->hr_y >= (tr_p->y));

}


/**
 * @brief 对带符号整数值进行调整并限制在指定范围内
 * @param val 当前值
 * @param change 调整量
 * @param min 允许的最小值
 * @param max 允许的最大值
 * @return 调整并限幅后的值
 */
int32_t change_and_limit_int(volatile int32_t val, int32_t change, int32_t min, int32_t max)
{
	val +=change;
	if (val< min)
	{
		val = min;
	}
	else if (val>  max)
	{
		val = max;
	}
	return val;
}



/**
 * @brief 对无符号整数值进行调整并限制在指定范围内(防溢出安全实现)
 * @param val 当前值
 * @param change 调整量(可为负)
 * @param min 允许的最小值
 * @param max 允许的最大值
 * @return 调整并限幅后的值
 */
uint32_t change_and_limit_uint(volatile uint32_t val, int32_t change, uint32_t min, uint32_t max)
{
	if (change < 0 && ( -change  > (val - min)))
	{
		val = min;
	}
	else if (change > 0 && change >  max - val)
	{
		val = max;
	}
	else
	{
		val +=change;
	}
	return val;
}

/**
 * @brief 对无符号整数值进行调整并在指定范围内回绕
 * @param val 当前值
 * @param change 调整量(可为负)
 * @param min 允许的最小值
 * @param max 允许的最大值
 * @return 调整并在范围内回绕后的值
 */
uint32_t change_and_wrap_uint(volatile uint32_t val, int32_t change, uint32_t min, uint32_t max)
{
	if (change  > ((int32_t)max - (int32_t)val))
	{
		val = min;
	}
	else if ((change + (int32_t)val) <  (int32_t)min)
	{
		val = max;
	}
	else
	{
		val +=change;
	}
	return val;
}

/**
 * @brief 将 uint8 值加一并在指定范围内回绕
 * @param ptr 指向待递增值的指针
 * @param min 允许的最小值
 * @param max 允许的最大值
 */
void incr_wrap_uint8(volatile uint8_t* ptr, uint8_t min, uint8_t max )
{
	*ptr = (change_and_wrap_uint(*ptr,+1,min,max))&0xff;
}

/**
 * @brief 将 uint16 值加一并在指定范围内回绕
 * @param ptr 指向待递增值的指针
 * @param min 允许的最小值
 * @param max 允许的最大值
 */
void incr_wrap_uint16(volatile uint16_t* ptr, uint16_t min, uint16_t max )
{
	*ptr = (change_and_wrap_uint(*ptr,+1,min,max))&0xff;
}

/**
 * @brief 将 uint8 值减一并在指定范围内回绕
 * @param ptr 指向待递减值的指针
 * @param min 允许的最小值
 * @param max 允许的最大值
 */
void decr_wrap_uint8(volatile uint8_t* ptr, uint8_t min, uint8_t max )
{
	*ptr = (change_and_wrap_uint(*ptr,-1,min,max))&0xff;
}

/**
 * @brief 将 uint16 值减一并在指定范围内回绕
 * @param ptr 指向待递减值的指针
 * @param min 允许的最小值
 * @param max 允许的最大值
 */
void decr_wrap_uint16(volatile uint16_t* ptr, uint16_t min, uint16_t max )
{
	*ptr = (change_and_wrap_uint(*ptr,-1,min,max))&0xff;
}

/**
 * @brief 判断触摸屏是否被按下
 * @return 触摸屏数据有效(被按下)返回 true
 */
bool is_touchscreen_pressed()
{
	return (ts.tp->state == TP_DATASETS_VALID);	// 触摸屏数据有效
}

/**
 * @brief 判断当前是否使用 VFO B
 * @return 使用 VFO B 返回 true
 */
bool is_vfo_b()
{
	return (ts.vfo_mem_mode & VFO_MEM_MODE_VFO_B) != 0;
}

/**
 * @brief 获取当前激活的 VFO
 * @return 当前激活的 VFO(A 或 B)
 */
vfo_name_t get_active_vfo()
{
    return is_vfo_b()?VFO_B:VFO_A;
}
// FIXME: DSP 相关代码应该放到单独的文件中
/**
 * @brief 判断噪声消隐(NB)功能是否已启用
 * @return 噪声消隐已启用时返回 true(即使显示为"关闭"状态)
 */
bool is_dsp_nb()
{
	return (ts.dsp.active & DSP_NB_ENABLE) != 0;
//	return (ts.nb_setting > 0); // 噪声消隐开启
}

/**
 * @brief 判断噪声消隐(NB)是否处于实际处理状态
 * @return 已启用且设置值表明应进行处理时返回 true
 */
bool is_dsp_nb_active()
{
    return is_dsp_nb() && (ts.dsp.nb_setting > 0);
}

/**
 * @brief 判断数字降噪(NR)功能是否已启用
 * @return NR 已启用返回 true
 */
bool is_dsp_nr()
{
	return (ts.dsp.active & DSP_NR_ENABLE) != 0;
}

/**
 * @brief 判断 AGC 之后的数字降噪(NR)功能是否已启用
 * @return AGC 后 NR 已启用返回 true
 */
bool is_dsp_nr_postagc()
{
	return (ts.dsp.active & DSP_NR_POSTAGC_ENABLE) != 0;
}

/**
 * @brief 判断陷波器功能是否已启用
 * @return 陷波器已启用返回 true
 */
bool is_dsp_notch()
{
	return (ts.dsp.active & DSP_NOTCH_ENABLE) != 0;
}

/**
 * @brief 判断手动陷波器功能是否已启用
 * @return 手动陷波器已启用返回 true
 */
bool is_dsp_mnotch()
{
	return (ts.dsp.active & DSP_MNOTCH_ENABLE) != 0;
}

/**
 * @brief 判断手动峰值(通带)功能是否已启用
 * @return 手动峰值已启用返回 true
 */
bool is_dsp_mpeak()
{
	return (ts.dsp.active & DSP_MPEAK_ENABLE) != 0;
}

#define KEYACTION_NOP    (NULL)				// 按下按键对应的该操作被视为已执行,但实际为空操作
#define KEYACTION_PASS ((void(*)())-1)		// 按下按键对应的该操作被视为不存在,即不上报按键事件已被处理

typedef struct
{
	uint32_t key_code;
	// 使用 KEYACTION_NONE 和 KEYACTION_PASS 来处理空操作和继续传递处理的情况,
	// 参见这些常量的说明注释
	void (*press_func)(); // 检测到按键短按时执行
	void (*hold_func)();  // 检测到按键按住(长按)时执行
} keyaction_descr_t;

typedef struct
{
	const keyaction_descr_t* actions;
	int32_t size;
} keyaction_list_descr_t;


/**
 * @brief 在区域列表及其关联函数中查找匹配的区域并执行相应动作
 * @param tld 指向触摸动作列表描述的指针
 * @param is_long_press 为 true 时执行长按关联函数
 * @return 找到与触摸坐标匹配的区域时返回 true
 */
bool UiDriver_ProcessTouchActions(const touchaction_list_descr_t* tld, bool is_long_press)
{
	bool retval = false;
	if (tld != NULL)
	{
		for (uint32_t idx = 0; idx < tld->size; idx++)
		{
			if (UiDriver_CheckTouchRegion(&tld->actions[idx].region))
			{
			    if (is_long_press)
			    {
			        if (tld->actions[idx].function_long_press != NULL)
			        {
			            (*tld->actions[idx].function_long_press)();
			        }
			    }
			    else
			    {
			        if (tld->actions[idx].function_short_press != NULL)
			        {
			            (*tld->actions[idx].function_short_press)();
			        }
			    }
			    retval = true;
			    break;
			}
		}
	}
	return retval;
}

/**
 * @brief 在键码列表及其关联函数中查找匹配的键码并执行相应动作
 * @param kld 指向按键动作列表描述的指针
 * @return 找到键码匹配并已执行函数(可为"空操作")时返回 true
 */

bool UiDriver_ProcessKeyActions(const keyaction_list_descr_t* kld)
{
	bool retval = false;
	if (kld != NULL)
	{
		for (uint32_t idx = 0; idx < kld->size; idx++)
		{
			if (kld->actions[idx].key_code == ks.button_id)
			{
				void (*func_ptr)() =  ks.press_hold == true ? kld->actions[idx].hold_func:kld->actions[idx].press_func;
				if (func_ptr != KEYACTION_NOP && func_ptr != KEYACTION_PASS)
				{
					(*func_ptr)();
				}
				retval = func_ptr != KEYACTION_PASS;
				break;
			}
		}
	}

	return retval;
}
/**
 * @brief 开始显示消息(清除频谱显示区)
 */
static void UiDriver_DisplayMessageStart()
{
    UiSpectrum_Clear();
}
/**
 * @brief 结束消息显示(恢复被消息覆盖的显示内容)
 */
static void UiDriver_DisplayMessageStop()
{
    if(ts.menu_mode)
    {
        UiMenu_RenderMenu(MENU_RENDER_ONLY);    // 更新菜单显示,菜单显示已被消息覆盖
    }
    else
    {
        UiSpectrum_Init();          // 不在菜单模式,重绘频谱/示波显示
    }
}


/**
 * @brief 重新启动 LCD 熄屏定时器,在所有检测到用户与设备交互的函数中调用
 */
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
/**
 * @brief 处理 LCD 熄屏定时器的定时检查
 */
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

static char ui_txt_msg_buffer[ui_txt_msg_buffer_size];

static int ui_txt_msg_idx= 0;
static bool ui_txt_msg_update = false;


/**
 * @brief 清除文本消息区缓冲区并清空屏幕显示
 */
void UiDriver_TextMsgClear()
{
	uint32_t fillcnt;
	for(fillcnt=0; fillcnt<ts.Layout->TextMsg_buffer_max;fillcnt++)
	{
		ui_txt_msg_buffer[fillcnt]=' ';
	}
	ui_txt_msg_buffer[fillcnt]='\0';

	// FIXME 有更高效的方式来清除屏幕上的空白区域。
    UiLcdHy28_PrintText(ts.Layout->TextMsgLine.x,ts.Layout->TextMsgLine.y, ui_txt_msg_buffer,Yellow,Black,ts.Layout->TextMsg_font);
    ui_txt_msg_idx = 0;
    ui_txt_msg_update = true;
}

/**
 * @brief 若文本消息有更新,则刷新显示
 */
void UiDriver_TextMsgDisplay()
{
    if (ui_txt_msg_update == true)
    {
        ui_txt_msg_update = false;
        if(ui_txt_msg_idx==0)
        {
        	uint32_t fillcnt;
        	for(fillcnt=0; fillcnt<ts.Layout->TextMsg_buffer_max;fillcnt++)
        	{
        		ui_txt_msg_buffer[fillcnt]=' ';
        	}
        	ui_txt_msg_buffer[fillcnt]='\0';
        }

        UiLcdHy28_PrintText(ts.Layout->TextMsgLine.x,ts.Layout->TextMsgLine.y, ui_txt_msg_buffer,Yellow,Black,ts.Layout->TextMsg_font);
    }
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiDriver_TextMsgPutChar(char ch)
{
    if (ch=='\n' || ch == '\r')
    {
        ui_txt_msg_idx=0;
    	ui_txt_msg_buffer[ui_txt_msg_idx] = '\0';
    }
    else if (ui_txt_msg_idx < (ts.Layout->TextMsg_buffer_max))
    {
        ui_txt_msg_idx++;
    	ui_txt_msg_buffer[ui_txt_msg_idx] = '\0'; // 先设置行结束符再添加字符,防止字符串未终止
        ui_txt_msg_buffer[ui_txt_msg_idx-1]=ch; //从左到右填充
    }
    else
    {
        for (int shift_count = 0;shift_count < (ts.Layout->TextMsg_buffer_max-1);shift_count++)
        {
            ui_txt_msg_buffer[shift_count]=ui_txt_msg_buffer[shift_count+1];
        }
        ui_txt_msg_buffer[ts.Layout->TextMsg_buffer_max-1]=ch;
    }
    ui_txt_msg_update = true;
}

/**
 * @brief 向文本消息区输出带尖括号包裹的信号标志
 * @param s 信号标志字符串(取前两个字符)
 */
void UiDriver_TextMsgPutSign(const char *s)
{
	UiDriver_TextMsgPutChar('<');
	UiDriver_TextMsgPutChar(s[0]);
	UiDriver_TextMsgPutChar(s[1]);
	UiDriver_TextMsgPutChar('>');
}

/**
 * @defgroup LEFTBOX_Column 左侧信息框列 (320x240)
 * @brief MCHF 板左侧垂直排列的 4 个信息框
 *
 * LEFTBOX 列包含 4 个统一对齐的信息框：
 * - AGC 框 (y=131): 显示 AGC 状态
 * - DSP 框 (y=145): 显示 DSP 模式 (由 E4 面板管理)
 * - FILTER 框 (y=159): 显示滤波器带宽
 * - DIGMODE 框 (y=188): 显示数字模式
 *
 * 所有框统一参数：
 * - x=0, w=58 (左右对齐)
 * - 垂直间距 1px (上下等距)
 * - 蓝色边框，激活时橙色
 * @{
 */

/**
 * @brief 绘制左侧信息框 (标签 + 数值/文本)
 *
 * 这是 LEFTBOX 列的核心绘制函数，用于显示带标签和数值的信息框。
 * 支持两种布局模式：
 * - MCHF 板：使用预定义的 LEFTBOX_xxx 布局 (320x240)
 * - 其他板：使用 LEFTBOXES_IND 行列布局
 *
 * @param row 框的行号 (MCHF: 0=DSP, 1=FILTER; 其他: 行列索引)
 * @param label 标签文本 (显示在框的上部)
 * @param encoder_active 该框对应的编码器是否处于激活状态
 *                      (激活时：橙色背景，黑色文字)
 * @param text 要显示的文本内容 (显示在框的下部)
 * @param color 文本颜色 (非激活状态)
 * @param clr_val 数值文本的颜色 (text_is_value=true 时使用)
 * @param text_is_value 为 true 时 text 按数值右对齐显示
 *
 * @note MCHF 板布局 (320x240):
 *       - row 0: LEFTBOX_DSP (y=145, h=13) - 由 E4 面板管理
 *       - row 1: LEFTBOX_FILTER (y=159, h=28) - 滤波器带宽
 *
 * @see UiDriver_E4RenderDSPStatus(), UiDriver_DisplayFilter()
 */
static void UiDriver_LeftBoxDisplay(const uint8_t row, const char *label, bool encoder_active,
		const char* text, uint32_t color, uint32_t clr_val, bool text_is_value)
{

	uint32_t label_color = encoder_active?Black:color;

	// 激活元素使用最大可见性配色：橙色背景，黑色文字
	uint32_t bg_color = encoder_active?Orange:Blue;
	uint32_t brdr_color = encoder_active?Orange:Blue;

	uint16_t posX, posY, box_w, box_h;

#ifdef UI_BRD_MCHF
	// MCHF 板使用统一的 LEFTBOX 布局定义
	// 所有框 x=0, w=58，垂直等距排列
	const UiArea_t* box = NULL;
	switch(row)
	{
	case 0: box = &ts.Layout->LEFTBOX_DSP; break;    // DSP 框 (y=145)
	case 1: box = &ts.Layout->LEFTBOX_FILTER; break; // 带宽框 (y=159)
	default: box = &ts.Layout->LEFTBOX_FILTER; break;
	}
	posX = box->x;
	posY = box->y;
	box_w = box->w;
	box_h = box->h;
#else
	// 其他板使用 LEFTBOXES_IND 行列布局
	if(ts.Layout->LEFTBOXES_MODE==MODE_HORIZONTAL)
	{
		posX=ts.Layout->LEFTBOXES_IND.x+ (row * ts.Layout->LEFTBOXES_IND.w);
		posY=ts.Layout->LEFTBOXES_IND.y;
	}
	else
	{
		posX=ts.Layout->LEFTBOXES_IND.x;
		posY=ts.Layout->LEFTBOXES_IND.y + (row * ts.Layout->LEFTBOXES_IND.h);
	}
	box_w = ts.Layout->LEFTBOXES_IND.w;
	box_h = ts.Layout->LEFTBOXES_IND.h;
#endif

	// 绘制外边框 (1px)
	UiLcdHy28_DrawEmptyRect(posX, posY, box_h - 2, box_w - 2, brdr_color);
	// 绘制标签背景并居中显示标签文本
	UiLcdHy28_PrintTextCentered(posX + 1, posY + 1, box_w - 3, label,
			label_color, bg_color, 0);

	// 绘制数值区域背景
	// TODO: 这会引起闪烁,但我现在懒得修
	UiLcdHy28_DrawFullRect(posX + 1, posY + 1 + 12, box_h - 4 - 11, box_w - 3, text_is_value?Black:bg_color);
	if (text_is_value)
	{
		// 数值模式：右对齐显示
		UiLcdHy28_PrintTextRight((posX + box_w - 4), (posY + 1 + ts.Layout->LEFTBOXES_ROW_2ND_OFF), text,
				clr_val, text_is_value?Black:bg_color, 0);
	}
	else
	{
		// 文本模式：居中显示
		UiLcdHy28_PrintTextCentered((posX + 1), (posY + 1 + ts.Layout->LEFTBOXES_ROW_2ND_OFF), box_w - 3, text,
				color, bg_color, 0);
	}

}

/** @} */ // end of LEFTBOX_Column group

/**
 * @brief 切换 LCD 熄屏的"静默"(背光定时关闭)模式
 */
static void UiDriver_LcdBlankingStealthSwitch()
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

/**
 * @brief 显示当前滤波器路径名称
 */
void UiDriver_DisplayFilter()
{
	const char* filter_ptr;

#ifdef UI_BRD_MCHF
	// mcHF/RS-918:BW 键长按进入带宽调节模式时点亮 FILTER 框,
	// 表示 E4 编码器当前只调这个框的带宽。
	// (原方案是 filter_path_change + 第三编码器,但 mcHF 没有 E1~E3,
	//  UiDriver_CheckSingleEncoder() 取代了 ENC1/2/3 的轮询。)
	const bool encoder_active = ui_e4_bw_mode;
#else
	const bool encoder_active = filter_path_change;
#endif
	uint32_t font_clr= encoder_active?Black:White;

	const char *filter_names[2];

	AudioFilter_GetNamesOfFilterPath(ts.filter_path,filter_names);
	if (filter_names[1] != NULL)
	{
		filter_ptr = filter_names[1];
	}
	else
	{
		filter_ptr = " ";
	}

	UiDriver_LeftBoxDisplay(1,filter_names[0],encoder_active,filter_ptr,font_clr, font_clr,false);
}

// TODO: 这部分大部分应该属于射频管理(radio management),而非 UI
/**
 * @brief 在数字模式与模拟模式之间切换
 */
static void UiDriver_ToggleDigitalMode()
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
	UiDriver_UpdateDisplayAfterParamChange();
}

/**
 * @brief 更新本振频率和显示数字,非必要情况下绝不更改本振
 *
 * @param full_update 设为 true 时完整更新所有显示数字
 *
 */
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
#ifdef UI_BRD_MCHF
	// Frequency redraws can erase the marker, especially when SPLIT changes
	// between the large and small layouts. Restore the single E4 marker last.
	UiDriver_E4RenderStatus();
#endif
}

/**
 * @brief 启用或禁用调试信息显示
 * @param enable 为 true 时启用显示
 */
void UiDriver_DebugInfo_DisplayEnable(bool enable)
{

	UiLcdHy28_PrintText(ts.Layout->DEBUG_X,ts.Layout->LOADANDDEBUG_Y,enable?"enabled":"       ",Green,Black,0);

	if (enable == false)
	{
		UiLcdHy28_PrintText(ts.Layout->LOAD_X,ts.Layout->LOADANDDEBUG_Y,"     ",White,Black,0);
	}

	ts.show_debug_info = enable;

}

/**
 * @brief 应用频谱布局参数变更(清空瀑布图并重新初始化频谱)
 */
void UiDriver_SpectrumChangeLayoutParameters()
{
	UiSpectrum_WaterfallClearData();
	AudioDriver_SetProcessingChain(ts.dmod_mode, false);


	if (ts.menu_mode == false)
	{
		UiSpectrum_Init();      // 初始化频谱示波
	}
}



/**
 * @brief 设置功率等级并相应更新显示
 * @param band 指向频段信息的指针
 * @param power_level 功率等级
 */
void UiDriver_HandlePowerLevelChange(const BandInfo* band, uint8_t power_level)
{
	if (RadioManagement_SetPowerLevel(band,power_level))
	{
		UiDriver_DisplayPowerLevel();
		if (ts.menu_mode)
		{
			UiMenu_RenderMenu(MENU_RENDER_ONLY);
		}
	}
}

/**
 * @brief 处理频段按键(按配置决定是否交换频段升/降方向)
 * @param button 被按下的频段按键编号
 */
void UiDriver_HandleBandButtons(uint16_t button)
{

	static const bool BAND_DOWN = false;
	static const bool BAND_UP = true;

	bool buttondirSwap = (ts.flags1 & FLAGS1_SWAP_BAND_BTN)?true:false;

	bool dir;

	if (button == BUTTON_BNDM)
	{
		dir = buttondirSwap ? BAND_UP : BAND_DOWN;
	}
	else
	{
		dir = buttondirSwap ? BAND_DOWN : BAND_UP;
	}

	UiDriver_ChangeBand(dir);
}


/**
 * @brief 初始化 UI 驱动对外公开的状态结构
 */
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


/**
 * @brief 初始化 DSP 模式掩码,确保掩码值有效
 */
static void UiDriver_DspModeMaskInit()
{
    if(mchf_touchscreen.present)
    {
        //防止 DSP 功能掩码出现无效值
        if (ts.dsp.mode_mask == 0 || ts.dsp.mode_mask == 1)
        {
            // 空掩码无效,将其设置为启用所有条目
            ts.dsp.mode_mask = DSP_SWITCH_MODEMASK_ENABLE_DEFAULT;
        }
        else
        {
            // 仅确保 DSP OFF 始终位于列表中
            ts.dsp.mode_mask|=DSP_SWITCH_MODEMASK_ENABLE_DSPOFF;
        }

        ts.dsp.mode_mask&=DSP_SWITCH_MODEMASK_ENABLE_MASK;
    }
    else
    {
        ts.dsp.mode_mask=DSP_SWITCH_MODEMASK_ENABLE_DEFAULT;        //未检测到触摸屏控制器时禁用掩码
    }
}



/**
 * @brief 初始化 UI 驱动模块
 */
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
	bool run_keytest = (UiDriver_LoadSavedConfigurationAtStartup() == false && UiDriver_TouchscreenCalibration() == false);


	if(mchf_touchscreen.present)
	{
		//触摸屏校准测试。
		//除了将校准值与 EEPROM 的空状态(0xff)进行比较外,我们无法用其他方法区分触摸屏未校准的情况。
	    //如果有人有更好的方法,无需深入校准矩阵计算来描述系数允许范围就好了。2018 年 2 月,SP9BSL。
		bool IS_TSCalibrated=0;
		for(int16_t m=0; m<6; m++)
		{
			IS_TSCalibrated|=ts.tp->cal[m]!=0xffffffff;
		}

		UiDriver_StartupScreen_LogIfProblem(IS_TSCalibrated == 0,
				"WARNING:  TOUCHSCREEN NOT CALIBRATED!!!\nRun calibration first!");
	}
	if (ts.special_functions_enabled != 1)
	{
	  UiDriver_StartupScreen_LogIfProblem(AudioDriver_GetTranslateFreq() == 0,
			"WARNING:  Freq. Translation is OFF!!!\nTranslation is STRONGLY recommended!!");
	}

	// 现在执行所有需要在进入测试屏模式"之前"完成的初始化
	uint8_t mirtemp;
	if(ts.flags1 & FLAGS1_REVERSE_X_TOUCHSCREEN)
	{
		mirtemp = 1;
	}
	else
	{
		mirtemp = 0;
	}
	if(ts.flags1 & FLAGS1_REVERSE_Y_TOUCHSCREEN)
	{
		mirtemp += 2;
	}

	UiLcdHy28_TouchscreenInit(mirtemp);

	if (run_keytest)
	{
		UiDriver_KeyTestScreen();
	}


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


/**
 * @brief 绘制底栏 F 按键的标签
 * @param button_num 按键编号(1 起始)
 * @param label 标签文本
 * @param label_color 标签颜色
 */
#define BOTTOM_BAR_LABEL_W (56)
#define POS_BOTTOM_BAR_F1_offset 2
/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiDriver_DrawFButtonLabel(uint8_t button_num, const char* label, uint32_t label_color)
{
	//UiLcdHy28_PrintTextCentered(BOTTOM_BAR_F1_X + (button_num - 1)*(POS_BOTTOM_BAR_BUTTON_W+2), POS_BOTTOM_BAR_F1_Y, BOTTOM_BAR_LABEL_W, label,
	UiLcdHy28_PrintTextCentered(ts.Layout->BOTTOM_BAR.x+POS_BOTTOM_BAR_F1_offset + (button_num - 1)*(ts.Layout->BOTTOM_BAR.w+2), ts.Layout->BOTTOM_BAR.y, BOTTOM_BAR_LABEL_W, label,
			label_color, Black, 0);
}


/**
 * @brief 绘制编码器指示区(标签 + 数值)
 * @param row 行号
 * @param column 列号
 * @param label 标签文本
 * @param encoder_active 编码器是否处于激活状态
 * @param temp 要显示的数值文本
 * @param color 数值文本颜色
 */
void UiDriver_EncoderDisplay(const uint8_t row, const uint8_t column, const char *label, bool encoder_active,
		const char temp[5], uint32_t color)
{

	uint32_t label_color = encoder_active?Black:Grey1;

	// 激活元素的最大可见性
	uint32_t bg_color = encoder_active?Orange:Grey;
	uint32_t brdr_color = encoder_active?Orange:Grey;

	if(ts.Layout->ENCODER_MODE==MODE_HORIZONTAL)
	{
		UiLcdHy28_DrawEmptyRect(ts.Layout->ENCODER_IND.x + ENC_COL_W *2 * column + row *ENC_COL_W+column*Xspacing, ts.Layout->ENCODER_IND.y , ENC_ROW_H - 2, ENC_COL_W - 2, brdr_color);
		UiLcdHy28_PrintTextCentered((ts.Layout->ENCODER_IND.x + 1 + ENC_COL_W * 2 * column + row *ENC_COL_W+column*Xspacing), (ts.Layout->ENCODER_IND.y + 1),ENC_COL_W - 3, label,
				label_color, bg_color, 0);
		UiLcdHy28_PrintTextRight((ts.Layout->ENCODER_IND.x + ENC_COL_W - 4 + ENC_COL_W * 2 * column+ row *ENC_COL_W+column*Xspacing), (ts.Layout->ENCODER_IND.y + 1 + ENC_ROW_2ND_OFF), temp,
				color, Black, 0);
	}
	else
	{
		UiLcdHy28_DrawEmptyRect(ts.Layout->ENCODER_IND.x + ENC_COL_W * column, ts.Layout->ENCODER_IND.y + row * ENC_ROW_H, ENC_ROW_H - 2, ENC_COL_W - 2, brdr_color);
		UiLcdHy28_PrintTextCentered((ts.Layout->ENCODER_IND.x + 1 + ENC_COL_W * column), (ts.Layout->ENCODER_IND.y + 1 + row * ENC_ROW_H),ENC_COL_W - 3, label,
				label_color, bg_color, 0);
		UiLcdHy28_PrintTextRight((ts.Layout->ENCODER_IND.x + ENC_COL_W - 4 + ENC_COL_W * column), (ts.Layout->ENCODER_IND.y + 1 + row * ENC_ROW_H + ENC_ROW_2ND_OFF), temp,
				color, Black, 0);
	}

}


/**
 * @brief 根据宏内容起始部分更新宏按键的标签
 * @param macro_idx 宏索引
 */
static void UiDriver_UpdateMacroKeyerLabel(int8_t macro_idx)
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
 * @brief 获取宏按键(电键记忆按键)的标签文本和颜色
 * @param macro_idx 宏按键索引
 * @param cap_p 输出标签文本指针
 * @param color_p 输出颜色指针
 * @return 宏按键功能激活时返回 true
 */
bool UiDriver_DisplayMacroKeyerLabel(int8_t macro_idx, const char** cap_p, uint32_t* color_p)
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
            UiDriver_UpdateMacroKeyerLabel(macro_idx);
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


/**
 * @brief 显示 F1 按键标签(菜单/退出或宏按键)
 */
void UiDriver_DisplayFButton_F1MenuExit()
{
	const char* cap;
	uint32_t color;

	if (UiDriver_DisplayMacroKeyerLabel(KEYER_BUTTON_1, &cap, &color) == false)
	{
		if (!ts.menu_var_changed)
		{

			if (ts.menu_mode)
			{
				cap = "EXIT";
				color = Yellow;
			}
			else
			{
				cap = "MENU";
				color = White;
			}
		}
		else
		{
			cap = ts.menu_mode?"EXIT *":"MENU *";
			color = Orange;
		}
	}
	UiDriver_DrawFButtonLabel(1, cap, color);
}



/**
 * @brief 显示 F2 按键标签(SNAP 或宏按键)
 */
static void UiDriver_DisplayFButton_F2SnapMeter()
{
	const char* cap;
	uint32_t color;

	if (UiDriver_DisplayMacroKeyerLabel(KEYER_BUTTON_2, &cap, &color) == false)
	{

		cap = "SNAP";
		color = White;    // 是 - 用颜色指示
//		color = White;
//		cap = "METER"(表头)
	}
	UiDriver_DrawFButtonLabel(2,cap,color);
}





/**
 * @brief 显示 F3 按键标签(MEM/SPLIT 或宏按键)
 */
static void UiDriver_FButton_F3MemSplit()
{
	const char* cap;
	uint32_t color;

	if (UiDriver_DisplayMacroKeyerLabel(KEYER_BUTTON_3, &cap, &color) == false)
	{
		if (ts.vfo_mem_flag)            // 当前是否处于 VFO 模式?
		{
			cap = "MEM";
			color = White;    // 是 - 用颜色指示
		}
		else
		{
			color = is_splitmode() ?
					SPLIT_ACTIVE_COLOUR : SPLIT_INACTIVE_COLOUR;
			cap = "SPLIT";
		}
	}
	UiDriver_DrawFButtonLabel(3, cap, color);
}



/**
 * @brief 显示 F4 按键标签(当前激活的 VFO 或宏按键的删除键)
 */
static inline void UiDriver_FButton_F4ActiveVFO()
{
	const char* cap;
	if (ts.keyer_mode.active)
	{
		cap = " "; //FIXME 此处将来会是 DEL(删除)
	}
	else
	{
		cap = is_vfo_b() ? "VFO B" : "VFO A";
	}
	UiDriver_DrawFButtonLabel(4, cap, White);
}


/**
 * @brief 显示 F5 按键标签(TUNE 调谐或 TXRX 切换)
 */
static inline void UiDriver_FButton_F5Tune()
{
	const char* cap;

	uint32_t color = RadioManagement_IsTxDisabled() ? Grey1 : (ts.tune ? Red : White);
	if (ts.keyer_mode.active)
	{
		cap = ts.buffered_tx ? "TXRX B" : "TXRX U";
	}
	else
	{
		cap = "TUNE";
	}
	UiDriver_DrawFButtonLabel(5, cap, color);
}



/**
 * @brief 以简单数值形式绘制编码器指示区
 * @param column 列号
 * @param row 行号
 * @param label 标签文本
 * @param encoder_active 编码器是否处于激活状态
 * @param value 要显示的数值
 */
void UiDriver_EncoderDisplaySimple(const uint8_t column, const uint8_t row, const char *label, bool encoder_active,
		ulong value)
{

	char temp[5];
	uint32_t color = encoder_active?White:Grey;

	snprintf(temp,5," %2lu",value);
	UiDriver_EncoderDisplay(column, row, label, encoder_active,
			temp, color);
}


/**
 * @brief 显示异频(SPLIT)模式下的 RX/TX 频率标签
 */
void UiDriver_DisplaySplitFreqLabels()
{
	// 是否处于异频(SPLIT)模式?
	const char *split_rx, *split_tx;
	if (!(is_vfo_b()))
	{
		split_rx = "(A) RX>";  // 放置接收频率的识别标记
		split_tx = "(B) TX>";  // 放置发射频率的识别标记
	}
	else
	{
		split_rx = "(B) RX>";  // 放置接收频率的识别标记
		split_tx = "(A) TX>";  // 放置发射频率的识别标记
	}
	UiLcdHy28_PrintText(ts.Layout->TUNE_SPLIT_MARKER_X - (SMALL_FONT_WIDTH * 5),
			ts.Layout->TUNE_FREQ.y, split_rx, RX_Grey, Black,
			0);  // 放置接收频率的识别标记
	UiLcdHy28_PrintText(ts.Layout->TUNE_SPLIT_MARKER_X - (SMALL_FONT_WIDTH * 5),
			ts.Layout->TUNE_SPLIT_FREQ_Y_TX, split_tx, TX_Grey, Black,
			0);  // 放置发射频率的识别标记
}


/**
 * @brief 将当前 VFO 的频率与模式复制到另一个 VFO
 */
void UiAction_CopyVfoAB()
{
	// 根据情况将 VFO A = VFO B 或 VFO B = VFO A
	VfoReg* vfo_store = &vfo[is_vfo_b()? VFO_A : VFO_B].band[ts.band->band_mode];

	vfo_store->dial_value = df.tune_new;
	vfo_store->decod_mode = ts.dmod_mode;                   // 将当前激活 VFO 的设置复制到另一个 VFO
	vfo_store->digital_mode = ts.digital_mode;

	UiDriver_FrequencyUpdateLOandDisplay(true);

	if (ts.menu_mode == false)
	{
		UiSpectrum_Clear();          // 清除频谱示波下方的显示内容
		UiLcdHy28_PrintText(80,160,is_vfo_b()?"VFO B -> VFO A":"VFO A -> VFO B",Cyan,Black,1);
		HAL_Delay(3000);
		UiSpectrum_Init();           // 初始化频谱示波
	}
}


/**
 * @brief 在 VFO A 与 VFO B 之间切换
 */
void UiAction_ToggleVfoAB()
{

	uint32_t old_dmod_mode = ts.dmod_mode;

	/**
	 * @warning - 下面的两个函数在最后都调用了同一个函数
	 * -> RadioManagement_SetDemodMode(),
	 * 因此应进行一些重构,以更集中的方式更好地处理模式切换...
	 */
	RadioManagement_ToggleVfoAB();
	UiDriver_SetDemodMode( ts.dmod_mode );

	UiDriver_FButton_F4ActiveVFO();

	// 执行频率/显示更新
	if(is_splitmode())      // 是否处于异频(SPLIT)模式?
	{
		UiDriver_DisplaySplitFreqLabels();
	}

	// 如有需要则更改解码模式
	if(ts.dmod_mode != old_dmod_mode)
	{
		UiDriver_UpdateDisplayAfterParamChange();
	}
	else
	{
		UiDriver_FrequencyUpdateLOandDisplay(true);
	}
}


/**
 * @brief 设置异频(SPLIT)模式
 * @param mode_active 为 true 时启用异频模式
 */
void UiDriver_SetSplitMode(bool mode_active)
{
	if(mode_active)      // 是否要启用异频(SPLIT)模式?
	{
		ts.vfo_mem_mode |= VFO_MEM_MODE_SPLIT;      // 是 - 置位最高位以激活 SPLIT
	}
	else // 不处于异频(SPLIT)模式?
	{
		ts.vfo_mem_mode &= ~VFO_MEM_MODE_SPLIT; // 是 - 清除最高位以关闭 SPLIT
	}
	UiDriver_CreateMainFreqDisplay();      //
	UiDriver_FrequencyUpdateLOandDisplay(true);
}

/**
 * @brief 刷新三个编码器的显示
 */
void UiDriver_RefreshEncoderDisplay()
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
#else
	UiDriver_DisplayEncoderOneMode();
	UiDriver_DisplayEncoderTwoMode();
	UiDriver_DisplayEncoderThreeMode();
#endif
}

/**
 * @brief 判断解调模式是否发生了变化(包括数字模式的变化)
 * @return 解调模式或数字模式发生变化时返回 true
 */
bool UiDriver_IsDemodModeChange()
{
	bool retval = (ts.dmod_mode != ui_driver_state.dmod_mode);
	retval |= ts.dmod_mode == DEMOD_DIGI && ts.digital_mode != ui_driver_state.digital_mode;

	return retval;
}

/**
 * @brief 在切换到下一个模式之前清除模式相关的 UI 元素
 * @param dmod_mode 待清除的解调模式
 * @param digital_mode 待清除的数字模式
 */
void UiDriver_ModeSpecificDisplayClear(uint8_t dmod_mode, uint8_t digital_mode)
{
	switch(dmod_mode)
	{
	case DEMOD_CW:
		UiDriver_TextMsgClear();
		CwDecoder_WpmDisplayClearOrPrepare(false);
		UiSpectrum_InitCwSnapDisplay(false);
		break;
	case DEMOD_DIGI:
	{
		switch(digital_mode)
		{
#ifdef USE_FREEDV
		case DigitalMode_FreeDV:
			FreeDv_DisplayClear();
			break;
#endif
		case DigitalMode_RTTY:
		case DigitalMode_BPSK:
			UiDriver_TextMsgClear();
			UiSpectrum_InitCwSnapDisplay(false);
			break;
		default:
			break;
		}
	}
	break;
	case DEMOD_AM:
	case DEMOD_SAM:
		UiSpectrum_InitCwSnapDisplay(false);
	break;

	default:
		break;
	}
}

/**
 * @brief 为运行指定模式准备模式相关的 UI 元素
 * @param dmod_mode 解调模式
 * @param digital_mode 数字模式
 */
void UiDriver_ModeSpecificDisplayPrepare(uint8_t dmod_mode, uint8_t digital_mode)
{
	switch(dmod_mode)
	{
	case DEMOD_CW:
	    if (ts.cw_decoder_enable == true)
	    {
	        CwDecoder_WpmDisplayClearOrPrepare(true);
	    }
	    if(cw_decoder_config.snap_enable == true && ts.dmod_mode == DEMOD_CW)
	    {
	    	UiSpectrum_InitCwSnapDisplay(true);
	    }
		break;
	case DEMOD_DIGI:
	{
		switch(digital_mode)
		{
#ifdef USE_FREEDV
		case DigitalMode_FreeDV:
			FreeDv_DisplayPrepare();
			break;
#endif
		case DigitalMode_RTTY:
		case DigitalMode_BPSK:
			UiDriver_TextMsgClear();
		    if(cw_decoder_config.snap_enable == true)
		    {
		    	UiSpectrum_InitCwSnapDisplay(true);
		    }
			break;
		default:
			break;
		}
	}
	break;
	case DEMOD_AM:
	case DEMOD_SAM:
	    if(cw_decoder_config.snap_enable == true)
	    {
	    	UiSpectrum_InitCwSnapDisplay(true);
	    }
	break;

	default:
		break;
	}
}


/**
 * @brief 参数变更后更新与解调模式相关的显示
 */
void UiDriver_UpdateDemodSpecificDisplayAfterParamChange()
{
    // 清除旧模式特定的显示内容
    UiDriver_ModeSpecificDisplayClear(ui_driver_state.dmod_mode,ui_driver_state.digital_mode);
    // 准备新模式中使用的模式相关 UI 元素
    UiDriver_ModeSpecificDisplayPrepare(ts.dmod_mode,ts.digital_mode);
    ui_driver_state.dmod_mode = ts.dmod_mode;
    ui_driver_state.digital_mode = ts.digital_mode;
}


/**
 * @brief 修改频率、解调模式等工作参数"之后"应调用的函数。
 * 它会确保更新显示,并在尚未调谐到新频率时调谐到新频率。
 */
void UiDriver_UpdateDisplayAfterParamChange()
{
    // TODO 也许应该拆分此函数,在执行通用处理"之前"进行清除,
    // 之后再做准备,但目前这种方式也能工作
	if (UiDriver_IsDemodModeChange())
	{
	    UiDriver_UpdateDemodSpecificDisplayAfterParamChange();
	}

	// 以下是始终存在的 UI 元素
	UiDriver_FrequencyUpdateLOandDisplay(false);   // 不检查编码器,更新频率显示

	UiDriver_DisplayDemodMode();

	UiDriver_DisplayMemoryLabel();

	UiDriver_DisplayFilter();    // 确保屏幕上的数字带宽指示已更新

	UiSpectrum_DisplayFilterBW();  // 更新屏幕上的滤波器带宽指示(图形化)

	UiDriver_RefreshEncoderDisplay();

	if(ts.menu_mode)    // 是否处于菜单模式?
	{
		UiMenu_RenderMenu(MENU_RENDER_ONLY);    // 是,切换模式时更新显示
	}

	UiVk_Redraw();			//调用虚拟键盘(用于刷新)
}
//
//
/**
 * @brief 按住步进按键时的临时步进大小选择
 * @param is_up 0=减小步进大小, 1=增大步进大小
 */
static void UiDriver_PressHoldStep(uchar is_up)
{
	ulong	minus_idx, plus_idx;

	switch(df.selected_idx)	 		// 根据当前步进大小选择合适的"备用"步进大小
	{
	case T_STEP_1HZ_IDX:	// 1Hz 步进
	case T_STEP_10HZ_IDX:	// 10Hz 步进
		minus_idx = T_STEP_1HZ_IDX;		// 使用 1 Hz 作为小步进
		plus_idx = T_STEP_1KHZ_IDX;		// 使用 1 kHz 作为大步进
		break;
	case T_STEP_100HZ_IDX:	// 100Hz 步进
		minus_idx = T_STEP_10HZ_IDX;		// 使用 10 Hz 作为小步进
		plus_idx = T_STEP_1KHZ_IDX;		// 使用 1 kHz 作为大步进
		break;
	case T_STEP_10KHZ_IDX:	// 10 kHz 步进
	case T_STEP_100KHZ_IDX:	// 100 kHz 步进
		minus_idx = T_STEP_100HZ_IDX;	// 使用 100 Hz 作为小步进
		plus_idx = T_STEP_100KHZ_IDX;	// 使用 100 kHz 作为大步进
		break;
	case T_STEP_1KHZ_IDX:	// 1 kHz 步进
	default:
		minus_idx = T_STEP_10HZ_IDX;	// 使用 10 Hz 作为小步进
		plus_idx = T_STEP_10KHZ_IDX;	// 使用 10 kHz 作为大步进
		break;
	}

	if(!is_up)	 		// 临时减小步进大小
	{
		ts.tune_step = STEP_PRESS_MINUS;
		ts.tune_step_idx_holder = df.selected_idx;
		if(df.selected_idx)
			df.tuning_step	= tune_steps[minus_idx];
		df.selected_idx = minus_idx;
	}
	else	 			// 临时增大步进大小
	{
		ts.tune_step = STEP_PRESS_PLUS;
		ts.tune_step_idx_holder = df.selected_idx;
		df.tuning_step	= tune_steps[plus_idx];
		df.selected_idx = plus_idx;
	}
	//
	UiDriver_DisplayFreqStepSize();		// 更新显示
}


/**
 * @brief 显示当前解调模式
 */
void UiDriver_DisplayDemodMode()
{
	// 清除控件
	char* txt = "???";
	uint16_t clr_fg = White,clr_bg = Blue;

	// 创建解码模式(USB/LSB/AM/FM/CW)
	switch(ts.dmod_mode)
	{
	case DEMOD_USB:
		txt = "USB";
		break;
	case DEMOD_LSB:
		txt = "LSB";
		break;
	case DEMOD_SAM:
		if(ads.sam_sideband == SAM_SIDEBAND_LSB)
		{
			txt = "SAM-L";
		}
		else if (ads.sam_sideband == SAM_SIDEBAND_USB)
		{
			txt = "SAM-U";
		}
#ifdef USE_TWO_CHANNEL_AUDIO
		else if (ads.sam_sideband == SAM_SIDEBAND_STEREO)
		{
			txt = "SAM-S";
		}
#endif
		else
		{
			txt = "SAM";
		}
		break;
	case DEMOD_AM:
		txt = "AM";
		break;
	case DEMOD_FM:
		txt = RadioManagement_FmDevIs5khz() ? "FM-W" : "FM-N";
		{
			if(ts.txrx_mode == TRX_MODE_RX)
			{
				if(ads.fm_conf.squelched == false)
				{
					// 音频是否未被静噪?
					if((ads.fm_conf.subaudible_tone_detected) && (ts.fm_subaudible_tone_det_select))
					{
						// 亚音频解码是否启用且正在检测到音调?
						clr_fg =  Black;
						clr_bg = Red2;	// 未静噪、音频通过 - 改变颜色!
					}
					else  	// 音调解码器已禁用 - 仅静噪
					{
						clr_fg = Black;
						clr_bg = White;	// 未静噪、音频通过 - 改变颜色,但与音调检测时不同
					}
				}
			}
			else if(ts.txrx_mode == TRX_MODE_TX)	 	// 处于发射模式?
			{
				if(ads.fm_conf.tone_burst_active)	 		// 是 - 亚音突发是否激活?
				{
					clr_fg = Black;
					clr_bg = Yellow;	// 是,将"FM"显示为黄色
				}
			}
			break;
		}
	case DEMOD_CW:
		txt = ts.cw_lsb?"CW-L":"CW-U";
		break;
	case DEMOD_DIGI:
		switch(ts.digital_mode)
		{
		case DigitalMode_RTTY:
			txt = ts.digi_lsb?"RT-L":"RT-U";
			break;
		case DigitalMode_BPSK:
			txt = ts.digi_lsb?"PSK-L":"PSK-U";
			break;
		default:
			txt = ts.digi_lsb?"DI-L":"DI-U";
		}
		break;
#ifdef USE_TWO_CHANNEL_AUDIO
	case DEMOD_IQ:
		txt = "IQ-S";
		break;
	case DEMOD_SSBSTEREO:
		txt = "SSB-S";
		break;
#endif
		default:
			break;
	}
	UiLcdHy28_PrintTextCentered(ts.Layout->DEMOD_MODE_MASK.x,ts.Layout->DEMOD_MODE_MASK.y,ts.Layout->DEMOD_MODE_MASK.w,txt,clr_fg,clr_bg,0);

#ifdef UI_BRD_MCHF
	// 本框的填充范围到 x=156(PrintTextCentered 会补齐左右两侧背景),
	// 与 E4 状态文字框 (x=151..238, y=79..93) 重叠 6 像素 —— 这是 320x240
	// 布局既有的冲突。上面这一画会啃掉 "TUN 100 kHz" 左边 6 像素。
	//
	// 原先靠"状态文字每 10ms 被重画一次"自愈;现在状态框做了去重(文字没变就不重画),
	// 所以必须在这里立刻补画一次,让"文字可读"优先于"蓝框背景完整的 6 个像素"。
	// 这也是唯一会画进状态框的其它元素,所以修复点就放在这里,不做全局广播。
	UiDriver_E4RenderStatus();
#endif

	UiDriver_DisplayModulationType();
}

/**
 * @brief 以可视化方式指示调谐旋钮所选的步进大小。
 * 本函数在频率中相应数字下方画一条线。
 * 本函数与频率数字显示代码紧密耦合。
 */
void UiDriver_DisplayFreqStepSize()
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderStatus();
	return;
#endif

	static	bool	step_line = 0;	// 用于指示步进指示线的存在

	const uint16_t font_width = is_splitmode()?SMALL_FONT_WIDTH:LARGE_FONT_WIDTH;
    const uint16_t x_pos = is_splitmode()?ts.Layout->TUNE_SPLIT_FREQ_X:ts.Layout->TUNE_FREQ.x;
    const uint16_t x_right = x_pos + (9* font_width);
	const uint32_t color = ts.tune_step?Cyan:White;		// 这是否为按住产生的"临时"步进大小?
	const uint32_t stepsize_background = (ts.flags1 & FLAGS1_DYN_TUNE_ENABLE)?Blue:Black;
	// 动态调谐激活 -> 是,显示在 Grey3 上

	if(step_line)	 	// 如果曾画过指示步进大小的下划线,则将其移除
	{
        const int32_t space_l = 3*(LARGE_FONT_WIDTH * 3 + LARGE_FONT_WIDTH/2); //3 个数字加半宽的小数点
        const int32_t space_s = 3*(SMALL_FONT_WIDTH * 3 + SMALL_FONT_WIDTH/2); //3 个数字加半宽的小数点

		UiLcdHy28_DrawStraightLineDouble(ts.Layout->TUNE_FREQ.x,(ts.Layout->TUNE_FREQ.y + 24),space_l,LCD_DIR_HORIZONTAL,Black);
		UiLcdHy28_DrawStraightLineDouble(ts.Layout->TUNE_SPLIT_FREQ_X,(ts.Layout->TUNE_FREQ.y + 24),space_s,LCD_DIR_HORIZONTAL,Black);
	}

	// 清空旧的步进大小
	// UiLcdHy28_DrawFullRect(POS_TUNE_STEP_X,POS_TUNE_STEP_Y-1,POS_TUNE_STEP_MASK_H,POS_TUNE_STEP_MASK_W,stepsize_background);

	char step_name[10];
	// 我知道下面的代码绝不可能赢得最易读代码奖,
	// 但它能够以还算合理的方式显示任意频率步进。
	// kHz/MHz 时只显示整 kHz/MHz,不显示小数部分。
	// 显示小数部分需要更多编码,目前尚无必要
	const int32_t pow10 = log10f(df.tuning_step);
	const int32_t digit_group = pow10/3;
	const int32_t digit_idx = pow10%3;

	const char* stepUnitPrefix[] = { "","k","M","G","T"};
	snprintf(step_name,10,"%d%sHz",(int)(df.tuning_step/exp10((digit_group)*3)), stepUnitPrefix[digit_group]);

	UiLcdHy28_PrintTextCentered(ts.Layout->TUNE_STEP.x,ts.Layout->TUNE_STEP.y,ts.Layout->TUNE_STEP.w,step_name,color,stepsize_background,0);

	if((ts.freq_step_config & FREQ_STEP_SHOW_MARKER) && pow10 < MAX_DIGITS)          // 是否启用频率步进标记线?
	{

	    const int32_t group_space = (font_width * 3) + font_width/2; //3 个数字加半宽的小数点

	    const uint32_t line_pos =  x_right -  digit_idx * font_width - (digit_group * group_space);

	    UiLcdHy28_DrawStraightLineDouble(line_pos, (ts.Layout->TUNE_FREQ.y + 24),font_width,LCD_DIR_HORIZONTAL,White);
	    step_line = 1;	// 指示已在步进大小下方画过线
	}
	else	// 标记线未启用
	{
	    step_line = 0;	// 之后无需擦除"步进大小"标记线
	}
}


typedef struct
{
	uint32_t start;
	uint32_t end;
	const char* name;
} BandGenInfo;

const BandGenInfo bandGenInfo[] =
{
		{150000, 285000, "LW" },
		{525000, 1605000, "MW" },
		{2300000, 2495000, "120m" },
		{3200000, 3400000, "90m" },
		{3900000, 4000000, "75m" },
		{4750000, 5060000, "60m" },
		{5950000, 6200000, "49m" },
		{7300000, 7350000, "41m" },
		{9400000, 9900000, "31m" },
		{11600000, 12100000, "25m" },
		{13570000, 13870000, "22m" },
		{15100000, 15800000, "19m" },
		{17480000, 17900000, "16m" },
		{18900000, 19020000, "15m" },
		{21450000, 21750000, "13m" },
		{25670000, 26100000, "11m" },
		{26965000, 27405000, "11m" },
		{ 0,  0,             "Gen" }
};


/**
 * @brief 显示当前频段内存/频段的标签
 */
static void UiDriver_DisplayMemoryLabel()
{
	char txt[12];
	uint32_t col = White;
	// 增量刷新缓存要求内容确定:下面两个分支必然有一个会填满 txt,
	// 但仍先置空,避免任何情况下把未初始化内容缓存下来。
	txt[0] = '\0';
	if (ts.band->band_mode < MAX_BAND_NUM && ts.cat_band_index == 255)
	{

#ifdef USE_MEMORY_MODE
	    // 启用所有频段内存,不使用频段名称
        snprintf(txt,12,"Mem%02d   ", ts.band->band_mode);
#else
        // 每个内存有其指定的频段,将其用作频段
        snprintf(txt,12,"Bnd%s   ", ts.band->name);
#endif
	}
	if (ts.cat_band_index != 255)		// 由于"CAT 运行在沙箱中",没有激活的频段存储位置
	{
		snprintf(txt,12,"  CAT   ");
	}
	txt[8]='\0'; // "Bnd" + 4 位数字 + "m" = 最多 8 个字符。确保字符串长度不会超过该值。

	// 标签内容只由 ts.band / ts.cat_band_index 决定,换波段才会变;
	// 但本函数在调谐期间会被 100Hz 调用,每次重画 8 个字符(约 768 像素
	// ≈ 1.2ms 的 SPI 时间)。内容与颜色都没变就直接返回,不碰屏幕。
	// 该单元格(320x240 下 x=253..316, y=64..75)与其它元素互不重叠,核对过:
	// 同一行的 PW_IND(x=116..157)、dBm 单元格(x=161..240)都在它左边;
	// 上方 S 表只到 y=58,下方副频率/DEMOD/E4 状态框都从 y=79 起。
	// 因此"不重画"不会让别处画上去的内容残留。
	if (ui_memlabel_valid && ui_memlabel_clr == col && strcmp(ui_memlabel_text, txt) == 0)
	{
		return;
	}
	UiLcdHy28_PrintText(ts.Layout->MEMORYLABEL.x,  ts.Layout->MEMORYLABEL.y,txt,col,Black,0);
	snprintf(ui_memlabel_text, sizeof(ui_memlabel_text), "%s", txt);
	ui_memlabel_clr = col;
	ui_memlabel_valid = true;
}

/**
 * @brief 显示当前所选频段的业余或广播频段名称
 * @param band 频段信息,最后一个频段 id 为 BAND_MODE_GEN,表示业余频段以外的所有频段
 */
static void UiDriver_DisplayBand(const BandInfo* band)
{

	if (band != NULL)
	{
	    const char* bandName;
	    bool print_bc_name = true;

		uint16_t col = Orange; // 非广播频段的默认颜色

		// 仅当我们不在业余频段内时,才检查广播频段的名称
		if (RadioManagement_IsGenericBand(band))
		{
		    int idx;
			for (idx = 0; bandGenInfo[idx].start !=0; idx++)
			{
				if (df.tune_old >= bandGenInfo[idx].start && df.tune_old < bandGenInfo[idx].end)
				{
					break; // 找到匹配
				}
			}

			if (bandGenInfo[idx].start !=0)
			{
				// 如果频率位于广播频段内,以黄色显示广播频段名称
				col = Yellow;
			}

			if  (bandGenInfo[idx].start == 26965000)
			{
				col = Blue;		// CB(民用)无线电 == 蓝色
			}

			if (idx == ts.bc_band)
			{
				print_bc_name = false;
			}

			ts.bc_band =idx;

			bandName = bandGenInfo[idx].name;
		}
		else
		{
			print_bc_name = true;
			bandName = band->name;
			ts.bc_band = 0xff;
		}
		if (print_bc_name)
		{
			UiLcdHy28_DrawFullRect(ts.Layout->BAND_MODE_MASK.x,ts.Layout->BAND_MODE_MASK.y,ts.Layout->BAND_MODE_MASK.h,ts.Layout->BAND_MODE_MASK.w,Black);
			UiLcdHy28_PrintTextRight(ts.Layout->BAND_MODE.x + 5*8,ts.Layout->BAND_MODE.y,bandName,col,Black,0);
		}
	}
}

/**
 * @brief 创建(绘制)主频率显示区
 */
static void UiDriver_CreateMainFreqDisplay()
{
    // TODO: 调整 ts.Layout->TUNE_FREQ.x 以匹配 10 位数字显示方案,可简化代码
    const uint16_t font_width = LARGE_FONT_WIDTH;
    const uint16_t x_right = ts.Layout->TUNE_FREQ.x + (9* font_width);
    const int32_t group_space = (font_width * 3) + font_width/2; //3 个数字加半宽的小数点
    const uint32_t box_width =  font_width + (3 * group_space); // 3 x 每组 3 个数字加小数点 + 1 x 单个数字 == 10 位数字

    UiLcdHy28_DrawFullRect(x_right - box_width,ts.Layout->TUNE_FREQ.y,24, box_width, Black);
    // 清空大数字频率显示区,该区也是异频(SPLIT)模式的最大显示区域

    // 这一整条频率数字带刚刚被抹黑,频率数字缓存必须失效。
    // 最容易漏掉的场景:退出 SPLIT 时,大字区被小字数字和 "(A) RX>" 之类
    // 的标签覆盖过,若不强制整块重画,大字会因为"内容没变"而永远不回来。
    UiDriver_InvalidateDisplayCaches();

    UiDriver_FButton_F3MemSplit();
	if((is_splitmode()))	 	// 是否处于异频(SPLIT)模式?
	{
		UiDriver_DisplaySplitFreqLabels();
	}
	UiDriver_DisplayFreqStepSize();
}

//
/**
 * @brief 根据解码模式创建功能按键(F1-F5)
 * @param full_repaint 为 true 时完整重绘
 */
static void UiDriver_CreateFunctionButtons(bool full_repaint)
{
	// 创建底栏
	if(full_repaint)
	{
		for (int i = 0; i < 5; i++)
		{
			UiLcdHy28_DrawBottomButton((ts.Layout->BOTTOM_BAR.x + (ts.Layout->BOTTOM_BAR.w+1)*i),(ts.Layout->BOTTOM_BAR.y - 4),ts.Layout->BOTTOM_BAR.h,ts.Layout->BOTTOM_BAR.w,Grey);
		}
	}

	// F1 按键
	UiDriver_DisplayFButton_F1MenuExit();

	// F2 按键
	UiDriver_DisplayFButton_F2SnapMeter();

	// F3 按键
	UiDriver_FButton_F3MemSplit();

	// F4 按键
	UiDriver_FButton_F4ActiveVFO();

	// F5 按键
	UiDriver_FButton_F5Tune();
}


/**
 * @brief 设置频谱显示模式
 * @param mode 频谱模式(空白/瀑布图/示波/双显)
 */
void UiDriver_SetSpectrumMode(SpectrumMode_t mode)
{
    ts.flags1 = (ts.flags1 & ~(FLAGS1_SCOPE_ENABLED | FLAGS1_WFALL_ENABLED)) |(mode << 7);
}

/**
 * @brief 获取当前频谱显示模式
 * @return 当前频谱模式
 */
SpectrumMode_t UiDriver_GetSpectrumMode()
{
    return (ts.flags1 & (FLAGS1_SCOPE_ENABLED | FLAGS1_WFALL_ENABLED))  >> 7;
}

//
/**
 * @brief 创建(绘制)主界面桌面(频率、功能按键、表头、频谱等全部 UI 元素)
 */
static void UiDriver_CreateDesktop()
{
	// 关闭背光 - 隐藏启动徽标
	UiLcdHy28_BacklightEnable(false);

	// 清屏
	UiLcdHy28_LcdClear(Black);

	// 屏幕刚被整体清空,所有增量刷新缓存必须失效,否则频率数字、内存标签、
	// E4 状态框会因为"内容和缓存一样"而跳过重画,停在空白上。
	// 开机画面、按键测试、触摸校准最终都汇聚到本函数,所以这里是唯一需要的入口。
	UiDriver_InvalidateDisplayCaches();

	// 频率
	UiDriver_CreateMainFreqDisplay();

	// 功能按键
	UiDriver_CreateFunctionButtons(true);

	// S 表
	UiDriver_CreateMeters();

	if (UiDriver_GetSpectrumMode() == SPECTRUM_BLANK)
	{
	    UiDriver_SetSpectrumMode(SPECTRUM_DUAL);
	}

	//UiSpectrum_GetSpectrumGraticule()->y=ts.graticulePowerupYpos;
	// 频谱示波
	UiSpectrum_Init();
	//*(volatile uint32_t*)(0x20000000 + 0x0002FFFC) = 123;


	UiDriver_RefreshEncoderDisplay();

	// 功率等级
	UiDriver_DisplayPowerLevel();


	UiDriver_CreateVoltageDisplay();

	UiDriver_CreateTemperatureDisplay();

	// 设置正确的频率
	UiDriver_FrequencyUpdateLOandDisplay(true);

	UiDriver_UpdateDisplayAfterParamChange();

	// 打开背光 - 仅在所有内容绘制完成后
	UiLcdHy28_BacklightEnable(true);
}



/**
 * @brief 绘制 S 表的一部分(顶部刻度线)
 * @param color 绘制颜色
 */
static void UiDriver_DrawSMeter(uint16_t color)
{
	// 绘制顶部线
	UiLcdHy28_DrawStraightLineDouble((ts.Layout->SM_IND.x +  18),(ts.Layout->SM_IND.y + 20),92,LCD_DIR_HORIZONTAL,color);
	// 在顶部白线上绘制 S 值刻度
	for(uint16_t i = 0; i < 10; i++)
	{
		uint8_t 	v_s;
		// 绘制 S 值文本,仅绘制奇数
		if(i%2)
		{
			v_s = 5;
		}
		else
		{
			v_s = 3;
		}
		// 刻度线
		UiLcdHy28_DrawStraightLineDouble(((ts.Layout->SM_IND.x + 18) + i*10),((ts.Layout->SM_IND.y + 20) - v_s),v_s,LCD_DIR_VERTICAL,color);
	}
}
//



#define BTM_MINUS 14

/**
 * @brief 删除表头(S 表)显示区域
 */
static void UiDriver_DeleteMeters()
{
	UiLcdHy28_DrawFullRect(ts.Layout->SM_IND.x+1,ts.Layout->SM_IND.y+1,ts.Layout->SM_IND.h ,ts.Layout->SM_IND.w,Black);
}


/**
 * @brief 清除 S 表标签区域
 */
static void UiDriver_DeleteSMeterLabels()
{
	UiLcdHy28_DrawFullRect(ts.Layout->SM_IND.x+1,ts.Layout->SM_IND.y+1,21,ts.Layout->SM_IND.w,Black);
}



/**
 * @brief 绘制功率表刻度标签
 */
static void UiDriver_DrawPowerMeterLabels()
{

    const uint16_t y_pos = (ts.Layout->SM_IND.y + 5);
    const uint16_t x_pos = (ts.Layout->SM_IND.x + 18);

    const int32_t maxW = ((mchf_pa.max_power > 5000) ? mchf_pa.max_power : 5000)  / 1000;

    // 获取以 0.5W 步进取下一个整数值的功率增量
    const float32_t PWR_INCR = (maxW % 5 == 0)? (maxW/10.0) : ((float32_t)maxW/5+1)/2.0  ; //.

	// 起始文本

	UiLcdHy28_PrintText(x_pos - 12 , y_pos,"P" , White, Black, 4);
	UiLcdHy28_PrintText(x_pos + 167, y_pos," W", White, Black, 4);

	// 绘制中线
	UiLcdHy28_DrawStraightLineDouble(x_pos, y_pos + 15, 170, LCD_DIR_HORIZONTAL, White);

	// 在中间白线上绘制刻度
	for(int i = 0; i < 12; i++)
	{

		uint16_t pwr_val = i * PWR_INCR;

        char    num[4];

		if(pwr_val < 10)
		{
			num[0] = pwr_val + 0x30;
			num[1] = 0;
		}
		else if (pwr_val < 100)
		{
			num[0] = pwr_val/10 + 0x30;
			num[1] = pwr_val%10 + 0x30;
			num[2] = 0;
		}
        else if (pwr_val < 1000)
        {
            num[0] = pwr_val/100 + 0x30;
            num[1] = (pwr_val%100)/10 + 0x30;
            num[2] = pwr_val%10 + 0x30;
            num[3] = 0;
        }
		else
		{
		    num[0] = 0; // 较大数值不显示数值
		}
		const int dw = UiLcdHy28_TextWidth(num,4);

		// 每隔一个数值才以数字形式显示,
		// 使用偶数索引
		if(i%2 == 0)
		{
			UiLcdHy28_PrintText((x_pos - dw/2 + i*15), y_pos, num, White,Black,4);
		}

		// 刻度线,偶数索引的刻度线较短以便给数字留出空间
		uint8_t v_s= (i%2 != 0)? 3 : 5;

		UiLcdHy28_DrawStraightLineDouble((x_pos + i*15),(y_pos + 15) - v_s, v_s, LCD_DIR_VERTICAL, White);
	}


}

/**
 * @brief 绘制 S 表刻度标签(S1-S9 及 +dB 刻度)
 */
static void UiDriver_DrawSMeterLabels()
{
	uchar   i,v_s;
	char    num[20];

	// 绘制顶部线
	UiLcdHy28_DrawFullRect((ts.Layout->SM_IND.x +  18),(ts.Layout->SM_IND.y + 20),2,92,White);
	UiLcdHy28_DrawFullRect((ts.Layout->SM_IND.x +  113),(ts.Layout->SM_IND.y + 20),2,75,Green);

	// 起始文本
	UiLcdHy28_PrintText(((ts.Layout->SM_IND.x + 18) - 12),(ts.Layout->SM_IND.y +  5),"S",  White,Black,4);

	// 结尾文本
	UiLcdHy28_PrintText((ts.Layout->SM_IND.x + 185),(ts.Layout->SM_IND.y + 5), "dB",Green,Black,4);


	num[1] = 0;
	// 在顶部白线上绘制 S 值刻度
	for(i = 0; i < 10; i++)
	{
		num[0] = i + 0x30;

		// 绘制 S 值文本,仅绘制奇数
		if(i%2)
		{
			UiLcdHy28_PrintText(((ts.Layout->SM_IND.x + 18) - 4 + i*10),(ts.Layout->SM_IND.y + 5),num,White,Black,4);
			v_s = 5;
		}
		else
			v_s = 3;

		// 刻度线
		UiLcdHy28_DrawStraightLineDouble(((ts.Layout->SM_IND.x + 18) + i*10),((ts.Layout->SM_IND.y + 20) - v_s),v_s,LCD_DIR_VERTICAL,White);
	}

	num[1] = 0x30;
	num[2] = 0x00;
	// 在顶部绿线上绘制 S 值刻度
	for(i = 0; i < 4; i++)
	{
		// 准备文本
		num[0] = i*2 + 0x30;

		if(i)
		{
			// 绘制文本
			UiLcdHy28_PrintText(((ts.Layout->SM_IND.x + 108) - 6 + i*20),(ts.Layout->SM_IND.y + 5),num,Green,Black,4);

			// 绘制竖线
			UiLcdHy28_DrawStraightLineDouble(((ts.Layout->SM_IND.x + 108) + i*20),(ts.Layout->SM_IND.y + 15),5,LCD_DIR_VERTICAL,Green);
		}
	}

}


/**
 * @brief 创建(绘制)表头(S 表/功率表/SWR 表/ALC 表)
 */
static void UiDriver_CreateMeters()
{
	uchar 	i;
	char	num[20];
	int		col;

	UiLcdHy28_DrawEmptyRect(ts.Layout->SM_IND.x,ts.Layout->SM_IND.y,ts.Layout->SM_IND.h,ts.Layout->SM_IND.w + 2,Grey);

	if (ts.txrx_mode == TRX_MODE_RX)
	{
		UiDriver_DrawSMeterLabels();
	}
	else
	{
		UiDriver_DrawPowerMeterLabels();
	}

	if(ts.tx_meter_mode == METER_SWR)
	{
		UiLcdHy28_PrintText(((ts.Layout->SM_IND.x + 18) - 12),(ts.Layout->SM_IND.y + 59 - BTM_MINUS),"SWR",Red2,Black,4);

		// 绘制 SWR 指示的底部线
		UiLcdHy28_DrawStraightLineDouble((ts.Layout->SM_IND.x + 18),(ts.Layout->SM_IND.y + 55 - BTM_MINUS), 62,LCD_DIR_HORIZONTAL,White);
		UiLcdHy28_DrawStraightLineDouble((ts.Layout->SM_IND.x + 83),(ts.Layout->SM_IND.y + 55 - BTM_MINUS),105,LCD_DIR_HORIZONTAL,Red);
		col = White;

		// 在中间白线上绘制 S 值刻度
		for(i = 0; i < 12; i++)
		{
			if(i > 6) col = Red;

			if(!(i%2))
			{
				if(i)
				{
					num[0] = i/2 + 0x30;
					num[1] = 0;

					// 文本
					UiLcdHy28_PrintText(((ts.Layout->SM_IND.x + 18) - 3 + i*10),(ts.Layout->SM_IND.y + 59 - BTM_MINUS),num,White,Black,4);

					UiLcdHy28_DrawStraightLineDouble(((ts.Layout->SM_IND.x + 18) + i*10),((ts.Layout->SM_IND.y + 55 - BTM_MINUS) - 2),2,LCD_DIR_VERTICAL,col);
				}
				else
				{
					UiLcdHy28_DrawStraightLineDouble(((ts.Layout->SM_IND.x + 18) + i*10),((ts.Layout->SM_IND.y + 55 - BTM_MINUS) - 7),7,LCD_DIR_VERTICAL,col);
				}
			}
		}
	}
	else if(ts.tx_meter_mode == METER_ALC)
	{
		UiLcdHy28_PrintText(((ts.Layout->SM_IND.x + 18) - 12),(ts.Layout->SM_IND.y + 59 - BTM_MINUS),"ALC",Yellow,Black,4);


		UiLcdHy28_DrawStraightLineDouble((ts.Layout->SM_IND.x + 18),(ts.Layout->SM_IND.y + 55 - BTM_MINUS), 62,LCD_DIR_HORIZONTAL,White);
		UiLcdHy28_DrawStraightLineDouble((ts.Layout->SM_IND.x + 83),(ts.Layout->SM_IND.y + 55 - BTM_MINUS),105,LCD_DIR_HORIZONTAL,Red);

		col = White;

		// 在中线上绘制刻度
		for(i = 0; i < 17; i++)
		{
			if(i > 6) col = Red;
			if(!(i%2))
			{
				if(i)
				{
					snprintf(num,20,"%d",(i*2));
					// 文本
					UiLcdHy28_PrintText(((ts.Layout->SM_IND.x + 18) - 3 + i*10),(ts.Layout->SM_IND.y + 59 - BTM_MINUS),num,White,Black,4);

					UiLcdHy28_DrawStraightLineDouble(((ts.Layout->SM_IND.x + 18) + i*10),((ts.Layout->SM_IND.y + 55 - BTM_MINUS) - 2),2,LCD_DIR_VERTICAL,col);
				}
				else
				{
					UiLcdHy28_DrawStraightLineDouble(((ts.Layout->SM_IND.x + 18) + i*10),((ts.Layout->SM_IND.y + 55 - BTM_MINUS) - 7),7,LCD_DIR_VERTICAL,col);
				}
			}
		}
	}
	else if(ts.tx_meter_mode == METER_AUDIO)
	{
		UiLcdHy28_PrintText(((ts.Layout->SM_IND.x + 18) - 12),(ts.Layout->SM_IND.y + 59 - BTM_MINUS),"AUD",Cyan,Black,4);

		// 绘制 SWR 指示的底部线
		UiLcdHy28_DrawStraightLineDouble((ts.Layout->SM_IND.x + 18),(ts.Layout->SM_IND.y + 55 - BTM_MINUS), 108,LCD_DIR_HORIZONTAL,White);
		UiLcdHy28_DrawStraightLineDouble((ts.Layout->SM_IND.x + 129),(ts.Layout->SM_IND.y + 55 - BTM_MINUS),59,LCD_DIR_HORIZONTAL,Red);
		col = White;

		// 在中线上绘制刻度
		for(i = 0; i < 17; i++)
		{
			if(i > 10) col = Red;
			if(!(i%2))
			{
				if(i)
				{
					snprintf(num,20,"%d",(i*2)-20);
					// 文本
					UiLcdHy28_PrintText(((ts.Layout->SM_IND.x + 18) - 3 + i*10),(ts.Layout->SM_IND.y + 59 - BTM_MINUS),num,White,Black,4);

					UiLcdHy28_DrawStraightLineDouble(((ts.Layout->SM_IND.x + 18) + i*10),((ts.Layout->SM_IND.y + 55 - BTM_MINUS) - 2),2,LCD_DIR_VERTICAL,col);
				}
				else
				{
					UiLcdHy28_DrawStraightLineDouble(((ts.Layout->SM_IND.x + 18) + i*10),((ts.Layout->SM_IND.y + 55 - BTM_MINUS) - 7),7,LCD_DIR_VERTICAL,col);
				}
			}
		}
	}
	// 绘制表头
	UiDriver_UpdateTopMeterA(34);
	UiDriver_UpdateTopMeterA(0);
	UiDriver_UpdateBtmMeter(34, 34);
	UiDriver_UpdateBtmMeter(0, 34);

}

//*----------------------------------------------------------------------------
//* 函数名              : UiDriverUpdateTopMeterA
//* 功能                : 重绘指示表,与上方实现类似
//* 输入参数            : 但无保持(hold)功能
//* 输出参数            :
//* 调用函数            :
//*----------------------------------------------------------------------------
#define SMETER_MAX_LEVEL 33

enum
{
	METER_TOP = 0,
	METER_BTM,
	METER_NUM
};
typedef struct MeterState_s
{
	uint8_t last;
	uint8_t last_warn;
} MeterState;

static MeterState meters[METER_NUM];

/**
 * @brief 以短划线段形式显示水平表条。
 *
 * @param val 要显示的值。最大值(100%)为 SMETER_MAX_LEVEL,超出部分将被截断。
 * @param warn 达到该值时以红色显示。0 表示禁用警告。
 * @param color_norm 默认(非警告)颜色
 * @param meterId 表在内部表数据存储中的索引。
 */
static void UiDriver_UpdateMeter(uchar val, uchar warn, uint32_t color_norm, uint8_t meterId)
{
    assert(meterId < METER_NUM);

	uint8_t from_warn = 255;

	// 限制表值
	if(val > SMETER_MAX_LEVEL)
	{
		val = SMETER_MAX_LEVEL;
	}
	if (warn == 0)
	{
		warn = SMETER_MAX_LEVEL+1;    // warn == 0 时永不警告
	}

	if(warn != meters[meterId].last_warn)
	{
		if (warn < meters[meterId].last_warn)
		{
			from_warn = warn;
		}
		else
		{
			from_warn = meters[meterId].last_warn;
		}
	}


	if(val != meters[meterId].last || from_warn != 255)
	{
	    uint8_t from, to;

		// 判断是需要绘制更多方块还是删除一些方块
		if (val > meters[meterId].last)
		{
			// 我们将绘制更多激活的方块
			from = meters[meterId].last;
			to = val+1;

		}
		else
		{
			from = val;
			to   = meters[meterId].last+1;
		}
		if (from_warn < from)
		{
			from = from_warn;
		}

		// 绘制指示表
		// 我们从不绘制零值,因此最小从 1 开始
		if (from == 0)
		{
			from = 1;
		}

	    uint32_t col = color_norm;
	    // 开始时:使用请求的颜色值

	    // 以下代码负责短线段的位置和大小
        // 以及绘制

        // 表条将位于两个位置中的哪一个
        const uint16_t ypos = meterId==METER_TOP?(ts.Layout->SM_IND.y + 28):(ts.Layout->SM_IND.y + 51 - BTM_MINUS);
        // 线段
        const uint8_t v_s = 3; // 线段长度

		for(int i = from; i < to; i++)
		{
			if (i>val)
			{
				col = Grid;    // 切换为删除颜色
			}
			if((i >= warn) && warn && col != Grid)    // 电平是否超过"警告"颜色?("warn"为零时禁用警告)
			{
				col = Red2;                 // 是 - 超过该值的以红色显示
			}

			UiLcdHy28_DrawStraightLineTriple(((ts.Layout->SM_IND.x + 18) + i*(v_s + 2)),(ypos - v_s),v_s,LCD_DIR_VERTICAL,col);
		}

		meters[meterId].last = val;
		meters[meterId].last_warn = warn;
	}
}



/**
 * @brief 更新顶部表(S 表)
 * @param val 要显示的值
 */
static void UiDriver_UpdateTopMeterA(uchar val)
{
	uint32_t clr;
	UiMenu_MapColors(ts.meter_colour_up,NULL,&clr);
	UiDriver_UpdateMeter(val,0,clr,METER_TOP);
}

/**
 * @brief 更新底部表
 * @param val 要显示的值,最大值为 S_METER_MAX,最小值为 0,超出范围的值将被限幅
 * @param warn 达到该电平值后表开始显示警告指示
 */
static void UiDriver_UpdateBtmMeter(float val, uchar warn)
{
	uint32_t clr;
	UiMenu_MapColors(ts.meter_colour_down,NULL,&clr);
	if (val < 0)
	{
		val = 0;
	}
	if (val > S_METER_MAX)
	{
		val = S_METER_MAX;
	}
	UiDriver_UpdateMeter(val,warn,clr,METER_BTM);
}

// FIXME: 移到 RadioManagement() 中

/**
 * @brief 初始化频段集合(根据振荡器频率范围确定可用频段)
 */
void UiDriver_InitBandSet()
{
    // TODO: 根据检测到的 RF 板功能进行此设置
    // 设置启用的频段
    uint32_t min_osc = osc->getMinFrequency();
    uint32_t max_osc = osc->getMaxFrequency();

    // 首先,我们根据报告的调谐频率范围为接收启用所有频段
    // 请注意,这可能启用了实际无法使用的频段,
    // 因为硬件的其他限制(如 LPF/BPF 限制等)
    // 可能生效。例如,标准 MCHF RF 的接收 BPF/LPF
    // 将 32 MHz 以上的接收限制掉了。

    // PA 本身有自己的限制,在发射前会进行检查,
    // 因此我们在此不关心这些限制

    for(int i = 0; i < MAX_BANDS; i++)
    {
        const BandInfo* bi = RadioManagement_GetBandInfo(i);
        band_enabled[i] = RadioManagement_IsBandSelectable(bi)
                && (bi->tune >= min_osc)
                && (bi->tune <= max_osc)
                && (bi->size <= (max_osc - bi->tune));
    }

    switch (ts.rf_board)
    {
    case FOUND_RF_BOARD_MCHF:
        // 此处可根据额外的硬件功能启用或禁用,
        // 但这应谨慎使用
        /*
        band_enabled[BAND_MODE_23] = false;
        band_enabled[BAND_MODE_70] = false;
        band_enabled[BAND_MODE_2] = false;
        band_enabled[BAND_MODE_4] = false;
        band_enabled[BAND_MODE_6] = false;
        band_enabled[BAND_MODE_630] = false;
        band_enabled[BAND_MODE_2200] = false;
        */
        break;
    case FOUND_RF_BOARD_OVI40:
        /*
        band_enabled[BAND_MODE_23] = false;
        band_enabled[BAND_MODE_70] = false;
        */
        break;
    }

	const char* test = Board_BootloaderVersion();
	char res = 0;
	for (int i=0; i<20;i++)			// 查找 bootloader 字符串中的最后一个字符
	{
		if(test[i] == 0)
		{
			res = test[i-1];
			break;
		}
	}
	if(res == 0x61)					// 如果是 "a" ==> DF8OE 版本,启用所有频段
	{
  		for(int i = 0; i < MAX_BANDS; i++)
  		{
			band_enabled[i] = RadioManagement_IsBandSelectable(RadioManagement_GetBandInfo(i));
  		}
	}
}

/**
 * @brief 初始化频率相关的默认值
 */
static void UiDriver_InitFrequency()
{
	// 清除频段值数组
	for(int i = 0; i < MAX_BANDS; i++)
	{
		vfo[VFO_A].band[i].dial_value = 0xFFFFFFFF;	// 清除拨盘值
		vfo[VFO_A].band[i].decod_mode = DEMOD_USB; 	// 清除解码模式
        vfo[VFO_A].band[i].digital_mode = DigitalMode_None;   // 清除数字模式
		vfo[VFO_B].band[i].dial_value = 0xFFFFFFFF;  // 清除拨盘值
		vfo[VFO_B].band[i].decod_mode = DEMOD_USB;   // 清除解码模式
        vfo[VFO_B].band[i].digital_mode = DigitalMode_None;   // 清除数字模式
	}

	// 较低频段默认为 LSB 模式
	// TODO: 此处需要检查,现在一些更低的频段具有更高的编号
	for(int i = 0; i < 4; i++)
	{
		vfo[VFO_A].band[i].decod_mode = DEMOD_LSB;
		vfo[VFO_B].band[i].decod_mode = DEMOD_LSB;
	}

	// 初始化频率相关的对外公开状态(设置不同的值以便执行 LCD 更新)
	df.tune_old 	= 0;
	df.tune_new 	= 3500001;
	df.selected_idx = T_STEP_1KHZ_IDX; 		// 1 kHz 启动步进
	df.tuning_step	= tune_steps[df.selected_idx];
	df.temp_factor	= 0;
	df.temp_factor_changed = false;
	df.temp_enabled = 0;		// TCXO 的启动状态

	UiDriver_InitBandSet();
}

/**
 * @brief 检查当前频率位于哪个频段,仅在变化时更新显示
 *
 * @param freq 频率,单位为 Hz
 */


void UiDriver_DisplayBandForFreq(uint32_t freq)
{
	// 此处我们维护上次显示频段的本地状态
    const BandInfo* band = RadioManagement_GetBand(freq);

    // ---- 频率是唯一事实来源:ts.band 跟随频率推导 ----
    // 这里用的是 GetClosestBand() 而不是上面的 GetBand():
    //   GetBand()        带外返回 Gen,服务于"当前实际情况"的显示/计算(band_effective)。
    //   GetClosestBand() 永远返回一个真实业余波段,服务于"应当使用哪套波段设置"的推导。
    // 因此 Bnd 标签不会出现 "Gen";"不在业余波段"的提示由 276,107 处的派生波段框
    // (UiDriver_DisplayBand,显示 Gen / 11m / 31m 等)承担,两者分工不同,不要合并。
    const BandInfo* bnd = RadioManagement_GetClosestBand(freq);
    if (bnd != ts.band)
    {
        ts.band = bnd;

        // 派生波段框 (UiDriver_DisplayBand, 276,107) 会在大字频率最右侧数字的
        // 背景列(第 275 列)上刷 Black —— 目前是黑刷黑、看不出问题,但这是
        // "借了频率数字的缓存假设"的写法。换波段本来就只发生在跨波段时,
        // 这里顺手让显示缓存失效,换波段后整块重画一次,彻底不留隐患。
        // 先失效再重画,否则下面 DisplayMemoryLabel() 会白画两遍。
        UiDriver_InvalidateDisplayCaches();

        UiDriver_DisplayMemoryLabel();       // 刷新 "Bnd20m" 标签
        UiDriver_RefreshEncoderDisplay();    // 刷新 E4 QCK 面板的 BND 行
    }

    // 发射频段是否确实发生了变化?
    // 或者我们是否处于通用频段(即发射频段之外)
    // 注意:ts.band_effective 不能删除,也不能用 ts.band 替代 —— uhsdr_main.c 把它
    // 初始化为 NULL,用于强制开机后第一次重绘波段名与功率;且 Gen 时 IsGenericBand()
    // 为真,广播段名(随频率变化)与功率需要持续重画。
	if(band != ts.band_effective || RadioManagement_IsGenericBand(band))
	{
		UiDriver_DisplayBand(band);    // 是,用当前频段更新显示
		UiDriver_HandlePowerLevelChange(band, ts.power_level); // 频段变化时同时校验功率等级
	}
	ts.band_effective = band;
}




/**
 * @brief 根据模式和其他设置更改调谐频率:将本振频率更改为与 df.tune_new 频率匹配(根据模式确定),
 * 同时检查频率是否可调谐,并更新各个 VFO 显示。除更改本振参数外不应直接调用本函数
 * (此时应使用 (true,0)),请改用 UiDriver_FrequencyUpdateLOandDisplay(full_update)。
 *
 * @param force_update true = 即使频率未变化也无条件更新合成器
 * @param mode  =0 自动, 1=强制大显示, 2=强制小显示、上方(RX), 3 = 小显示、下方(TX)
 *
 * @warning 如果以 "mode = 3" 调用,必须始终以 "mode = 2" 再次调用以复位内部变量。
 * 内部使用 ts.txrx_mode 确定频率用途(TRX_MODE_TX/TRX_MODE_RX)。
 */
void UiDriver_UpdateFrequency(bool force_update, enum UpdateFrequencyMode_t mode)
{

	// FIXME: 不喜欢处于异频(Split)模式且正在发射时对 lo_result 的处理方式
	uint32_t		dial_freq;
	Oscillator_ResultCodes_t       lo_result = OSC_OK;
	bool        lo_change_not_pending = true;

	if(mode == UFM_SMALL_TX)
		// 是否正在更新发射频率(小显示、下方显示)?
	{
		dial_freq = RadioManagement_GetTXDialFrequency();

		// 使用 si570 代码检查频率是否可调谐,但不实际调谐到该频率。
		lo_result = RadioManagement_ValidateFrequencyForTX(dial_freq);

	}
	else
	{
		dial_freq = df.tune_new;

		lo_change_not_pending =  RadioManagement_ChangeFrequency(force_update, dial_freq, ts.txrx_mode);
		lo_result = ts.last_lo_result;   // 使用上次的 ts.lo_result
	}

	if (mode == UFM_SMALL_RX && ts.txrx_mode == TRX_MODE_TX )
		// 此处不显示发射频率(即 dial_freq),因此不能使用 dial_freq
	{
		dial_freq = RadioManagement_GetRXDialFrequency();

		// 使用 si570 代码检查频率是否可调谐,但不实际调谐到该频率。
		// lo_result = RadioManagement_ValidateFrequencyForTX(dial_freq);
	}

	// 以下全部为 UI 代码
	{
		uint32_t clr;

		if (lo_change_not_pending)
		{

			if (mode != UFM_SMALL_TX)
			{
				UiDriver_DisplayBandForFreq(dial_freq);
				// 检查当前正在调谐的频段并更新显示

				UiDriver_UpdateLcdFreq(RadioManagement_GetRXDialFrequency() ,White, UFM_SECONDARY);
				// 将 mode 参数设为 UFM_SECONDARY 以更新副显示(使用 RIT 时显示实际接收频率)
				// 副显示不使用颜色参数
			}

			switch(lo_result)
			{
			case OSC_TUNE_IMPOSSIBLE:
				clr = Orange; // 设置频率出现问题时以橙色显示
				break;
			case OSC_TUNE_LIMITED:
				clr = Yellow; // 频率无法精确设置时以黄色显示
				break;
			case OSC_LARGE_STEP:
			case OSC_OK:
				clr = White;
				break;
			default:
                clr = Red; // 发生严重错误，例如 I2C 不工作等。
			}
		}
		else
		{
			// 我们没有执行该变更,因此以蓝色显示频率。
			// 一旦发生调谐,它就会变成相应的颜色。
			// 在发布版本中使用白色,许多用户抱怨蓝色数字
			clr = White; // Blue;
		}
		// 更新频率显示
		UiDriver_UpdateLcdFreq(dial_freq, clr, mode);
	}
}




/**
 * @brief 更新频率数字显示(逐位绘制,只重画真正变化的位)
 *
 * 绘制位置与字符内容与旧实现完全一致,区别只在于:本次与上次实际画到屏上的
 * 内容逐条比对,相同的字符直接跳过,不再往 SPI 上推一遍像素。
 * 详见 @ref DisplayIncrementalRefresh。
 *
 * @param dial_freq 拨盘频率
 * @param pos_x_loc 显示区域左上角 X 坐标
 * @param pos_y_loc 显示区域左上角 Y 坐标
 * @param color 数字颜色
 * @param digit_font 数字字体
 */
static void UiDriver_UpdateFreqDisplay(uint64_t dial_freq, uint32_t pos_x_loc, uint32_t pos_y_loc, uint16_t color, uint8_t digit_font)
{
    uint8_t digits[MAX_DIGITS];
    uint8_t last_non_zero = 0;
    const uint8_t font_width = UiLcdHy28_TextWidth("0",digit_font);

    // 终止数字字符串
    char digit[2];
    digit[1] = 0;

    // 计算各位数字
    uint64_t dial_freq_temp = dial_freq;
    for (uint32_t idx = 0; idx < MAX_DIGITS; idx++)
    {
        digits[idx] = dial_freq_temp % 10;
        dial_freq_temp /= 10;
        if (digits[idx] != 0) last_non_zero = idx;
    }

    const uint16_t group_space = 3* font_width + font_width/2;

    const uint16_t x_right = pos_x_loc + (9* font_width);

    // ---- 第一步:先算出本次每个条目"应该长什么样",暂不画 ----
    // 条目顺序必须与原先的绘制顺序一致:先 UFD_DOT_NUM 个小数点,再 MAX_DIGITS 位数字。
    // 保持这个顺序是为了万一以后换字体导致字符单元互相重叠时,结果仍与整块重画一致。
    char     want_ch[UFD_GLYPH_NUM];
    uint16_t want_clr[UFD_GLYPH_NUM];
    uint16_t want_x[UFD_GLYPH_NUM];

    for (uint32_t idx = 3, slot = 0; idx < MAX_DIGITS; idx+=3, slot++)
    {
        bool noshow = last_non_zero < idx;
        int digit_group = idx / 3; // 每 3 位数字一组

        want_ch[slot] = '.';
        want_clr[slot] = noshow?Black:color;
        if (digit_font != 5)
        {
            want_x[slot] = x_right - (digit_group * group_space) + font_width/2 + 1;
        }
        else
        {
            want_x[slot] = x_right - (digit_group * group_space) + font_width;
        }
    }

    for (uint32_t idx = 0; idx < MAX_DIGITS; idx++)
    {
        int digit_group = idx / 3; // 每 3 位数字一组
        int digit_idx = idx % 3;

        bool noshow = idx > last_non_zero;
        // 不显示前导零,第 0 位除外
        want_ch[UFD_DOT_NUM + idx] = noshow?'0':(char)(0x30 + (digits[idx] & 0x0F));
        want_clr[UFD_DOT_NUM + idx] = noshow?Black:color;
        want_x[UFD_DOT_NUM + idx] = x_right - digit_idx * font_width - (digit_group * group_space);
    }

    // ---- 第二步:找到本显示槽位的缓存 ----
    // 槽位由 (x, y, 字体) 唯一确定;找不到说明是首次绘制或几何变了(SPLIT 切换、
    // 大小字切换、频率字体设置变化),此时整槽重画。
    ufd_cache_t* cache = NULL;
    for (uint32_t i = 0; i < UFD_CACHE_SLOTS; i++)
    {
        if (ufd_cache[i].valid && ufd_cache[i].x == pos_x_loc
                && ufd_cache[i].y == pos_y_loc && ufd_cache[i].font == digit_font)
        {
            cache = &ufd_cache[i];
            break;
        }
    }
    if (cache == NULL)
    {
        // 优先占用空闲槽位;全满则复用 0 号槽位(几何变化时本来就是整槽重画,复用是安全的)
        cache = &ufd_cache[0];
        for (uint32_t i = 0; i < UFD_CACHE_SLOTS; i++)
        {
            if (ufd_cache[i].valid == false)
            {
                cache = &ufd_cache[i];
                break;
            }
        }
        cache->valid = true;
        cache->x = pos_x_loc;
        cache->y = pos_y_loc;
        cache->font = digit_font;
        for (uint32_t i = 0; i < UFD_GLYPH_NUM; i++)
        {
            cache->ch[i] = 0;   // 0 不是任何待画字符(数字是 '0'..'9',小数点是 '.'),保证首次全部重画
            cache->clr[i] = 0;
        }
    }

    // ---- 第三步:只重画与缓存不一致的条目 ----
    for (uint32_t i = 0; i < UFD_GLYPH_NUM; i++)
    {
        if (cache->ch[i] == want_ch[i] && cache->clr[i] == want_clr[i])
        {
            // 屏上已经是这个样子了 —— 不必再推一遍像素。
            // 颜色必须一起比较:前导零是"用 Black 画 '0'"抹掉的,锁频变灰、
            // 调谐受限变黄、失锁变橙、变频器变蓝时都要靠颜色不同触发重画。
            continue;
        }

        digit[0] = want_ch[i];
        UiLcdHy28_PrintText(want_x[i], pos_y_loc, digit, want_clr[i], Black, digit_font);

#ifdef UI_BRD_MCHF
        // 副频率最左侧数字与 E4 状态文字框右边缘有 3 像素重叠,
        // 这里一旦真的画进去,就要请状态框补画,否则它的右边缘会被啃掉。
        UiDriver_E4MarkStatusDirtyIfOverlapped(want_x[i], font_width);
#endif

        cache->ch[i] = want_ch[i];
        cache->clr[i] = want_clr[i];
    }
}

/**
 * @brief 控制并更新 LCD 频率显示,如同 7 段数码管一样
 * @param dial_freq 频率(Hz)
 * @param color 颜色
 * @param mode 模式: 0 = 自动, 1= 强制普通(大数字), 2= 强制上方小数字, 3 = 强制下方小数字, 4 = 副显示
 */
static void UiDriver_UpdateLcdFreq(ulong dial_freq, uint16_t color, uint16_t mode)
{
	if(ts.frequency_lock)
	{
		// 频率已锁定 - 更改显示颜色
		color = Grey;
	}

	if(mode == UFM_AUTOMATIC)
	{
	    mode = is_splitmode() ? UFM_SMALL_RX : UFM_LARGE;
		// 是否处于"异频(split)"模式?
		// 是 - 更新上方小数字(接收频率)
		// 否 - 使用普通大小的大数字
	}

	uint64_t disp_freq;

	// 如果处于变频器(transverter)模式,主显示以 Blue2 颜色显示转换后的频率
	// 副显示始终显示真实的未转换频率

	if(RadioManagement_Transverter_IsEnabled() && mode != UFM_SECONDARY)	 	// 变频器模式已激活?
	{
	    uint8_t txrx_mode = (mode == UFM_LARGE) ?
	            ts.txrx_mode
	            :
	            (mode == UFM_SMALL_TX ? TRX_MODE_TX : TRX_MODE_RX);

		disp_freq = RadioManagement_Transverter_GetFreq(dial_freq, txrx_mode);
		// 按本振倍频缩放并加上变频器频率偏移
		color = Blue2;
	}
	else
	{
	    disp_freq = dial_freq;
	}

	// 处理"CW 接收"模式下的频率显示偏移
	if(ts.dmod_mode == DEMOD_CW)	 		// 处于 CW 模式?
	{
		switch(ts.cw_offset_mode)
		{
		case CW_OFFSET_LSB_RX:	// 是 - 处于带显示偏移的 LSB 模式?
		case CW_OFFSET_USB_RX:	// 处于带显示偏移的 USB 模式?
		case CW_OFFSET_AUTO_RX:	// 处于带显示偏移的"自动"模式?
			if(ts.cw_lsb)
			{
				disp_freq -= ts.cw_sidetone_freq;		// 是 - LSB - 显示频率减去侧音量
			}
			else
			{
				disp_freq += ts.cw_sidetone_freq;		// 是 - USB - 显示频率加上侧音量
			}
			break;
		}
	}

    uint16_t       pos_y_loc;
    uint16_t       pos_x_loc;
    uint8_t     digit_font;


	switch(mode)
	{
	case UFM_SMALL_RX:
		digit_font = 0;
		pos_y_loc = ts.Layout->TUNE_FREQ.y;
		pos_x_loc = ts.Layout->TUNE_SPLIT_FREQ_X;
		break;
	case UFM_SMALL_TX:					// 下方位置的小数字
		digit_font = 0;
		pos_y_loc = ts.Layout->TUNE_SPLIT_FREQ_Y_TX;
		pos_x_loc = ts.Layout->TUNE_SPLIT_FREQ_X;
		break;
	case UFM_SECONDARY:
		digit_font = 0;
		pos_y_loc = ts.Layout->TUNE_SFREQ.y;
		pos_x_loc = ts.Layout->TUNE_SFREQ.x;
		break;
	case UFM_LARGE:
	default:			// 默认:普通大小(大)数字
#ifdef USE_8bit_FONT
		digit_font=ts.FreqDisplayFont==0?1:5;
#else
		digit_font = 1;
#endif
		pos_y_loc = ts.Layout->TUNE_FREQ.y;
		pos_x_loc = ts.Layout->TUNE_FREQ.x;
	}

	// 在 SAM 模式下,绝不显示任何 RIT 等,而是
	// 使用小显示区显示 PLL 已锁定的载波频率
	if(ts.dmod_mode == DEMOD_SAM && (mode == UFM_SMALL_RX || mode == UFM_SECONDARY))
	{
		digit_font = 0;
		pos_y_loc = ts.Layout->TUNE_SFREQ.y;
		pos_x_loc = ts.Layout->TUNE_SFREQ.x;
		disp_freq += ads.carrier_freq_offset;
		color = Yellow;
	}

    UiDriver_UpdateFreqDisplay(disp_freq, pos_x_loc, pos_y_loc, color, digit_font);
}

/**
 * @brief 更改调谐步进
 * @param is_up 非零表示增大步进,零表示减小步进
 */
void UiDriver_ChangeTuningStep(uchar is_up)
{
    const int8_t step = is_up ? +1 : -1;

	int32_t idx = df.selected_idx;

	int8_t idx_limit = T_STEP_MAX_STEPS;

	if((!ts.xvtr_adjust_flag) && (!ts.xverter_mode))
	{
		// 普通频率调谐开放到 1 MHz；10 MHz 仍仅用于变频器调整。
		idx_limit = T_STEP_10MHZ_IDX;
	}

	idx = (idx + step + idx_limit) % idx_limit;

	df.tuning_step	= tune_steps[idx];
	df.selected_idx = idx;

	// 更新屏幕上的步进显示
	UiDriver_DisplayFreqStepSize();

}


/**
 * @brief 显示发射错误消息(无输出功率或偏置为零时提示操作员)
 */
static void UiDriver_ShowTxErrorMessages()
{
    // 如果功率因子为零(== 无输出功率)
    // 或有效偏置为 0(== 无输出或输出严重失真),
    // 则告知操作员
	const bool no_tx_power = ts.tx_power_factor == 0.0;
	const bool no_bias = (ts.dmod_mode != DEMOD_CW && ts.pa_bias == 0) || (ts.dmod_mode == DEMOD_CW && ts.pa_cw_bias == 0 && ts.pa_bias == 0);
	

    if (RadioManagement_IsTxDisabled() == false && (no_tx_power || no_bias))
    {
        UiDriver_DisplayMessageStart();
		int display_time = 3000;
		
        const uint16_t scope_middle_y = sd.Slayout->full.h/2+sd.Slayout->full.y;
        
		const char* txp = NULL;
		
		if (no_bias && no_tx_power) 
		{ 
			txp = "No TX power and no bias.\nCheck PA calibration!";
		} 
		else if (no_bias) 
		{
			txp = "PA BIAS is 0.\nAdjust Bias before TX!";
		} 
		else if (no_tx_power)
		{
			txp = "PA TX Power Factor is 0.\nAdjust TX power for band!";
		}
		
		if(ts.menu_mode)
		{
			// 我们假定在菜单模式下 tune 用于功率校准
			if (ts.tune)
			{
				// 如果已设置偏置,则禁用错误消息显示。
				if (no_bias == false)
				{
					txp = NULL;
				}
				else
				{
					txp = "PA BIAS is 0.\nAdjust Bias before TX!";
				}
			}
			else
			{
				// 更短的显示时间
				display_time = 1000;
			}
		}
    	
		if (display_time > 0 && txp != NULL)
		{
        	UiLcdHy28_PrintTextCentered(sd.Slayout->full.x, scope_middle_y-6, sd.Slayout->full.w,txp,Red,Black,0);

        	HAL_Delay(display_time);
		}
        UiDriver_DisplayMessageStop();
    }
}

/**
 * @brief 扫描按键 0-16:0-15 为普通按键,16 为电源键,17 为触摸
 * @param button_num 按键编号,0 到 BUTTON_NUM - 1
 * @return 按键被按下时返回 true
 */

static bool UiDriver_IsButtonPressed(ulong button_num)
{
	// FIXME: 这段代码很脆弱,因为它依赖于在短时间(ms 级)内被多次调用。
	// 由于会定期查询按键矩阵,这种方式是可行的。
	UiLcdHy28_TouchscreenDetectPress();
	return Keypad_IsKeyPressed(button_num);
}


/**
 * @brief 阻塞等待指定按键被按下
 * @param button_num 按键编号
 */
static void UiDriver_WaitForButtonPressed(uint32_t button_num)
{
    while (true)
    {
        Keypad_Scan();
        if (UiDriver_IsButtonPressed(button_num))
        {
            break;
        }
        HAL_Delay(20);
    }
}


/**
 * @brief 处理旧的按键单击事件(按键状态机)
 */
void UiDriver_KeyboardProcessOldClicks()
{
    static uchar press_hold_release_delay = 0;

    Keypad_Scan(); // 更新所有按键状态

    // 状态机 - 处理旧的单击
    if(ks.button_processed == false)
    {
        // 状态机 - 单击或释放(去抖滤波)
        if(ks.button_pressed == false)
        {
            // 扫描逻辑按键输入(硬件按键扫描的结果),
            // 该算法优先选择编号最小的被按下按键
            for(int i = 0; i < BUTTON_NUM; i++)
            {
                if(UiDriver_IsButtonPressed(i))
                {
                    // 将状态更改为已单击
                    ks.button_id      = i;
                    ks.button_pressed = true;
                    ks.button_released    = 0;
                    ks.button_just_pressed    = 0;
                    ks.debounce_time  = 0;
                    ks.debounce_check_complete    = 0;
                    ks.press_hold         = 0;
                    //printf("button_pressed %02x\n\r",ks.button_id);
                    // 退出；每次仅处理一次点击
                    break;
                }
            }
        }
        else if((ks.debounce_time >= BUTTON_PRESS_DEBOUNCE) && (!ks.debounce_check_complete))
        {
            if(UiDriver_IsButtonPressed(ks.button_id))        // 按键仍被按下?
            {
                ks.button_just_pressed = 1; // 是!
                ks.debounce_check_complete = 1; // 指示去抖检查已完成
            }
            else
            {
                ks.button_pressed = false;          // 去抖未完成,按键已释放 - 取消检测
            }
        }
        else if((ks.debounce_time >= BUTTON_HOLD_TIME) && (!ks.press_hold))     // 按住(长按)处理
        {
            ks.button_processed = 1;                      // 指示按键已被处理
            ks.button_just_pressed = 0;                   // 清除此标志,使下面的释放不会被检测到
            ks.press_hold = 1;
            press_hold_release_delay = PRESS_HOLD_RELEASE_DELAY_TIME; // 为按住释放后设置一点延时
        }
        else if(ks.press_hold && (!UiDriver_IsButtonPressed(ks.button_id)))     // 曾经按住且现在按键已释放?
        {
            if(press_hold_release_delay)                  // 按住延时已到期?
            {
                press_hold_release_delay--;                 // 否 - 在取消"按住"模式之前继续倒计时
            }
            else                              // 按住模式的延时已到!
            {
                ks.button_pressed = 0;          // 复位并退出按住模式,以防使用多个按键时出现多余的按键按下
                ks.button_released = 0;
                ks.press_hold = 0;
                ks.button_just_pressed = 0;
            }
        }
        else if(!UiDriver_IsButtonPressed(ks.button_id) && (!ks.press_hold))        // 按键已释放且已完成去抖?
        {
            // 如果按键已被充分按住,则将状态从单击改为已释放,并置位处理标志
            ks.button_pressed     = 0;
            ks.button_released    = 1;
            ks.button_processed   = 1;
            ks.button_just_pressed = 0;
            //printf("button_released %02x\n\r",ks.button_id);
        }
        //
        // 处理按住调谐步进调整
        //
        if((ts.tune_step != STEP_PRESS_OFF) && (!ks.press_hold))     // 我们处于按住步进模式且按键已被释放?
        {
            ts.tune_step = STEP_PRESS_OFF;                        // 是,取消偏移
            df.selected_idx = ts.tune_step_idx_holder;            // 恢复先前的设置
            df.tuning_step    = tune_steps[df.selected_idx];
            UiDriver_DisplayFreqStepSize();
        }
    }
}




/**
 * @brief 收发状态(TRX 状态机状态)
 */
enum TRX_States_t
{
	TRX_STATE_TX_TO_RX,
	TRX_STATE_RX,
	TRX_STATE_RX_TO_TX,
	TRX_STATE_TX,
};


/**
 * @brief 接收/发射状态切换时的 UI 更新
 * @param state 目标 TRX 状态
 */
static void UiDriver_TxRxUiSwitch(enum TRX_States_t state)
{
	static uchar enc_one_mode =     ENC_ONE_MODE_AUDIO_GAIN;  // 进入发射时保存编码器的模式
	static uchar enc_two_mode =     ENC_TWO_MODE_RF_GAIN;    // 进入发射时保存编码器的模式
	static uchar enc_three_mode =   ENC_THREE_MODE_CW_SPEED;    // 进入发射时保存编码器的模式


	{
		if(state == TRX_STATE_RX_TO_TX)
		{

			UiDriver_DeleteSMeterLabels();
			UiDriver_DrawPowerMeterLabels();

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
			UiDriver_RefreshEncoderDisplay();

			// 如果需要向操作员提示与发射模式相关的信息
			// (例如 PA 未正确配置),我们在此时执行。
			UiDriver_ShowTxErrorMessages();
		}
		else if (state == TRX_STATE_TX_TO_RX)
		{

			UiDriver_DeleteSMeterLabels();
			UiDriver_DrawSMeterLabels();
			if((ts.flags1 & FLAGS1_TX_AUTOSWITCH_UI_DISABLE) == false)                // 如果启用了发射/接收自动切换
			{
				ts.enc_one_mode = enc_one_mode;
				ts.enc_two_mode = enc_two_mode;
				ts.enc_thr_mode = enc_three_mode;
			}

			// 强制重新显示编码器框和数值
			UiDriver_RefreshEncoderDisplay();
		}
	}

	UiDriver_UpdateBtmMeter(0,0);        // 返回接收时清除底部表上的所有残留指示
	if((ts.menu_mode))              // 当我们处于(或曾处于)菜单模式时更新菜单
	{
		UiMenu_RenderMenu(MENU_RENDER_ONLY);
	}
}

/**
 * @brief 调整音量、从发射返回接收以及其他与时间相关的功能,
 * 必须定期调用
 */
static void UiDriver_TimeScheduler()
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

			UiDriver_DisplayDemodMode();                           // 是 - 更新屏幕指示以显示静噪打开/关闭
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
			UiDriver_DisplayDemodMode();                           // 是 - 更新屏幕指示以显示亚音突发开/关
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

		UiDriver_DisplayEncoderTwoMode();

		audio_spkr_volume_update_request = 1;      // 置位取消静音标志以强制取消音频静音 - 以防启动时处于静音状态!
		Codec_MuteDAC(false);                      // 确保取消音频静音
	}
}


/*
 * 告知给定频率(赫兹)下首选的 SSB 解调模式
 */
/**
 * @brief 更改解调器模式
 * @param new_mode 新的解调模式;内部参数 "noskip" 为 TRUE 时包含已禁用的模式
 */

/**
 * @brief 本函数负责按给定的新模式对 UI 布局进行所需的更改,
 * 例如启用正确的编码器框组合等。
 */
typedef struct
{
	int16_t encoder_modes[3];
} encoder_mode_store_t;

/**
 * @brief 函数：执行相关界面驱动操作
 */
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
	UiDriver_UpdateDisplayAfterParamChange();
}


/**
 * @brief 切换到下一个解调模式
 * @param select_alternative_mode 为 true 时选择备用模式序列中的下一个
 */
static void UiDriver_ChangeToNextDemodMode(bool select_alternative_mode)
{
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

/**
 * @brief 波段切换的统一实现:按给定频率切到指定波段
 *
 * 本函数只负责"切到某个波段、并把频率设为 new_freq",new_freq 从哪来由调用者决定。
 * 对外只暴露两个语义明确的入口:
 *   - UiDriver_SelectBandMemory() 用 vfo 槽位里存的频率(虚拟键盘手输频率走这条)
 *   - UiDriver_SelectBandPreset()  用硬编码预设值(波段键 / 触摸选波段走这条)
 * 之所以要分开:虚拟键盘是先把输入频率写进 vfo 槽位再调用切换函数的,
 * 如果切换函数一律跳预设值,手输频率就会被丢弃。
 *
 * @param vfo_sel	使用的 VFO A/B
 * @param new_band_index 新的频段索引
 * @param new_freq	切换后要设置的拨盘频率(Hz)
 */
static void UiDriver_ApplyBandSelection(uint16_t vfo_sel, uint8_t new_band_index, uint32_t new_freq)
{
		if(vfo_sel >= VFO_MAX || new_band_index >= MAX_BANDS || !band_enabled[new_band_index])
		{
			return;
		}

		// TODO: 与 UiDriverProcessFunctionKeyClick 中约第 2053 行的代码非常相似
		df.tune_new = new_freq;

		bool new_lsb = RadioManagement_CalculateCWSidebandMode();

		uint16_t new_dmod_mode = vfo[vfo_sel].band[new_band_index].decod_mode;
		uint16_t new_digital_mode = vfo[vfo_sel].band[new_band_index].digital_mode;

		bool isNewDigitalMode = ts.digital_mode != new_digital_mode && new_dmod_mode == DEMOD_DIGI;


		// 由于切换频段可能产生可闻的咔哒/噗声,此处需要静音
		RadioManagement_MuteTemporarilyRxAudio();

		ts.digital_mode = new_digital_mode;

		if(ts.dmod_mode != new_dmod_mode || (new_dmod_mode == DEMOD_CW && ts.cw_lsb != new_lsb) || isNewDigitalMode)
		{
			// 更新模式
			ts.cw_lsb = new_lsb;
			RadioManagement_SetDemodMode(new_dmod_mode);
		}

		// 最后通过设置相应的 bandInfo 来更新
		// 对外公开标志
		ts.band = RadioManagement_GetBandInfo(new_band_index);

		UiDriver_UpdateDisplayAfterParamChange();    // 因为模式/滤波器可能已改变
		UiVk_Redraw();		//调用虚拟键盘(用于刷新)
}

/**
 * @brief 切换频段内存。设置 VFO 使用指定频段内存中存储的频率。不保存"旧"值。
 *
 * @note 本入口保持"载入槽位里存的值"这一原始语义,供虚拟键盘手输频率使用
 *       (它先把输入值写进 vfo 槽位)。波段键请使用 UiDriver_SelectBandPreset()。
 *
 * @param vfo_sel	使用的 VFO A/B
 * @param new_band_index 新的频段索引
 */
void UiDriver_SelectBandMemory(uint16_t vfo_sel, uint8_t new_band_index)
{
	if (vfo_sel >= VFO_MAX || new_band_index >= MAX_BANDS)
	{
		return;		// 越界时不能让下面的数组下标访问越界
	}
	UiDriver_ApplyBandSelection(vfo_sel, new_band_index, vfo[vfo_sel].band[new_band_index].dial_value);
}

/**
 * @brief 跳转到指定波段的硬编码预设值
 *
 * 预设值 = bandInfo[].tune + DEFAULT_FREQ_OFFSET,即
 *   160m 1.813 / 80m 3.503 / 60m 5.253 / 40m 7.003 / 30m 10.103 /
 *   20m 14.003 / 17m 18.071 / 15m 21.003 / 12m 24.893 / 10m 28.003 MHz
 * 这些值来自硬编码的波段表,用户不可修改,也不受"上次在这里调到多少"影响。
 *
 * @param vfo_sel	使用的 VFO A/B
 * @param new_band_index 新的频段索引
 */
void UiDriver_SelectBandPreset(uint16_t vfo_sel, uint8_t new_band_index)
{
	if (new_band_index >= MAX_BANDS)
	{
		return;
	}

	uint32_t preset = RadioManagement_GetBandInfo(new_band_index)->tune + DEFAULT_FREQ_OFFSET;

	// 防御性钳位:正常波段表里预设值必然落在可调范围内,这里只是防止越界设频
	if (preset < RADIO_BAND_SELECT_MIN_FREQ)
	{
		preset = RADIO_BAND_SELECT_MIN_FREQ;
	}
	else if (preset > RADIO_BAND_SELECT_WRAP_FREQ)
	{
		preset = RADIO_BAND_SELECT_WRAP_FREQ;
	}

	UiDriver_ApplyBandSelection(vfo_sel, new_band_index, preset);
}

/**
 * @brief 按预设值(tune)升序查找上/下一个已启用波段,越界回绕
 *
 * 用预设值排序而不是 band_mode 枚举顺序,是因为枚举顺序里 2200m/630m/160m
 * 排在最后,按表序循环会出现"从 23cm 跳到 2200m"这类不按频率走的跳变。
 * 回绕时:向上取预设值最小者,向下取预设值最大者。
 *
 * @param current_tune 当前波段的预设值(bandInfo[].tune)
 * @param is_up true = 向更高频率的波段
 * @return 目标波段索引;若一个已启用波段都没有则返回 0(调用方会因 band_enabled 而放弃)
 */
static uint8_t UiDriver_NextBandByPreset(uint32_t current_tune, bool is_up)
{
	uint8_t  best = 0;
	uint32_t best_tune = 0;
	bool     found = false;

	// 第一趟:严格高于/低于当前预设值中最近的一个
	for (int idx = 0; idx < MAX_BANDS; idx++)
	{
		if (band_enabled[idx] == false)
		{
			continue;
		}

		const uint32_t tune = RadioManagement_GetBandInfo((uint8_t)idx)->tune;

		bool candidate;
		if (is_up)
		{
			candidate = (tune > current_tune) && (found == false || tune < best_tune);
		}
		else
		{
			candidate = (tune < current_tune) && (found == false || tune > best_tune);
		}

		if (candidate)
		{
			best = (uint8_t)idx;
			best_tune = tune;
			found = true;
		}
	}

	if (found)
	{
		return best;
	}

	// 第二趟:已到端点,回绕到另一端
	for (int idx = 0; idx < MAX_BANDS; idx++)
	{
		if (band_enabled[idx] == false)
		{
			continue;
		}

		const uint32_t tune = RadioManagement_GetBandInfo((uint8_t)idx)->tune;

		if ((found == false)
				|| (is_up ? (tune < best_tune) : (tune > best_tune)))
		{
			best = (uint8_t)idx;
			best_tune = tune;
			found = true;
		}
	}

	return best;
}

/**
 * @brief 发起频段切换。
 * @param is_up 选择下一个更高的频段,否则切换到下一个更低的频段
 *
 * @note 切换目标是硬编码预设值(见 UiDriver_SelectBandPreset),不是上次调谐到的频率。
 *       基准取自 ts.band —— 它现在由当前频率推导(见 UiDriver_DisplayBandForFreq),
 *       因此频率落在业余波段之外时,Bnd 显示的是"应当使用的波段",±1 档也以它为基准。
 */
static void UiDriver_ChangeBand(bool is_up)
{

	// 发射期间不允许切换频段
	if(ts.txrx_mode != TRX_MODE_TX)
	{

		vfo_name_t vfo_sel = get_active_vfo();

		uint8_t curr_band_index = ts.band->band_mode; // 当前所选频段在频段表中的索引


		// 保存旧频段值
		// 注意:这段保存只服务于 VFO A/B 的逐波段回忆,波段键本身已不再读它
		// (UiDriver_SelectBandPreset 一律用硬编码预设值)。
		if(curr_band_index < (MAX_BANDS) && ts.cat_band_index == 255)
		{
			// 保存拨盘值,但仅在不处于"CAT 模式"时
			vfo[vfo_sel].band[curr_band_index].dial_value = df.tune_old;
			vfo[vfo_sel].band[curr_band_index].decod_mode = ts.dmod_mode;
			vfo[vfo_sel].band[curr_band_index].digital_mode = ts.digital_mode;
		}
		else
		{
			ts.cat_band_index = 255;
		}

		// 按预设值顺序找上/下一个已启用波段,越界回绕
		const uint8_t new_band_index = UiDriver_NextBandByPreset(ts.band->tune, is_up);

		UiDriver_SelectBandPreset(vfo_sel, new_band_index);
	}
}


/**
 * @brief 读取频率编码器的变化,并通过设置全局变量发起频率变更。
 *
 * @return 检测到频率变更并已在全局变量中设置新调谐频率时返回 true。
 */
static bool UiDriver_CheckFrequencyEncoder()
{
	int 		pot_diff;
	bool		retval = false;
	int		enc_multiplier;
	static float 	enc_speed_avg = 0.0;  //保存平均后的编码器速度
	int		delta_t, enc_speed;

	pot_diff = UiDriverEncoderRead(ENCFREQ);


	if (pot_diff != 0)
	{
		delta_t = ts.audio_int_counter;  // 获取自上次编码器变化以来的节拍差
		ts.audio_int_counter = 0;		 //复位节拍计数器

		UiDriver_LcdBlankingStartTimer();	// 计算/处理 LCD 熄屏定时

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


#ifdef UI_BRD_MCHF
        // Dedicated E4 TUN mode is restricted to the supported HF range.
        // Clamp after acceleration quantisation so a large step cannot jump
        // through the 1.8 MHz lower boundary.
        if (ui_e4_state == UI_E4_TUNING && df.tune_new < 1800000U)
        {
            df.tune_new = 1800000U;
        }
#endif

		retval = true;
	}
	return retval;
}



/**
 * @brief 检查编码器一的变化并执行相应操作
 */
#ifdef UI_BRD_MCHF

/**
 * @brief E4 ADJ 模式可调整参数枚举
 *
 * 定义 ADJ (调整) 模式下所有可通过编码器调整的参数。
 * 参数按功能分组排列，部分参数仅在特定条件下可用。
 */
typedef enum
{
    E4_ADJ_AF_GAIN = 0,   ///< 音频增益 (AF Gain)
    E4_ADJ_RF_GAIN,       ///< RF 增益 / FM 静噪阈值
    E4_ADJ_RIT,           ///< RIT 偏移 (仅接收模式)
    E4_ADJ_INPUT_GAIN,    ///< 输入增益 (MIC/LINE)
    E4_ADJ_TX_COMP,       ///< 发射压缩器等级
    E4_ADJ_NB_LEVEL,      ///< 噪声抑制器 (NB) 强度
    E4_ADJ_NR_LEVEL,      ///< 降噪 (NR) 强度
    E4_ADJ_BASS,          ///< 低音增益
    E4_ADJ_TREBLE,        ///< 高音增益
    E4_ADJ_NOTCH_FREQ,    ///< 手动陷波频率
    E4_ADJ_PEAK_FREQ,     ///< 峰值滤波频率
    E4_ADJ_CW_SPEED,      ///< CW 键控速度 (WPM)
    E4_ADJ_SIDETONE,      ///< 侧音增益
    E4_ADJ_RTTY_SPEED,    ///< RTTY 速度
    E4_ADJ_RTTY_SHIFT,    ///< RTTY 频移
    E4_ADJ_PSK_SPEED,     ///< PSK 速度
    E4_ADJ_QUICK,         ///< 快捷功能入口
    E4_ADJ_COUNT          ///< 参数总数
} UiE4AdjustId;

/**
 * @brief E4 QCK 模式快捷功能枚举
 *
 * 定义 QCK (快捷) 模式下所有可用的快捷功能。
 * 这些功能提供快速访问常用设置的途径。
 */
typedef enum
{
    E4_QCK_NB = 0,        ///< 噪声抑制器开关
    E4_QCK_DSP,           ///< DSP 模式切换
    E4_QCK_INPUT,         ///< 发射输入源选择
    E4_QCK_MACRO,         ///< 宏按键
    E4_QCK_KEYER_MODE,    ///< 键控模式
    E4_QCK_DIGITAL_MODE,  ///< 数字模式选择
    E4_QCK_FILTER,        ///< 滤波器选择
    E4_QCK_BAND,          ///< 频段选择
    E4_QCK_DYNAMIC_TUNE,  ///< 动态调谐
    E4_QCK_SPECTRUM,      ///< 频谱显示
    E4_QCK_COUNT          ///< 功能总数
} UiE4QuickId;

/**
 * @brief E4 项目文本结构
 *
 * 存储每个 E4 项目的短名称 (用于紧凑行显示)
 * 和长名称 (用于活动行显示)。
 */
typedef struct
{
    const char* short_name;  ///< 短名称 (3-4字符)
    const char* long_name;   ///< 长名称 (完整描述)
} UiE4ItemText;

/** @brief ADJ 模式参数文本表 */
static const UiE4ItemText ui_e4_adjust_text[E4_ADJ_COUNT] =
{
    { "AFG", "Audio Gain" },      // E4_ADJ_AF_GAIN
    { "AGC", "RF/SQL Gain" },     // E4_ADJ_RF_GAIN
    { "RIT", "RIT Offset" },      // E4_ADJ_RIT
    { "IN",  "Input Gain" },      // E4_ADJ_INPUT_GAIN
    { "CMP", "TX Compress" },     // E4_ADJ_TX_COMP
    { "NB",  "NB Strength" },     // E4_ADJ_NB_LEVEL
    { "NR",  "NR Strength" },     // E4_ADJ_NR_LEVEL
    { "BAS", "Bass Gain" },       // E4_ADJ_BASS
    { "TRB", "Treble Gain" },     // E4_ADJ_TREBLE
    { "MNT", "Notch Freq" },      // E4_ADJ_NOTCH_FREQ
    { "PEK", "Peak Freq" },       // E4_ADJ_PEAK_FREQ
    { "WPM", "CW Speed" },        // E4_ADJ_CW_SPEED
    { "STG", "Sidetone Gain" },   // E4_ADJ_SIDETONE
    { "RTS", "RTTY Speed" },      // E4_ADJ_RTTY_SPEED
    { "SFT", "RTTY Shift" },      // E4_ADJ_RTTY_SHIFT
    { "PSK", "PSK Speed" },       // E4_ADJ_PSK_SPEED
    { "Q",   "Quick Actions" }    // E4_ADJ_QUICK
};

/** @brief QCK 模式快捷功能文本表 */
static const UiE4ItemText ui_e4_quick_text[E4_QCK_COUNT] =
{
    { "NB",  "Noise Blank" },     // E4_QCK_NB
    { "DSP", "DSP Mode" },        // E4_QCK_DSP
    { "IN",  "TX Input" },        // E4_QCK_INPUT
    { "MAC", "Macro Keys" },      // E4_QCK_MACRO
    { "KMD", "Keyer Mode" },      // E4_QCK_KEYER_MODE
    { "DIG", "Digital Mode" },    // E4_QCK_DIGITAL_MODE
    { "FIL", "Filter" },          // E4_QCK_FILTER
    { "BND", "Band" },            // E4_QCK_BAND
    { "DYN", "Dynamic Tune" },    // E4_QCK_DYNAMIC_TUNE
    { "SCP", "Spectrum" }         // E4_QCK_SPECTRUM
};

static int8_t UiDriver_E4Direction(int32_t pot_diff)
{
    return pot_diff < 0 ? -1 : 1;
}

static bool UiDriver_E4AdjustApplicable(uint8_t item)
{
    switch ((UiE4AdjustId)item)
    {
    case E4_ADJ_RIT:
        return ts.txrx_mode == TRX_MODE_RX;
    case E4_ADJ_INPUT_GAIN:
        return ts.tx_audio_source == TX_AUDIO_MIC || ts.tx_audio_source == TX_AUDIO_LINEIN_L || ts.tx_audio_source == TX_AUDIO_LINEIN_R;
    case E4_ADJ_TX_COMP:
        return ts.dmod_mode != DEMOD_CW && ts.dmod_mode != DEMOD_DIGI;
    case E4_ADJ_NB_LEVEL:
        return is_dsp_nb() && ts.dmod_mode != DEMOD_FM;
    case E4_ADJ_NR_LEVEL:
        return is_dsp_nr();
    case E4_ADJ_NOTCH_FREQ:
        return is_dsp_mnotch();
    case E4_ADJ_PEAK_FREQ:
        return is_dsp_mpeak();
    case E4_ADJ_CW_SPEED:
        return ts.dmod_mode == DEMOD_CW;
    case E4_ADJ_SIDETONE:
        return RadioManagement_UsesTxSidetone();
    case E4_ADJ_RTTY_SPEED:
    case E4_ADJ_RTTY_SHIFT:
        return is_demod_rtty();
    case E4_ADJ_PSK_SPEED:
        return is_demod_psk();
    default:
        return true;
    }
}

static bool UiDriver_E4QuickApplicable(uint8_t item)
{
    switch ((UiE4QuickId)item)
    {
    case E4_QCK_NB:
        return ts.dmod_mode != DEMOD_FM;
    case E4_QCK_INPUT:
        return ts.dmod_mode != DEMOD_CW;
    case E4_QCK_FILTER:
        return !ts.tune;
    case E4_QCK_BAND:
        return ts.txrx_mode == TRX_MODE_RX;
    default:
        return true;
    }
}

static uint8_t UiDriver_E4NextApplicable(uint8_t current, int8_t direction, uint8_t count, bool (*applicable)(uint8_t))
{
    uint8_t item = current;
    for (uint8_t tries = 0; tries < count; tries++)
    {
        item = direction > 0 ? (uint8_t)((item + 1U) % count) : (uint8_t)((item + count - 1U) % count);
        if (applicable(item))
        {
            return item;
        }
    }
    return current;
}

static void UiDriver_E4EnsureSelection(void)
{
    if (!UiDriver_E4AdjustApplicable(ui_e4_adjust_item))
    {
        ui_e4_adjust_item = UiDriver_E4NextApplicable(ui_e4_adjust_item, 1, E4_ADJ_COUNT, UiDriver_E4AdjustApplicable);
    }
    if (!UiDriver_E4QuickApplicable(ui_e4_quick_item))
    {
        ui_e4_quick_item = UiDriver_E4NextApplicable(ui_e4_quick_item, 1, E4_QCK_COUNT, UiDriver_E4QuickApplicable);
    }
}

static void UiDriver_E4FormatAdjustValue(uint8_t item, char* out, size_t out_len)
{
    switch ((UiE4AdjustId)item)
    {
    case E4_ADJ_AF_GAIN:
        snprintf(out, out_len, "%u", ts.rx_gain[RX_AUDIO_SPKR].value);
        break;
    case E4_ADJ_RF_GAIN:
        snprintf(out, out_len, "%d", ts.dmod_mode == DEMOD_FM ? ts.fm_sql_threshold : agc_wdsp_conf.thresh);
        break;
    case E4_ADJ_RIT:
        snprintf(out, out_len, "%+d", ts.rit_value);
        break;
    case E4_ADJ_INPUT_GAIN:
        if (ts.tx_audio_source == TX_AUDIO_MIC)
            snprintf(out, out_len, "MIC %u", ts.tx_gain[ts.tx_audio_source]);
        else if (ts.tx_audio_source == TX_AUDIO_LINEIN_L)
            snprintf(out, out_len, "L-L %u", ts.tx_gain[ts.tx_audio_source]);
        else if (ts.tx_audio_source == TX_AUDIO_LINEIN_R)
            snprintf(out, out_len, "L-R %u", ts.tx_gain[ts.tx_audio_source]);
        else
            snprintf(out, out_len, "EXT");
        break;
    case E4_ADJ_TX_COMP:
        if (ts.tx_comp_level == TX_AUDIO_COMPRESSION_MIN) snprintf(out, out_len, "OFF");
        else if (ts.tx_comp_level == TX_AUDIO_COMPRESSION_MAX) snprintf(out, out_len, "CUS");
        else snprintf(out, out_len, "%d", ts.tx_comp_level);
        break;
    case E4_ADJ_NB_LEVEL:
        snprintf(out, out_len, "%u", ts.dsp.nb_setting);
        break;
    case E4_ADJ_NR_LEVEL:
        snprintf(out, out_len, "%u", ts.dsp.nr_strength);
        break;
    case E4_ADJ_BASS:
        snprintf(out, out_len, "%d", ts.txrx_mode == TRX_MODE_TX ? ts.dsp.tx_bass_gain : ts.dsp.bass_gain);
        break;
    case E4_ADJ_TREBLE:
        snprintf(out, out_len, "%d", ts.txrx_mode == TRX_MODE_TX ? ts.dsp.tx_treble_gain : ts.dsp.treble_gain);
        break;
    case E4_ADJ_NOTCH_FREQ:
        snprintf(out, out_len, "%lu", ts.dsp.notch_frequency);
        break;
    case E4_ADJ_PEAK_FREQ:
        snprintf(out, out_len, "%lu", ts.dsp.peak_frequency);
        break;
    case E4_ADJ_CW_SPEED:
        snprintf(out, out_len, "%u WPM", ts.cw_keyer_speed);
        break;
    case E4_ADJ_SIDETONE:
        snprintf(out, out_len, "%u", ts.cw_sidetone_gain);
        break;
    case E4_ADJ_RTTY_SPEED:
        snprintf(out, out_len, "%s", rtty_speeds[rtty_ctrl_config.speed_idx].label);
        break;
    case E4_ADJ_RTTY_SHIFT:
        snprintf(out, out_len, "%s", rtty_shifts[rtty_ctrl_config.shift_idx].label);
        break;
    case E4_ADJ_PSK_SPEED:
        snprintf(out, out_len, "%s", psk_speeds[psk_ctrl_config.speed_idx].label);
        break;
    case E4_ADJ_QUICK:
        snprintf(out, out_len, "OPEN");
        break;
    default:
        snprintf(out, out_len, "-");
        break;
    }
}

static const char* UiDriver_E4DspModeText(uint8_t mode)
{
    static const char* const names[DSP_SWITCH_MAX] = { "OFF", "NR", "A-NOT", "NR+NOT", "M-NOT", "PEAK" };
    return mode < DSP_SWITCH_MAX ? names[mode] : "?";
}

static const char* UiDriver_E4InputText(void)
{
    static const char* const names[TX_AUDIO_NUM] = { "MIC", "LINE-L", "LINE-R", "DIG", "DIG-IQ" };
    return ts.tx_audio_source < TX_AUDIO_NUM ? names[ts.tx_audio_source] : "?";
}

static const char* UiDriver_E4KeyerModeText(void)
{
    static const char* const names[] = { "IAMB-B", "IAMB-A", "STRAIGHT", "ULTIM" };
    return ts.cw_keyer_mode <= CW_KEYER_MODE_ULTIMATE ? names[ts.cw_keyer_mode] : "?";
}

static void UiDriver_E4FormatQuickValue(uint8_t item, char* out, size_t out_len)
{
    const char* names[2] = { NULL, NULL };
    switch ((UiE4QuickId)item)
    {
    case E4_QCK_NB:
        snprintf(out, out_len, "%s", is_dsp_nb() ? "ON" : "OFF");
        break;
    case E4_QCK_DSP:
        snprintf(out, out_len, "%s", UiDriver_E4DspModeText(ts.dsp.mode));
        break;
    case E4_QCK_INPUT:
        snprintf(out, out_len, "%s", UiDriver_E4InputText());
        break;
    case E4_QCK_MACRO:
        snprintf(out, out_len, "%s", ts.keyer_mode.active ? "ON" : "OFF");
        break;
    case E4_QCK_KEYER_MODE:
        snprintf(out, out_len, "%s", UiDriver_E4KeyerModeText());
        break;
    case E4_QCK_DIGITAL_MODE:
        if (ts.digital_mode < DigitalMode_Num_Modes)
            snprintf(out, out_len, "%s", digimodes[ts.digital_mode].label);
        else
            snprintf(out, out_len, "?");
        break;
    case E4_QCK_FILTER:
        AudioFilter_GetNamesOfFilterPath(ts.filter_path, names);
        snprintf(out, out_len, "%s", names[1] != NULL ? names[1] : names[0]);
        break;
    case E4_QCK_BAND:
        snprintf(out, out_len, "%s", ts.band != NULL ? ts.band->name : "GEN");
        break;
    case E4_QCK_DYNAMIC_TUNE:
        snprintf(out, out_len, "%s", (ts.flags1 & FLAGS1_DYN_TUNE_ENABLE) ? "ON" : "OFF");
        break;
    case E4_QCK_SPECTRUM:
        switch (UiDriver_GetSpectrumMode())
        {
        case SPECTRUM_WATERFALL: snprintf(out, out_len, "WFALL"); break;
        case SPECTRUM_SCOPE: snprintf(out, out_len, "SCOPE"); break;
        case SPECTRUM_DUAL: snprintf(out, out_len, "DUAL"); break;
        default: snprintf(out, out_len, "OFF"); break;
        }
        break;
    default:
        snprintf(out, out_len, "-");
        break;
    }
}

/**
 * @defgroup E4_Panel E4 编码器面板布局 (320x240)
 * @brief MCHF 板专用的单编码器用户界面系统
 *
 * E4 面板是 mcHF/RS-918 设备的核心用户界面组件，提供：
 * - 5行参数显示区域 (ADJ/QCK 模式)
 * - 中央高亮活动行 (2行高)
 * - 橙色边框标识
 * - 与 LEFTBOX 列协同工作
 *
 * 布局结构：
 * - 面板区域: x=0, y=16, w=116, h=72 (6行)
 * - 活动行: y=40, h=24 (第3-4行)
 * - 边框: 2px 橙色
 * @{
 */

#define E4_PANEL_X                 0U      ///< 面板左上角 X 坐标
#define E4_PANEL_Y                 16U     ///< 面板左上角 Y 坐标
#define E4_PANEL_FRAME_Y           15U     ///< 面板边框起始 Y 坐标 (含1px边框)
#define E4_PANEL_W                 116U    ///< 面板宽度 (像素)
#define E4_PANEL_ROW_H             12U     ///< 单行高度 (像素)
#define E4_PANEL_ACTIVE_Y          (E4_PANEL_Y + 2U * E4_PANEL_ROW_H)  ///< 活动行起始 Y
#define E4_PANEL_ACTIVE_H          (2U * E4_PANEL_ROW_H)               ///< 活动行高度 (2行)
#define E4_ADJ_VISIBLE_COUNT       5U      ///< ADJ 模式可见行数
#define E4_QUICK_VISIBLE_COUNT     5U      ///< QCK 模式可见行数
#define E4_ADJ_PANEL_H             (6U * E4_PANEL_ROW_H)  ///< ADJ 面板总高度
#define E4_QUICK_PANEL_H           (6U * E4_PANEL_ROW_H)  ///< QCK 面板总高度
#define E4_PANEL_FRAME_H           (E4_QUICK_PANEL_H + 4U) ///< 含边框总高度
#define E4_PANEL_CLEAR_H           E4_PANEL_FRAME_H        ///< 清屏高度
#define E4_PANEL_FONT              0U      ///< 面板字体 (8x12 粗体等宽)

/** @} */ // end of E4_Panel group

static bool ui_e4_step_marker_drawn = false;
static uint16_t ui_e4_marker_x = 0;
static uint16_t ui_e4_marker_y = 0;
static uint16_t ui_e4_marker_width = 0;
static bool ui_e4_marker_split = false;

static void UiDriver_E4DrawBorder(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint32_t color, uint8_t thickness)
{
    for (uint8_t inset = 0; inset < thickness && (uint16_t)(inset * 2U) < w && (uint16_t)(inset * 2U) < h; inset++)
    {
        UiLcdHy28_DrawEmptyRect(x + inset, y + inset, h - (uint16_t)(inset * 2U) - 1U,
                w - (uint16_t)(inset * 2U) - 1U, color);
    }
}

static void UiDriver_E4DrawCompactRow(uint16_t y, const char* short_name, const char* value)
{
    UiLcdHy28_DrawFullRect(E4_PANEL_X, y, E4_PANEL_ROW_H, E4_PANEL_W, Black);
    UiLcdHy28_PrintText(E4_PANEL_X + 3U, y + 1U, short_name, Grey2, Black, E4_PANEL_FONT);
    UiLcdHy28_PrintTextRight(E4_PANEL_X + E4_PANEL_W - 3U, y + 1U, value, Grey2, Black, E4_PANEL_FONT);
}

static void UiDriver_E4DrawActiveRows(uint16_t y, const char* long_name, const char* value, bool quick, bool editing)
{
    const uint32_t value_bg = editing ? Orange : Black;
    const uint32_t value_fg = editing ? Black : White;
    const uint16_t name_x = E4_PANEL_X + (quick ? 16U : 3U);
    const uint16_t name_w = E4_PANEL_W - (quick ? 19U : 6U);

    // Navigation highlights the center name row throughout the complete E4
    // list. Editing keeps the current full two-row orange selection. Draw the
    // thick center border before the glyphs so it cannot cut off their tops.
    UiLcdHy28_DrawFullRect(E4_PANEL_X, y, E4_PANEL_ROW_H, E4_PANEL_W, Orange);
    UiLcdHy28_DrawFullRect(E4_PANEL_X, y + E4_PANEL_ROW_H, E4_PANEL_ROW_H, E4_PANEL_W, value_bg);
    UiDriver_E4DrawBorder(E4_PANEL_X, y, E4_PANEL_W, E4_PANEL_ACTIVE_H, Orange, 3U);
    if (quick)
    {
        UiLcdHy28_PrintText(E4_PANEL_X + 4U, y + 1U, "Q", Black, Orange, E4_PANEL_FONT);
    }
    UiLcdHy28_PrintTextCentered(name_x, y + 1U, name_w, long_name, Black, Orange, E4_PANEL_FONT);
    UiLcdHy28_PrintTextCentered(E4_PANEL_X + 3U, y + E4_PANEL_ROW_H + 1U, E4_PANEL_W - 6U,
            value, value_fg, value_bg, E4_PANEL_FONT);

    // The value row's background/text repaint can cover the lower edge of the
    // center selection frame. Restore only that edge after the glyphs; doing a
    // second full border pass would clip the top of the center name again.
    UiLcdHy28_DrawStraightLineDouble(E4_PANEL_X,
            y + E4_PANEL_ACTIVE_H - 1U, E4_PANEL_W, LCD_DIR_HORIZONTAL, Orange);
}

static void UiDriver_E4BuildVisibleItems(uint8_t* visible, uint8_t visible_count, uint8_t current,
        uint8_t count, bool (*applicable)(uint8_t))
{
    const uint8_t center = 2U;
    visible[center] = current;
    for (uint8_t idx = center; idx > 0U; idx--)
    {
        visible[idx - 1U] = UiDriver_E4NextApplicable(visible[idx], -1, count, applicable);
    }
    for (uint8_t idx = center + 1U; idx < visible_count; idx++)
    {
        visible[idx] = UiDriver_E4NextApplicable(visible[idx - 1U], 1, count, applicable);
    }
}

static void UiDriver_E4RenderAdjustPanel(void)
{
    uint8_t visible[E4_ADJ_VISIBLE_COUNT];
    char value[20];

    UiDriver_E4BuildVisibleItems(visible, E4_ADJ_VISIBLE_COUNT, ui_e4_adjust_item,
            E4_ADJ_COUNT, UiDriver_E4AdjustApplicable);
    for (uint8_t row = 0; row < E4_ADJ_VISIBLE_COUNT; row++)
    {
        const uint8_t item = visible[row];
        UiDriver_E4FormatAdjustValue(item, value, sizeof(value));
        if (row == 2U)
        {
            UiDriver_E4DrawActiveRows(E4_PANEL_ACTIVE_Y, ui_e4_adjust_text[item].long_name, value,
                    false, ui_e4_state == UI_E4_ADJ_SET);
        }
        else
        {
            const uint16_t y = row < 2U
                    ? (uint16_t)(E4_PANEL_Y + row * E4_PANEL_ROW_H)
                    : (uint16_t)(E4_PANEL_ACTIVE_Y + E4_PANEL_ACTIVE_H + (row - 3U) * E4_PANEL_ROW_H);
            UiDriver_E4DrawCompactRow(y, ui_e4_adjust_text[item].short_name, value);
        }
    }
    UiDriver_E4DrawBorder(E4_PANEL_X, E4_PANEL_FRAME_Y, E4_PANEL_W, E4_PANEL_FRAME_H, Orange, 2U);
}

static void UiDriver_E4RenderQuickPanel(void)
{
    uint8_t visible[E4_QUICK_VISIBLE_COUNT];
    char value[20];

    UiDriver_E4BuildVisibleItems(visible, E4_QUICK_VISIBLE_COUNT, ui_e4_quick_item,
            E4_QCK_COUNT, UiDriver_E4QuickApplicable);
    for (uint8_t row = 0; row < E4_QUICK_VISIBLE_COUNT; row++)
    {
        const uint8_t item = visible[row];
        UiDriver_E4FormatQuickValue(item, value, sizeof(value));
        if (row == 2U)
        {
            UiDriver_E4DrawActiveRows(E4_PANEL_ACTIVE_Y, ui_e4_quick_text[item].long_name, value,
                    true, ui_e4_state == UI_E4_QCK_SET);
        }
        else
        {
            const uint16_t y = row < 2U
                    ? (uint16_t)(E4_PANEL_Y + row * E4_PANEL_ROW_H)
                    : (uint16_t)(E4_PANEL_ACTIVE_Y + E4_PANEL_ACTIVE_H + (row - 3U) * E4_PANEL_ROW_H);
            UiDriver_E4DrawCompactRow(y, ui_e4_quick_text[item].short_name, value);
        }
    }
    UiDriver_E4DrawBorder(E4_PANEL_X, E4_PANEL_FRAME_Y, E4_PANEL_W, E4_PANEL_FRAME_H, Orange, 2U);
}

/**
 * @brief 渲染 DSP 状态框
 *
 * 在 LEFTBOX_DSP 区域 (x=0, y=145, w=58, h=13) 显示当前 DSP 模式。
 * 此框是 LEFTBOX 列的第 2 个框，位于 AGC 框下方、滤波器框上方。
 *
 * 显示内容根据激活的 DSP 功能组合：
 * - "DSP OFF" - 无 DSP 功能激活 (灰色)
 * - "NR" - 噪声抑制激活
 * - "A-NOTCH" - 自动陷波激活
 * - "NR+NOTC" - NR + 自动陷波同时激活
 * - "M-NOTCH" - 手动陷波激活
 * - "PEAK" - 峰值滤波激活
 * - "ERROR" - 未知组合 (灰色)
 *
 * @note 此函数由 UiDriver_E4RenderPanel() 调用，确保与 E4 面板同步刷新
 * @see UiDriver_E4RenderPanel(), UiDriver_GetActiveDSPFunctions()
 */
static void UiDriver_E4RenderDSPStatus(void)
{
    // 使用统一的 LEFTBOX_DSP 布局定义 (x=0, y=145, w=58, h=13)
    const UiArea_t* dsp = &ts.Layout->LEFTBOX_DSP;

    uint32_t dsp_functions_active = UiDriver_GetActiveDSPFunctions();
    const char* mode_text = "DSP";
    uint32_t text_color = White;

    // 根据激活的 DSP 功能选择显示文本
    switch (dsp_functions_active)
    {
    case 0:
        mode_text = "DSP OFF";
        text_color = Grey2;  // 未激活时使用灰色
        break;
    case DSP_NR_ENABLE:
        mode_text = "NR";
        break;
    case DSP_NOTCH_ENABLE:
        mode_text = "A-NOTCH";
        break;
    case DSP_NOTCH_ENABLE | DSP_NR_ENABLE:
        mode_text = "NR+NOTC";
        break;
    case DSP_MNOTCH_ENABLE:
        mode_text = "M-NOTCH";
        break;
    case DSP_MPEAK_ENABLE:
        mode_text = "PEAK";
        break;
    default:
        mode_text = "ERROR";
        text_color = Grey2;
        break;
    }

    // 绘制边框（与 LeftBoxDisplay 保持一致：h-2, w-2）
    UiLcdHy28_DrawEmptyRect(dsp->x, dsp->y, dsp->h - 2, dsp->w - 2, Blue);
    // 填充背景
    UiLcdHy28_DrawFullRect(dsp->x + 1, dsp->y + 1, dsp->h - 2, dsp->w - 2, Blue);
    // 显示文本（垂直居中）
    UiLcdHy28_PrintTextCentered(dsp->x + 1, dsp->y, dsp->w - 3, mode_text,
            text_color, Blue, 0);
}

/**
 * @brief 渲染 E4 编码器主面板
 *
 * 这是 E4 用户界面的核心渲染函数，负责绘制整个编码器面板区域。
 * 面板支持两种模式：
 * - ADJ (调整模式): 显示可调整的参数列表
 * - QCK (快捷模式): 显示快捷功能列表
 *
 * 面板结构 (5行可见 + 1行活动行):
 * - 行 0-1: 上方参数行 (紧凑显示)
 * - 行 2-3: 中央活动行 (高亮显示，2行高)
 * - 行 4: 下方参数行 (紧凑显示)
 *
 * 渲染流程：
 * 1. 检查屏幕尺寸和菜单模式 (仅 320x240，非菜单模式)
 * 2. 确保当前选择有效
 * 3. 清除面板区域 (防止 ADJ/QCK 切换残留)
 * 4. 根据当前状态渲染 ADJ 或 QCK 面板
 * 5. 在面板下方绘制 DSP 状态框
 *
 * @note 此函数在以下情况被调用：
 *       - 编码器旋转时
 *       - 编码器按钮按下时
 *       - 相关参数值改变时
 *       - 屏幕刷新时
 *
 * @see UiDriver_E4RenderAdjustPanel(), UiDriver_E4RenderQuickPanel(),
 *      UiDriver_E4RenderDSPStatus(), UiDriver_E4EnsureSelection()
 */
static void UiDriver_E4RenderPanel(void)
{
    // 仅在 320x240 分辨率且非菜单模式下渲染
    if (ts.Layout->Size.x != 320 || ts.menu_mode)
    {
        return;
    }

    // 确保当前选择的项目有效 (处理模式切换后的无效选择)
    UiDriver_E4EnsureSelection();

    // 清除整个面板区域，防止 ADJ/QCK 切换时留下残留显示
    // 使用最大高度确保完全清除
    UiLcdHy28_DrawFullRect(E4_PANEL_X, E4_PANEL_FRAME_Y, E4_PANEL_CLEAR_H, E4_PANEL_W, Black);

    // 根据当前状态渲染对应的面板
    if (ui_e4_state == UI_E4_QCK_NAV || ui_e4_state == UI_E4_QCK_SET)
    {
        UiDriver_E4RenderQuickPanel();   // 快捷功能面板
    }
    else
    {
        UiDriver_E4RenderAdjustPanel();  // 参数调整面板
    }

    // 在 E4 面板下方绘制 DSP 状态框 (y=145)
    // 确保 DSP 状态与面板同步更新
    UiDriver_E4RenderDSPStatus();
}

static void UiDriver_E4StepText(char* out, size_t out_len)
{
    if (df.tuning_step >= 1000000U)
        snprintf(out, out_len, "TUN %lu MHz", df.tuning_step / 1000000U);
    else if (df.tuning_step >= 1000U)
        snprintf(out, out_len, "TUN %lu kHz", df.tuning_step / 1000U);
    else
        snprintf(out, out_len, "TUN %lu Hz", df.tuning_step);
}

static void UiDriver_E4ClearStepMarker(void)
{
    if (!ui_e4_step_marker_drawn)
    {
        return;
    }

    // Clear only the marker that was actually drawn. The former full-width
    // cleanup crossed the large frequency display and damaged glyph rows.
    UiLcdHy28_DrawStraightLineDouble(ui_e4_marker_x, ui_e4_marker_y,
            ui_e4_marker_width, LCD_DIR_HORIZONTAL, Black);
    if (ui_e4_marker_split)
    {
        UiLcdHy28_DrawStraightLineDouble(ui_e4_marker_x, ui_e4_marker_y + 12U,
                ui_e4_marker_width, LCD_DIR_HORIZONTAL, Black);
    }
    ui_e4_step_marker_drawn = false;
    ui_e4_marker_split = false;
}

static void UiDriver_E4RenderStepMarker(void)
{
    UiDriver_E4ClearStepMarker();
    // BW 调节模式期间编码器不再调谐,即使 ui_e4_state 仍是 TUNING
    // (从调谐模式直接长按 BW 进入)也不显示调谐位数标记。
    if (ui_e4_state != UI_E4_TUNING || ui_e4_bw_mode || df.tuning_step == 0U)
    {
        return;
    }

    uint32_t step = df.tuning_step;
    uint8_t pow10 = 0;
    while (step > 1U && step % 10U == 0U)
    {
        step /= 10U;
        pow10++;
    }
    if (step != 1U || pow10 >= MAX_DIGITS)
    {
        return;
    }

    const bool split = is_splitmode();
    const uint16_t font_width = split ? SMALL_FONT_WIDTH : LARGE_FONT_WIDTH;
    const uint16_t x_pos = split ? ts.Layout->TUNE_SPLIT_FREQ_X : ts.Layout->TUNE_FREQ.x;
    // The large 16x24 glyphs end at y+23. Keep a two-pixel gap before the
    // marker so drawing or clearing it cannot nick the bottom of a digit.
    const uint16_t y_pos = split ? ts.Layout->TUNE_FREQ.y + 12U : ts.Layout->TUNE_FREQ.y + 26U;
    const uint16_t x_right = x_pos + 9U * font_width;
    const uint16_t group_space = 3U * font_width + font_width / 2U;
    const uint16_t line_pos = x_right - (pow10 % 3U) * font_width - (pow10 / 3U) * group_space;
    UiLcdHy28_DrawStraightLineDouble(line_pos, y_pos, font_width, LCD_DIR_HORIZONTAL, White);
    if (split)
    {
        UiLcdHy28_DrawStraightLineDouble(line_pos, ts.Layout->TUNE_SPLIT_FREQ_Y_TX + 12U,
                font_width, LCD_DIR_HORIZONTAL, White);
    }
    ui_e4_marker_x = line_pos;
    ui_e4_marker_y = y_pos;
    ui_e4_marker_width = font_width;
    ui_e4_marker_split = split;
    ui_e4_step_marker_drawn = true;
}

static void UiDriver_E4RenderStatus(void)
{
    if (ts.Layout->Size.x != 320)
    {
        return;
    }

    char status[E4_STATUS_TEXT_MAX];
    // BW 键长按进入的带宽调节模式优先显示,提示编码器当前只调带宽
    if (ui_e4_bw_mode)
    {
        snprintf(status, sizeof(status), "BW ADJ");
    }
    else
    {
        switch (ui_e4_state)
        {
        case UI_E4_ADJ_NAV: snprintf(status, sizeof(status), "ADJ NAV"); break;
        case UI_E4_ADJ_SET: snprintf(status, sizeof(status), "ADJ SET"); break;
        case UI_E4_QCK_NAV: snprintf(status, sizeof(status), "QCK NAV"); break;
        case UI_E4_QCK_SET: snprintf(status, sizeof(status), "QCK SET"); break;
        case UI_E4_TUNING: UiDriver_E4StepText(status, sizeof(status)); break;
        case UI_E4_MENU_NAV: snprintf(status, sizeof(status), "MNU NAV"); break;
        case UI_E4_MENU_SET: snprintf(status, sizeof(status), "MNU SET"); break;
        default: snprintf(status, sizeof(status), "E4"); break;
        }
    }
    // Keep the repaint cell no wider than the longest E4 status. The layout's
    // wider touch region starts 10 px inside the LSB/USB box, so clearing all of
    // it would erase the right edge of that blue box on every status refresh.
    const uint8_t status_font = 4U;
    const uint16_t status_w = UiLcdHy28_TextWidth("TUN 100 kHz", status_font);
    const uint16_t status_x = ts.Layout->TUNE_STEP.x
            + (ts.Layout->TUNE_STEP.w - status_w + 1U) / 2U;

    // 把状态框的屏幕范围登记出去,供频率数字重绘判断"是否画进了本框"。
    ui_e4_status_x = status_x;
    ui_e4_status_w = status_w;

    // 只有文字真的变了、或频率数字刚画进本框范围时,才擦掉重画。
    // 本函数在调谐期间会被 UiDriver_FrequencyUpdateLOandDisplay() 以 100Hz 调用,
    // 而文字只在 E4 状态 / 调谐步进变化时才变 —— 每次省下
    // DrawFullRect(15x88) + 11 个字符 ≈ 1960 像素 ≈ 3ms 的 SPI 时间。
    if (ui_e4_status_dirty || strcmp(status, ui_e4_status_text) != 0)
    {
        UiLcdHy28_DrawFullRect(status_x, ts.Layout->TUNE_STEP.y,
                ts.Layout->TUNE_STEP.h, status_w, Black);
        UiLcdHy28_PrintTextCentered(status_x, ts.Layout->TUNE_STEP.y,
                status_w, status, White, Black, status_font);

        snprintf(ui_e4_status_text, sizeof(ui_e4_status_text), "%s", status);
        ui_e4_status_dirty = false;
    }

    // 调谐位数标记必须每次补画,不做去重:
    // SPLIT 模式下它画在 (TUNE_FREQ.y+12) 和 (TUNE_SPLIT_FREQ_Y_TX+12),
    // 前者正落在小字接收频率数字行内,会被频率重绘擦掉,所以这里要最后补一笔。
    // 它本身很小(双线 16x2,约 64 像素),去重省不下什么。
    UiDriver_E4RenderStepMarker();
}

static float32_t UiDriver_E4PeakMaxFrequency(void)
{
    return ts.filters_p != NULL && ts.filters_p->sample_rate_dec == RX_DECIMATION_RATE_24KHZ ? 10000.0f : 5000.0f;
}

static void UiDriver_E4AdjustValue(int8_t direction)
{
    const int32_t step = direction < 0 ? -1 : 1;
    switch ((UiE4AdjustId)ui_e4_adjust_item)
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
    default:
        break;
    }
    ts.menu_var_changed = true;
    UiDriver_DisplayFButton_F1MenuExit();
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

/**
 * @brief 按方向切换接收滤波器路径(即带宽档位)
 *
 * 统一三处步进行为,保证"按一次 BW 键 == E4 编码器转一格":
 * - BW 键短按 (UiAction_ChangeFilterBW)
 * - BW 键长按进入的 BW 调节模式 (UiDriver_CheckSingleEncoder)
 * - E4 快捷菜单的 FILTER 项 (UiDriver_E4QuickValue)
 *
 * @note 必须使用 PATH_ALL_APPLICABLE,不能使用 PATH_USE_RULES:
 *       PATH_USE_RULES 只认 ts.filter_path_mem[模式][1..4] 里用户配置过的滤波器,
 *       而该表在 EEPROM 中的默认值是 0 (UNUSED,只有 FM 被
 *       AudioFilter_SetDefaultMemories() 硬编码填充),因此除 FM 外查找结果会
 *       原地不动 —— 这正是以前"BW 键按了没反应"的原因。
 *
 * @note 两条调用的顺序不能颠倒:新路径先由 NextApplicableFilterPath 写入
 *       ts.filter_path_mem[模式][0],再由 AudioDriver_SetProcessingChain()
 *       读回并真正生效(见 audio_driver.c 中该函数的说明)。
 *
 * @param direction 大于 0:向上(带宽变大);小于 0:向下
 */
static void UiDriver_E4StepFilterPath(int8_t direction)
{
    AudioFilter_NextApplicableFilterPath(PATH_ALL_APPLICABLE | (direction < 0 ? PATH_DOWN : PATH_UP),
            AudioFilter_GetFilterModeFromDemodMode(ts.dmod_mode), ts.filter_path);
    AudioDriver_SetProcessingChain(ts.dmod_mode, false);
}

static void UiDriver_E4QuickValue(int8_t direction)
{
    switch ((UiE4QuickId)ui_e4_quick_item)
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
        UiDriver_CreateFunctionButtons(false);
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
        UiDriver_UpdateDisplayAfterParamChange();
        break;
    case E4_QCK_BAND:
        UiDriver_ChangeBand(direction > 0);
        break;
    case E4_QCK_DYNAMIC_TUNE:
        if (direction > 0) ts.flags1 |= FLAGS1_DYN_TUNE_ENABLE;
        else ts.flags1 &= ~FLAGS1_DYN_TUNE_ENABLE;
        break;
    case E4_QCK_SPECTRUM:
    {
        SpectrumMode_t mode = UiDriver_GetSpectrumMode();
        if (mode < SPECTRUM_WATERFALL || mode > SPECTRUM_DUAL) mode = SPECTRUM_DUAL;
        mode = direction > 0 ? (SpectrumMode_t)(mode == SPECTRUM_DUAL ? SPECTRUM_WATERFALL : mode + 1) : (SpectrumMode_t)(mode == SPECTRUM_WATERFALL ? SPECTRUM_DUAL : mode - 1);
        UiDriver_SetSpectrumMode(mode);
        UiSpectrum_ResetSpectrum();
        UiSpectrum_Init();
        break;
    }
    default:
        break;
    }
    ts.menu_var_changed = true;
    UiDriver_DisplayFButton_F1MenuExit();
}

static void UiDriver_E4HandleShortPress(void)
{
    if (ui_e4_bw_mode)
    {
        // BW 调节模式期间 E4 按键不参与状态机,避免改动 ui_e4_state 而
        // 破坏"其他选项不动、退出后回到原本选项"。退出请再长按 BW 键。
        return;
    }
    switch (ui_e4_state)
    {
    case UI_E4_ADJ_NAV:
        if (ui_e4_adjust_item == E4_ADJ_QUICK) ui_e4_state = UI_E4_QCK_NAV;
        else ui_e4_state = UI_E4_ADJ_SET;
        break;
    case UI_E4_ADJ_SET:
        ui_e4_state = UI_E4_ADJ_NAV;
        break;
    case UI_E4_QCK_NAV:
        ui_e4_state = UI_E4_QCK_SET;
        break;
    case UI_E4_QCK_SET:
        ui_e4_state = UI_E4_QCK_NAV;
        break;
    case UI_E4_TUNING:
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
    UiDriver_E4RenderPanel();
    UiDriver_E4RenderStatus();
}

static void UiDriver_E4HandleLongPress(void)
{
    if (ts.menu_mode)
    {
        return;
    }
    if (ui_e4_bw_mode)
    {
        // 同上:E4 长按在 BW 调节模式期间被拦截(否则会跳到 TUNING 而丢失 BW 模式)
        return;
    }
    if (ui_e4_state == UI_E4_QCK_NAV || ui_e4_state == UI_E4_QCK_SET)
        ui_e4_state = UI_E4_ADJ_NAV;
    else if (ui_e4_state == UI_E4_TUNING)
        ui_e4_state = UI_E4_ADJ_NAV;
    else
        ui_e4_state = UI_E4_TUNING;
    UiDriver_E4RenderPanel();
    UiDriver_E4RenderStatus();
}

static void UiDriver_CheckSingleEncoder(void)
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
        UiDriver_LcdBlankingStartTimer();
        UiDriver_E4StepFilterPath(UiDriver_E4Direction(bw_diff));
        // 更新带宽显示、频谱带宽条、FILTER 框以及 E4 面板(选项本身不变,
        // 只是各行的数值可能随模式/参数变化),无需额外调用 RenderStatus。
        UiDriver_UpdateDisplayAfterParamChange();
        return;
    }

    if (ui_e4_state == UI_E4_TUNING)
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
    UiDriver_LcdBlankingStartTimer();
    if (UiDriver_IsButtonPressed(BUTTON_E4_SWITCH_PRESSED)) return;

    const int8_t direction = UiDriver_E4Direction(pot_diff);
    switch (ui_e4_state)
    {
    case UI_E4_ADJ_NAV:
        ui_e4_adjust_item = UiDriver_E4NextApplicable(ui_e4_adjust_item, direction, E4_ADJ_COUNT, UiDriver_E4AdjustApplicable);
        break;
    case UI_E4_ADJ_SET:
        UiDriver_E4AdjustValue(direction);
        break;
    case UI_E4_QCK_NAV:
        ui_e4_quick_item = UiDriver_E4NextApplicable(ui_e4_quick_item, direction, E4_QCK_COUNT, UiDriver_E4QuickApplicable);
        break;
    case UI_E4_QCK_SET:
        UiDriver_E4QuickValue(direction);
        break;
    case UI_E4_TUNING:
        return;
    case UI_E4_MENU_NAV:
        UiMenu_RenderChangeItem(pot_diff);
        break;
    case UI_E4_MENU_SET:
        UiMenu_RenderChangeItemValue(pot_diff);
        UiDriver_DisplayFButton_F1MenuExit();
        break;
    }
    UiDriver_E4RenderPanel();
    UiDriver_E4RenderStatus();
}

#endif

static void UiDriver_CheckEncoderOne()
{
	int32_t pot_diff = UiDriverEncoderRead(ENC1);

	if (pot_diff)
	{
		int8_t pot_diff_step = pot_diff < 0?-1:1;

		UiDriver_LcdBlankingStartTimer();	// 计算/处理 LCD 熄屏定时
		// 采取相应操作
		switch(ts.enc_one_mode)
		{
		case ENC_ONE_MODE_RTTY_SPEED:
			// 转换为音频增益增/减
			rtty_ctrl_config.speed_idx = change_and_limit_int(rtty_ctrl_config.speed_idx,pot_diff_step,0,RTTY_SPEED_NUM-1);
			Rtty_Modem_Init(ts.samp_rate);
			UiDriver_DisplayRttySpeed(true);
			break;
			// 更新音频音量
		case ENC_ONE_MODE_AUDIO_GAIN:
			ts.rx_gain[RX_AUDIO_SPKR].value = change_and_limit_uint(ts.rx_gain[RX_AUDIO_SPKR].value,pot_diff_step,0,ts.rx_gain[RX_AUDIO_SPKR].max);
			UiDriver_DisplayAfGain(1);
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
			UiDriver_DisplaySidetoneGain(true);
			break;
		case ENC_ONE_MODE_CMP_LEVEL:
			ts.tx_comp_level = change_and_limit_int(ts.tx_comp_level,pot_diff_step,TX_AUDIO_COMPRESSION_MIN,TX_AUDIO_COMPRESSION_MAX);
			AudioManagement_CalcTxCompLevel();		// 计算压缩等级选择所需的数值
			UiDriver_DisplayCmpLevel(true);	// 更新屏幕显示
			break;
		default:
			break;
		}
	}
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_CheckEncoderTwo()
{
	int32_t pot_diff = UiDriverEncoderRead(ENC2);

	if (pot_diff != 0)
	{
        UiDriver_LcdBlankingStartTimer();	// 计算/处理 LCD 熄屏计时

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
					UiDriver_DisplayRttyShift(1);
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

					UiDriver_DisplayRfGain(1);    // 更新屏幕显示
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
					UiDriver_DisplayNoiseBlanker(1);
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
					UiDriver_DisplayDSPMode(1);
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
						UiDriver_DisplayDSPMode(1);
					}
					break;
				case ENC_TWO_MODE_BASS_GAIN:
					ts.dsp.bass_gain = change_and_limit_int(ts.dsp.bass_gain,pot_diff_step,MIN_BASS,MAX_BASS);
                    // 设置滤波器实例
					AudioDriver_SetProcessingChain(ts.dmod_mode, false);
					// 显示低音增益
					UiDriver_DisplayTone(true);
					break;
				case ENC_TWO_MODE_TREBLE_GAIN:
					ts.dsp.treble_gain = change_and_limit_int(ts.dsp.treble_gain,pot_diff_step,MIN_TREBLE,MAX_TREBLE);
                    // 设置滤波器实例
					AudioDriver_SetProcessingChain(ts.dmod_mode, false);
					// 显示高音增益
					UiDriver_DisplayTone(true);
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
						UiDriver_DisplayDSPMode(1);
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
					UiDriver_DisplayTone(true);
					break;
				case ENC_TWO_MODE_TREBLE_GAIN:
					ts.dsp.tx_treble_gain = change_and_limit_int(ts.dsp.tx_treble_gain,pot_diff_step,MIN_TX_TREBLE,MAX_TX_TREBLE);
                    // 设置滤波器实例
					AudioDriver_SetProcessingChain(ts.dmod_mode, false);
					// 显示高音增益
					UiDriver_DisplayTone(true);
					break;
				default:
					break;
				}
			}
		}
	}
}


/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_CheckEncoderThree()
{
	int 	pot_diff;

	pot_diff = UiDriverEncoderRead(ENC3);


	if (pot_diff)
	{
		int8_t pot_diff_step = pot_diff < 0?-1:1;

        UiDriver_LcdBlankingStartTimer(); // 计算/处理 LCD 熄屏计时
		if (filter_path_change)
		{
			AudioFilter_NextApplicableFilterPath(PATH_ALL_APPLICABLE | (pot_diff < 0?PATH_DOWN:PATH_UP),AudioFilter_GetFilterModeFromDemodMode(ts.dmod_mode),ts.filter_path);
            // 将新滤波器保存到当前活动滤波器位置
            AudioDriver_SetProcessingChain(ts.dmod_mode, false);
            // 激活该滤波器（实际上是最后使用的、刚选中的滤波器）；

			UiDriver_UpdateDisplayAfterParamChange();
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
					UiDriver_DisplayRit(1);
					// 改变频率
					UiDriver_FrequencyUpdateLOandDisplay(false);
				}
				break;
				// 键控速度
			case ENC_THREE_MODE_CW_SPEED:
                // 转换为音频增益增减
				ts.cw_keyer_speed = change_and_limit_int(ts.cw_keyer_speed,pot_diff_step,CW_KEYER_SPEED_MIN,CW_KEYER_SPEED_MAX);
				CwGen_SetSpeed();
				UiDriver_DisplayKeyerSpeed(1);
				break;
			case ENC_THREE_MODE_PSK_SPEED:
				psk_ctrl_config.speed_idx = change_and_limit_int(psk_ctrl_config.speed_idx,pot_diff_step,0,PSK_SPEED_NUM-1);
				UiDriver_TextMsgClear();
				Psk_Modem_Init(ts.samp_rate);
				UiDriver_DisplayPskSpeed(true);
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
				UiDriver_DisplayLineInModeAndGain(1);
			}
			break;
			default:
				break;
			}
		}
	}
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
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


/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_DisplayEncoderOneMode()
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

/**
 * @brief 函数：执行相关界面驱动操作
 */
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


/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_DisplayEncoderTwoMode()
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


/**
 * @brief 函数：执行相关界面驱动操作
 */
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


/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_DisplayEncoderThreeMode()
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


/**
 * 处理三个编码器的模式切换逻辑
 */

static void UiDriver_ChangeEncoderMode(volatile uint8_t* mode_ptr, uint8_t num_modes, bool (*is_applicable_f)(uint8_t), void(*display_encoder_f)())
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
			*mode_ptr = new_enc_mode;
			(*display_encoder_f)();
		}
	}
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_ChangeEncoderOneMode()
{
	UiDriver_ChangeEncoderMode(&ts.enc_one_mode, ENC_ONE_NUM_MODES, UiDriver_IsApplicableEncoderOneMode, UiDriver_DisplayEncoderOneMode);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_ChangeEncoderTwoMode()
{
	UiDriver_ChangeEncoderMode(&ts.enc_two_mode, ENC_TWO_NUM_MODES, UiDriver_IsApplicableEncoderTwoMode, UiDriver_DisplayEncoderTwoMode);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_ChangeEncoderThreeMode()
{
	UiDriver_ChangeEncoderMode(&ts.enc_thr_mode, ENC_THREE_NUM_MODES, UiDriver_IsApplicableEncoderThreeMode, UiDriver_DisplayEncoderThreeMode);
}

/**
 * @brief 显示音频扬声器音量
 */
static void UiDriver_DisplayAfGain(bool encoder_active)
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
	return;
#endif

	UiDriver_EncoderDisplaySimple(0,0,"AFG", encoder_active, ts.rx_gain[RX_AUDIO_SPKR].value);
}

/**
 * @brief 显示 CW 侧音增益（CW 发射或训练期间使用）
 */
static void UiDriver_DisplaySidetoneGain(bool encoder_active)
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
	return;
#endif

	UiDriver_EncoderDisplaySimple(1,0,"STG", encoder_active, ts.cw_sidetone_gain);
}

/**
 * @brief 显示发射压缩器等级
 */
static void UiDriver_DisplayCmpLevel(bool encoder_active)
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

/**
 * @brief 函数：执行相关界面驱动操作
 */
uint32_t UiDriver_GetActiveDSPFunctions()
{
	return ts.dsp.active & (DSP_NOTCH_ENABLE|DSP_NR_ENABLE|DSP_MNOTCH_ENABLE|DSP_MPEAK_ENABLE);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_DisplayDSPMode(bool encoder_active)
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

    UiVk_Redraw(); // 虚拟键盘调用（用于刷新）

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


/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_DisplayKeyerSpeed(bool encoder_active)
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

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_DisplayRttySpeed(bool encoder_active)
{
	uint16_t  color = encoder_active?White:Grey;
	UiDriver_EncoderDisplay(1,0,"BD", encoder_active, rtty_speeds[rtty_ctrl_config.speed_idx].label, color);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_DisplayPskSpeed(bool encoder_active)
{
	uint16_t  color = encoder_active?White:Grey;
	UiDriver_EncoderDisplay(1,2,"PSK", encoder_active, psk_speeds[psk_ctrl_config.speed_idx].label, color);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_DisplayRttyShift(bool encoder_active)
{
	uint16_t  color = encoder_active?White:Grey;
	UiDriver_EncoderDisplay(1,1,"SFT", encoder_active, rtty_shifts[rtty_ctrl_config.shift_idx].label, color);
}


/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_DisplayLineInModeAndGain(bool encoder_active)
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

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_DisplayRfGain(bool encoder_active)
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

/**
 * @brief 函数：执行相关界面驱动操作
 */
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
//*----------------------------------------------------------------------------
//* Function Name       : UiDriverChangeSigProc
//* Object              : 显示与信号处理相关的设置--DSP 降噪或噪声抑制器强度
//* Input Parameters    :
//* Output Parameters   :
//* Functions called    :
//*----------------------------------------------------------------------------
/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_DisplayNoiseBlanker(bool encoder_active)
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

//*----------------------------------------------------------------------------
//* Function Name       : UiDriverDisplayBass
//* Object              : 显示与低音和高音滤波器相关的设置
//* Input Parameters    :
//* Output Parameters   :
//* Functions called    :
//*----------------------------------------------------------------------------
/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_DisplayTone(bool encoder_active)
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


/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_DisplayRit(bool encoder_active)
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

/**
 * @brief 显示数字模式/调制方式 (LEFTBOX_DIGMODE 框)
 *
 * 在 LEFTBOX 列的第4个框 (y=188) 显示当前解调模式或数字模式。
 * 显示内容根据当前解调模式动态变化：
 * - DEMOD_DIGI: 显示数字模式标签 (RTTY, PSK, FreeDV 等)
 * - DEMOD_LSB/USB: 显示 "SSB"
 * - DEMOD_CW: 显示 "CW"
 * - 其他: 显示空白
 *
 * 颜色方案：
 * - 背景: DV 模式时为橙色，否则为蓝色
 * - 文本: 启用时为白色/黑色，禁用时为灰色
 *
 * @note MCHF 板使用 LEFTBOX_DIGMODE 布局 (x=0, y=188, w=58, h=13)
 *       其他板使用 DIGMODE 布局
 *
 * @see UiDriver_DisplayDigitalMode(), LEFTBOX_Column
 */
static void UiDriver_DisplayModulationType()
{

	ushort bgclr = ts.dvmode?Orange:Blue;
	ushort color = digimodes[ts.digital_mode].enabled?(ts.dvmode?Black:White):Grey2;
	char txt_empty[]="       ";
	char txt_SSB[]="SSB";
	char txt_CW[]="CW";

	// 根据解调模式选择显示文本
	const char* txt;
	switch(ts.dmod_mode)
	{
	case DEMOD_DIGI:
#if defined(USE_FREEDV)
	    if  (ts.digital_mode == DigitalMode_FreeDV)
	    {
	        txt = freedv_modes[freedv_conf.mode].label;
	    }
	    else
#endif
	    {
	        txt = digimodes[ts.digital_mode].label;
	    }
		break;
	case DEMOD_LSB:
	case DEMOD_USB:
		txt = txt_SSB;
		break;
	case DEMOD_CW:
		txt = txt_CW;
		break;
	default:
		txt = txt_empty;
	}

    // 绘制框线和文本
#ifdef UI_BRD_MCHF
	// MCHF 板：使用 LEFTBOX_DIGMODE 布局 (x=0, y=188, w=58)
	UiLcdHy28_DrawStraightLine(ts.Layout->LEFTBOX_DIGMODE.x,(ts.Layout->LEFTBOX_DIGMODE.y - 1),ts.Layout->LEFTBOX_DIGMODE.w,LCD_DIR_HORIZONTAL,bgclr);
	UiLcdHy28_PrintTextCentered(ts.Layout->LEFTBOX_DIGMODE.x,ts.Layout->LEFTBOX_DIGMODE.y,ts.Layout->LEFTBOX_DIGMODE.w,txt,color,bgclr,0);
#else
	// 其他板：使用 DIGMODE 布局
	UiLcdHy28_DrawStraightLine(ts.Layout->DIGMODE.x,(ts.Layout->DIGMODE.y - 1),ts.Layout->DIGMODE.w,LCD_DIR_HORIZONTAL,bgclr);
	UiLcdHy28_PrintTextCentered(ts.Layout->DIGMODE.x,ts.Layout->DIGMODE.y,ts.Layout->DIGMODE.w,txt,color,bgclr,0);
#endif
	if(disp_resolution!=RESOLUTION_320_240)
	{
		UiLcdHy28_DrawStraightLineDouble(ts.Layout->DIGMODE.x,ts.Layout->DIGMODE.y+12,ts.Layout->DIGMODE.w,LCD_DIR_HORIZONTAL,bgclr);
		UiLcdHy28_DrawStraightLine(ts.Layout->DIGMODE.x,ts.Layout->DIGMODE.y+14,ts.Layout->DIGMODE.w,LCD_DIR_HORIZONTAL,Blue);
	}
}
/**
 * 将毫瓦为单位的功率值转换为可用的以空字符结尾的字符串
 * @param txt 至少 5 个字符的字符数组
 * @param txt_len txt 数组的长度
 * @param power_mW 功率值，为 0 时结果为 "FULL"
 */
void UiDriver_Power2String(char* txt, size_t txt_len,uint32_t power_mW)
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

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_DisplayPowerLevel()
{
    uint16_t fg_clr = White;
    char txt[5];

    UiDriver_Power2String(txt,sizeof(txt),ts.power);

    uint16_t bg_clr = Blue; // 正常工作

    if (RadioManagement_IsTxDisabled() == true)
    {
        // 我们不会发射，功率无关
        bg_clr = Grey;
    }
    else if (ts.tx_power_factor == 0)
    {
        // 功率因数为 0 时不会产生任何输出
        // 可能是 PA 未校准
        bg_clr = Red;
    }
    else if (ts.power_modified == true)
    {
        // 发射功率 p，功率无关
        bg_clr = Orange;
    }

	UiLcdHy28_PrintTextCentered((ts.Layout->PW_IND.x),(ts.Layout->PW_IND.y),ts.Layout->PW_IND.w,txt,fg_clr,bg_clr,0);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_DisplayDbm()
{
    // TODO: 移至 UI 驱动程序
    bool display_something = false;
    static long oldVal=99999;
    static uint8_t dBmShown=0;
    if( ts.txrx_mode == TRX_MODE_RX)
    {
        long val;
        const char* unit_label;

        switch(ts.display_dbm)
        {
        case DISPLAY_S_METER_DBM:
            display_something = true;
            val = sm.dbm;
            unit_label = "dBm   ";
            break;
        case DISPLAY_S_METER_DBMHZ:
            display_something = true;
            val = sm.dbmhz;
            unit_label = "dBm/Hz";
            break;
        }

        if ((display_something == true) && (val!=oldVal))
        {
            char txt[12];
            snprintf(txt,12,"%4ld      ", val);
            UiLcdHy28_PrintText(ts.Layout->DisplayDbm.x,ts.Layout->DisplayDbm.y,txt,White,Blue,0);
            UiLcdHy28_PrintText(ts.Layout->DisplayDbm.x+SMALL_FONT_WIDTH * 4,ts.Layout->DisplayDbm.y,unit_label,White,Blue,4);
            oldVal=val;     // 防止对相同内容进行无用重绘
            dBmShown=1;     // 表示已显示 dBm，擦除函数需要时可将其清除
        }
    }

    // 清除显示，因为当前未显示 dBm 或 dBm/Hz，或者处于发射模式
    if ((display_something == false) && (dBmShown==1))
    {
        UiLcdHy28_DrawFullRect(ts.Layout->DisplayDbm.x, ts.Layout->DisplayDbm.y, 15, SMALL_FONT_WIDTH * 10 , Black);
        dBmShown=0;     // 表示 dBm 已擦除
        oldVal=99999;   // 强制在用户启用 dBm 显示时刷新
    }
}

/**
 * 处理 S 表数值的计算，并处理输入增益调整以使输入保持在合适范围内
 */
void RadioManagement_HandleIqGainAndSMeter()
{
    if(ts.txrx_mode == TRX_MODE_RX)
    {
        RadioManagement_HandleRxIQSignalCodecGain();

        // 低通 IIR 滤波器
        // Wheatley 2011：两个具有不同时间常数的平均器
        // 类似一阶 RC 滤波单元的单元素 IIR 滤波器
        // 但会根据信号是增大（attack）还是减小（decay），
        // 使用两个不同的时间常数（ALPHA = 1 - e^(-T/Tau)）
        // 我们将 Alpha 值放大 100 倍，以便在菜单项中配置 attack 和 decay 的速度时具有可用范围（1 到 100）

        const float32_t alpha_scale_inv = 0.01;
        float32_t attackAlpha = sm.config.alphaSplit.AttackAlpha *alpha_scale_inv;

        float32_t decayAlpha = sm.config.alphaSplit.DecayAlpha *alpha_scale_inv;
        sm.AttackAvedbm =   (1.0 - attackAlpha) * sm.AttackAvedbm   + attackAlpha * sm.dbm_cur;
        sm.DecayAvedbm =    (1.0 - decayAlpha)  * sm.DecayAvedbm    + decayAlpha  * sm.dbm_cur;
        sm.AttackAvedbmhz = (1.0 - attackAlpha) * sm.AttackAvedbmhz + attackAlpha * sm.dbmhz_cur;
        sm.DecayAvedbmhz =  (1.0 - decayAlpha)  * sm.DecayAvedbmhz  + decayAlpha  * sm.dbmhz_cur;

        if (sm.AttackAvedbm > sm.DecayAvedbm)
        { // 若 attack 平均值更大，则信号必然在增大
            sm.dbm = sm.AttackAvedbm; // 使用 attack 平均值作为输出
            sm.DecayAvedbm = sm.AttackAvedbm; // 将 decay 平均值设为 attack 平均值，供下次使用
        }
        else
        { // 信号在减小，因此使用 decay 平均值
            sm.dbm = sm.DecayAvedbm;
        }

        if (sm.AttackAvedbmhz > sm.DecayAvedbmhz)
        { // 若 attack 平均值更大，则信号必然在增大
            sm.dbmhz = sm.AttackAvedbmhz; // 使用 attack 平均值作为输出
            sm.DecayAvedbmhz = sm.AttackAvedbmhz; // 将 decay 平均值设为 attack 平均值，供下次使用
        }
        else
        { // 信号在减小，因此使用 decay 平均值
            sm.dbmhz = sm.DecayAvedbmhz;
        }
    }
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_HandleSMeter()
{

	// 仅在接收模式下
	if(ts.txrx_mode == TRX_MODE_RX)
	{
        // A/D 发生削波时，使 S 表的一部分变红
        //
		{
			static bool         clip_indicate = 0;

			const float *S_Meter_Cal_Ptr = S_Meter_Cal_dbm;
			uint32_t s_count = 0;

            // 查找对应的信号电平
			for (
					s_count = 1;
					(sm.dbm >= S_Meter_Cal_Ptr[s_count]) && (s_count < S_Meter_Cal_Size);
					s_count++)
			{
                // 此处无需操作
			}

            sm.s_count = s_count; // 保留该值供 CAT 电平读取

            if(ads.adc_clip) // 是否发生削波？
			{
                if(!clip_indicate) // 此前是否已检测到削波？
				{
                    UiDriver_DrawSMeter(Red); // 将 S 表第一部分设为红色，以指示 A/D 过载
                    clip_indicate = true; // 设置标志，表示检测到削波并已更改屏幕（防止连续重绘）
				}
                ads.adc_clip = false; // 重置削波检测标志
			}
            else // 未发生削波？
			{
                if(clip_indicate) // 自上次执行此代码以来是否发生过削波？
                {
                    UiDriver_DrawSMeter(White); // 是——恢复 S 表为白色
                    clip_indicate = false; // 清除表示发生过削波的标志
				}
			}

            // 确保 S 表始终显示某个值！
			UiDriver_UpdateTopMeterA((s_count>0) ? s_count : 1);
            UiDriver_DisplayDbm();
		}
	}
}



/**
 *
 * 功率、SWR、ALC 和音频指示器的处理
 */
static void UiDriver_HandleTXMeters()
{
	// 仅在发射模式下
	if(ts.txrx_mode != TRX_MODE_TX)
	{
        swrm.vswr_dampened = 0; // 不在发射模式时重置平均读数
		swrm.fwd_pwr_avg = -1;
		swrm.rev_pwr_avg = -1;

        swrm.p_curr   = 0;
        swrm.fwd_calc = 0;
        swrm.rev_calc = 0;
        swrm.high_vswr_detected = false;

	}
	else
	{
		static uint8_t    old_power_level = 99;

		if(swrm.high_vswr_detected == true)
		{
			Board_RedLed(LED_STATE_TOGGLE);
		}

        // 显示正向和反向功率（毫瓦）——用于校准（若已启用）
		if(swrm.pwr_meter_disp)
		{
            if((swrm.fwd_pwr_avg < 0) || (ts.power_level != old_power_level)) // 若为零（例如复位）或功率等级改变，则用当前值初始化
			{
				swrm.fwd_pwr_avg = swrm.fwd_pwr;
			}
			else
			{
                swrm.fwd_pwr_avg = (swrm.fwd_pwr_avg * (1-PWR_DAMPENING_FACTOR)) + swrm.fwd_pwr * PWR_DAMPENING_FACTOR; // 对正向功率读数应用 IIR 平滑
			}

            if((swrm.rev_pwr_avg < 0) || (ts.power_level != old_power_level)) // 若为零（例如复位）或功率等级改变，则用当前值初始化
			{
				swrm.rev_pwr_avg = swrm.rev_pwr;
			}
			else
			{
                swrm.rev_pwr_avg = (swrm.rev_pwr_avg * (1-PWR_DAMPENING_FACTOR)) + swrm.rev_pwr * PWR_DAMPENING_FACTOR; // 对反向功率读数应用 IIR 平滑
			}

        old_power_level = ts.power_level; // 更新功率等级变化检测器
		}

		{
			char txt[16];
			const char* txp = NULL;
			if (swrm.pwr_meter_disp)
			{
                snprintf(txt,16, "%5d,%5d", (int)(swrm.fwd_pwr_avg*1000), (int)(swrm.rev_pwr_avg*1000)); // 缩放为毫瓦以显示功率
                txp = txt;
                swrm.pwr_meter_was_disp = 1; // 表示功率表曾经显示
            }
            else if(swrm.pwr_meter_was_disp) // 数值显示之前是否启用、现在又禁用了？
            {
                txp = "           ";            // 是——用空格覆盖数值功率表显示区域
                swrm.pwr_meter_was_disp = 0; // 清除标志，避免再次执行
			}
			if (txp != NULL)
			{
				UiLcdHy28_PrintText(ts.Layout->PWR_NUM_IND.x, ts.Layout->PWR_NUM_IND.y,
                            txp, Grey, Black, 0);
			}
		}


		// 执行可选的表头读数
		float   btm_mtr_val = 0.0;
		uint32_t btm_mtr_red_level = 13;


		if(ts.tx_meter_mode == METER_SWR)
		{
            if(swrm.fwd_pwr >= SWR_MIN_CALC_POWER) // 正向功率是否足够高以进行有效 VSWR 计算？
            {
                // 低于此功率等级时不执行操作/冻结旧数据
                if(swrm.vswr_dampened < 1) // 首次进入时初始化平均值（例如 VSWR < 1，刚从发射返回接收）
				{
					swrm.vswr_dampened = swrm.vswr;
				}
				else
				{
					swrm.vswr_dampened = swrm.vswr_dampened * (1 - VSWR_DAMPENING_FACTOR) + swrm.vswr * VSWR_DAMPENING_FACTOR;
				}
                btm_mtr_val = swrm.vswr_dampened * 4; // 每个 VSWR 单位对应四个点
			}
		}
		else if(ts.tx_meter_mode == METER_ALC)
		{
            btm_mtr_val = ads.alc_val; // 获取发射 ALC 值
            btm_mtr_val *= btm_mtr_val; // 求平方
            btm_mtr_val = log10f(btm_mtr_val); // 获取 log10
            btm_mtr_val *= -10; // 转换为分贝并反转符号，然后缩放到表值
		}
		else if(ts.tx_meter_mode == METER_AUDIO)
		{
            btm_mtr_val = ads.peak_audio/10000; // 获取发射音频峰值副本（最大参考值 = 30000）
            ads.peak_audio = 0; // 重置峰值检测
            btm_mtr_val *= btm_mtr_val; // 求平方
            btm_mtr_val = log10f(btm_mtr_val); // 获取 log10
            btm_mtr_val *= 10; // 转换为分贝并缩放到表值
            btm_mtr_val += 11; // 表值偏移

            btm_mtr_red_level = 22; // 设置“红色”阈值
		}

        // 计算并显示射频功率读数
        UiDriver_UpdateTopMeterA(swrm.fwd_pwr * 3);
        // 显示选定的底部表值
        UiDriver_UpdateBtmMeter(btm_mtr_val, btm_mtr_red_level);   // 更新电平表并设置“红色”阈值
	}
}


static void UiDriver_CreateVoltageDisplay() {
	// 创建电压显示
	UiLcdHy28_PrintTextCentered (ts.Layout->PWR_IND.x,ts.Layout->PWR_IND.y,ts.Layout->LEFTBOXES_IND.w,   "--.- V",  COL_PWR_IND,Black,0);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static bool UiDriver_SaveConfiguration()
{
	bool savedConfiguration = true;

	const uint16_t scope_middle_y = sd.Slayout->full.h/2+sd.Slayout->full.y;

	const char* txp;
	uint16_t txc;

	switch (ts.configstore_in_use)
	{
	case CONFIGSTORE_IN_USE_FLASH:
		txp = "Saving settings to Flash Memory";
		break;
	case CONFIGSTORE_IN_USE_I2C:
		txp = "Saving settings to I2C EEPROM";
		break;
	default:
		txp = "Detected problems: Not saving";
		savedConfiguration = false;
	}
	UiLcdHy28_PrintTextCentered(sd.Slayout->full.x, scope_middle_y-6, sd.Slayout->full.w,txp,Blue,Black,0);

	if (savedConfiguration)
	{
		// 保存设置
		if (UiConfiguration_SaveEepromValues() == 0)
		{
			txp = "Saving settings finished";
			txc = Green;
		}
		else
		{
			txp = "Saving settings failed";
			txc = Red;
			savedConfiguration = false;
		}
		UiLcdHy28_PrintTextCentered(sd.Slayout->full.x, scope_middle_y+6, sd.Slayout->full.w,txp,txc,Black,0);
	}
	return savedConfiguration;
}


/*
 * @brief 显示正在执行关机并在需要时保存 EEPROM
 */
static void UiDriver_PowerDownCleanup(bool saveConfiguration)
{
	const char* txp;
	// 关闭所有电源；置高电平以禁用主稳压器

    ts.powering_down = 1;   // 表示正在执行关机

    UiSpectrum_Clear();   // 清除频谱示波器下方的显示

    // 硬件静音
    Codec_MuteDAC(true);  // 关机时静音

	txp = " ";

	UiLcdHy28_PrintTextCentered(60,148,240,txp,Blue2,Black,0);
	UiLcdHy28_PrintTextCentered(60,156,240,"Powering off...",Blue2,Black,0);
	UiLcdHy28_PrintTextCentered(60,168,240,txp,Blue2,Black,0);

	if (saveConfiguration)
	{
		UiDriver_SaveConfiguration();
	}
	else
	{
		UiLcdHy28_PrintTextCentered(60,176,260,"...without saving settings...",Blue,Black,0);
	}


	if(saveConfiguration)
	{
		UiConfiguration_SaveEepromValues();     // 保存 EEPROM 数值
	}

	HAL_Delay(3000);
}



/*
 * @brief 显示外部电压
 */
static void UiDriver_DisplayVoltage()
{
	uint32_t low_power_threshold = ((ts.low_power_config & LOW_POWER_THRESHOLD_MASK) + LOW_POWER_THRESHOLD_OFFSET) * 10;
	// 是否检测到电压变化？

	uint32_t col = COL_PWR_IND;  // 假定电压正常，因此设置正常颜色

	if (pwmt.voltage < low_power_threshold + 50)
	{
		col = Red;
	}
	else if (pwmt.voltage < low_power_threshold + 100)
	{
		col = Orange;
	}
	else if (pwmt.voltage < low_power_threshold + 150)
	{
		col = Yellow;
	}

	static uint8_t voltage_blink = 0;
	// 即将因低电压关机时，让电压以 1 Hz 闪烁
	if (pwmt.undervoltage_detected == true && voltage_blink < 1 )
	{
		col = Black;
	}
	voltage_blink++;
	if (voltage_blink == 2)
	{
		voltage_blink = 0;
	}

	char digits[6];
	snprintf(digits,6,"%2ld.%02ld",pwmt.voltage/100,pwmt.voltage%100);
	UiLcdHy28_PrintText(ts.Layout->PWR_IND.x,ts.Layout->PWR_IND.y,digits,col,Black,0);
}

/**
 * @brief 测量电压并控制欠压检测
 * @returns 若需要更新显示则返回 true，否则返回 false
 */
static bool UiDriver_HandleVoltage()
{
	bool retval = false;
    // 若设为 true，表示发生了与用户相关的事件，应更新显示。

	// 收集采样值
	if(pwmt.p_curr < POWER_SAMPLES_CNT)
	{
        // 加入累加器
		pwmt.pwr_aver = pwmt.pwr_aver + HAL_ADC_GetValue(&hadc1);
		pwmt.p_curr++;
	}
	else
	{

        // 获取平均值
		uint32_t val_p  = ((pwmt.pwr_aver/POWER_SAMPLES_CNT) * (ts.voltmeter_calibrate + 900))/2500;

		// 重置累加器
		pwmt.p_curr     = 0;
		pwmt.pwr_aver   = 0;


		retval = pwmt.voltage != val_p;

		pwmt.voltage = val_p;


		uint32_t low_power_threshold = ((ts.low_power_config & LOW_POWER_THRESHOLD_MASK) + LOW_POWER_THRESHOLD_OFFSET) * 10;
		bool low_power_shutdown_enabled = (ts.low_power_config & LOW_POWER_ENABLE_MASK) == LOW_POWER_ENABLE;

		if (low_power_shutdown_enabled && (val_p < low_power_threshold ))
		{
            // 电压过低，需要进行指示
			pwmt.undervoltage_detected = true;
			retval = true;

			if (ts.txrx_mode == TRX_MODE_RX)
			{
                if (ts.sysclock > ts.low_power_shutdown_time )         // 仅在接收模式下允许关机
				{
					UiDriver_PowerDownCleanup(true);
				}
			}
			else
			{
				ts.low_power_shutdown_time = ts.sysclock + LOW_POWER_SHUTDOWN_DELAY_TIME;
                // 发射模式下延长等待时间，避免关机
                // 发射刚结束就关机，并给电池一些“恢复”时间
			}
		}
		else
		{
			if (pwmt.undervoltage_detected == true)
			{
				retval = true;
				pwmt.undervoltage_detected = false;
				Board_GreenLed(LED_STATE_ON);
			}
			ts.low_power_shutdown_time = ts.sysclock + LOW_POWER_SHUTDOWN_DELAY_TIME;
		}
	}

	return retval;
}

#if 0
/*
 * @brief 在条形图中显示温度补偿值
 */
static void UiDriverUpdateLoMeter(uchar val,uchar active)
{
	static int last_active = 99;
	static uint32_t last_active_val = 99;
	uchar 	i,v_s = 3;
	int		clr = White;

	if (last_active != active)
	{
		last_active = active;
		last_active_val = val;
		// 全部重绘
		for(i = 1; i < 26; i++)
		{
			if (active)
			{
				clr = val==i?Blue:White;
			}
			else
			{
				clr = Grey;
			}
			UiLcdHy28_DrawStraightLineTriple(((POS_TEMP_IND_X + 1) + i*4),((POS_TEMP_IND_Y + 21) - v_s),v_s,LCD_DIR_VERTICAL,clr);
		}
	}
	else if (active && (last_active_val != val))
	{
		// 局部重绘
		if (val>1 && val < 26) {
			UiLcdHy28_DrawStraightLineTriple(((POS_TEMP_IND_X + 1) + val*4),((POS_TEMP_IND_Y + 21) - v_s),v_s,LCD_DIR_VERTICAL,Blue);
		}
		if (last_active_val>1 && last_active_val < 26) {
			UiLcdHy28_DrawStraightLineTriple(((POS_TEMP_IND_X + 1) + last_active_val*4),((POS_TEMP_IND_Y + 21) - v_s),v_s,LCD_DIR_VERTICAL,White);
		}
		last_active_val = val;
	}
}
#endif

/**
 * \\brief 绘制 TCXO 温度显示，必须调用一次
 *
 * @param create 设为 true 以同时绘制界面的静态部分。
 * @param enabled 设为 true 以启用实际温度显示
 */
#define TEMP_DATA 43
/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiDriver_CreateTemperatureDisplay()
{
	const char *label, *txt;
	uint32_t label_color, txt_color;

	bool enabled = lo.sensor_present == true && RadioManagement_TcxoIsEnabled();

	label = "TCXO";
	label_color = Black;

    // 顶部区域——名称和温度显示
	UiLcdHy28_DrawEmptyRect(ts.Layout->TEMP_IND.x, ts.Layout->TEMP_IND.y,13,109,Grey);

	if (enabled)
	{
		txt = RadioManagement_TcxoIsFahrenheit()?"*---.-F":"*---.-C";
		txt_color = Grey;
	}
	else
	{
		if (SoftTcxo_IsSupported() == false)
		{
			// 当前 LO(Si5351A)自带 TCXO,固件不做温度补偿,
			// 因此没有温度读数可显示,不是故障
			txt = "*  N/A ";
			txt_color = Grey;
		}
		else if (lo.sensor_present == false)
		{
			txt = "SENSOR!";
			txt_color = Red;
		}
		else
		{
			txt = "*  OFF ";
			txt_color = Grey;
		}
	}

    // 标签
    UiLcdHy28_PrintText((ts.Layout->TEMP_IND.x + 1), (ts.Layout->TEMP_IND.y + 1),label,label_color,Grey,0);
    // 锁定指示器
    UiLcdHy28_PrintText(ts.Layout->TEMP_IND.x + TEMP_DATA,(ts.Layout->TEMP_IND.y + 1), txt,txt_color,Black,0); // 显示基础字符串
}

/**
 * @brief 显示测得的温度和 TCXO 当前状态
 * @param temp 以摄氏度十分之一为单位的温度（10 = 1 摄氏度）
 */
static void UiDriver_DisplayTemperature(int temp)
{
	static int last_disp_temp = -100;
	uint32_t clr =  RadioManagement_TcxoGetMode() ==TCXO_ON ? Blue:Red;

	UiLcdHy28_PrintText(ts.Layout->TEMP_IND.x + TEMP_DATA,(ts.Layout->TEMP_IND.y + 1),"*",clr,Black,0);

	if (temp != last_disp_temp)
	{
		char out[10];
		char* txt_ptr;
		if((temp < 0) || (temp > 1000))  // 温度是否超出范围？
		{
			txt_ptr = "RANGE!";
		}
		else {
			last_disp_temp = temp;

			int32_t ttemp = last_disp_temp;
			if(RadioManagement_TcxoIsFahrenheit())
			{
			ttemp = ((ttemp *9)/5) + 320;			// 乘以 1.8 并加上 32 度
			}
			snprintf(out,10,"%3ld.%1ld",ttemp/10,(ttemp)%10);
			txt_ptr = out;
		}
		UiLcdHy28_PrintText(ts.Layout->TEMP_IND.x + TEMP_DATA + SMALL_FONT_WIDTH*1,(ts.Layout->TEMP_IND.y + 1),txt_ptr,Grey,Black,0);
	}
}

//*----------------------------------------------------------------------------
//* Function Name       : UiDriverHandleLoTemperature
//* Object              : 显示 LO 温度并补偿漂移
//* Input Parameters    :
//* Output Parameters   :
//* Functions called    :
//*----------------------------------------------------------------------------
/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_HandleLoTemperature()
{
	if (SoftTcxo_HandleLoTemperatureDrift())
	{
		UiDriver_DisplayTemperature(lo.temp/1000); // 精度为 0.1，由最低位表示
	}
}



//*----------------------------------------------------------------------------
//* Function Name       : UiDriverEditMode
//* Object              :
//* Input Parameters    :
//* Output Parameters   :
//* Functions called    :
//*----------------------------------------------------------------------------
/*static void UiDriverEditMode()
{
	char symb[2];

	// 是否处于编辑模式？
	if(kbs.set_mode != 1)
		return;

	// 有按键按下
	if(kbs.last_char == 0)
		return;

	//printf("key = %02x ",kbs.last_char);

	// 处理回车
	if(kbs.last_char == 0x0a)
	{
		kbs.edit_item_id++;
		if(kbs.edit_item_id == 3)
			kbs.edit_item_id = 0;

		// 切换项目
		switch(kbs.edit_item_id)
		{
			case 0:
			{
				UiLcdHy28_PrintText((POS_SPECTRUM_IND_X + 5),(POS_SPECTRUM_IND_Y +  0),"Call:  ",White,Black,0);
				UiLcdHy28_PrintText((POS_SPECTRUM_IND_X + 5),(POS_SPECTRUM_IND_Y + 15),"Loc:   ",Grey, Black,0);
				UiLcdHy28_PrintText((POS_SPECTRUM_IND_X + 5),(POS_SPECTRUM_IND_Y + 30),"Power: ",Grey, Black,0);
				break;
			}

			case 1:
			{
				UiLcdHy28_PrintText((POS_SPECTRUM_IND_X + 5),(POS_SPECTRUM_IND_Y +  0),"Call:  ",Grey,Black,0);
				UiLcdHy28_PrintText((POS_SPECTRUM_IND_X + 5),(POS_SPECTRUM_IND_Y + 15),"Loc:   ",White, Black,0);
				UiLcdHy28_PrintText((POS_SPECTRUM_IND_X + 5),(POS_SPECTRUM_IND_Y + 30),"Power: ",Grey, Black,0);
				break;
			}

			case 2:
			{
				UiLcdHy28_PrintText((POS_SPECTRUM_IND_X + 5),(POS_SPECTRUM_IND_Y +  0),"Call:  ",Grey,Black,0);
				UiLcdHy28_PrintText((POS_SPECTRUM_IND_X + 5),(POS_SPECTRUM_IND_Y + 15),"Loc:   ",Grey, Black,0);
				UiLcdHy28_PrintText((POS_SPECTRUM_IND_X + 5),(POS_SPECTRUM_IND_Y + 30),"Power: ",White, Black,0);
				break;
			}

			default:
				break;
		}

		// 重置水平指针
		kbs.edit_item_hor = 0;
	}
	else
	{
		symb[0] = kbs.last_char;
		symb[1] = 0;

		// 打印项目
		switch(kbs.edit_item_id)
		{
			case 0:
			{
				// 加入缓冲区
				kbs.item_0[kbs.edit_item_hor] = kbs.last_char;

				UiLcdHy28_PrintText((POS_SPECTRUM_IND_X + 80 + (kbs.edit_item_hor*12)),(POS_SPECTRUM_IND_Y +  0),symb,Grey,Black,0);
				break;
			}

			case 1:
			{
				// 加入缓冲区
				kbs.item_1[kbs.edit_item_hor] = kbs.last_char;

				UiLcdHy28_PrintText((POS_SPECTRUM_IND_X + 80 + (kbs.edit_item_hor*12)),(POS_SPECTRUM_IND_Y + 15),symb,Grey, Black,0);
				break;
			}

			case 2:
			{
				// 加入缓冲区
				kbs.item_2[kbs.edit_item_hor] = kbs.last_char;

				UiLcdHy28_PrintText((POS_SPECTRUM_IND_X + 80 + (kbs.edit_item_hor*12)),(POS_SPECTRUM_IND_Y + 30),symb,Grey, Black,0);
				break;
			}

			default:
				break;
		}

		// 光标右移
		kbs.edit_item_hor++;
		if(kbs.edit_item_hor == 10)
			kbs.edit_item_hor = 0;
	}

	// 清除公共变量
	kbs.last_char = 0;
}*/

typedef enum
{
	CONFIG_DEFAULTS_KEEP = 0,
	CONFIG_DEFAULTS_LOAD_FREQ,
	CONFIG_DEFAULTS_LOAD_ALL
} CONFIG_DEFAULTS;


/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_WaitForBandMAndBandPorPWR()
{
    while((((UiDriver_IsButtonPressed(BUTTON_BNDM_PRESSED)) && (UiDriver_IsButtonPressed(BUTTON_BNDP_PRESSED))) == false) && UiDriver_IsButtonPressed(BUTTON_PWR_PRESSED) == false)
    {
        HAL_Delay(20);
        Keypad_Scan();
    }
}


/*
 * @brief 处理启动时的配置加载（包括按请求加载默认值）
 * @returns 正常启动返回 false，已加载默认值返回 true
 */
static bool UiDriver_LoadSavedConfigurationAtStartup()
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
		// 现在显示所有警告信息
		UiLcdHy28_PrintTextCentered(2,05, 316, top_line,clr_fg,clr_bg,1);
		UiLcdHy28_PrintTextCentered(2,35, 316, "-> LOAD REQUEST <-",clr_fg,clr_bg,1);

		UiLcdHy28_PrintTextCentered(2,70, 316,
				"If you don't want to do this\n"
				"press POWER button to start normally.",clr_fg,clr_bg,0);

		UiLcdHy28_PrintTextCentered(2,120, 316,
				"If you want to load default settings\n"
				"press and hold BAND+ AND BAND-.\n"
				"Settings will be saved at POWEROFF",clr_fg,clr_bg,0);

		// 屏幕延时
		HAL_Delay(5000);

		// 添加此步骤以强调提示
		UiLcdHy28_PrintTextCentered(2,195, 316,
				"Press BAND+ and BAND-\n"
				"to confirm loading",clr_fg,clr_bg,0);

		UiDriver_WaitForBandMAndBandPorPWR();

		const char* txp;

		if(UiDriver_IsButtonPressed(BUTTON_PWR_PRESSED))
		{
			clr_bg = Black;							// 清空屏幕
			clr_fg = White;
			txp = "...performing normal start...";

			load_mode = CONFIG_DEFAULTS_KEEP;
			retval = false;
		}
		else
		{
			txp = "...loading defaults in progress...";
			// 调用函数加载默认值，而不是 EEPROM 中的值
			retval = true;
			ts.menu_var_changed = true;
		}
		UiLcdHy28_LcdClear(clr_bg);                         // 清空屏幕
		UiLcdHy28_PrintTextCentered(2,108,316,txp,clr_fg,clr_bg,0);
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

//*----------------------------------------------------------------------------
//* Function Name       : UiCheckForPressedKey
//* Object              : 用于测试前面板的按键
//* Input Parameters    :
//* Output Parameters   :
//* Functions called    :
//* Comments            : 若在开机时按住某个按键（POWER 除外），屏幕会显示当前按下的是哪个按键（若有）
//  Comments            : 。若同时按下多个按键，仅显示优先级最高的那个。优先级由高到低
//  Comments            : 依次为：M2、G3、G2、BNDM、G4、M3、STEPM、STEPP、M1、M3、F1、F2、F4、BNDP、F5、G1 和 POWER。[KA7OEI 2015 年 10 月]
//*----------------------------------------------------------------------------
/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_KeyTestScreen()
{
	ushort p_o_state = 0, rb_state = 0, new_state = 0;
	uint32_t poweroffCount = 0, rebootCount = 0;

	// int direction;

	uint32_t keyScanState = 0;

    Keypad_Scan(); // 读取按键并映射为逻辑按钮
    // 并非所有按键都有对应按钮，有些按键可能映射到同一按钮

	if (UiDriver_IsButtonPressed(TOUCHSCREEN_ACTIVE))
	{
	    UiLcdHy28_TouchscreenHasProcessableCoordinates();
    // 触摸屏已按下：
    // 稍等片刻，确认触摸是否仍处于按下状态
    // 某些收发信机即使未按下也可能检测到触摸屏事件
	    HAL_Delay(500);
	}

	Keypad_Scan();

    keyScanState = Keypad_KeyStates(); // 记住被按下的按键
	if(Keypad_IsAnyKeyPressed()) { // 至少有一个按钮被按下

        char txt_buf[40];
        const char* txt;
        uint32_t encoderCount = 0;
        const uint32_t clr_fg = White;
        const uint32_t clr_bg = Blue;

		UiLcdHy28_LcdClear(Blue);							// 清空屏幕
        UiLcdHy28_PrintTextCentered(2,05,ts.Layout->Size.x-4,"INPUT TEST SCREEN",clr_fg,clr_bg,1);
        UiLcdHy28_PrintTextCentered(0,70,ts.Layout->Size.x,"press & hold POWER button to poweroff\npress & hold BAND- button to reboot",White,Blue,0);
		snprintf(txt_buf,40,"Keys Initial: %08lx",keyScanState);
		UiLcdHy28_PrintTextCentered(0,30,ts.Layout->Size.x,txt_buf,White,Blue,0);

		UiLcdHy28_PrintTextCentered(0,70,ts.Layout->Size.x,"press & hold POWER button to poweroff\npress & hold BAND- button to reboot",White,Blue,0);

		for(;;) // 在测试期间停留在此循环
		{
			uint32_t idxFirstPressedButton = 99; // 加载标志值
			uint32_t numOfPressedButtons = 0;
			// 稍微降低循环速度，使等待计数器有时间递减。
            HAL_Delay(10);

	        Keypad_Scan();
	        // 读取硬件按键并映射为逻辑按键
	        // 并非所有按键都有对应按钮，有些按键可能映射到同一按钮


	        uint32_t newKeyScanState = Keypad_KeyStates();   // 检查哪些硬件按键被按下

	        if (newKeyScanState != keyScanState)
	        {
	            keyScanState = newKeyScanState;
	            snprintf(txt_buf,40,"Keys Current: %08lx",keyScanState);
	            UiLcdHy28_PrintTextCentered(0,45,ts.Layout->Size.x,txt_buf,White,Blue,0);
	        }


	        //  查明哪些（逻辑）按钮被按下，而非硬件按键
			for(int buttonIdx = 0; buttonIdx < BUTTON_NUM ; buttonIdx++)
			{
				// 扫描所有按钮
				if(UiDriver_IsButtonPressed(buttonIdx))
				{
					// 该按钮是否被按下？
					numOfPressedButtons++;
					if(idxFirstPressedButton == 99)						// 这是第一个被按下的按钮吗？
					{
						idxFirstPressedButton = buttonIdx;						// 保存按钮编号
					}
				}
			}

			if(idxFirstPressedButton == BUTTON_BNDM_PRESSED && new_state == 0)	// 若是用 BANDM 进入按键测试模式则延时
			{
				rebootCount = 0;
				new_state = 1;
			}


			// 现在查明是否有编码器被转动（通过编码器值不为 0 来检测）
			int32_t encoderDirection;

			uint32_t encoderIdx;
			for(encoderIdx = 0; encoderIdx < ENC_MAX; encoderIdx++)
			{
				encoderDirection = UiDriverEncoderRead(encoderIdx);
				if(encoderDirection != 0)
				{
					encoderCount = 200;
					break;
				}
			}

			if(encoderIdx != ENC_MAX)
			{
				snprintf(txt_buf,40," Encoder %ld <%s>", encoderIdx+1, encoderDirection>0 ? "right":"left");		// 为编码器构造字符串
				idxFirstPressedButton = BUTTON_NUM+encoderIdx;					// 将编码器排在按钮之后；
			}

			if (idxFirstPressedButton < BUTTON_NUM)
			{
				txt = Keypad_GetLabelOfButton( idxFirstPressedButton );
			}
			else
			{
				txt = NULL;
			}
			switch(idxFirstPressedButton)	 				// decode keyPin to text
			{
			case	BUTTON_PWR_PRESSED:
				if(poweroffCount > 75)
				{
					txt = "powering off...";
					p_o_state = 1;
				}
				poweroffCount++;
				break;
			case	BUTTON_BNDM_PRESSED:
				if(rebootCount > 75)
				{
					txt = "rebooting...";
					rb_state = 1;
				}
				rebootCount++;
				break;
			case	TOUCHSCREEN_ACTIVE:

				if (UiLcdHy28_TouchscreenHasProcessableCoordinates())
				{

					snprintf(txt_buf,40,"x/y: %04d/%04d x/y raw: %04x/%04x",ts.tp->hr_x,ts.tp->hr_y,ts.tp->xraw,ts.tp->yraw);	// 显示触摸坐标
					UiLcdHy28_PrintTextCentered(2,216,ts.Layout->Size.x-4,txt_buf,White,Blue,0);           // 在屏幕上标识按键
					UiLcdHy28_DrawColorPoint(ts.tp->hr_x,ts.tp->hr_y,White);

					txt = "Touch";
				}
				else
				{
					if (mchf_touchscreen.present)
					{
						txt = "Touch (no coord.)";
					}
					else
					{
						txt = "Touch (no cntrlr)";
					}
				}
				break;
			case	BUTTON_NUM+ENC1:							// 处理编码器事件
			case	BUTTON_NUM+ENC2:
			case	BUTTON_NUM+ENC3:
            case    BUTTON_NUM+ENCFREQ:
			    txt = txt_buf;
			    break;
			default:
				if (txt == NULL)
				{
					if(encoderCount == 0)
					{
						txt = "<no key>";				// 无按键被按下
					}
					else
					{
						encoderCount--;
					}
					poweroffCount = 0;
					rebootCount = 0;
				}
			}

			if(txt != NULL)
			{
				UiLcdHy28_PrintTextCentered(0,120,ts.Layout->Size.x,txt,White,Blue,1);			// 在屏幕上标识按键
			}

			snprintf(txt_buf,40, "# of buttons pressed: %ld  ", numOfPressedButtons);
			UiLcdHy28_PrintTextCentered(0,160,ts.Layout->Size.x,txt_buf,White,Blue,0);			// 在屏幕上显示按下的按键数量

			if(ts.tp->present)			// 若存在触摸屏则显示其转换信息
			{
				txt = "Touch Coordinates:";
			}
			else
			{
				txt = "Touch Controller not present";
			}

			UiLcdHy28_PrintTextCentered(0,200,ts.Layout->Size.x,txt,White,Blue,0);

			if(p_o_state == 1)
			{
                if(idxFirstPressedButton != BUTTON_PWR_PRESSED)
                {
                    Board_Powerdown();
                }
				// 永不可达
			}
			if(rb_state == 1)
			{
				if(idxFirstPressedButton != BUTTON_BNDM_PRESSED)
				{
					Board_Reboot();
				}
			}
		}
	}
}
// 十字尺寸定义，必须为奇数
#define CrossSizeH 11
#define CrossSizeV 11
/**
 * @brief 函数：执行相关界面驱动操作
 */
static void DrawCross(int16_t* coord,uint16_t color)
{
	UiLcdHy28_DrawStraightLine(coord[0]-(CrossSizeH/2), coord[1],CrossSizeH,        LCD_DIR_HORIZONTAL,color);
	UiLcdHy28_DrawStraightLine(coord[0], coord[1]-(CrossSizeV/2),CrossSizeV,        LCD_DIR_VERTICAL,color);
}


/*
 * @brief 触摸屏校准函数
 * @returns 正常启动时返回 false，触摸屏已校准则返回 true
 */

#define ARM_MATH_MATRIX_CHECK
#define Touch_ShowTestscreen

/**
 * @brief 计算触摸屏校准矩阵并保存校准参数。
 */
static void UiDriver_TouchscreenCalibrationRun()
{
    UiLcdHy28_TouchscreenReadCoordinates();
    ts.tp->state = TP_DATASETS_NONE;
    uint16_t MAX_X=ts.Layout->Size.x; uint16_t MAX_Y=ts.Layout->Size.y;

    int16_t cross[5][4] =
    {
            {      20,      20,0,0},
            {MAX_X-20,      20,0,0},
            {      20,MAX_Y-20,0,0},
            {MAX_X-20,MAX_Y-20,0,0},
            { MAX_X/2, MAX_Y/2,0,0},
    };

    // 获取点之前重置校准系数
    for(int16_t m=0; m<6; m++)
    {
        ts.tp->cal[m]=0;
    }

    ts.tp->cal[0]=65536;
    ts.tp->cal[4]=65536;

    for (int16_t idx = 0; idx < 5; idx++)
    {
        UiDriver_DoCrossCheck(cross[idx]);
    }

    // 校准算法基于出版物《触摸屏系统中的校准》，Texas Instruments，
    // Analog Applications Journal 2007 年第三季度。

    /*// 测试向量
    int16_t cross[0][4] = {     128,     384,1698,2258};
    int16_t cross[1][4] = {      64,     192, 767,1149};
    int16_t cross[2][4] = {     192,     192,2807,1327};
    int16_t cross[3][4] = {     192,     576,2629,3367};
    int16_t cross[4][4] = {      64,     576, 588,3189};*/

    // 矩阵字段定义
    float mA[3*5];
    float mAT[3*5];
    float mATAinv[3*3];
    float mbuff[3*3];
    float mcom[3*5];
    float mX[5];
    float mY[5];
    float mABC[3];
    float mDEF[3];

    // 初始化矩阵数据
    for (int m=0; m < 5; m++)
    {
        mA[3*m+0]=cross[m][2];
        mA[3*m+1]=cross[m][3];
        mA[3*m+2]=1.0;
        mX[m]= cross[m][0];
        mY[m]= cross[m][1];
    }

    // 创建矩阵实例
    arm_matrix_instance_f32 m_A,m_AT,m_ATAinv,m_X,m_Y,m_ABC,m_DEF,m_buff,m_com;

    // 初始化矩阵
    arm_mat_init_f32(&m_A,5,3,mA);
    arm_mat_init_f32(&m_AT,3,5,mAT);
    arm_mat_init_f32(&m_ATAinv,3,3,mATAinv);
    arm_mat_init_f32(&m_X,5,1,mX);
    arm_mat_init_f32(&m_Y,5,1,mY);
    arm_mat_init_f32(&m_ABC,3,1,mABC);
    arm_mat_init_f32(&m_DEF,3,1,mDEF);
    arm_mat_init_f32(&m_buff,3,3,mbuff);
    arm_mat_init_f32(&m_com,3,5,mcom);

    // 执行矩阵计算
    arm_mat_trans_f32(&m_A,&m_AT);           // A^T，尺寸 5x3 -> 3x5
    arm_mat_mult_f32(&m_AT,&m_A,&m_buff);        // A^T x A，尺寸 3x5 * 5x3 -> 3x3
    arm_mat_inverse_f32(&m_buff,&m_ATAinv);  // (A^T x A)^-1，尺寸 3x3
    arm_mat_mult_f32(&m_ATAinv,&m_AT,&m_com);// (A^T x A)^-1 x A^T，尺寸 3x3 * 3x5 -> 3x5

    arm_mat_mult_f32(&m_com,&m_X,&m_ABC);   // 计算 X 数据的系数，尺寸 3x5 * 5x1 -> 3x1
    arm_mat_mult_f32(&m_com,&m_Y,&m_DEF);   // 计算 Y 数据的系数，尺寸 3x5 * 5x1 -> 3x1

    // 保存校准参数
    for (int m=0; m < 3; m++)
    {
        ts.tp->cal[m]=mABC[m]*65536;
        ts.tp->cal[m+3]=mDEF[m]*65536;
    }
}

/**
 * @brief 执行触摸屏校准流程。
 *
 * @return 正常启动时返回 false；完成触摸屏校准时返回 true。
 */
static bool UiDriver_TouchscreenCalibration()
{
	bool retval = false;
	uint16_t MAX_X=ts.Layout->Size.x; uint16_t MAX_Y=ts.Layout->Size.y;

    bool run_calibration = false;

    const uint32_t clr_bg = Black;
    const uint32_t clr_fg = White;

    Keypad_Scan();

    //if (UiDriver_IsButtonPressed(TOUCHSCREEN_ACTIVE) && UiDriver_IsButtonPressed(BUTTON_F5_PRESSED))
    if (UiDriver_IsButtonPressed(TOUCHSCREEN_ACTIVE))
    {
        // 等待片刻以滤除不需要的尖峰
        HAL_Delay(500);
        Keypad_Scan();

        if(UiDriver_IsButtonPressed(TOUCHSCREEN_ACTIVE))
        {

            UiLcdHy28_LcdClear(clr_bg);

            if (ts.tp->present)
            {
                // 现在显示所有警告信息
                UiLcdHy28_PrintTextCentered(2,05,MAX_X-4,"TOUCH CALIBRATION",clr_fg,clr_bg,1);
                UiLcdHy28_PrintTextCentered(2, 70, MAX_X-4, "If you don't want to do this\n"
                        "press POWER button to start normally.\n"
                        " Settings will be saved at POWEROFF"
                        ,clr_fg,clr_bg,0);

                // 稍作延时
                HAL_Delay(3000);

                // 添加此步骤以强调提示
                UiLcdHy28_PrintTextCentered(2, 195, MAX_X-4, "Press BAND+ and BAND-\n"
                        "to start calibration",clr_fg,clr_bg,0);

                UiDriver_WaitForBandMAndBandPorPWR();

                if (UiDriver_IsButtonPressed(BUTTON_PWR_PRESSED))
                {
                    UiLcdHy28_LcdClear(Black);							// 清空屏幕
                    UiLcdHy28_PrintTextCentered(2,108,MAX_X-4,"      ...performing normal start...",White,Black,0);
                    HAL_Delay(3000);
                }
                else
                {
                    run_calibration = true;
                }
            }
            else
            {
                UiLcdHy28_PrintTextCentered(2,05,MAX_X-4,"TOUCHSCREEN ERROR",clr_fg,clr_bg,1);
                UiLcdHy28_PrintTextCentered(2, 70, MAX_X-4, "A touchscreen press was detected\n"
                        "but no touchscreen controller found\n"
                        "Calibration cannot be executed!"
                        ,clr_fg,clr_bg,0);
                // 稍作延时
                HAL_Delay(3000);
            }
		}
	}

	if (run_calibration)
	{
	    UiLcdHy28_LcdClear(clr_bg);
	    UiLcdHy28_PrintTextCentered(2,70, MAX_X-4,
	            "On the next screen crosses will appear.\n"
	            "Touch as exact as you can on the middle\n"
	            "of each cross. After three valid\n"
	            "samples position of cross changes.\n"
	            "Repeat until the five test positions\n"
	            "are finished.",clr_fg,clr_bg,0);

	    UiLcdHy28_PrintTextCentered(2,195,MAX_X-4,"Touch at any position to start.",clr_fg,clr_bg,0);

 	    UiDriver_WaitForButtonPressed(TOUCHSCREEN_ACTIVE);

	    UiLcdHy28_LcdClear(clr_bg);
	    UiLcdHy28_PrintTextCentered(2,100,MAX_X-4,"Wait one moment please...",Yellow,clr_bg,0);
	    HAL_Delay(1000);

	    UiDriver_TouchscreenCalibrationRun();

	    UiLcdHy28_LcdClear(clr_bg);

#ifdef Touch_ShowTestscreen
	    UiLcdHy28_PrintTextCentered(2, 195, MAX_X-4, "Press BAND+ and BAND-\n"
	            "to run drawing on screen\n"
	            "or POWER to boot",clr_fg,clr_bg,0);

	    UiDriver_WaitForBandMAndBandPorPWR();

	    if (UiDriver_IsButtonPressed(BUTTON_PWR_PRESSED))
	    {
	        UiLcdHy28_LcdClear(Black);                          // 清空屏幕
	        UiLcdHy28_PrintTextCentered(2,108,MAX_X-4,"      ...performing normal start...",White,Black,0);
	    }
	    else
        {
            UiLcdHy28_LcdClear(clr_bg);
            UiLcdHy28_PrintTextCentered(2, MAX_Y/2-8, MAX_X-4, "Test screen.\n"
                    "You can draw by pressing the screen.\n"
                    "Press Power to boot",clr_fg,clr_bg,0);
            while(1)
            {
                do
                {
                    HAL_Delay(10);
                    Keypad_Scan();
                } while (UiDriver_IsButtonPressed(TOUCHSCREEN_ACTIVE) == false && UiDriver_IsButtonPressed(BUTTON_PWR_PRESSED) == false);

                if(UiDriver_IsButtonPressed(BUTTON_PWR_PRESSED) == true)
                {
                    UiLcdHy28_LcdClear(Black);                          // 清空屏幕
                    UiLcdHy28_PrintTextCentered(2,108,MAX_X-4,"      ...performing normal start...",White,Black,0);
                    break;
                }

                if (UiLcdHy28_TouchscreenHasProcessableCoordinates())
                {
                    //          *xt_corr += (ts.tp->hr_x - cross[0]);
                    //          *yt_corr += (ts.tp->hr_y - cross[1]);
                    UiLcdHy28_DrawColorPoint(ts.tp->hr_x,ts.tp->hr_y,White);
                }

            }
        }
#endif
	    HAL_Delay(2000);
	    retval = true;
	    ts.menu_var_changed = true;
	}
	return retval;
}

#define CrossCheckCount 3
/**
 * @brief 采集触摸屏校准十字位置的坐标样本。
 *
 * @param cross 十字位置及校准数据数组。
 */
void UiDriver_DoCrossCheck(int16_t cross[])
{
	uint16_t MAX_X=ts.Layout->Size.x;
	uint32_t clr_fg, clr_bg;
	clr_bg = Black;
	clr_fg = White;

	UiLcdHy28_LcdClear(clr_bg);
	DrawCross(cross,clr_fg);

	char txt_buf[40];
	uchar datavalid = 0, samples = 0;

	int16_t* xt_corr=&cross[2];
	int16_t* yt_corr=&cross[3];

	*xt_corr=0;
	*yt_corr=0;

	do
	{
	    UiDriver_WaitForButtonPressed(TOUCHSCREEN_ACTIVE);

		if (UiLcdHy28_TouchscreenHasProcessableCoordinates())
		{
			//if(abs(ts.tp->hr_x - cross[0]) < MaxTouchError && abs(ts.tp->hr_y - cross[1]) < MaxTouchError)
			//{
				datavalid++;
				*xt_corr += ts.tp->hr_x;
				*yt_corr += ts.tp->hr_y;
				clr_fg = Green;
				snprintf(txt_buf,40,"Try (%d) error: x = %+d / y = %+d",datavalid,ts.tp->hr_x-cross[0],ts.tp->hr_y-cross[1]);	// 显示偏差
			/*}
			else
			{
				clr_fg = Red;
				snprintf(txt_buf,40,"Try (%d) BIG error: x = %+d / y = %+d",samples,ts.tp->hr_x-cross[0],ts.tp->hr_y-cross[1]);	// 显示偏差
			}*/
			samples++;
			UiLcdHy28_PrintTextCentered(2,70,MAX_X-4,txt_buf,clr_fg,clr_bg,0);

			snprintf(txt_buf,40,"RAW: x = %+d / y = %+d",ts.tp->xraw,ts.tp->yraw);	// 显示偏差
			UiLcdHy28_PrintTextCentered(2,85,MAX_X-4,txt_buf,clr_fg,clr_bg,0);
			ts.tp->state = TP_DATASETS_PROCESSED;
		}
	}
	while(datavalid < CrossCheckCount);

	UiLcdHy28_PrintTextCentered(2,100,MAX_X-4,"Wait one moment please...",Yellow,clr_bg,0);

	*xt_corr/=CrossCheckCount; // 对数据取平均
	*yt_corr/=CrossCheckCount;

	HAL_Delay(2000);
}


static uint16_t startUpScreen_nextLineY;
static bool startUpError = false;

/**
 * @brief 在启动画面上报告初始化问题。
 *
 * 只能在启动画面显示期间调用。
 *
 * @param isProblem 为 true 时在屏幕上报告问题，否则不执行操作。
 * @param txt 描述检测到问题的文本字符串。
 */
void UiDriver_StartupScreen_LogIfProblem(bool isProblem, const char* txt)
{
	if (isProblem)
	{
		startUpScreen_nextLineY = UiLcdHy28_PrintTextCentered(ts.Layout->StartUpScreen_START.x,startUpScreen_nextLineY,320,txt,Black,Red3,0);
		startUpError = true;
	}
}

static uint16_t fw_version_number_major = 0;    // 保存新的固件版本
static uint16_t fw_version_number_release = 0;
static uint16_t fw_version_number_minor = 0;

/**
 * @brief 检查运行中的固件版本是否与已加载配置中的版本不同。
 *
 * @return 固件版本不同时返回 true。
 */
static bool UiDriver_FirmwareVersionCheck()
{

	fw_version_number_major = atoi(UHSDR_VER_MAJOR);    // 保存新的固件版本
	fw_version_number_release = atoi(UHSDR_VER_RELEASE);
	fw_version_number_minor = atoi(UHSDR_VER_MINOR);

	return ((ts.version_number_major != fw_version_number_major) || (ts.version_number_release != fw_version_number_release) || (ts.version_number_minor != fw_version_number_minor));        // 是——检查是否有新版本
}
/**
 * @brief 将配置中的固件版本号更新为当前运行固件的版本号。
 */
static void UiDriver_FirmwareVersionUpdateConfig()
{

	if (UiDriver_FirmwareVersionCheck())
	{
		ts.version_number_major = fw_version_number_major;    // 保存新的固件版本
		ts.version_number_release = fw_version_number_release;
		ts.version_number_minor = fw_version_number_minor;

	}
}


/**
 * @brief 显示初始启动画面，本函数在配置存储初始化之后运行！
 * @param hold_time 继续执行前画面显示的时长（毫秒）
 */
void UiDriver_StartUpScreenInit()
{
	char   tx[100];
	//uint32_t clr;
	// 全部清除
	UiLcdHy28_LcdClear(Black);
	uint16_t nextY = ts.Layout->StartUpScreen_START.y;
	snprintf(tx,100,"%s",DEVICE_STRING);
	nextY = UiLcdHy28_PrintTextCentered(ts.Layout->StartUpScreen_START.x, nextY+85, 320, tx, Cyan, Black, 1);

#ifdef TRX_HW_LIC
	//snprintf(tx,100,"Welcome %s",TRX_HW_LIC);
	//nextY = UiLcdHy28_PrintTextCentered(ts.Layout->StartUpScreen_START.x, nextY + 3, 320, tx, White,Black, 0);
#endif
#ifdef TRX_HW_CREATOR
	//nextY = UiLcdHy28_PrintTextCentered(ts.Layout->StartUpScreen_START.x, nextY, 320, TRX_HW_CREATOR, White,Black, 0);
#endif

	snprintf(tx,100,"%s",TRX_MODEL_NAME);
	nextY = UiLcdHy28_PrintTextCentered(ts.Layout->StartUpScreen_START.x, nextY + 8, 320, tx, Yellow, Black, 1);

	nextY = UiLcdHy28_PrintTextCentered(ts.Layout->StartUpScreen_START.x, nextY + 3, 320, "" UHSDR_LICENCE "\n" UHSDR_REPO, White, Black, 0);

    // 显示重要错误状态
    startUpScreen_nextLineY = nextY + 10; // 将 y 坐标重置为错误消息的第一行

	UiLcdHy28_BacklightEnable(true);

}

/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiDriver_StartUpScreenFinish()
{
	const char* txp;
	char   tx[100];
	uint32_t clr, fg_clr;

	uint32_t hold_time;

	bool osc_present_problem = osc->isPresent() == false;

	UiDriver_StartupScreen_LogIfProblem(osc_present_problem, "Local Oscillator NOT Detected!");

	// 仅当当前 LO 需要外部温度传感器(Si570)且 TCXO 已启用时,
	// 传感器缺失才算问题。Si5351A 自带 TCXO,不需要 MCP9801,
	// 因此不得在此报告传感器错误。
	if(SoftTcxo_IsSupported() && RadioManagement_TcxoIsEnabled())
	{
		UiDriver_StartupScreen_LogIfProblem(lo.sensor_present == false, "MCP9801 Temp Sensor NOT Detected!");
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
	  UiDriver_StartupScreen_LogIfProblem((HAL_ADC_GetValue(&hadc2) > MAX_VSWR_MOD_VALUE) && (HAL_ADC_GetValue(&hadc3) > MAX_VSWR_MOD_VALUE),
			"SWR Bridge resistor mod NOT completed!");
	}

    // 仅当理论上能够发射且未禁用发射（例如仅接收设备）时，才报告此问题
    //
    if (RadioManagement_IsTxDisabled() == false && osc_present_problem == false)
    {
        bool pa_bias_problem = ts.pa_bias == 0;
        UiDriver_StartupScreen_LogIfProblem(pa_bias_problem,
              "PA Bias is 0, TX not possible");
    }

	if (UiDriver_FirmwareVersionCheck())
	{
		hold_time = 10000; // 10s
		txp = "Firmware change detected!\nPlease review settings!";
		startUpScreen_nextLineY = UiLcdHy28_PrintTextCentered(ts.Layout->StartUpScreen_START.x,startUpScreen_nextLineY + 10,320,txp,White,Black,0);

		UiDriver_FirmwareVersionUpdateConfig();
	}


	if(startUpError == true)
	{
		hold_time = 15000; // 15s
		//hold_time = 3000; // 3s
		txp = "Boot Delay because of Errors or Warnings";
		clr = Red3;
		fg_clr = Black;
	}
	else
	{
		hold_time = 3000; // 3s
		txp = "...starting up normally...";
		clr =  Black;
		fg_clr = Green;
	}

	UiLcdHy28_PrintTextCentered(ts.Layout->StartUpScreen_START.x,startUpScreen_nextLineY + 10,320,txp,fg_clr,clr,0);

	HAL_Delay(hold_time);

	UiDriver_CreateDesktop();
}

// UiAction_... 通常是执行特定界面功能的小函数，由按键或触摸事件触发
// 它们不接受参数且不返回值。应尽量保持函数原子性，并独立于所分配的按键或触摸区域。
// 也就是说，这里最好不要根据菜单模式与否实现两个函数
// 相关逻辑应单独处理，使操作可在不同触发场景（触摸、按键甚至 CAT）中复用
// 如果某操作并非始终适用，应检查函数是否需要自行处理并成为“无操作”或显示消息，
// 或通过模式表仅在特定工作模式下调用该函数来隐式处理。

// TODO：使其原子化
/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ChangeLowerMeterDownOrSnap()
{

	sc.snap = 1;

	// 不在菜单模式时——选择表头模式
//	decr_wrap_uint8(&ts.tx_meter_mode,0,METER_MAX-1);
//	UiDriver_DeleteMeters();
//	UiDriver_CreateMeters();    // 重绘表头
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiAction_ChangeLowerMeterUp()
{
	incr_wrap_uint8(&ts.tx_meter_mode,0,METER_MAX-1);
	UiDriver_DeleteMeters();
	UiDriver_CreateMeters();	// 重绘表头
}

/**
 *
 * @param dsp_mode a valid dsp mode id
 * @return true if dsp_mode is currently available, false otherwise
 */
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

/**
 * 请求激活某个 DSP 模式。如果请求模式无效，则尝试查找“下一个”有效模式；最坏情况下使用始终允许的“DSP 关闭”。
 * @param new_dsp_mode 请求的新 DSP 模式，也可以是任意值；过大的值会从最低模式开始
 */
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
	UiDriver_DisplayEncoderTwoMode();         // DSP 控制映射到第 2 列
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ChangeToNextDspMode()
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


/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiAction_ChangeSpectrumSize()
{
    ts.menu_var_changed = 1;
    if (ts.spectrum_size == SPECTRUM_BIG)
    {
        ts.spectrum_size = SPECTRUM_NORMAL;
    }
    else
    {
        ts.spectrum_size = SPECTRUM_BIG;
    }

    UiDriver_SpectrumChangeLayoutParameters();
}


/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiAction_ChangeSpectrumZoomLevelDown()
{
	ts.menu_var_changed = 1;
	decr_wrap_uint8(&sd.magnify,MAGNIFY_MIN,MAGNIFY_MAX);

	UiDriver_SpectrumChangeLayoutParameters();
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiAction_ChangeSpectrumZoomLevelUp()
{
	ts.menu_var_changed = 1;
	incr_wrap_uint8(&sd.magnify,MAGNIFY_MIN,MAGNIFY_MAX);
	UiDriver_SpectrumChangeLayoutParameters();
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiAction_ChangeFrequencyToNextKhz()
{
	df.tune_new = floor((float32_t)(df.tune_new) / 1000) * 1000;   // 将末三位设置为"0"
	UiDriver_FrequencyUpdateLOandDisplay(true);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiAction_ToggleWaterfallScopeDisplay()
{
    SpectrumMode_t temp = UiDriver_GetSpectrumMode();

    if (temp != SPECTRUM_BLANK)
    {
        // 我们需要 0～2 的范围，而非通常的 1～3
        temp--;
    }
    temp++;
    temp%=3;
    temp++;
    UiDriver_SetSpectrumMode(temp);
    UiSpectrum_ResetSpectrum();
    UiSpectrum_Init();   // 初始化频谱显示
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiAction_ChangeDemodMode()
{
	if((!ts.tune) && (ts.txrx_mode == TRX_MODE_RX))	 	// 调谐模式或发射模式下不允许切换模式
	{
		UiDriver_ChangeToNextDemodMode(0);
	}
}
/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ChangeDemodModeToAlternativeMode()
{
	if((!ts.tune) && (ts.txrx_mode == TRX_MODE_RX))	 	// 调谐模式或发射模式下不允许切换模式
	{
		UiDriver_ChangeToNextDemodMode(1);
	}
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiAction_ChangePowerLevel()
{
    uint8_t pl = ts.power_level;
    incr_wrap_uint8(&pl,0,mchf_power_levelsInfo.count-1);
	UiDriver_HandlePowerLevelChange(ts.band_effective, pl);

}

/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiAction_ChangeAudioSource()
{
	if(ts.dmod_mode != DEMOD_CW)
	{
		incr_wrap_uint8(&ts.tx_audio_source,0,TX_AUDIO_MAX_ITEMS);

		UiDriver_DisplayEncoderThreeMode();
	}
}

// TODO：决定是否确实需要切换
// 顺序与普通按键一致
/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiAction_ChangeBandDownOrUp()
{
	UiDriver_HandleBandButtons(BUTTON_BNDM);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiAction_ChangeBandUpOrDown()
{
	UiDriver_HandleBandButtons(BUTTON_BNDP);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_SaveConfigurationToMemory()
{
	if(ts.txrx_mode == TRX_MODE_RX)	 				// only allow EEPROM write in receive mode
	{
		UiDriver_DisplayMessageStart();
		UiDriver_SaveConfiguration();
		HAL_Delay(3000);
        UiDriver_DisplayMessageStop();

		ts.menu_var_changed = 0;                    // 清除 "EEPROM SAVE IS NECESSARY" 指示
		UiDriver_DisplayFButton_F1MenuExit();
	}
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_DrawGraticule_Rect(bool show)
{
	uint16_t pos_y=sd.Slayout->graticule.y;
	if(show)
	{

		UiLcdHy28_PrintText(sd.Slayout->graticule.x+5,pos_y+4,"CHOOSE NEW POSITION",White,Black,4);
		UiLcdHy28_PrintText(sd.Slayout->graticule.x+sd.Slayout->graticule.w-65,pos_y+4,"| OK |",Green,Black,4);
		UiLcdHy28_PrintText(sd.Slayout->graticule.x+sd.Slayout->graticule.w-20,pos_y+4,"X",Orange,Black,4);
		UiLcdHy28_DrawEmptyRect(sd.Slayout->graticule.x+1,pos_y+1,sd.Slayout->graticule.h-3,sd.Slayout->graticule.w-3,White);
	}
	else
	{
        // 清除刻度区域
		UiLcdHy28_DrawFullRect(sd.Slayout->graticule.x+1,pos_y+1,sd.Slayout->graticule.h-2,sd.Slayout->graticule.w-2,Black);
	}
}

/*
 * Special actions for long pressed spectrum/waterfall area
 */
void UiAction_CheckSpectrumTouchActions()
{
	//UiArea_t* ScGRAT_area=UiSpectrum_GetSpectrumGraticule();	//fetch the current scope graticule area pointer

	if(UiDriver_CheckTouchRegion(&sd.Slayout->graticule)			//check for spectrum/waterfall size ratio change
			&&ts.txrx_mode == TRX_MODE_RX)
	{
		if(ts.SpectrumResize_flag==0)
		{
			UiSpectrum_Clear();
			UiDriver_DrawGraticule_Rect(true);		//draw new graticule control
			UiLcdHy28_DrawEmptyRect(sd.Slayout->full.x,sd.Slayout->full.y,sd.Slayout->full.h-1,sd.Slayout->full.w-1,White);
			ts.SpectrumResize_flag=1;
			return;
		}
	}
}

//SpectrumVirtualKeys_flag

/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiAction_ChangeFrequencyByTouch()
{
	if (ts.frequency_lock == false)
	{
		int step = 500;				// 调整到 500Hz

		if(sd.magnify == 3)
		{
			step = 100;					// 调整到 100Hz
		}
		if(sd.magnify == 4)
		{
			step = 10;					// 调整到 10Hz
		}
		if(sd.magnify == 5)
		{
			step = 1;					// 调整到 1Hz
		}
		if(ts.dmod_mode == DEMOD_AM || ts.dmod_mode == DEMOD_SAM)
		{
			step = 5000;				// 调整到 5KHz
		}

		//int16_t line =sd.marker_pos[0] + UiSpectrum_GetSpectrumStartX();
		int16_t line =sd.marker_pos[0] + sd.Slayout->scope.x;

		/*int16_t line =sd.rx_carrier_pos;
		if(ts.dmod_mode == DEMOD_CW)
		{
			line=sd.marker_pos[0];
		}*/

		//uint32_t tunediff = ((IQ_SAMPLE_RATE/slayout.scope.w)/(1 << sd.magnify))*(ts.tp->hr_x-line);
		int32_t tunediff = sd.hz_per_pixel*(ts.tp->hr_x-line);
		df.tune_new = lround((float32_t)(df.tune_new + tunediff)/step) * step;
		UiDriver_FrequencyUpdateLOandDisplay(true);
	}
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiAction_ChangeDigitalMode()
{
	incr_wrap_uint8(&ts.digital_mode,0,DigitalMode_Num_Modes-1);
    // 将可访问的模式限制为当前真正可用的模式
    // 当前为 FreeDV1、RTTY、BPSK
	UiDriver_ToggleDigitalMode();
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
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

	UiDriver_DisplayFreqStepSize();
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiAction_ChangeDebugInfoDisplay()
{
	UiDriver_DebugInfo_DisplayEnable(!ts.show_debug_info);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ChangeFilterBW()
{
	if(!ts.tune)
	{
#ifdef UI_BRD_MCHF
		// mcHF/RS-918:短按 BW 键 = 带宽向上调整一档。
		// 步进粒度与 E4 编码器 FILTER 项完全一致(共用 UiDriver_E4StepFilterPath),
		// 即"按一次键 == 编码器转一格"。
		// 菜单模式下不响应:滤波器选择交给菜单的 "Filter Selection" 页面。
		if (ts.menu_mode)
		{
			return;
		}
		UiDriver_E4StepFilterPath(1);
#else
		if (filter_path_change == true)
		{
			filter_path_change = false;
		}
		else
		{
			AudioFilter_NextApplicableFilterPath(PATH_USE_RULES,AudioFilter_GetFilterModeFromDemodMode(ts.dmod_mode),ts.filter_path);
			// 我们将新滤波器存入当前活动滤波器位置
			AudioDriver_SetProcessingChain(ts.dmod_mode, false);
			// 我们激活它（实际上是最后使用的、即新选中的那个）；
		}
#endif
		// 切换滤波器
		UiDriver_UpdateDisplayAfterParamChange();		// 因滤波器变化而重新初始化，包括显示更新
		UiDriver_DisplayEncoderThreeMode();
	}
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ChangeTuningStepDownOrUp()
{
	UiDriver_ChangeTuningStep(ts.freq_step_config & FREQ_STEP_SWAP_BTN? true: false);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ChangeTuningStepUpOrDown()
{
	UiDriver_ChangeTuningStep(ts.freq_step_config & FREQ_STEP_SWAP_BTN? false: true);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ChangeBacklightBrightness()
{
	incr_wrap_uint8(&ts.lcd_backlight_brightness,LCD_DIMMING_LEVEL_MIN,LCD_DIMMING_LEVEL_MAX);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ToggleTxDisable()
{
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
		UiDriver_FButton_F5Tune();
	}
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ToggleVfoMem()
{
	RadioManagement_ToggleVfoMem();
	UiDriver_FButton_F3MemSplit();
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ToggleDspEnable()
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
		UiDriver_DisplayEncoderTwoMode();
	}
}

// TODO：拆分为独立的操作及其组合
/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ChangeRxFilterOrFmToneBurst()
{
#ifdef UI_BRD_MCHF
	// mcHF/RS-918 没有 E1~E3:原方案"长按置 filter_path_change,再由
	// UiDriver_CheckEncoderThree() 调带宽"在此板上完全不可用
	// (UiDriver_CheckSingleEncoder() 取代了 ENC1/2/3 的轮询)。
	//
	// 现改为:长按把 E4 编码器切成"只调带宽"模式,再次长按退出并回到
	// 进入前的 E4 状态与选中项 —— ui_e4_state / ui_e4_adjust_item /
	// ui_e4_quick_item 在 BW 模式期间不会被任何代码修改,因此"其他选项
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
		UiDriver_E4RenderStatus();
		UiDriver_DisplayFilter();
	}
#else
	if((!ts.tune) && (ts.txrx_mode == TRX_MODE_RX))	  // only allow in receive mode and when NOT in FM
	{
		filter_path_change = true;
		UiDriver_DisplayFilter();
		UiDriver_DisplayEncoderThreeMode();
	}
	else if((ts.txrx_mode == TRX_MODE_TX) && (ts.dmod_mode == DEMOD_FM))
	{
		if(ts.fm_tone_burst_mode != FM_TONE_BURST_OFF)	 	// 音频脉冲模式是否已启用？
		{
			ads.fm_conf.tone_burst_active = 1;					// 激活音频脉冲
			ts.fm_tone_burst_timing = ts.sysclock + FM_TONE_BURST_DURATION;	// 设置音频脉冲的持续时间/时序
		}
	}
#endif
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ToggleNoiseblanker()
{
	ts.dsp.active ^= DSP_NB_ENABLE;	// 切换是否显示 DSP 或 NB
	UiDriver_DisplayEncoderTwoMode();
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ToggleTuneMode()
{
	ts.tune = RadioManagement_Tune(!ts.tune);
	UiDriver_DisplayPowerLevel();           // 调谐可能临时改变功率等级
	UiDriver_FButton_F5Tune();
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_PlayKeyerBtnN(int8_t n)
{
	uint8_t* pmacro;
	uint16_t c = 0;

	if (ts.keyer_mode.button_recording == KEYER_BUTTON_NONE)
	{
		pmacro = ( uint8_t* )ts.keyer_mode.macro[n];
		if (*pmacro != '\0') // 若存在宏
		{
			while (*pmacro != '\0')
			{
				DigiModes_TxBufferPutChar( *pmacro++, UI );
			}
			if (ts.buffered_tx)
			{
			    DigiModes_TxBufferPutChar( 0x04, UI );
			    // 我们在缓冲区放入一个 EOT，告知相应的消费方
			    // 在发送此之前的所有字符后返回接收
			}

			if ((ts.dmod_mode == DEMOD_CW
			        && ts.cw_keyer_mode != CW_KEYER_MODE_STRAIGHT)
			        || is_demod_psk()
			        || is_demod_rtty())
			{
				RadioManagement_Request_TxOn();
			}
		}
		UiDriver_TextMsgPutChar('>');
	}
	else if (ts.keyer_mode.button_recording == n)
	{
		ts.cw_text_entry = false; // FIXME 看起来可以移除 cw_text_entry
		pmacro = (uint8_t *)ts.keyer_mode.macro[n];
		c = 0;
		/*
		 * 算是个小技巧。若第一个条件为假则不会检查第二个条件，
		 * 因此它将指针保留在数组中最后一个可用元素处，
		 * 以便在那里放入终止符
		 */
		while (( ++c <= KEYER_MACRO_LEN - 1 ) && DigiModes_TxBufferRemove( pmacro, UI ))
		{
		    pmacro++;
		}
		*pmacro = '\0';

		// 去除行末的空格
		while(( pmacro != ts.keyer_mode.macro[n] ) && *--pmacro == ' ' )
		{
			*pmacro = '\0';
		}

		UiDriver_TextMsgPutChar('<');
		ts.keyer_mode.button_recording = KEYER_BUTTON_NONE;

		// 恢复数字缓冲区先前的消费方
		// 由于 UI 优先级更高，我们可以确定
		// 它不会因切换模式而改变
		DigiModes_Restore_BufferConsumer();
	}
	UiDriver_CreateFunctionButtons( false );
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_PlayKeyerBtn1()
{
	UiAction_PlayKeyerBtnN(KEYER_BUTTON_1);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_PlayKeyerBtn2()
{
	UiAction_PlayKeyerBtnN(KEYER_BUTTON_2);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_PlayKeyerBtn3()
{
	UiAction_PlayKeyerBtnN(KEYER_BUTTON_3);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_RecordKeyerBtnN(int8_t n)
{
	if (ts.keyer_mode.button_recording == KEYER_BUTTON_NONE
	        && ts.txrx_mode == TRX_MODE_RX
	        && !ts.cw_text_entry
	        && ( ts.dmod_mode == DEMOD_CW
	        || is_demod_psk()
	        || is_demod_rtty()))
	{
		ts.cw_text_entry = true; // FIXME 日后可移除

		ts.keyer_mode.button_recording = n;
		DigiModes_Set_BufferConsumer( UI );
		DigiModes_TxBufferReset();
		UiDriver_TextMsgPutChar(':');
		UiDriver_CreateFunctionButtons(false);
	}
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_RecordKeyerBtn1()
{
	UiAction_RecordKeyerBtnN(KEYER_BUTTON_1);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_RecordKeyerBtn2()
{
	UiAction_RecordKeyerBtnN(KEYER_BUTTON_2);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_RecordKeyerBtn3()
{
	UiAction_RecordKeyerBtnN(KEYER_BUTTON_3);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ToggleBufferedTXMode()
{
	ts.buffered_tx = ! ts.buffered_tx;
	UiDriver_FButton_F5Tune();
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ToggleTxRx()
{
	if(ts.txrx_mode == TRX_MODE_RX)
	{
	    RadioManagement_Request_TxOn();
	}
	else
	{
	    RadioManagement_Request_TxOff();
	}
	UiDriver_FButton_F5Tune();
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ToggleSplitModeOrToggleMemMode()
{
	if(!ts.vfo_mem_flag)	 		// 若处于 VFO（非存储）模式则更新屏幕
	{
		UiDriver_SetSplitMode(!is_splitmode());
	}
	else	 		// 处于存储模式
	{
		UiSpectrum_Clear();		// 总是清除显示
		ts.mem_disp = !ts.mem_disp;
		if (ts.mem_disp == 0 )
		{
			UiSpectrum_Init();	// 初始化频谱示波器
		}
	}
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ToggleMenuMode()
{
	if(!ts.mem_disp)	 			// 仅在非存储显示模式下允许
	{
		if(ts.menu_mode == false)	 	// 若尚未进入菜单模式且启动时无需暂停，则进入菜单模式
		{
			ts.menu_mode = true;
#ifdef UI_BRD_MCHF
			ui_e4_state = UI_E4_MENU_NAV;
			UiMenu_SetCursorEditing(false);
			// BW 键长按进入的带宽调节模式在菜单中停用(退出菜单后回到 ADJ NAV)
			ui_e4_bw_mode = false;
#endif
			ts.encoder3state = filter_path_change;
			filter_path_change = false;			// 菜单模式下停用
			UiDriver_DisplayFilter();
			UiSpectrum_Clear();
			UiDriver_DisplayFButton_F1MenuExit();
			UiDriver_DrawFButtonLabel(2,"PREV",Yellow);
			UiDriver_DrawFButtonLabel(3,"NEXT",Yellow);
			UiDriver_DrawFButtonLabel(4,"DEFLT",Yellow);
			//
			//
			// 将调节项置灰，并将编码器置于已知状态
			//
			UiDriver_RefreshEncoderDisplay();
#ifdef UI_BRD_MCHF
			UiDriver_E4RenderStatus();
#endif

			ts.menu_var = 0;
			//
			UiMenu_RenderMenu(MENU_RENDER_ONLY);	// 首次绘制菜单
			UiMenu_RenderMenu(MENU_PROCESS_VALUE_CHANGE);	// 更新第一个菜单项
		}
		else	 	// 已在菜单模式——现在退出
		{
			ts.menu_mode = false;
#ifdef UI_BRD_MCHF
			UiMenu_SetCursorEditing(false);
			ui_e4_state = UI_E4_ADJ_NAV;
#endif
			filter_path_change = ts.encoder3state;
			UiDriver_DisplayFilter();
			UiSpectrum_Init();			// 初始化频谱示波器

			// 将编码器显示恢复为先前的模式
			UiDriver_RefreshEncoderDisplay();
#ifdef UI_BRD_MCHF
			UiDriver_E4RenderStatus();
#endif
			UiDriver_DisplayFilter();	// 更新带宽显示
			UiDriver_CreateFunctionButtons(false);
		}
	}
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_ToggleKeyerMode()
{
	ts.keyer_mode.active = !ts.keyer_mode.active;
	UiDriver_CreateFunctionButtons(false);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_BandMinusHold()
{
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

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_BandPlusHold()
{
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

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_PowerHold()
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

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_StepMinusHold()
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

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_MenuSetDefaultValue()
{
	UiMenu_RenderMenu(MENU_PROCESS_VALUE_SETDEFAULT);
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_MenuRenderPrevScreen()
{
    UiMenu_RenderPrevScreen();
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_MenuRenderNextScreen()
{
    UiMenu_RenderNextScreen();
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiAction_StepPlusHold()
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

/**
 * @brief 函数：执行相关界面驱动操作
 */
static bool UiDriver_Process_WFscope_RatioChange()
{
	bool TouchProcessed=false;

	UiArea_t OKArea;
	OKArea.x=sd.Slayout->graticule.x+sd.Slayout->graticule.w-65;
	OKArea.y=sd.Slayout->graticule.y;
	OKArea.h=sd.Slayout->graticule.h;
	OKArea.w=25;
	UiArea_t ExitArea;
	ExitArea.x=sd.Slayout->graticule.x+sd.Slayout->graticule.w-30;
	ExitArea.y=sd.Slayout->graticule.y;
	ExitArea.h=sd.Slayout->graticule.h;
	ExitArea.w=30;

	if(UiDriver_CheckTouchRegion(&OKArea))
	{
		ts.SpectrumResize_flag=0;
		ts.graticulePowerupYpos=sd.Slayout->graticule.y;		//store current graticule position for future eeprom save
		UiDriver_DisplayFButton_F1MenuExit();		//redraw the menu button to indicate the changed item
		ts.menu_var_changed=1;
		ts.flags1 |= FLAGS1_SCOPE_ENABLED;
		ts.flags1 |= FLAGS1_WFALL_ENABLED;
		UiSpectrum_Init();
		TouchProcessed=true;
	}
	else if(UiDriver_CheckTouchRegion(&ExitArea))
	{
		ts.SpectrumResize_flag=0;
		UiSpectrum_Init();
		TouchProcessed=true;
	}
	else if(UiDriver_CheckTouchRegion(&sd.Slayout->full))
	{
		UiDriver_DrawGraticule_Rect(false); 	 //clear graticule current area
		sd.Slayout->graticule.y=UiSprectrum_CheckNewGraticulePos(ts.tp->hr_y);
		UiDriver_DrawGraticule_Rect(true);		//draw new graticule control
		TouchProcessed=true;
	}

	return TouchProcessed;
}
#define TOUCH_SHOW_REGIONS_AND_POINTS	//this definition enables the drawing of boxes of regions and put the pixel in touch point

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_HandleTouchScreen(bool is_long_press)
{
	if(is_touchscreen_pressed())
	{
		uint32_t touchaction_idx = ts.menu_mode == true?1:0;

		if (ts.show_debug_info)					// 为编码目的显示坐标
		{
			char text[14];
			snprintf(text,14,"%04d%s%04d%s",ts.tp->hr_x," : ",ts.tp->hr_y,"  ");

    #ifdef TOUCH_SHOW_REGIONS_AND_POINTS
			UiLcdHy28_DrawColorPoint(ts.tp->hr_x,ts.tp->hr_y,White);

			uint16_t x,y,w,h;
			for(int n=0;n<ts.Layout->touchaction_list[touchaction_idx].size;n++)
			{
				x=ts.Layout->touchaction_list[touchaction_idx].actions[n].region.x;
				y=ts.Layout->touchaction_list[touchaction_idx].actions[n].region.y;
				w=ts.Layout->touchaction_list[touchaction_idx].actions[n].region.w;
				h=ts.Layout->touchaction_list[touchaction_idx].actions[n].region.h;
				UiLcdHy28_DrawEmptyRect(x,y,h,w,Red);
			}
    #endif


			UiLcdHy28_PrintText(0,ts.Layout->LOADANDDEBUG_Y,text,White,Black,0);
		}

		bool TouchProcessed=0;
		if(ts.SpectrumResize_flag==true
				&& ts.menu_mode==0)
		{
			TouchProcessed=UiDriver_Process_WFscope_RatioChange();
		}
		else if(ts.VirtualKeysShown_flag)
		{
			TouchProcessed=UiVk_Process_VirtualKeypad(is_long_press);
		}

		if(!TouchProcessed)
		{
			UiDriver_ProcessTouchActions(&ts.Layout->touchaction_list[touchaction_idx], is_long_press);
		}

		ts.tp->state = TP_DATASETS_PROCESSED;							// 将状态机置为数据已获取
	}
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_HandleTouchScreenShortPress()
{
    UiDriver_HandleTouchScreen(false);
}
/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_HandleTouchScreenLongPress()
{
    UiDriver_HandleTouchScreen(true);
}

static const keyaction_descr_t keyactions_normal[] =
{
		{ TOUCHSCREEN_ACTIVE, 	UiDriver_HandleTouchScreenShortPress,       UiDriver_HandleTouchScreenLongPress },
		{ BUTTON_F1_PRESSED, 	UiAction_ToggleMenuMode, 					UiAction_SaveConfigurationToMemory },
		{ BUTTON_F2_PRESSED, 	UiAction_ChangeLowerMeterDownOrSnap, 		UiAction_ChangeLowerMeterUp },
		{ BUTTON_F3_PRESSED, 	UiAction_ToggleSplitModeOrToggleMemMode, 	UiAction_ToggleVfoMem },
		{ BUTTON_F4_PRESSED, 	UiAction_ToggleVfoAB, 						UiAction_CopyVfoAB },
		{ BUTTON_F5_PRESSED, 	UiAction_ToggleTuneMode,					UiAction_ToggleTxDisable },
		{ BUTTON_G1_PRESSED, 	UiAction_ChangeDemodMode,					UiAction_ChangeDemodModeToAlternativeMode },
		{ BUTTON_G2_PRESSED, 	UiAction_ChangeToNextDspMode,				UiAction_ToggleDspEnable },
		{ BUTTON_G3_PRESSED, 	UiAction_ChangePowerLevel,					KEYACTION_NOP },
		{ BUTTON_G4_PRESSED, 	UiAction_ChangeFilterBW,					UiAction_ChangeRxFilterOrFmToneBurst },
		{ BUTTON_M1_PRESSED, 	UiDriver_ChangeEncoderOneMode,				UiAction_ToggleKeyerMode },
		{ BUTTON_M2_PRESSED, 	UiDriver_ChangeEncoderTwoMode,				UiAction_ToggleNoiseblanker },
		{ BUTTON_M3_PRESSED, 	UiDriver_ChangeEncoderThreeMode,			UiAction_ChangeAudioSource },
#ifdef UI_BRD_MCHF
		{ BUTTON_E4_SWITCH_PRESSED, UiDriver_E4HandleShortPress,			UiDriver_E4HandleLongPress },
#else
		{ BUTTON_STEPM_PRESSED, UiAction_ChangeTuningStepDownOrUp,			UiAction_StepMinusHold },
#endif
		{ BUTTON_STEPP_PRESSED, UiAction_ChangeTuningStepUpOrDown,			UiAction_StepPlusHold },
		{ BUTTON_BNDM_PRESSED, 	UiAction_ChangeBandDownOrUp,				UiAction_BandMinusHold },
		{ BUTTON_BNDP_PRESSED,  UiAction_ChangeBandUpOrDown,				UiAction_BandPlusHold },
		{ BUTTON_PWR_PRESSED, UiAction_ChangeBacklightBrightness,			UiAction_PowerHold },
};

static const keyaction_descr_t keyactions_menu[] =
{
#ifdef UI_BRD_MCHF
		{ BUTTON_E4_SWITCH_PRESSED, UiDriver_E4HandleShortPress,			KEYACTION_NOP },
#endif
		{ BUTTON_F2_PRESSED, 	UiAction_MenuRenderPrevScreen, 		UiMenu_RenderFirstScreen },
		{ BUTTON_F3_PRESSED, 	UiAction_MenuRenderNextScreen, 		UiMenu_RenderLastScreen },
		{ BUTTON_F4_PRESSED, 	UiAction_MenuSetDefaultValue,				KEYACTION_NOP },
};

static const keyaction_descr_t keyactions_keyer[] =
{
#ifndef UI_BRD_MCHF
		{ BUTTON_F1_PRESSED, 	UiAction_PlayKeyerBtn1, 		UiAction_RecordKeyerBtn1 },
#endif
		{ BUTTON_F2_PRESSED, 	UiAction_PlayKeyerBtn2, 		UiAction_RecordKeyerBtn2 },
		{ BUTTON_F3_PRESSED, 	UiAction_PlayKeyerBtn3, 		UiAction_RecordKeyerBtn3 },
		{ BUTTON_F4_PRESSED, 	KEYACTION_NOP, 		KEYACTION_NOP },
		{ BUTTON_F5_PRESSED, 	UiAction_ToggleTxRx,		UiAction_ToggleBufferedTXMode },
};

static const keyaction_list_descr_t key_sets[] =
{
		// 注意：此大小计算仅适用于真正的数组，不适用于指针！
		{ keyactions_normal, sizeof(keyactions_normal)/sizeof(*keyactions_normal) },
		{ keyactions_menu, sizeof(keyactions_menu)/sizeof(*keyactions_menu) },
		{ keyactions_keyer, sizeof(keyactions_keyer)/sizeof(*keyactions_keyer) },
};

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_HandleKeyboard()
{
	if(ks.button_processed)
	{
		UiDriver_LcdBlankingStartTimer();	// 计算/处理 LCD 熄屏时序
		AudioManagement_KeyBeep();  // 若已启用则发出键盘提示音

		bool keyIsProcessed = false;
		if (ts.keyer_mode.active == true)
		{
			keyIsProcessed = UiDriver_ProcessKeyActions(&key_sets[2]);
		}
		if (keyIsProcessed == false && ts.menu_mode == true)
		{
			keyIsProcessed = UiDriver_ProcessKeyActions(&key_sets[1]);
		}
		if (keyIsProcessed == false)
		{
			keyIsProcessed = UiDriver_ProcessKeyActions(&key_sets[0]);
		}
		// 重置标志，允许检查其他按键
		ks.button_processed = 0;
		ks.debounce_time	= 0;
	}
}


typedef enum {
	SCTimer_ENCODER_KEYS =0, // 10ms
	SCTimer_RTC, // 100 * 10ms
	SCTimer_LODRIFT, // 64 * 10ms
	SCTimer_VOLTAGE, // 8 * 10ms
	SCTimer_SMETER, // 4 * 10ms
	SCTimer_MAIN, // 4 * 10ms
	SCTimer_LEDBLINK, // 64 * 10ms
    SCTimer_SAM, // 25 * 10ms
	SCTimer_NUM
} SysClockTimers;

uint32_t last_sysclock_seen[SCTimer_NUM];


/*
 * 实现一个简单的超时定时器。
 * 若当前 sysclock 与之相差达到或超过 divider 个周期则返回 true。
 * divider 应为 2 的幂以生成最优代码
 */
bool UiDriver_TimerIsExpired(SysClockTimers sct,uint32_t now, uint32_t divider)
{
	return (last_sysclock_seen[sct] != now/divider);
}

/**
 * @brief 实现一个简单的超时定时器。将时间设为 now/divider，因此将在 now+divider 个周期后超时
 * divider 应为 2 的幂以生成最优代码
 */
void UiDriver_TimerRewind(SysClockTimers sct,uint32_t now, uint32_t divider)
{
	last_sysclock_seen[sct] = now/divider;
}

/**
 * @brief 实现一个简单的超时定时器。若已超时则自动重启该定时器。
 *
 * @param sct 定时器数据结构
 * @param divider 应为 2 的幂以生成最优代码
 * @param now 当前 sysclock 值
 *
 * @returns 若 now 相差达到或超过 divider 个周期则返回 true。
 *
 */
bool UiDriver_TimerExpireAndRewind(SysClockTimers sct,uint32_t now, uint32_t divider)
{
	bool retval = UiDriver_TimerIsExpired(sct, now, divider);
	if (retval) {
		UiDriver_TimerRewind(sct, now, divider);
	}
	return retval;
}



#ifdef USE_USBHOST
#include "usb_host.h"
#include "usbh_core.h"
#include "usbh_hid_keybd.h"
extern USBH_HandleTypeDef hUsbHostHS;
#endif

/**
 * 本处理程序由音频中断通过 PendSV 中断以 1500 Hz 的频率激活。
 * 但由于本处理程序的执行可能超过 0.66 微秒，因此不能用它来计时
 * 也不能指望它每 0.66 微秒被调用一次。它下一次被激活不会晚于
 * 上一次处理程序结束后 0.66 微秒。
 *
 * 本处理程序作为 PendSV 中断处理程序执行，优先级最低，即其执行
 * 会被所有更高优先级的中断所打断。
 *
 * 请注意：不要在此调用任何与界面相关的函数，本质上只应包含高优先级
 * 任务，例如耗时较长的音频处理（如 FreeDV 或降噪处理），这些任务应
 * 以尽可能低的延迟执行，但又太耗时而不适合直接放入音频中断处理程序本身
 * 另需注意：若本处理函数耗时过长，界面处理（包括显示更新）
 * 会变得迟钝甚至完全无法工作，因为所有处理时间都耗在此处，
 * 主任务将永远得不到执行。
 *
 * 简而言之，除非有非常充分的理由，否则不要在此处增改任何内容。
 *
 */
void UiDriver_TaskHandler_HighPrioTasks()
{
    // 在修改下方任何内容之前，请先阅读上方那段冗长的注释！！！
    // 没错，先去读！谢谢！
    if (ads.af_disabled == 0)
    {
        // 仅当接收数据处理处于活动状态时，才处理这些音频事务
#ifdef USE_FREEDV
        if (ts.dmod_mode == DEMOD_DIGI && ts.digital_mode == DigitalMode_FreeDV)
        {
            FreeDv_HandleFreeDv();
        }
#endif // USE_FREEDV

#ifdef USE_ALTERNATE_NR
        if ((is_dsp_nb_active() || is_dsp_nr()) && (ads.decimated_freq == 12000))
        {

            AudioNr_HandleNoiseReduction();
        }
#endif
    }
#ifdef USE_HIGH_PRIO_PTT
    if (RadioManagement_SwitchTxRx_Possible())
    {
        RadioManagement_HandlePttOnOff();
    }
#endif
#ifdef USE_CONVOLUTION
    	convolution_handle();
#endif

}

/**
 * 处理 UI 域中一些实时活动的定期更新与运行
 * 主要是定时器，不要在此放置耗时较长的代码。这里运行的是我们拥有的最高优先级
 * 中断上下文。因此除非你清楚自己在做什么，否则不要在此放置任何内容
 * 且别无他法时才可放入。
 *
 * 以 IQ_INTERRUPT_FREQ（当前为 1500 Hz）频率调用。
 */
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

    if(ks.debounce_time < DEBOUNCE_TIME_MAX)
    {
        ks.debounce_time++;   // 键盘消抖定时器
    }

}

/**
 * @brief 函数：执行相关界面驱动操作
 */
static void UiDriver_HandleUSB_Keyboard()
{
#ifdef USE_USBKEYBOARD
    if(USBH_HID_GetDeviceType(&hUsbHostHS) == HID_KEYBOARD)
    {
        HID_KEYBD_Info_TypeDef *k_pinfo = USBH_HID_GetKeybdInfo(&hUsbHostHS);

        const uint32_t kb_buffer_size = (sizeof(k_pinfo->keys)/sizeof(k_pinfo->keys[0]));
        static uint8_t keys_buffer[sizeof(k_pinfo->keys)/sizeof(k_pinfo->keys[0])] = { 0 };

        /*
         * 参见 -> https://www.usb.org/sites/default/files/documents/hid1_11.pdf 第 72 页。
         *
         * 数组字段中键码的顺序没有意义。顺序的判定
         * 由主机软件将上一次报告的内容与
         * 当前报告进行比较来完成。若一次报告中包含两个或更多按键，其顺序是
         * 不确定的。键盘可能会缓存那些原本会
         * 在单次报告中产生多个事件的事件。
         *
         * 因此，下方代码保留了键盘上一次的报告以便比较，
         * 并滤除多次按下的按键。日后这可用于
         * 判定长按或按住时的重复按键，例如：
         *
         * 若 F5 按住 2 秒，则开始录制 F1 按键……
         */
        if(k_pinfo != NULL)
        {
            /*
             * 下方代码的相关讨论见
             * -> https://github.com/df8oe/UHSDR/pull/1702
             */
            for( uint32_t idx = 0; idx < kb_buffer_size; idx++ )
            {
                bool is_exist_in_buffer = false;
                for( uint32_t i = 0; i < kb_buffer_size; i++ )
                {
                    /*
                     * 通过遍历本数组，在上一次的数组中查找相同符号。
                     */
                    if ( keys_buffer[i] == k_pinfo->keys[idx])
                    {
                        /*
                         * 若某符号同时出现在两个数组中，则意味着
                         * 它已被处理，需要忽略。
                         */
                        is_exist_in_buffer = true;
                        break;
                    }
                }
                if ( is_exist_in_buffer == true )
                {
                    /*
                     * 在上一次报告中找到了相同字符，
                     * 因此忽略本次
                     */
                    continue;
                }
                else
                {
                    switch(k_pinfo->keys[idx])
                    {
                    case KEY_ESCAPE:
                      DigiModes_TxBufferReset();
                      break;
                    case KEY_BACKSPACE:
                        UiDriver_TextMsgClear();
                      break;
                    case KEY_F1:
                      RadioManagement_Request_TxOn();
                      break;
                    case KEY_F2:
                      RadioManagement_Request_TxOff();
                      break;
                    case KEY_F5:
                        if (k_pinfo->lshift)
                        {
                            UiAction_RecordKeyerBtn1();
                        }
                        else
                        {
                            UiAction_PlayKeyerBtn1();
                        }
                        break;
                    case KEY_F6:
                        if (k_pinfo->lshift)
                        {
                            UiAction_RecordKeyerBtn2();
                        }
                        else
                        {
                            UiAction_PlayKeyerBtn2();
                        }
                        break;
                    case KEY_F7:
                        if (k_pinfo->lshift)
                        {
                            UiAction_RecordKeyerBtn3();
                        }
                        else
                        {
                            UiAction_PlayKeyerBtn3();
                        }
                        break;
                    case KEY_F8:
                        if (k_pinfo->lshift)
                        {
                            UiAction_ToggleBufferedTXMode();
                        }
                        else
                        {
                            UiAction_ToggleKeyerMode();
                        }
                      break;

                    }

                    uint8_t kbdChar = USBH_HID_GetASCIICode( k_pinfo, idx );
                    if (kbdChar != '\0')
                    {
                      // FIXME 似乎只能压入 Digi_buffer……
                      if (is_demod_rtty() || is_demod_psk() || ts.dmod_mode == DEMOD_CW)
                      {
                          DigiModes_TxBufferPutChar( kbdChar, KeyBoard );
                      }
                      else
                      {
                          UiDriver_TextMsgPutChar( kbdChar );
                      }
                    }
                }
            }
            memcpy( keys_buffer, k_pinfo->keys, sizeof(k_pinfo->keys));
        }
    }
#endif // USE_USBKEYBOARD
}

/**
 * @brief 函数：执行相关界面驱动操作
 */
void UiDriver_TaskHandler_MainTasks()
{

	uint32_t now = ts.sysclock;
	//        HAL_GetTick()/10;
	RadioManagement_TxRxSwitching_Disable();
	CatDriver_HandleProtocol();
	RadioManagement_TxRxSwitching_Enable();

#ifndef USE_PENDSV_FOR_HIGHPRIO_TASKS
	UiDriver_TaskHandler_HighPrioTasks();
#endif

    // 开始——尽可能频繁地调用
#ifndef USE_HIGH_PRIO_PTT
	if (ts.tx_stop_req == true  || ts.ptt_req == true)
	{
		RadioManagement_HandlePttOnOff();
	}
#endif
	// 结束——尽可能频繁地调用

#ifdef USE_USBHOST
    MX_USB_HOST_Process();
#endif // USE_USBHOST

	// 下方所有调用均基于 10 毫秒的 SYSCLOCK 时钟
	if (UiDriver_TimerExpireAndRewind(SCTimer_ENCODER_KEYS,now,1))
	{
		// 10ms have elapsed.
		// 现在处理那些需要以 100 Hz 频率定期处理的事件
		// 切记要尽量简短，因为这里除
		// 下方所有其他处理之外还会执行此处代码。
	    RadioManagement_TxRxSwitching_Disable();
#ifdef UI_BRD_MCHF
		UiDriver_CheckSingleEncoder();
#else
		UiDriver_CheckEncoderOne();
		UiDriver_CheckEncoderTwo();
		UiDriver_CheckEncoderThree();
		UiDriver_CheckFrequencyEncoder();
#endif
		UiDriver_KeyboardProcessOldClicks();
#ifndef USE_HIGH_PRIO_PTT
		RadioManagement_HandlePttOnOff();
#endif
		RadioManagement_UpdatePowerAndVSWR();
		RadioManagement_TxRxSwitching_Enable();
		if (ts.twinpeaks_tested == TWINPEAKS_CODEC_RESTART)
		{
		    Codec_RestartI2S();
		    ts.twinpeaks_tested = TWINPEAKS_WAIT;
		}
        UiDriver_HandleUSB_Keyboard();
	}

	UiSpectrum_Redraw();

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
	            UiDriver_HandleTXMeters();
	            RadioManagement_HandleIqGainAndSMeter();
				UiDriver_HandleSMeter();
#ifdef USE_FREEDV
				if (ts.dmod_mode == DEMOD_DIGI && ts.digital_mode == DigitalMode_FreeDV)
				{
			        FreeDv_DisplayUpdate();
				}
#endif // USE_FREEDV

			}
			break;
		case STATE_HANDLE_POWERSUPPLY:
			Board_HandlePowerDown();

			if (UiDriver_TimerExpireAndRewind(SCTimer_VOLTAGE,now,8))
			{
				if (UiDriver_HandleVoltage())
				{
					UiDriver_DisplayVoltage();
				}

				if (pwmt.undervoltage_detected == true) {
					if (UiDriver_TimerExpireAndRewind(SCTimer_LEDBLINK, now, 64)) {
						Board_GreenLed(LED_STATE_TOGGLE);
					}
				}
				UiDriver_TextMsgDisplay();
			}
			break;
		case STATE_LO_TEMPERATURE:
			if (UiDriver_TimerExpireAndRewind(SCTimer_LODRIFT,now,64))
			{
				UiDriver_HandleLoTemperature();
#if 1
				ProfilingTimedEvent* pe_ptr = profileTimedEventGet(ProfileAudioInterrupt);

				// 音频中断负载百分比 = 每次音频中断的周期数 / ((两次中断之间最大周期数 ) / 100 )
				//
				// 每次音频中断的周期数 = 所有已计数中断的周期数 / 中断次数
				// 两次中断之间最大周期数 / 100 = HCLK 频率 / 中断频率 -> 例如 168000000 / 1500 / 100 = 1120
				// FIXME：需弄清使用的是哪个时钟，mcHF 为 168000000，I40 UI = 168.000.000 或 216.000.000 或其他……

				uint32_t load =  pe_ptr->duration / (pe_ptr->count * (1120));
				profileTimedEventReset(ProfileAudioInterrupt);
				char str[20];
				snprintf(str,20,"L%3u%%",(unsigned int)load);
				if(ts.show_debug_info)
				{
					UiLcdHy28_PrintText(ts.Layout->LOAD_X,ts.Layout->LOADANDDEBUG_Y,str,White,Black,0);
				}
#endif
			}
			if (UiDriver_TimerExpireAndRewind(SCTimer_RTC,now,100))
			{
				// Always clear the complete HH:MM:SS cell. If no RTC is fitted the
				// status row remains blank rather than retaining stale characters.
				const uint8_t rtc_font = ts.Layout->Size.x == 320 ? 4U : 0U;
				const uint16_t rtc_width = UiLcdHy28_TextWidth("00:00:00", rtc_font);
				UiLcdHy28_DrawFullRect(ts.Layout->RTC_IND.x, ts.Layout->RTC_IND.y,
						UiLcdHy28_TextHeight(rtc_font), rtc_width, Black);
				if (ts.rtc_present)
				{
					RTC_TimeTypeDef sTime;
					Rtc_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);

					char str[12];
					snprintf(str, sizeof(str), "%02u:%02u:%02u", sTime.Hours, sTime.Minutes, sTime.Seconds);
					UiLcdHy28_PrintText(ts.Layout->RTC_IND.x, ts.Layout->RTC_IND.y, str, White, Black, rtc_font);
				}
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
				UiDriver_DisplayMemoryLabel();				// 这是因为若启用了 "CAT in sandbox"，则必须指示通过 CAT 拨号频率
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
		case STATE_DISPLAY_SAM_CARRIER:
			if (UiDriver_TimerExpireAndRewind(SCTimer_SAM,now,25))
			{
				if(ts.dmod_mode == DEMOD_SAM)
				{
					UiDriver_UpdateLcdFreq(df.tune_old, Yellow, UFM_SECONDARY);
				}
				else if (ts.dmod_mode == DEMOD_CW && cw_decoder_config.snap_enable)
				{
					//UiDriver_UpdateLcdFreq(ads.snap_carrier_freq, Green, UFM_SECONDARY);
				}
		// 显示 AGC 框及 AGC 状态 (LEFTBOX_AGC, y=131)
				// AGC 状态指示：
				// - 背景白色 + 文本黑色: AGC 挂起动作中
				// - 背景蓝色 + 文本白色: AGC 正常动作
				// - 文本 "AGC": AGC 正在动作
				// - 文本空白: AGC 未激活
				const char* txt = "   ";
				uint16_t AGC_bg_clr = Black;
				uint16_t AGC_fg_clr = Black;

				if(agc_wdsp_conf.hang_action == 1 && agc_wdsp_conf.hang_enable == 1)
				{
					// AGC 挂起动作：白色背景，黑色文本
					AGC_bg_clr = White;
					AGC_fg_clr = Black;
				}
				else
				{
					// AGC 正常：蓝色背景，白色文本
					AGC_bg_clr = Blue;
					AGC_fg_clr = White;
				}
				if(agc_wdsp_conf.action == 1)
				{
					txt = "AGC";
				}

#ifdef UI_BRD_MCHF
				// MCHF 板：使用 LEFTBOX_AGC 布局 (x=0, y=131, w=58)
				UiLcdHy28_PrintTextCentered(ts.Layout->LEFTBOX_AGC.x,ts.Layout->LEFTBOX_AGC.y,ts.Layout->LEFTBOX_AGC.w,txt,AGC_fg_clr,AGC_bg_clr,0);
#else
				// 其他板：使用 AGC_MASK 布局
				UiLcdHy28_PrintTextCentered(ts.Layout->AGC_MASK.x,ts.Layout->AGC_MASK.y,ts.Layout->AGC_MASK.w,txt,AGC_fg_clr,AGC_bg_clr,0);
#endif
				// 显示 CW 解码器的 WPM 速度
				if(ts.cw_decoder_enable && ts.dmod_mode == DEMOD_CW)
				{
					CwDecoder_WpmDisplayUpdate(false);
				}

			}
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

/*
 * 本处理程序为 LCD 背光生成一个软件 PWM。它需要被
 * 非常规律地调用才能正常工作。目前它由音频中断激活，
 * 频率为 1.5 kHz。该频率本身要求不严格，
 * 只要足够高且非常规律即可。
 */

#define LCD_DIMMING_PWM_COUNTS 16

/**
 * @brief 函数：执行相关界面驱动操作
 */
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

