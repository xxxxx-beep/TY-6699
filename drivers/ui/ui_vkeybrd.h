/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                **
 **                                        UHSDR                                   **
 **               适用于基于 STM32 的 SDR 收发机的强大固件             **
 **                                                                                **
 **--------------------------------------------------------------------------------**
 **                                                                                **
 **  File name:		ui_vkeybrd.h                                                   **
 **  描述：          虚拟键盘定义头文件                       **
 **  Licence:		GNU GPLv3                                                      **
 **  Author: 		Slawomir Balon/SP9BSL                                          **
 ************************************************************************************/

#ifndef UI_UI_VKEYBRD_H_
#define UI_UI_VKEYBRD_H_

#include "uhsdr_types.h"


typedef uint8_t (*VKeyStateFunc)(uint8_t KeyNum, uint32_t param);
typedef void (*TouchFunc)(uint8_t KeyNum, uint32_t param);
typedef void (*VKeyRedrawFunc)(void);

typedef struct
{
	char KeyText[16];
	uint8_t SizeX;	//普通按键尺寸的倍数，0=使用 VKeypad 定义的正常尺寸
	uint8_t SizeY;	//普通按键尺寸的倍数，0=使用 VKeypad 定义的正常尺寸
	VKeyStateFunc KeyWarning;	//如果存在此函数，且函数结果为 1，则在此按键上标记警告
	uint16_t TextColor;	//按键未按下时的按键文字颜色
	uint16_t PressedTextColor;	//按键按下时的按键文字颜色
	TouchFunc ShortFnc;		//短按时调用的函数
	uint32_t ShortPar;		//短按函数调用参数
	TouchFunc LongFnc;		//短按时调用的函数
	uint32_t LongPar;		//长按函数调用参数
	uint8_t KeyFont;		//字体编号
} VKey;


typedef struct
{
	uint8_t NumberOfKeys;	//键盘中的按键数量（参见 UiVk_MaxKeyCount，如需更多按键请增大该值）
	uint8_t Rows;			//行数
	uint8_t Columns;		//列数
	uint16_t KeyWidth;		//单个按键的宽度
	uint16_t KeyHeight;		//单个按键的高度
	uint8_t KeySpacing;		//按键之间的间隙
	uint8_t Backgr_Wnlarge;	//键盘背景宽度增量
	uint8_t Backgr_Hnlarge;	//键盘背景宽度增量
	const VKey* Keys;		//指向键盘数据的指针
	uint8_t VKeyGroupMode;	//按键类型：参见 Vkey_Group_
	VKeyStateFunc VKeyStateCallBack;	//控制按键显示状态的回调函数指针
	uint16_t YtopMargin;	//顶部附加边距，即上边缘与第一个按键之间的距离
	VKeyRedrawFunc RedrawFunct;	//重绘回调函数指针
} VKeypad;

#define UiVk_MaxKeyCount 24

#define Vbtn_State_Normal 0
#define Vbtn_State_Selected 1
#define Vbtn_State_Disabled 2
#define Vbtn_State_Pressed 8

enum Vkey_Group_ {Vkey_Group_OneAllowed=0, Vkey_Group_MultipleAllowed};


//void UiVk_RedrawDSPVirtualKeys(void);
bool UiVk_Process_VirtualKeypad(bool LongPress);
void UiVk_Redraw(void);

void UiVk_DSPVirtualKeys(void);

//void UiVk_RedrawBndSelVirtualKeys(void);
void UiVk_BndSelVirtualKeys(void);

//void UiVk_RedrawBndFreqSetVirtualKeys(void);
void UiVk_BndFreqSetVirtualKeys(void);

//void UiVk_RedrawModSelVirtualKeys(void);
void UiVk_ModSelVirtualKeys(void);
#endif /* UI_UI_VKEYBRD_H_ */
