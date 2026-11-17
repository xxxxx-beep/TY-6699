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

#ifndef __UI_DRIVER_H
#define __UI_DRIVER_H

#include "uhsdr_board.h"
#include "control_band.h"
#include "control_mode.h"


// SI570 启动值(接收频率 * 4)
//#define 	STARTUP_FREQ					112000000
#define 	STARTUP_FREQ					56000000

#define 	T_STEP_1HZ						1
#define 	T_STEP_10HZ						10
#define 	T_STEP_100HZ					100
#define 	T_STEP_1KHZ						1000
#define 	T_STEP_10KHZ					10000
#define 	T_STEP_100KHZ					100000
#define		T_STEP_1MHZ						1000000		// 用于变频器(Transverter)偏移调整
#define		T_STEP_10MHZ					10000000	// 用于变频器(Transverter)偏移调整
//
enum
{
    T_STEP_1HZ_IDX = 0,
    T_STEP_10HZ_IDX,
    T_STEP_100HZ_IDX,
    T_STEP_1KHZ_IDX,
    T_STEP_10KHZ_IDX,
    T_STEP_100KHZ_IDX,
    T_STEP_1MHZ_IDX,
    T_STEP_10MHZ_IDX,
    T_STEP_MAX_STEPS
};

//#define 	MAX_STEPS						6

// S 表
#define 	S_METER_V_POS					55
#define 	S_METER_SIZE					9
#define 	S_VERTI_SIZE					10
#define 	S_LEFT_SHIFT					20
#define 	S_BLOCK_GAP						2
#define 	S_COLOR_INCR					1
#define 	S_HEIGHT_INCR					12

// 按键定义
#define 	BUTTON_NONE						0
#define		BUTTON_PRESS_DEBOUNCE			75		// 普通按键按下的去抖时间
#define 	BUTTON_HOLD_TIME				1000	// 按住(长按)的时间
#define 	AUTO_BLINK_TIME					200000



#define	PRESS_HOLD_RELEASE_DELAY_TIME	10		// 按键释放后重置"按住"标志前等待的时间

#define S_METER_MAX						34


//
// --------------------------------------------------------------------------
// 控制位置及部分相关颜色
// --------------------

//




#define	PWR_DAMPENING_FACTOR				0.10		// 阻尼/平均因子(例如每次"新"读数所占比例)- 仅用于数字功率读数
//
// 耦合度调整范围
//
#define	SWR_COUPLING_MIN					50
#define	SWR_COUPLING_MAX					150
#define	SWR_COUPLING_DEFAULT				100
//
//
//
#define	SWR_MIN_CALC_POWER					0.25	// 进行 SWR 计算所需的最低前向功率
//
//
#define	VSWR_DAMPENING_FACTOR				0.25		// 阻尼/平均因子(例如每次"新"读数所占比例)- 仅用于 VSWR 表指示
//
#define MAX_VSWR_MOD_VALUE					75				// FWD/REV 功率传感器的最大 A/D 值,超过则显示警告提示未进行电阻改装
//
// 电压(直流电源)表
//
#define POWER_SAMPLES_CNT					32
//

//
#define	VOLTMETER_ADC_FULL_SCALE			4095
//
//
// 电源
typedef struct PowerMeter
{
    uint32_t    pwr_aver;
    uint32_t    p_curr;

    uint32_t    voltage;

    bool        undervoltage_detected;
} PowerMeter;

//
// --------------------------------------------------------------------------
// 导出函数
/**
 * @brief 初始化 UI 驱动模块
 */
void 	UiDriver_Init(void);
/**
 * @brief 执行 UI 驱动的主循环任务调度
 */
void 	UiDriver_TaskHandler_MainTasks(void);

/**
 * @brief 更新频率显示
 * @param force_update 为 true 时强制刷新显示
 * @param mode 更新模式(大显示/小显示等)
 */
void 	UiDriver_UpdateFrequency(bool force_update, enum UpdateFrequencyMode_t mode);
/**
 * @brief 更新本振频率并刷新显示
 * @param full_update 为 true 时执行完整更新
 */
void    UiDriver_FrequencyUpdateLOandDisplay(bool full_update);

/**
 * @brief E4 选项条当前是否应该显示高亮(菜单、调谐、带宽模式时为 false)。
 *
 * 只读视图,供界面模型层取样;E4 状态机本身仍然由编码器输入驱动。
 */
