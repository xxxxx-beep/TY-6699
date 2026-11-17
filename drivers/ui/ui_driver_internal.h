/**
 * @file ui_driver_internal.h
 * @brief ui_driver 拆分后各模块共用的类型、宏与跨模块变量声明(自动生成,勿手改)。
 */
#ifndef UI_DRIVER_INTERNAL_H
#define UI_DRIVER_INTERNAL_H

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

#include "osc_si5351a.h"

#include "audio_nr.h"

#include "uhsdr_keypad.h"

#include "serial_eeprom.h"

#include "ui_lcd_hy28.h"

#include "ui_spectrum.h"

#include "ui_rotary.h"

#include "cat_driver.h"

#include "codec.h"

#include "audio_management.h"

#include "ui_driver.h"

#include "ui_configuration.h"

#include "lv_port.h"

#include "ui_boot.h"

#include "ui_model.h"

#include "screen_main.h"

#include "cw_gen.h"

#include "uhsdr_digi_buffer.h"

#include "radio_management.h"

#include "input_keys.h"
#include "input_state.h"

#include "soft_tcxo.h"

#include "rtty.h"

#include "cw_decoder.h"

#include "psk.h"

#include "audio_agc.h"

typedef enum {
    ENC_ONE_MODE_AUDIO_GAIN  = 0,
    ENC_ONE_MODE_RTTY_SPEED,
    ENC_ONE_MODE_ST_GAIN,
    ENC_ONE_MODE_CMP_LEVEL,
    ENC_ONE_NUM_MODES
} EncoderOneModes;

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

typedef enum {
    ENC_THREE_MODE_RIT =            0,
    ENC_THREE_MODE_CW_SPEED,
    ENC_THREE_MODE_INPUT_CTRL,
    ENC_THREE_MODE_PSK_SPEED,
    ENC_THREE_NUM_MODES
} EncoderThreeModes;

#define	S_Meter_Cal_Size	33	// 下表的条目数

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

typedef enum
{
    UI_E4_NAV = 0,      ///< 浏览:转编码器在平表上移动光标,短按进入调值
    UI_E4_SET,          ///< 调值:转编码器改当前项的值,短按回到浏览
    UI_E4_TUNING,       ///< 调谐模式：调整频率
    UI_E4_MENU_NAV,     ///< 菜单导航模式：浏览菜单
    UI_E4_MENU_SET      ///< 菜单设置模式：调整菜单项值
} UiE4ControlState;

typedef struct
{
	uint32_t start;
	uint32_t end;
	const char* name;
} BandGenInfo;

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

enum TRX_States_t
{
	TRX_STATE_TX_TO_RX,
	TRX_STATE_RX,
	TRX_STATE_RX_TO_TX,
	TRX_STATE_TX,
};

typedef struct
{
	int16_t encoder_modes[3];
} encoder_mode_store_t;

typedef enum
{
	CONFIG_DEFAULTS_KEEP = 0,
	CONFIG_DEFAULTS_LOAD_FREQ,
	CONFIG_DEFAULTS_LOAD_ALL
} CONFIG_DEFAULTS;

typedef enum {
	SCTimer_ENCODER_KEYS =0, // 10ms
	SCTimer_LODRIFT, // 64 * 10ms
	SCTimer_VOLTAGE, // 8 * 10ms
	SCTimer_SMETER, // 4 * 10ms
	SCTimer_MAIN, // 4 * 10ms
	SCTimer_LEDBLINK, // 64 * 10ms
	SCTimer_NUM
} SysClockTimers;

#ifdef USE_USBHOST
#include "usb_host.h"
#endif

#ifdef USE_USBHOST
#include "usbh_core.h"
#endif

#ifdef USE_USBHOST
#include "usbh_hid_keybd.h"
#endif

/* ui_driver.c 对外函数(模块间调用) */
void UiDriver_Init();
void UiDriver_TxRxUiSwitch(enum TRX_States_t state);
void UiDriver_Callback_AudioISR();
void UiDriver_TaskHandler_MainTasks();
/* 跨模块变量 */
extern const ulong tune_steps[T_STEP_MAX_STEPS];
extern const float S_Meter_Cal[S_Meter_Cal_Size];
extern const float S_Meter_Cal_dbm[S_Meter_Cal_Size];
extern BandRegs vfo[VFO_MAX];
extern PowerMeter					pwmt;
extern uchar drv_state;
extern bool filter_path_change;
extern ufd_cache_t ufd_cache[UFD_CACHE_SLOTS];
extern bool     ui_memlabel_valid;
extern UiE4ControlState ui_e4_state;
extern uint8_t ui_e4_cursor;
extern bool ui_e4_bw_mode;
extern bool     ui_e4_zoom_mode;
extern uint16_t ui_sp_span_pm;
extern const BandGenInfo bandGenInfo[];
extern uint32_t last_sysclock_seen[SCTimer_NUM];
#ifdef USE_USBHOST
extern USBH_HandleTypeDef hUsbHostHS;
#endif

#endif /* UI_DRIVER_INTERNAL_H */
