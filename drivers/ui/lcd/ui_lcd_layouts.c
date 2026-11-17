/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                **
 **                                        UHSDR                                   **
 **               a powerful firmware for STM32 based SDR transceivers             **
 **                                                                                **
 **--------------------------------------------------------------------------------**
 **                                                                                **
 **  File name:		ui_lcd_layouts.c                                               **
 **  Description:   布局定义文件                                        **
 **  Licence:		GNU GPLv3                                                      **
 **  Author: 		Slawomir Balon/SP9BSL                                          **
 ************************************************************************************/

#ifndef BOOTLOADER_BUILD
#include "uhsdr_board.h"
#include "ui_lcd_hy28.h"
#include "ui_lcd_layouts.h"
#include "ui_driver.h"


//------------------------------------------------------------------------------------------------------------------------------------------
//本地 320x240 计算，便于修改时使用
#define R320240_TUNE_FREQ_X             		116
#define R320240_TUNE_FREQ_Y             		100
#define R320240_TUNE_SPLIT_FREQ_X            	(R320240_TUNE_FREQ_X+80)//向右略微偏移，以闭合频率数字。
#define R320240_TUNE_SPLIT_MARKER_X         	(R320240_TUNE_FREQ_X+40)
#define R320240_TUNE_SPLIT_FREQ_Y_TX        	(R320240_TUNE_FREQ_Y+12)
#define R320240_TUNE_SFREQ_X            		(R320240_TUNE_FREQ_X + 120)//第二频率显示控件
#define R320240_TUNE_SFREQ_Y            		(R320240_TUNE_FREQ_Y - 20)

#define R320240_DisplayDbm_X					(R320240_TUNE_FREQ_X+45)
#define R320240_DisplayDbm_Y					(R320240_TUNE_FREQ_Y-36)

#define R320240_MEMORYLABEL_X 					(R320240_TUNE_FREQ_X+45+(SMALL_FONT_WIDTH * 11)+4)
#define R320240_MEMORYLABEL_Y 					(R320240_TUNE_FREQ_Y-36)

#define R320240_BAND_MODE_X             		(R320240_TUNE_FREQ_X + 160)
#define R320240_BAND_MODE_Y             		(R320240_TUNE_FREQ_Y + 7)
#define R320240_BAND_MODE_MASK_X            	(R320240_BAND_MODE_X - 1)
#define R320240_BAND_MODE_MASK_Y            	(R320240_BAND_MODE_Y - 1)
#define R320240_BAND_MODE_MASK_H            	13
#define R320240_BAND_MODE_MASK_W            	33

//解调模式控件
#define R320240_DEMOD_MODE_X            		(R320240_TUNE_FREQ_X + 1)
#define R320240_DEMOD_MODE_Y            		(R320240_TUNE_FREQ_Y - 20)
#define R320240_DEMOD_MODE_MASK_X           	(R320240_DEMOD_MODE_X - 1)
#define R320240_DEMOD_MODE_MASK_Y           	(R320240_DEMOD_MODE_Y - 1)
#define R320240_DEMOD_MODE_MASK_H           	13
#define R320240_DEMOD_MODE_MASK_W           	41

//AGC 显示框
#define R320240_AGC_MASK_X                    0
#define R320240_AGC_MASK_Y                    131
#define R320240_AGC_MASK_W                    58
#define R320240_AGC_MASK_H                    13

//调谐步进控件
#define R320240_TUNE_STEP_X             		147
#define R320240_TUNE_STEP_Y             		(R320240_TUNE_FREQ_Y - 21)
#define R320240_TUNE_STEP_MASK_H            	15
#define R320240_TUNE_STEP_MASK_W            	(SMALL_FONT_WIDTH*12)

#define R320240_PW_IND_X                		(R320240_DEMOD_MODE_X -1)
#define R320240_PW_IND_Y                		(R320240_DEMOD_MODE_Y - 16)
#define R320240_PW_IND_W						41

#define R320240_SM_IND_X                		116
#define R320240_SM_IND_Y                		0
#define R320240_SM_IND_W 						(200)
#define R320240_SM_IND_H 						(72 - 14)