bool UiDriver_E4IsVisible(void);
/** @brief E4 当前光标位置(平表下标,0..E4_ADJ_COUNT+E4_QCK_COUNT-1)。 */
uint8_t UiDriver_E4CursorGet(void);
/**
 * @brief 平表可用性位掩码:bit i = 位置 i 当前可用(光标能停上去)。
 *
 * 视图层靠它把右侧格子过滤成"接下来真正能转到的项" —— 显示顺序必须和
 * UiDriver_E4NextApplicable() 的转动顺序一致,否则列表里会出现转不到的格子。
 */
uint32_t UiDriver_E4UsableMask(void);
/** @brief 光标停在不可用项上时,移到下一个可用项(SDR ↔ CB 切换后用)。 */
void UiDriver_E4EnsureSelection(void);
/** @brief E4 当前是否处于 SET(调值)状态,而不是 NAV(浏览)状态。 */
bool UiDriver_E4IsAdjusting(void);
/** @brief 是否处于 BW 键长按进入的带宽调节模式(E4 只调带宽)。 */
bool UiDriver_E4IsBwMode(void);
/** @brief 是否处于频谱宽度调节模式(调谐模式下双击 E4 进入)。 */
bool UiDriver_E4IsZoomMode(void);
/** @brief 编码器当前控制对象,返回值是 ui_e4_mode_t(见 ui_model.h)。 */
uint8_t UiDriver_E4EncoderMode(void);
/**
 * @brief E4 按键的长按进度,0..1000(千分比);没有在按、已触发长按、或此刻长按没有动作时为 0。
 *        1000 = 再不松手就会触发长按。时间基准与状态机一致:ks.debounce_time / BUTTON_HOLD_TIME。
 */
uint16_t UiDriver_E4HoldProgressPm(void);
/** @brief 频谱显示宽度,千分比(1000 = 整条 FFT 带宽)。 */
uint16_t UiDriver_SpectrumSpanPm(void);
/** 守听界面(Spectrum Type = WFALL,新界面整屏 3D 瀑布)正在显示 */
bool UiDriver_IsWatchScreen(void);



/**
 * @brief 启动 LCD 空白(熄屏)定时器
 */
void	UiDriver_LcdBlankingStartTimer(void);


/**
 * @brief 向上或向下切换调谐步进
 * @param is_up 非零表示增大步进
 */
void UiDriver_ChangeTuningStep(uchar is_up);
/**
 * @brief 设置解调模式
 * @param new_mode 新的解调模式
 */
void UiDriver_SetDemodMode(uint8_t new_mode);

/**
 * @brief 初始化启动画面
 */
void UiDriver_StartUpScreenInit(void);
/**
 * @brief 结束启动画面
 */
void UiDriver_StartUpScreenFinish(void);

/**
 * @brief 切换 VFO A/B
 */
void UiAction_ToggleVfoAB(void);
/**
 * @brief 设置异频(Split)模式
 * @param mode_active 为 true 时启用异频模式
 */
void UiDriver_SetSplitMode(bool mode_active);


/**
 * @brief 启动画面期间记录问题日志
 * @param isError 为 true 时按错误级别记录
 * @param txt 日志文本
 */
void UiDriver_StartupScreen_LogIfProblem(bool isError, const char* txt);

/**
 * @brief 背光调光处理
 */
void UiDriver_BacklightDimHandler(void);

/**
 * @brief 设置频谱显示模式
 * @param mode 频谱模式(空白/瀑布图/示波/双显)
 */
void UiDriver_SetSpectrumMode(SpectrumMode_t mode);
/**
 * @brief 获取当前频谱显示模式
 * @return 当前频谱模式
 */
SpectrumMode_t UiDriver_GetSpectrumMode(void);

//供布局定义使用的部分导出函数
/**
 * @brief 切换下部表头显示
 */
void UiAction_ChangeLowerMeterUp(void);
/**
 * @brief 切换瀑布图/示波显示
 */
void UiAction_ToggleWaterfallScopeDisplay(void);
/**
 * @brief 切换频谱显示尺寸
 */
void UiAction_ChangeSpectrumSize(void);
/**
 * @brief 降低频谱缩放级别
 */
void UiAction_ChangeSpectrumZoomLevelDown(void);
/**
 * @brief 提高频谱缩放级别
 */
void UiAction_ChangeSpectrumZoomLevelUp(void);
/**
 * @brief 检查频谱区域的触摸操作
 */
/**
 * @brief 将频率调整到下一个整 kHz
 */
void UiAction_ChangeFrequencyToNextKhz(void);
/**
 * @brief 切换解调模式
 */
void UiAction_ChangeDemodMode(void);
/**
 * @brief 切换功率等级
 */
void UiAction_ChangePowerLevel(void);
/**
 * @brief 切换音频源
 */
