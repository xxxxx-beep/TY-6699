/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                **
 **                                        UHSDR                                   **
 **               基于 STM32 的强大 SDR 收发机固件                            **
 **                                                                                **
 **--------------------------------------------------------------------------------**
 **                                                                                **
 **  文件名：		ui_lcd_layouts.h                                               **
 **  描述：		布局定义头文件                                                 **
 **  许可证：		GNU GPLv3                                                      **
 **  作者：		Slawomir Balon/SP9BSL                                          **
 ************************************************************************************/

#ifndef UI_LCD_LAYOUTS_H_
#define UI_LCD_LAYOUTS_H_

#include <stdint.h>

#define COL_SPECTRUM_GRAD					0x40
#define Grid                RGB(COL_SPECTRUM_GRAD,COL_SPECTRUM_GRAD,COL_SPECTRUM_GRAD)      // 频谱网格颜色；COL_SPECTRUM_GRAD = 0x40
#define WATERFALL_HEIGHT 70
#define SPECTRUM_MAX_MARKER 3
#define SPECTRUM_SCOPE_GRID_VERT_COUNT  8
#define SPECTRUM_SCOPE_GRID_HORIZ 16


//#define LEFTBOX_WIDTH 58 // 左下方控件使用的宽度
//#define LEFTBOX_ROW_H  (28)
//#define LEFTBOX_ROW_2ND_OFF  (13)

#define ENC_COL_W (37)
#define ENC_ROW_H (30)
#define ENC_ROW_2ND_OFF (14)
#define Xspacing 5
#define ui_txt_msg_buffer_size 51		// 定义最大配置下文本消息行缓冲区的大小。
										// 请将其设为比 ts.Layout->TextMsg_buffer_max 大一。
typedef enum
{
    RESOLUTION_320_240,
    RESOLUTION_480_320,
	RESOLUTION_800_480
} disp_resolution_t;

typedef struct {
    uint16_t x;
    uint16_t y;
    uint16_t w;
    uint16_t h;
} UiArea_t;

typedef struct
{
	UiArea_t region;
	void (*function_short_press)(void);
	void (*function_long_press)(void);
} touchaction_descr_t;

typedef struct
{
	const touchaction_descr_t* actions;
	int32_t size;
} touchaction_list_descr_t;

typedef struct
{
    uint16_t x;
    uint16_t y;
} UiCoord_t ;

typedef struct {
	UiCoord_t Size;					// LCD 尺寸

	UiCoord_t StartUpScreen_START;

	UiArea_t SpectrumWindow;		// 频谱窗口参数

	UiCoord_t TUNE_FREQ;			// 调谐频率显示控件

	uint16_t TUNE_SPLIT_FREQ_X;	// 遮盖频率数字的分隔符偏移量
	uint16_t TUNE_SPLIT_MARKER_X;
	uint16_t TUNE_SPLIT_FREQ_Y_TX;

	UiCoord_t TUNE_SFREQ;			// 次频率显示控件

	UiCoord_t BAND_MODE;			// 波段选择控件
	UiArea_t BAND_MODE_MASK;

	UiArea_t DEMOD_MODE_MASK;		// 解调器模式控件

	UiArea_t AGC_MASK;			// AGC 显示掩码

	UiArea_t TUNE_STEP;			// 调谐步进控件

	UiArea_t BOTTOM_BAR;			// 底栏

	UiCoord_t ENCODER_IND;			// 编码器控件指示器
	uint8_t ENCODER_MODE;			// 水平/垂直绘制顺序

	UiArea_t LEFTBOXES_IND;			// DSP 底部区域
	uint16_t LEFTBOXES_ROW_2ND_OFF;
	uint8_t LEFTBOXES_MODE;

	/**
	 * @defgroup LEFTBOX_Layout LEFTBOX 列布局 (320x240 MCHF)
	 * @brief 左侧垂直排列的 4 个信息框统一定义
	 *
	 * 布局参数 (320x240):
	 * - 所有框: x=0, w=58 (左右对齐)
	 * - 垂直间距: 1px (上下等距)
	 * - 顺序: AGC -> DSP -> FILTER -> DIGMODE
	 *
	 * 各框位置:
	 * - AGC:     y=131, h=13 (131-144)
	 * - DSP:     y=145, h=13 (145-158) - 由 E4 面板管理
	 * - FILTER:  y=159, h=28 (159-187) - 两行显示
	 * - DIGMODE: y=188, h=13 (188-201)
	 * @{
	 */
	UiArea_t LEFTBOX_AGC;			///< AGC 状态框 (y=131)
	UiArea_t LEFTBOX_DSP;			///< DSP 模式框 (y=145, E4面板下方)
	UiArea_t LEFTBOX_FILTER;		///< 滤波器带宽框 (y=159, 两行高)
	UiArea_t LEFTBOX_DIGMODE;		///< 数字模式框 (y=188)
	/** @} */

	UiArea_t PW_IND;				// 功率电平

	UiArea_t DIGMODE;				// 数字模式元素
	UiArea_t SM_IND;				// S 表位置
	UiCoord_t PWR_IND;				// 电源电压指示器
	UiCoord_t TEMP_IND;				// 温度指示器
	UiCoord_t RTC_IND;				// RTC

	UiCoord_t CW_DECODER_WPM;

	UiCoord_t TextMsgLine;			// 文本消息行坐标（CW 解码器或 FreeDV 输出）
	uint16_t TextMsg_buffer_max;	// 文本消息缓冲区大小
	uint8_t  TextMsg_font;

	UiCoord_t SNAP_CARRIER;		// 可变频率标记的中心位置

	UiCoord_t PWR_NUM_IND;	// 正向/反向功率数值指示器位置

	UiCoord_t FREEDV_SNR;	// 显示状态的 FreeDV 坐标
	UiCoord_t FREEDV_BER;
	uint16_t FREEDV_FONT;

	UiCoord_t DisplayDbm;

	UiCoord_t MEMORYLABEL;

	uint16_t LOADANDDEBUG_Y;
	uint16_t DEBUG_X;
	uint16_t LOAD_X;
	uint16_t SpectrumWindowPadding;

	uint16_t MENUSIZE;				// 每页/屏显示的菜单项数量

	UiCoord_t MENU_IND;		// 正在修改的菜单项描述的 X 坐标
	uint16_t MENU_CHANGE_X;     // 正在修改的变量位置
	uint16_t MENU_CURSOR_X;     // 指示所选项目的光标位置
	uint8_t MENU_TEXT_SIZE_MAX;	// 单行最大长度

	const touchaction_list_descr_t* touchaction_list;
} LcdLayout;

enum MODE_{
	MODE_VERTICAL=0,
	MODE_HORIZONTAL
};

enum LcdLayout_{
	LcdLayout_320x240=0,
	LcdLayout_480x320,
	LcdLayout_800x480,
	LcdLayoutsCount		// 用于确定布局数组的最后一个枚举项；请在其前添加新名称
};

extern const LcdLayout LcdLayouts[LcdLayoutsCount];
extern disp_resolution_t disp_resolution;

#endif /* UI_LCD_LAYOUTS_H_ */