#define R320240_LEFTBOXES_IND_X              	0
#define R320240_LEFTBOXES_IND_Y              	131
#define R320240_LEFTBOX_WIDTH 					58 //用于左下方的控件
#define R320240_LEFTBOX_ROW_H  					28
#define R320240_LEFTBOX_ROW_2ND_OFF  			13

#define R320240_ENCODER_IND_X                	0
#define R320240_ENCODER_IND_Y                	16

#define R320240_DIGMODE_IND_X              		0
#define R320240_DIGMODE_IND_Y              		188
#define R320240_DIGMODE_IND_W					58

//------------------------------------------------------------------------------------------------------------------------------------------
const LcdLayout LcdLayouts[LcdLayoutsCount]=
{
		//-----------------------------------------------------------------
		{		//320x240
				.Size = { 320, 240 },
				.StartUpScreen_START = { 0, 10 },
				.SpectrumWindow = {  .x = 58, .y = 128, .w = 260, .h = 94  },

				.SpectrumWindowPadding=2,

				.TUNE_FREQ= { R320240_TUNE_FREQ_X, R320240_TUNE_FREQ_Y },
				.TUNE_SPLIT_FREQ_X=R320240_TUNE_SPLIT_FREQ_X,
				.TUNE_SPLIT_MARKER_X=R320240_TUNE_SPLIT_MARKER_X,
				.TUNE_SPLIT_FREQ_Y_TX=R320240_TUNE_SPLIT_FREQ_Y_TX,
				.TUNE_SFREQ = { R320240_TUNE_SFREQ_X, R320240_TUNE_SFREQ_Y },
				.DisplayDbm = { R320240_DisplayDbm_X, R320240_DisplayDbm_Y },
				.MEMORYLABEL= { R320240_MEMORYLABEL_X, R320240_MEMORYLABEL_Y} ,

				.BAND_MODE = { R320240_BAND_MODE_X, R320240_BAND_MODE_Y},
				.BAND_MODE_MASK = { .x = R320240_BAND_MODE_MASK_X, .y = R320240_BAND_MODE_MASK_Y, .h = R320240_BAND_MODE_MASK_H, .w = R320240_BAND_MODE_MASK_W },

				.DEMOD_MODE_MASK = { .x = R320240_DEMOD_MODE_MASK_X, .y = R320240_DEMOD_MODE_MASK_Y, .h = R320240_DEMOD_MODE_MASK_H, .w = R320240_DEMOD_MODE_MASK_W},
				.AGC_MASK = {.x = R320240_AGC_MASK_X, .y = R320240_AGC_MASK_Y, .h = R320240_AGC_MASK_H,
						                .w = R320240_AGC_MASK_W},
				.TUNE_STEP={.x=R320240_TUNE_STEP_X, .y=R320240_TUNE_STEP_Y, .h=R320240_TUNE_STEP_MASK_H, .w=R320240_TUNE_STEP_MASK_W},

				.ENCODER_IND = { R320240_ENCODER_IND_X, R320240_ENCODER_IND_Y},
				.ENCODER_MODE=MODE_VERTICAL,

				.DIGMODE={.x=R320240_DIGMODE_IND_X,.y=R320240_DIGMODE_IND_Y,.w=R320240_DIGMODE_IND_W},

				.LEFTBOXES_IND = { .x=R320240_LEFTBOXES_IND_X, .y=R320240_LEFTBOXES_IND_Y, .w=R320240_LEFTBOX_WIDTH, .h=R320240_LEFTBOX_ROW_H},
				.LEFTBOXES_MODE=MODE_VERTICAL,
				.LEFTBOXES_ROW_2ND_OFF=R320240_LEFTBOX_ROW_2ND_OFF,

				/**
			 * LEFTBOX 列布局定义 (320x240 MCHF)
			 *
			 * 设计原则：
			 * - 左右对齐：所有框 x=0, w=58
			 * - 上下等距：相邻框间距 1px
			 * - 顺序固定：AGC -> DSP -> FILTER -> DIGMODE
			 *
			 * 各框说明：
			 * - AGC (131-144): 显示 AGC 状态和动作指示
			 * - DSP (145-158): 显示 DSP 模式，由 E4 面板管理
			 * - FILTER (159-187): 显示滤波器带宽，两行显示
			 * - DIGMODE (188-201): 显示数字模式/调制方式
			 */
				.LEFTBOX_AGC = { .x = 0, .y = 131, .w = 58, .h = 13 },
				.LEFTBOX_DSP = { .x = 0, .y = 145, .w = 58, .h = 13 },
				.LEFTBOX_FILTER = { .x = 0, .y = 159, .w = 58, .h = 28 },
				.LEFTBOX_DIGMODE = { .x = 0, .y = 188, .w = 58, .h = 13 },

				.PW_IND = { .x=R320240_PW_IND_X, .y=R320240_PW_IND_Y, .w=R320240_PW_IND_W},
				.TEMP_IND={.x = 0, .y = 0},
				/**
				 * 时间显示 (RTC)
				 *
				 * 使用 font 4 (GL_Font8x8, 高 8px)，占用 99~106。
				 * 位于 TextMsgLine 下方，宽度仅 56px (x=0~55)，
				 * 不会与右侧大字频率显示互相干涉。
				 *
				 * 位置约束：
				 * - 上方：TextMsgLine 占 91~98
				 * - 下方：与 CW/FreeDV 状态行 (109) 留 2px 间隙 (107~108)
				 */
				.RTC_IND={.x = 0, .y = 99},

				.LOADANDDEBUG_Y=95,
				.DEBUG_X=0,
				.LOAD_X=280,

				.PWR_NUM_IND = { 1, 80},

				/**
				 * CW 解码器速度显示位置
				 *
				 * 使用 font 0 (8x12)，占用 109~120。
				 * 上方与 RTC(99~106) 留 2px 间隙 (107~108)，
				 * 下方与 SNAP_CARRIER(121~128) 相邻不重叠。
				 */
				.CW_DECODER_WPM = { 0, 109},

				.SNAP_CARRIER = { 27, 122},

				/**
				 * 文本消息行 (CW 解码输出 / FreeDV 文本)
				 *
				 * 使用 font 4 (GL_Font8x8, 高 8px)，占用 91~98。
				 *
				 * 必须保持在最上方：本行宽 44 字符 × 7px = 308px，横跨整屏，
				 * 一旦下移就会与右侧大字频率显示 (TUNE_FREQ, y=100，字高 24px，
				 * 占 100~123) 干涉。
				 * 位置约束：E4 面板边框占 15~90，本行需紧贴其下沿 (y >= 91)。
				 */
				.TextMsgLine = { 5, 91},
				.TextMsg_buffer_max=44,
				.TextMsg_font=4,

				/**
				 * FreeDV 状态显示位置
				 *
				 * 使用 font 4 (GL_Font8x8, 高 8px)：BER 占 109~116，SNR 占 117~124。
				 * 两行之间 8px 行距互不重叠。
				 * 注：FreeDV 模式不显示 SNAP_CARRIER(121~128)，
				 * 因此 SNR 末行 124 不会与其冲突。
				 */

				.SM_IND={.x=R320240_SM_IND_X,.y=R320240_SM_IND_Y,.h=R320240_SM_IND_H,.w=R320240_SM_IND_W},
				.PWR_IND={.x = 4, .y = 193+15},

				.BOTTOM_BAR={.x=0,.y=228, .h=16, .w=62},

				.MENUSIZE=7,
				.MENU_IND = { 60, 128},
				.MENU_CHANGE_X=244,
				.MENU_CURSOR_X=311,
				.MENU_TEXT_SIZE_MAX=34
		},


};



disp_resolution_t disp_resolution;

/* 版式指针从 ui_layout_current 移出,由界面层自己持有。 */
const LcdLayout* ui_layout_current = &LcdLayouts[LcdLayout_320x240];
#endif