void UiAction_ChangeAudioSource(void);
/**
 * @brief 切换到下一个或上一个频段
 */
void UiAction_ChangeBandDownOrUp(void);
/**
 * @brief 切换到上一个或下一个频段
 */
void UiAction_ChangeBandUpOrDown(void);
/**
 * @brief 切换数字模式
 */
void UiAction_ChangeDigitalMode(void);
/**
 * @brief 切换动态调谐
 */
void UiAction_ChangeDynamicTuning(void);
/**
 * @brief 切换调试信息显示
 */
void UiAction_ChangeDebugInfoDisplay(void);
/**
 * @brief 通过触摸修改频率
 */
/**
 * @brief 重启 I2S 编解码器
 */
void Codec_RestartI2S(void);
/**
 * @brief 获取当前处于激活状态的 DSP 功能位图
 * @return DSP 功能位图
 */
uint32_t UiDriver_GetActiveDSPFunctions(void);
/**
 * @brief 更新 DSP 处理模式
 * @param new_dsp_mode 新的 DSP 模式
 */
void UiDriver_UpdateDSPmode(uint8_t new_dsp_mode);

/**
 * @brief 初始化频段集合
 */
void UiDriver_InitBandSet(void);
/**
 * @brief 选择频段内存:载入该频段槽位中存储的频率
 * @note 供虚拟键盘手输频率使用(它先把输入值写进槽位)。波段键请用 UiDriver_SelectBandPreset()。
 * @param vfo_sel VFO 选择
 * @param new_band_index 新的频段索引
 */
void UiDriver_SelectBandMemory(uint16_t vfo_sel, uint8_t new_band_index);


/**
 * @brief 跳转到指定波段的硬编码预设值(bandInfo[].tune + DEFAULT_FREQ_OFFSET)
 * @param vfo_sel VFO 选择
 * @param new_band_index 新的频段索引
 */
void UiDriver_SelectBandPreset(uint16_t vfo_sel, uint8_t new_band_index);


/**
 * @brief 音频 ISR 回调
 */
void UiDriver_Callback_AudioISR(void);

// 使用 ts.sysclock(以 100 Hz 运行)计时的项目
//
#define	DSP_STARTUP_DELAY					350		// 启动后允许启用 DSP NR 或陷波器之前的延时(单位:1/100 秒)
#define	DSP_REENABLE_DELAY					13		// 返回接收后允许重新启用 DSP NR 或陷波器之前的延时(单位:1/100 秒)
#define	DSP_BAND_CHANGE_DELAY				100		// 切换频段后恢复 DSP NR 之前的延时(单位:1/100 秒)
//
#define TUNING_LARGE_STEP_MUTING_TIME_DSP_ON	5	// DSP 开启时,"大"步进调谐后音频静音的延时(单位:1/100 秒,避免音频"噗"声)
#define TUNING_LARGE_STEP_MUTING_TIME_DSP_OFF	3	// DSP 关闭时,"大"步进调谐后音频静音的延时(单位:1/100 秒,避免音频"噗"声)
#define	RX_MUTE_START_DELAY					(DSP_STARTUP_DELAY + TUNING_LARGE_STEP_MUTING_TIME_DSP_ON)	// 确定系统启动后音频静音开始生效的最早时间
//
#define	THREAD_TIMING_DELAY					1				// 线程任务之间的延时(单位:1/100 秒)
//
#define TXRX_SWITCH_AUDIO_MUTE_DELAY_DEFAULT     1          // PTT(按下/释放电键)后音频静音的默认延时(单位:1/100 秒),防止"咔哒"声和"哐当"声
#define	TXRX_SWITCH_AUDIO_MUTE_DELAY_MAX	25			// PTT(按下/释放电键)后音频静音的最大延时(单位:1/100 秒),防止"咔哒"声和"哐当"声


// UI 驱动状态机定义
enum
{
    STATE_S_METER = 0,
    STATE_HANDLE_POWERSUPPLY,
    STATE_LO_TEMPERATURE,
    STATE_TASK_CHECK,
    STATE_UPDATE_FREQUENCY,
    STATE_PROCESS_KEYBOARD,
    STATE_MAX
};

//
// 用于按住"临时"步进调整
//
#define	STEP_PRESS_OFF						0
#define	STEP_PRESS_MINUS					1
#define	STEP_PRESS_PLUS						2
//


// ------------------------------------------------
// 键盘状态

// ------------------------------------------------
// 电源表
extern PowerMeter				pwmt;

// ------------------------------------------------

extern const ulong tune_steps[T_STEP_MAX_STEPS];

#endif
