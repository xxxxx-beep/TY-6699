/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                **
 **                                        UHSDR                                   **
 **               a powerful firmware for STM32 based SDR transceivers             **
 **                                                                                **
 **--------------------------------------------------------------------------------**
 **                                                                                **
 **  File name:		ui_vkeybrd.c                                                   **
 **  Description:   Virtual keyboard functions                                     **
 **  Licence:		GNU GPLv3                                                      **
 **  Author: 		Slawomir Balon/SP9BSL                                          **
 ************************************************************************************/

#include "uhsdr_board.h"
#include "ui_spectrum.h"
#include "ui_driver.h"
#include <stdlib.h>
#include <stdio.h>
#include "radio_management.h"

#define Col_BtnForeCol RGB(0x90,0x90,0x90)
#define Col_BtnForePressed RGB(0x70,0x70,0x70)
#define Col_BtnLightLeftTop RGB(0xd0,0xd0,0xd0)
#define Col_BtnLightRightBot RGB(0x50,0x50,0x50)
#define Col_BtnDisabled RGB(0x60,0x60,0x60)
#define Col_Warning RGB(0xC0,0xC0,0x50)

void UiVk_RedrawBndSelVirtualKeys();
void UiVk_RedrawBndFreqSetVirtualKeys();
void UiVk_RedrawModSelVirtualKeys();
void UiVk_RedrawDSPVirtualKeys();

uint8_t UiVk_KeyState[UiVk_MaxKeyCount];

/**
 * @brief 绘制基本按钮外形
 * @param Ka 指向按钮描述区域的指针
 * @param col_Bcgr 背景颜色（按钮内部）
 * @param col_LeftUP 左侧/上侧边缘颜色（高亮）
 * @param col_RightBot 右侧/下侧边缘颜色（阴影）
 */

static void UiVk_DrawButtonBody(UiArea_t* Ka, uint16_t col_Bcgr, uint16_t col_LeftUP, uint16_t col_RightBot)
{
	UiLcdHy28_DrawFullRect(Ka->x+1,Ka->y+1,Ka->h-1,Ka->w-1,col_Bcgr);
	UiLcdHy28_DrawStraightLine(Ka->x,Ka->y,Ka->h+1,LCD_DIR_VERTICAL,col_LeftUP);	//左侧
	UiLcdHy28_DrawStraightLine(Ka->x+1,Ka->y,Ka->w,LCD_DIR_HORIZONTAL,col_LeftUP);	//顶部
	UiLcdHy28_DrawStraightLine(Ka->x+Ka->w,Ka->y+1,Ka->h-1,LCD_DIR_VERTICAL,col_RightBot);	//右侧
	UiLcdHy28_DrawStraightLine(Ka->x+1,Ka->y+Ka->h,Ka->w,LCD_DIR_HORIZONTAL,col_RightBot); //底部
}

/**
 * @brief 按指定状态和文本绘制按钮
 * @param Btn_area 描述按钮位置和大小的矩形
 * @param Warning 1 表示警告标志
 * @param Vbtn_State 参见 @ref Vbtn_State_
 * @param txt 要显示在按钮上的文本
 * @param text_color_NotPressed 未按下按钮的文本颜色
 * @param text_color_Pressed 已按下（正常）按钮的文本颜色
 */
static void UiVk_DrawButton(UiArea_t* Btn_area, bool Warning, uint8_t Vbtn_State, const char* txt, uint16_t text_color_NotPressed, uint16_t text_color_Pressed, uint8_t font)
{
	uint16_t col_LeftUP, col_RightBot, col_Bcgr, col_Text;

	switch(Vbtn_State)
	{
	case Vbtn_State_Disabled:
		col_LeftUP=Col_BtnDisabled;
		col_RightBot=Col_BtnDisabled;
		col_Bcgr=Col_BtnForeCol;
		col_Text=Col_BtnDisabled;
		break;
	case Vbtn_State_Pressed:
		col_LeftUP=Col_BtnLightRightBot;
		col_RightBot=Col_BtnLightLeftTop;
		col_Bcgr=Col_BtnForePressed;
		col_Text=text_color_Pressed;
		break;
	case Vbtn_State_Normal:
	default:
		col_LeftUP=Col_BtnLightLeftTop;
		col_RightBot=Col_BtnLightRightBot;
		col_Bcgr=Warning?Col_Warning:Col_BtnForeCol;
		col_Text=text_color_NotPressed;
		break;
	}

    uint8_t FontHeight=UiLcdHy28_TextHeight(font);
    uint16_t TextHeight =  FontHeight;

    const char* txt_=txt;
    while(*txt_!=0)
    {
    	if(*txt_=='\n')
    	{
    		TextHeight+=FontHeight;
    	}
    	txt_++;
    }

	UiVk_DrawButtonBody(Btn_area,col_Bcgr,col_LeftUP,col_RightBot);
	UiLcdHy28_PrintTextCentered(Btn_area->x+2,Btn_area->y+Btn_area->h/2-TextHeight/2,Btn_area->w-4,txt,col_Text,col_Bcgr,font);
}

/**
 * @brief 返回虚拟键盘绘制区域的尺寸
 * @param KeybArea 指向虚拟键盘绘制区域的指针
 */
static void UiVk_GetKeybArea(UiArea_t* KeybArea)
{
	const VKeypad* VKpad=ts.VirtualKeyPad;

	KeybArea->w=VKpad->Columns*VKpad->KeyWidth+
			(VKpad->Columns-1)*VKpad->KeySpacing;
	KeybArea->h=VKpad->Rows*(VKpad->KeyHeight)+
			(VKpad->Rows-1)*VKpad->KeySpacing+VKpad->YtopMargin;

	KeybArea->x=sd.Slayout->full.x+sd.Slayout->full.w/2-KeybArea->w/2;
	KeybArea->y=sd.Slayout->full.y+sd.Slayout->full.h/2-KeybArea->h/2;
}

/**
 * @brief 返回所选按键的尺寸和位置
 * @param Key 要定位的键盘按键编号
 * @param bp 返回的按键区域指针
 */
static void UiVk_GetButtonRgn(uint8_t Key, UiArea_t *bp)
{
	const VKeypad* VKpad=ts.VirtualKeyPad;

	int row, col;
	row=Key/VKpad->Columns;
	col=Key-row*VKpad->Columns;
	UiArea_t KeybArea;
	UiVk_GetKeybArea(&KeybArea);
	uint16_t KeyExpX=VKpad->Keys[Key].SizeX;
	uint16_t KeyExpY=VKpad->Keys[Key].SizeY;

	bp->x=KeybArea.x+col*(VKpad->KeyWidth+VKpad->KeySpacing);
	bp->y=KeybArea.y+row*(VKpad->KeyHeight+VKpad->KeySpacing)+VKpad->YtopMargin;
	bp->w=VKpad->KeyWidth*(KeyExpX+1)+(VKpad->KeySpacing*KeyExpX);
	bp->h=VKpad->KeyHeight*(KeyExpY+1)+(VKpad->KeySpacing*KeyExpY);
}

/**
 * @brief 绘制虚拟键盘
 */
static void UiVk_DrawVKeypad()
{
	const VKeypad* VKpad=ts.VirtualKeyPad;
	int row, col, keycnt=0, Warning=0;
	UiArea_t b_area;
	for(row=0;row<VKpad->Rows;row++)
	{
		for(col=0;col<VKpad->Columns;col++)
		{
			if(keycnt==VKpad->NumberOfKeys)
			{
				return;
			}
			UiVk_GetButtonRgn(keycnt,&b_area);


			if(VKpad->Keys[keycnt].KeyWarning)
				Warning=VKpad->Keys[keycnt].KeyWarning(keycnt,0);

			uint8_t KeyState=VKpad->VKeyStateCallBack(keycnt,VKpad->Keys[keycnt].ShortPar);
			UiVk_KeyState[keycnt]=KeyState;

			UiVk_DrawButton(&b_area,
					Warning,KeyState,VKpad->Keys[keycnt].KeyText,
					VKpad->Keys[keycnt].TextColor,VKpad->Keys[keycnt].PressedTextColor,VKpad->Keys[keycnt].KeyFont);

			keycnt++;
		}
	}
}

/**
 * @brief 处理虚拟键盘的触摸输入
 * @param is_long_press 当前触摸是否为长按
 * @return 当整个键盘区域消费了该触摸时返回 true
 */
bool UiVk_Process_VirtualKeypad(bool is_long_press)
{
	bool TouchProcessed=UiDriver_CheckTouchRegion(&sd.Slayout->full);	//若按下虚拟按键区域，则标记为已处理，供其他操作使用

	UiArea_t bp;
	for(int i=0;i<ts.VirtualKeyPad->NumberOfKeys;i++)
	{
		UiVk_GetButtonRgn(i,&bp);
		if(UiDriver_CheckTouchRegion(&bp))
		{
			if(is_long_press && ts.VirtualKeyPad->Keys[i].LongFnc)
			{
					ts.VirtualKeyPad->Keys[i].LongFnc(i,ts.VirtualKeyPad->Keys[i].LongPar);
			}
			else if(ts.VirtualKeyPad->Keys[i].ShortFnc)
			{
					ts.VirtualKeyPad->Keys[i].ShortFnc(i,ts.VirtualKeyPad->Keys[i].ShortPar);
			}
		}
	}

	return TouchProcessed;
}

/**
 * @brief 绘制虚拟键盘背景
 * @param X_enlarge 键盘背景在 X 方向的扩展像素数（实际 X 尺寸扩大该值的两倍）
 * @param Y_enlarge 键盘背景在 Y 方向的扩展像素数（实际 Y 尺寸扩大该值的两倍）
 */
static void UiVk_DrawBackGround()
{
	UiArea_t Ka;//绘制背景
	UiVk_GetKeybArea(&Ka);

	Ka.x-=ts.VirtualKeyPad->Backgr_Wnlarge;
	Ka.y-=ts.VirtualKeyPad->Backgr_Hnlarge;
	Ka.w+=2*ts.VirtualKeyPad->Backgr_Wnlarge;
	Ka.h+=2*ts.VirtualKeyPad->Backgr_Hnlarge;

	UiVk_DrawButtonBody(&Ka,Col_BtnForeCol,Col_BtnLightLeftTop,Col_BtnLightRightBot);

}

/**
 * @brief 重绘可见的虚拟键盘
 */
void UiVk_Redraw()
{
	if(ts.VirtualKeysShown_flag && ts.VirtualKeyPad->RedrawFunct)
	{
		ts.VirtualKeyPad->RedrawFunct();
	}
}
//虚拟键盘主体结束
//---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
//虚拟键盘的实际定义从此处开始


//DSP 框虚拟键盘=================================================================
uint32_t prev_dsp_functions_active;	//用于检测虚拟 DSP 按键是否需要重绘
//由于 ts.dsp.mode 与 ts.dsp.active 使用不同的位定义，因此不能直接传递 CallBackShort 参数，需要此数组
const uint32_t dsp_functions[]={0, DSP_NR_ENABLE, DSP_NOTCH_ENABLE, DSP_NOTCH_ENABLE|DSP_NR_ENABLE, DSP_MNOTCH_ENABLE, DSP_MPEAK_ENABLE};

/** @brief 处理 DSP 按键的短按回调。 */
static void UiVk_DSPVKeyCallBackShort(uint8_t KeyNum, uint32_t param)
{
    uint8_t new_dsp_mode = ts.dsp.mode;
	if(((ts.dsp.mode_mask&(1<<KeyNum))!=0) || (KeyNum==0))
	{
		new_dsp_mode=param;
	}

	//尝试启用所选 DSP 模式
	UiDriver_UpdateDSPmode(new_dsp_mode);
}

/** @brief 处理 DSP 按键的长按回调。 */
static void UiVk_DSPVKeyCallBackLong(uint8_t KeyNum, uint32_t param)
{
	ts.dsp.mode_mask^=1<<KeyNum;
	//屏蔽此 DSP 功能，使其不再可用
	prev_dsp_functions_active=-1;
	//从当前模式开始查找新的有效模式
	//仅当当前激活模式正是刚刚禁用的模式时才切换模式
	UiDriver_UpdateDSPmode(ts.dsp.mode);
}

/** @brief 返回 DSP 按键警告状态。 */
static uint8_t UiVk_DSPVKeyCallBackWarning(uint8_t KeyNum, uint32_t param)
{
	uint8_t result=0;

	if((KeyNum==3) && mchf_display.use_spi)
		result=1;

	return result;
}

/** @brief 返回 DSP 按键的绘制状态。 */
static uint8_t UiVk_DSPVKeyInitTypeDraw(uint8_t KeyNum, uint32_t param)
{
	uint8_t Keystate=Vbtn_State_Normal;
	uint32_t dsp_functions_active =UiDriver_GetActiveDSPFunctions();
	if(((ts.dsp.mode_mask&(1<<KeyNum))==0) && (KeyNum>0))
	{
		Keystate=Vbtn_State_Disabled;
	}
	else if(dsp_functions_active==dsp_functions[KeyNum])
	{
		Keystate=Vbtn_State_Pressed;
	}

	return Keystate;
}

#define col_Keys_DSP_pr RGB(0xff,0xff,0xff)		//按下时的文本颜色
#define col_Keys_DSP_npr Black		//正常状态下的文本颜色

const VKey Keys_DSP[]={
		{.ShortFnc=UiVk_DSPVKeyCallBackShort, .ShortPar=DSP_SWITCH_OFF, .KeyText="DSP\nOFF", .TextColor=Black, .PressedTextColor=RGB(0,0xff,0xff)},
		{.ShortFnc=UiVk_DSPVKeyCallBackShort, .ShortPar=DSP_SWITCH_NR, .LongFnc=UiVk_DSPVKeyCallBackLong,.KeyText="NR", .TextColor=col_Keys_DSP_npr, .PressedTextColor=col_Keys_DSP_pr},
		{.ShortFnc=UiVk_DSPVKeyCallBackShort, .ShortPar=DSP_SWITCH_NOTCH, .LongFnc=UiVk_DSPVKeyCallBackLong,.KeyText="AUTO\nNOTCH", .TextColor=col_Keys_DSP_npr, .PressedTextColor=col_Keys_DSP_pr},
		{.ShortFnc=UiVk_DSPVKeyCallBackShort, .ShortPar=DSP_SWITCH_NR_AND_NOTCH,.KeyWarning=UiVk_DSPVKeyCallBackWarning, .LongFnc=UiVk_DSPVKeyCallBackLong,.KeyText="NR\n+NOTCH", .TextColor=col_Keys_DSP_npr, .PressedTextColor=col_Keys_DSP_pr},
		{.ShortFnc=UiVk_DSPVKeyCallBackShort, .ShortPar=DSP_SWITCH_NOTCH_MANUAL, .LongFnc=UiVk_DSPVKeyCallBackLong,.KeyText="MAN\nNOTCH", .TextColor=col_Keys_DSP_npr, .PressedTextColor=col_Keys_DSP_pr},
		{.ShortFnc=UiVk_DSPVKeyCallBackShort, .ShortPar=DSP_SWITCH_PEAK_FILTER, .LongFnc=UiVk_DSPVKeyCallBackLong,.KeyText="PEAK", .TextColor=col_Keys_DSP_npr, .PressedTextColor=col_Keys_DSP_pr}
};

const VKeypad Keypad_DSP480x320={
	.NumberOfKeys=6,
	.Rows=2,
	.Columns=3,
	.Keys=Keys_DSP,
	.KeyWidth=60,
	.KeyHeight=40,
	.KeySpacing=8,
	.Backgr_Wnlarge=4,
	.Backgr_Hnlarge=4,
	.VKeyStateCallBack=UiVk_DSPVKeyInitTypeDraw,
	.RedrawFunct=UiVk_RedrawDSPVirtualKeys
};

const VKeypad Keypad_DSP320x240={
	.NumberOfKeys=6,
	.Rows=2,
	.Columns=3,
	.Keys=Keys_DSP,
	.KeyWidth=52,
	.KeyHeight=32,
	.KeySpacing=4,
	.Backgr_Wnlarge=4,
	.Backgr_Hnlarge=4,
	.VKeyStateCallBack=UiVk_DSPVKeyInitTypeDraw,
	.RedrawFunct=UiVk_RedrawDSPVirtualKeys
};

/** @brief 重绘 DSP 虚拟键盘。 */
void UiVk_RedrawDSPVirtualKeys()
{
	if(ts.VirtualKeysShown_flag)
	{
		uint32_t dsp_functions_active =UiDriver_GetActiveDSPFunctions();
		if(prev_dsp_functions_active!=dsp_functions_active)
		{
			prev_dsp_functions_active=dsp_functions_active;
			UiVk_DrawVKeypad();
		}
	}
}

/** @brief 显示或隐藏 DSP 虚拟键盘。 */
void UiVk_DSPVirtualKeys()
{
	if(ts.VirtualKeysShown_flag && ((ts.VirtualKeyPad==&Keypad_DSP320x240) || (ts.VirtualKeyPad==&Keypad_DSP480x320)))
	{
		ts.VirtualKeysShown_flag=false;
		UiSpectrum_Init();
	}
	else
	{
		if(disp_resolution==RESOLUTION_480_320)
			ts.VirtualKeyPad=&Keypad_DSP480x320;
		else
			ts.VirtualKeyPad=&Keypad_DSP320x240;

		prev_dsp_functions_active=-1;
		UiSpectrum_Clear();
		ts.VirtualKeysShown_flag=true;	//always after UiSpectrum_Clear, because it is cleared there
		UiVk_DrawBackGround();
		UiVk_RedrawDSPVirtualKeys();
	}
}
//DSP 框虚拟键盘结束===============================================================

//波段选择虚拟键盘==============================================================
uint8_t prev_BndSel;
/** @brief 处理波段选择按键的短按回调。 */
static void UiVk_BndSelVKeyCallBackShort(uint8_t KeyNum, uint32_t param)
{
	if(param==255)
	{
		UiVk_BndFreqSetVirtualKeys();		//按下直接设置频率
	}
	else
	{
		if(param < MAX_BANDS && band_enabled[param])
		{
			// 选波段 = 跳到该波段的硬编码预设值,与波段键一致
			// (注:本硬件无触摸电路,此路径不可达,仅为保持语义一致)
			UiDriver_SelectBandPreset(get_active_vfo(), param);
		}
	}
}

/** @brief 返回波段选择按键的绘制状态。 */
static uint8_t UiVk_BndSelVKeyInitTypeDraw(uint8_t KeyNum, uint32_t param)
{
	uint8_t Keystate=Vbtn_State_Normal;
	if(param != 255 && (param >= MAX_BANDS || !band_enabled[param]))
	{
		Keystate=Vbtn_State_Disabled;
	}
	else if(param==ts.band->band_mode)
	{
		Keystate=Vbtn_State_Pressed;
	}

	return Keystate;
}

#define col_Keys_BndSel_pr RGB(0xff,0xff,0xff)		//按下时的文本颜色
#define col_Keys_BndSel_npr Black		//正常状态下的文本颜色

const VKey Keys_BndSel480x320[]={
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=14, .KeyText="2200m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=15, .KeyText="630m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=16, .KeyText="160m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=0, .KeyText="80m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=1, .KeyText="60m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=2, .KeyText="40m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=3, .KeyText="30m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=4, .KeyText="20m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=5, .KeyText="17m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=6, .KeyText="15m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=7, .KeyText="12m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=8, .KeyText="10m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=9, .KeyText="6m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=10, .KeyText="4m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=11, .KeyText="2m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=255, .KeyText="Frequency Set", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr, .SizeX=2},
};

const VKeypad Keypad_BndSel480x320={
	.NumberOfKeys=16,
	.Rows=3,
	.Columns=6,
	.Keys=Keys_BndSel480x320,
	.KeyWidth=60,
	.KeyHeight=40,
	.KeySpacing=8,
	.Backgr_Wnlarge=4,
	.Backgr_Hnlarge=4,
	.VKeyStateCallBack=UiVk_BndSelVKeyInitTypeDraw,
	.RedrawFunct=UiVk_RedrawBndSelVirtualKeys
};

const VKey Keys_BndSel320x240[]={
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=16, .KeyText="160m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=0, .KeyText="80m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=1, .KeyText="60m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=2, .KeyText="40m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=3, .KeyText="30m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=4, .KeyText="20m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=5, .KeyText="17m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=6, .KeyText="15m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=7, .KeyText="12m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_BndSelVKeyCallBackShort, .ShortPar=8, .KeyText="10m", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr}
};

const VKeypad Keypad_BndSel320x240={
	.NumberOfKeys=10,
	.Rows=2,
	.Columns=5,
	.Keys=Keys_BndSel320x240,
	.KeyWidth=45,
	.KeyHeight=32,
	.KeySpacing=4,
	.Backgr_Wnlarge=4,
	.Backgr_Hnlarge=4,
	.VKeyStateCallBack=UiVk_BndSelVKeyInitTypeDraw,
	.RedrawFunct=UiVk_RedrawBndSelVirtualKeys
};

/** @brief 重绘波段选择虚拟键盘。 */
void UiVk_RedrawBndSelVirtualKeys()
{
	if((ts.VirtualKeysShown_flag)  &&
			((ts.VirtualKeyPad==&Keypad_BndSel480x320) || (ts.VirtualKeyPad==&Keypad_BndSel320x240)) )
	{
		if(prev_BndSel!=ts.band->band_mode)
		{
			prev_BndSel=ts.band->band_mode;
			UiVk_DrawVKeypad();
		}
	}
}

/** @brief 显示或隐藏波段选择虚拟键盘。 */
void UiVk_BndSelVirtualKeys()
{
	if(ts.VirtualKeysShown_flag &&
			((ts.VirtualKeyPad==&Keypad_BndSel480x320) || (ts.VirtualKeyPad==&Keypad_BndSel320x240)) )
	{
		ts.VirtualKeysShown_flag=false;
		UiSpectrum_Init();
	}
	else
	{
		if(disp_resolution==RESOLUTION_480_320)
			ts.VirtualKeyPad=&Keypad_BndSel480x320;
		else
			ts.VirtualKeyPad=&Keypad_BndSel320x240;

		prev_BndSel=255;
		UiSpectrum_Clear();
		ts.VirtualKeysShown_flag=true;	//必须在 UiSpectrum_Clear 之后设置，因为该函数会清除此标志
		UiVk_DrawBackGround();
		UiVk_RedrawBndSelVirtualKeys();
	}
}

//波段选择直接输入频率键盘========================================
#define UiVk_MaxFreqText 12
char UiVk_FreqEditText[UiVk_MaxFreqText];
uint8_t UiVk_FreqEditTextCntr=0;
uint8_t UiVk_prevFreqEditTextCntr=0xff;
uint8_t UiVk_BandChangeEN=0;
uint8_t UiVk_EnableFrequencySet=0;
#define UiVk_InfoWindowWidth 120
#define BackSpaceChar 8
#define EscChar 0x1b

/** @brief 更新频率输入键的显示。 */
static void UiVk_FSetNumKeyUpdate()
{
	UiArea_t KeybArea;
	UiVk_GetKeybArea(&KeybArea);

	char txt[4];
	int i, n=0, t;

	char txtInfo[16]="               ";
	uint64_t freq=atol(UiVk_FreqEditText);
	uint32_t textColor=RGB(0xff,0xff,0xff);
	UiVk_EnableFrequencySet=1;
	if(UiVk_BandChangeEN==0)
	{
		// 判据改为可调范围,而不是"当前波段区间"。
		// 原因:ts.band 现在由频率就近推导(Bnd 永远显示真实业余波段),
		// 频率本身不再被波段区间约束,输完频率后 Bnd 会自动跟随。
		// (注:本硬件无触摸电路,此路径不可达,仅为保持语义一致)
		if(freq < RADIO_BAND_SELECT_MIN_FREQ || freq > RADIO_BAND_SELECT_WRAP_FREQ)
		{
			textColor=RGB(0xff,0xff,0x00);
			UiVk_EnableFrequencySet=0;		//不允许设置可调范围之外的频率
			sprintf(txtInfo,"Out of range");
		}
	}
#ifdef USE_8bit_FONT
	uint8_t FSet_font=ts.FreqDisplayFont==0?1:5;
#else
	uint8_t FSet_font=1;
#endif
	uint16_t txtPosX=KeybArea.x+KeybArea.w-4;
	const uint8_t font_width = UiLcdHy28_TextWidth("0",FSet_font);

	i=UiVk_FreqEditTextCntr;

	while(i>0)
	{
	    t=3;
	    if(i<3)
	    {
	        t=i;
	    }

	    for(n=t;n>0;n--)
	    {
	        txt[n-1]=UiVk_FreqEditText[i-1];
	        i--;
	    }
	    txt[t]=0;
	    if(i>0)
	    {
	        UiLcdHy28_PrintTextRight(txtPosX-UiLcdHy28_TextWidth(txt,FSet_font)+font_width/2,KeybArea.y+4,".",textColor,Col_BtnForeCol,FSet_font);
	    }

        UiLcdHy28_PrintTextRight(txtPosX,KeybArea.y+4,txt,textColor,Col_BtnForeCol,FSet_font);
	    txtPosX-=UiLcdHy28_TextWidth(txt,FSet_font)+font_width/2;
	}

	UiLcdHy28_PrintText(KeybArea.x+4,KeybArea.y+4,txtInfo,RGB(0xff,0xff,0x00),Col_BtnForeCol,4);
}

/** @brief 擦除频率显示区域。 */
static void UiVk_FSetEraseFreqArea()
{
	UiArea_t KeybArea;
	UiVk_GetKeybArea(&KeybArea);
	UiLcdHy28_DrawFullRect(KeybArea.x+2+UiVk_InfoWindowWidth,KeybArea.y+4,28,KeybArea.w-UiVk_InfoWindowWidth-4,Col_BtnForeCol);
}

/** @brief 处理频率输入键的长按回调。 */
static void UiVk_FSetNumKeyVKeyCallBackLong(uint8_t KeyNum, uint32_t param)
{
	switch(param)
	{
	case BackSpaceChar:
		UiVk_FreqEditTextCntr=0;
		UiVk_FreqEditText[0]='\0';
		UiVk_FSetEraseFreqArea();
		UiVk_FSetNumKeyUpdate();
		break;
	}
}

/** @brief 处理频率输入键的短按回调。 */
static void UiVk_FSetNumKeyVKeyCallBackShort(uint8_t KeyNum, uint32_t param)
{
	bool valueChanged=false;
	switch(param)
	{
	case 1000:
	{
		int i=0;
		for(i=0;i<3;i++)
		{
			if(UiVk_FreqEditTextCntr<(UiVk_MaxFreqText-1))
			{
				UiVk_FreqEditText[UiVk_FreqEditTextCntr++]='0';
			}
			else
				break;

			UiVk_FreqEditText[UiVk_FreqEditTextCntr]=0;
			valueChanged=true;
		}
	}
	break;
	case 'B':
		UiVk_BandChangeEN^=1;
		UiVk_RedrawBndFreqSetVirtualKeys();
		valueChanged=true;
		break;
	case BackSpaceChar:
		if(UiVk_FreqEditTextCntr>0)
		{
			UiVk_FreqEditTextCntr--;
			UiVk_FreqEditText[UiVk_FreqEditTextCntr]=0;
			UiVk_FSetEraseFreqArea();
			valueChanged=true;
		}
		break;
	case EscChar:
		ts.VirtualKeysShown_flag=false;
		UiSpectrum_Init();

		break;
	case 0x0d:
		if(UiVk_EnableFrequencySet)
		{
			uint64_t freq=atol(UiVk_FreqEditText);

			uint8_t band_scan=ts.band->band_mode;

			if(UiVk_BandChangeEN)
			{
				// 用"应当使用的波段"来选槽位,与 Bnd 标签的推导保持一致
				// (ts.band 现在是真实业余波段,band_scan 必然是可选的,
				//  下面 UiDriver_SelectBandMemory() 不会因 !band_enabled 而早退丢弃输入)
				// 注:本硬件无触摸电路,此路径不可达,仅为保持语义一致
				const BandInfo* bi = RadioManagement_GetClosestBand(freq);

				if(band_enabled[bi->band_mode] == true)
				{
					band_scan= bi->band_mode;
				}
			}

			//修改波段记忆中存储的频率，然后
			//切换到该波段记忆（这会隐式改变频率）。
			//注意:这里必须用 SelectBandMemory(载入槽位值)而不是 SelectBandPreset,
			//     否则刚输入的频率会被预设值覆盖掉。
            uint16_t vfo_sel = get_active_vfo();
			vfo[vfo_sel].band[band_scan].dial_value=freq;
			UiDriver_SelectBandMemory(vfo_sel, band_scan);
		}
		break;
	default:
		if(UiVk_FreqEditTextCntr<(UiVk_MaxFreqText-1))
		{
			UiVk_FreqEditText[UiVk_FreqEditTextCntr++]=param;
			UiVk_FreqEditText[UiVk_FreqEditTextCntr]=0;
			valueChanged=true;
		}
	}

	if(valueChanged)
	{
		UiVk_FSetNumKeyUpdate();
	}
}

/** @brief 返回直接频率输入键的绘制状态。 */
static uint8_t UiVk_BndFreqSetVKeyInitTypeDraw(uint8_t KeyNum, uint32_t param)
{
	uint8_t Keystate=Vbtn_State_Normal;
	if((param=='B') && (UiVk_BandChangeEN==1))
	{
		Keystate=Vbtn_State_Pressed;
	}
	return Keystate;
}

#ifdef USE_8bit_FONT
#define UiVk_FSetNumFont 5
#else
#define UiVk_FSetNumFont 1
#endif
#define UiVk_FSetNumCol (RGB(0xff,0xff,0xff))

const VKey Keys_BndFreqSet[]={
		{.ShortFnc=UiVk_FSetNumKeyVKeyCallBackShort, .ShortPar=0x31, .KeyText="1", .TextColor=UiVk_FSetNumCol, .PressedTextColor=col_Keys_BndSel_pr, .KeyFont=UiVk_FSetNumFont},
		{.ShortFnc=UiVk_FSetNumKeyVKeyCallBackShort, .ShortPar=0x32, .KeyText="2", .TextColor=UiVk_FSetNumCol, .PressedTextColor=col_Keys_BndSel_pr, .KeyFont=UiVk_FSetNumFont},
		{.ShortFnc=UiVk_FSetNumKeyVKeyCallBackShort, .ShortPar=0x33, .KeyText="3", .TextColor=UiVk_FSetNumCol, .PressedTextColor=col_Keys_BndSel_pr, .KeyFont=UiVk_FSetNumFont},
		{.ShortFnc=UiVk_FSetNumKeyVKeyCallBackShort, .ShortPar='B', .KeyText="BAND\nchange", .TextColor=0, .PressedTextColor=RGB(0xff,0xff,0x00)},
		{.ShortFnc=UiVk_FSetNumKeyVKeyCallBackShort, .ShortPar=BackSpaceChar, .LongFnc=UiVk_FSetNumKeyVKeyCallBackLong,.LongPar=BackSpaceChar,.KeyText=">>", .TextColor=UiVk_FSetNumCol, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_FSetNumKeyVKeyCallBackShort, .ShortPar=0x34, .KeyText="4", .TextColor=UiVk_FSetNumCol, .PressedTextColor=col_Keys_BndSel_pr, .KeyFont=UiVk_FSetNumFont},
		{.ShortFnc=UiVk_FSetNumKeyVKeyCallBackShort, .ShortPar=0x35, .KeyText="5", .TextColor=UiVk_FSetNumCol, .PressedTextColor=col_Keys_BndSel_pr, .KeyFont=UiVk_FSetNumFont},
		{.ShortFnc=UiVk_FSetNumKeyVKeyCallBackShort, .ShortPar=0x36, .KeyText="6", .TextColor=UiVk_FSetNumCol, .PressedTextColor=col_Keys_BndSel_pr, .KeyFont=UiVk_FSetNumFont},
		{.ShortFnc=UiVk_FSetNumKeyVKeyCallBackShort, .ShortPar=1000, .KeyText="000", .TextColor=UiVk_FSetNumCol, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_FSetNumKeyVKeyCallBackShort, .ShortPar=EscChar, .KeyText="CLOSE", .TextColor=RGB(0xff,0xe0,0x00), .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_FSetNumKeyVKeyCallBackShort, .ShortPar=0x37, .KeyText="7", .TextColor=UiVk_FSetNumCol, .PressedTextColor=col_Keys_BndSel_pr, .KeyFont=UiVk_FSetNumFont},
		{.ShortFnc=UiVk_FSetNumKeyVKeyCallBackShort, .ShortPar=0x38, .KeyText="8", .TextColor=UiVk_FSetNumCol, .PressedTextColor=col_Keys_BndSel_pr, .KeyFont=UiVk_FSetNumFont},
		{.ShortFnc=UiVk_FSetNumKeyVKeyCallBackShort, .ShortPar=0x39, .KeyText="9", .TextColor=UiVk_FSetNumCol, .PressedTextColor=col_Keys_BndSel_pr, .KeyFont=UiVk_FSetNumFont},
		{.ShortFnc=UiVk_FSetNumKeyVKeyCallBackShort, .ShortPar=0x30, .KeyText="0", .TextColor=UiVk_FSetNumCol, .PressedTextColor=col_Keys_BndSel_pr, .KeyFont=UiVk_FSetNumFont},
		{.ShortFnc=UiVk_FSetNumKeyVKeyCallBackShort, .ShortPar=0x0d, .KeyText="OK", .TextColor=RGB(0xc0,0xff,0xc0), .PressedTextColor=col_Keys_BndSel_pr},
};

const VKeypad Keypad_BndFreqSet480x320={
	.NumberOfKeys=15,
	.Rows=3,
	.Columns=5,
	.Keys=Keys_BndFreqSet,
	.KeyWidth=60,
	.KeyHeight=36,
	.KeySpacing=8,
	.Backgr_Wnlarge=4,
	.Backgr_Hnlarge=4,
	.VKeyStateCallBack=UiVk_BndFreqSetVKeyInitTypeDraw,
	.YtopMargin=38,
	.RedrawFunct=UiVk_RedrawBndFreqSetVirtualKeys
};

/** @brief 重绘直接频率输入虚拟键盘。 */
void UiVk_RedrawBndFreqSetVirtualKeys()
{
	if(ts.VirtualKeysShown_flag)
	{
			UiVk_prevFreqEditTextCntr=UiVk_FreqEditTextCntr;
			UiVk_DrawVKeypad();
	}
}


/** @brief 显示或隐藏直接频率输入虚拟键盘。 */
void UiVk_BndFreqSetVirtualKeys()
{
	if(ts.VirtualKeysShown_flag && (ts.VirtualKeyPad==&Keypad_BndFreqSet480x320))
	{
		ts.VirtualKeysShown_flag=false;
		UiSpectrum_Init();
	}
	else
	{
		if(disp_resolution==RESOLUTION_480_320)
			ts.VirtualKeyPad=&Keypad_BndFreqSet480x320;

		UiVk_FreqEditTextCntr=0;

		for(int i=0;i<UiVk_MaxFreqText;i++)
		{
			UiVk_FreqEditText[i]=0;
		}
		UiVk_prevFreqEditTextCntr=0xff;

		UiSpectrum_Clear();
		ts.VirtualKeysShown_flag=true;	//必须在 UiSpectrum_Clear 之后设置，因为该函数会清除此标志
		UiVk_DrawBackGround();
		UiVk_RedrawBndFreqSetVirtualKeys();
	}
}
//波段选择虚拟键盘结束==========================================================

//调制方式选择虚拟键盘========================================================
/** @brief 处理调制方式选择按键的短按回调。 */
static void UiVk_ModSelVKeyCallBackShort(uint8_t KeyNum, uint32_t param)
{
	if(UiVk_KeyState[KeyNum]!=Vbtn_State_Disabled)
	{
		uint8_t param2nd=(param>>8)&0xff;
		uint8_t param3rd=(param>>16)&0xff;

		switch(param&0xff)
		{
		case DEMOD_CW:
			ts.cw_lsb=param2nd;
			break;
		case DEMOD_SAM:
			ads.sam_sideband = param2nd;
			break;
		case DEMOD_DIGI:
			ts.digi_lsb=param2nd;
			ts.digital_mode=param3rd;
			break;
		}

		UiDriver_SetDemodMode(param&0xff);
		UiVk_DrawVKeypad();
	}
}

/** @brief 切换 CW 模式的启用状态。 */
static void UiVk_ModSelVKeyToggleCW(uint8_t KeyNum, uint32_t param)
{
	ts.demod_mode_disable^=DEMOD_CW_DISABLE;
	ts.menu_var_changed = true;
	UiDriver_DisplayFButton_F1MenuExit();
	UiVk_DrawVKeypad();
}

/** @brief 切换 AM 模式的启用状态。 */
static void UiVk_ModSelVKeyToggleAM(uint8_t KeyNum, uint32_t param)
{
	ts.demod_mode_disable^=DEMOD_AM_DISABLE;
	ts.menu_var_changed = true;
	UiDriver_DisplayFButton_F1MenuExit();
	UiVk_DrawVKeypad();
}

/** @brief 切换数字模式的启用状态。 */
static void UiVk_ModSelVKeyToggleDIGI(uint8_t KeyNum, uint32_t param)
{
	ts.demod_mode_disable^=DEMOD_DIGI_DISABLE;
	ts.menu_var_changed = true;
	UiDriver_DisplayFButton_F1MenuExit();
	UiVk_DrawVKeypad();
}

/** @brief 切换 SAM 模式的启用状态。 */
static void UiVk_ModSelVKeyToggleSAM(uint8_t KeyNum, uint32_t param)
{
	ts.flags1^=FLAGS1_SAM_ENABLE;
	ts.menu_var_changed = true;
	UiDriver_DisplayFButton_F1MenuExit();
	UiVk_DrawVKeypad();
}

/** @brief 切换 FM 模式的启用状态。 */
static void UiVk_ModSelVKeyToggleFM(uint8_t KeyNum, uint32_t param)
{
	ts.flags2^=FLAGS2_FM_MODE_ENABLE;
	ts.menu_var_changed = true;
	UiDriver_DisplayFButton_F1MenuExit();
	UiVk_DrawVKeypad();
}

/** @brief 返回调制方式按键的绘制状态。 */
static uint8_t UiVk_ModSelVKeyInitTypeDraw(uint8_t KeyNum, uint32_t param)
{
	uint8_t Keystate=Vbtn_State_Normal;

	uint8_t param2nd=(param>>8)&0xff;
	uint8_t param3rd=(param>>16)&0xff;
	if((param&0xff) == ts.dmod_mode)
	{
		switch(param&0xff)
		{
		case DEMOD_CW:
			if(param2nd==ts.cw_lsb)
				Keystate=Vbtn_State_Pressed;
			break;
		case DEMOD_SAM:
			if((ads.sam_sideband == SAM_SIDEBAND_LSB) && (param2nd==1))
				Keystate=Vbtn_State_Pressed;
			if((ads.sam_sideband == SAM_SIDEBAND_USB) && (param2nd==2))
				Keystate=Vbtn_State_Pressed;
			if((ads.sam_sideband == SAM_SIDEBAND_BOTH) && (param2nd==0))
				Keystate=Vbtn_State_Pressed;
			break;
		case DEMOD_DIGI:
			if((ts.digital_mode==param3rd) &&(param2nd==ts.digi_lsb))
				Keystate=Vbtn_State_Pressed;
			break;
		default:
			Keystate=Vbtn_State_Pressed;
		}
	}

	switch(param&0xff)
	{
	case DEMOD_CW:
		if(ts.demod_mode_disable&DEMOD_CW_DISABLE)
			Keystate=Vbtn_State_Disabled;
		break;
	case DEMOD_AM:
		if(ts.demod_mode_disable&DEMOD_AM_DISABLE)
			Keystate=Vbtn_State_Disabled;
		break;
	case DEMOD_DIGI:
		if(ts.demod_mode_disable&DEMOD_DIGI_DISABLE)
			Keystate=Vbtn_State_Disabled;
		break;
	case DEMOD_FM:
		if(!(ts.flags2&FLAGS2_FM_MODE_ENABLE))		//TODO: 调制标志 FM 和 SAM 需要重构（移至 demod_mode_disable）
			Keystate=Vbtn_State_Disabled;
		break;
	case DEMOD_SAM:
		if(!(ts.flags1&FLAGS1_SAM_ENABLE))
			Keystate=Vbtn_State_Disabled;
		break;
	}


	return Keystate;
}

const VKey Keys_ModSel480x320[]={
		{.ShortFnc=UiVk_ModSelVKeyCallBackShort, .ShortPar=DEMOD_CW|(1<<8), .KeyText="CW-L", .LongFnc=UiVk_ModSelVKeyToggleCW,.TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_ModSelVKeyCallBackShort, .ShortPar=DEMOD_CW|(0<<8), .KeyText="CW-U", .LongFnc=UiVk_ModSelVKeyToggleCW,.TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_ModSelVKeyCallBackShort, .ShortPar=DEMOD_LSB,		.KeyText="LSB", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_ModSelVKeyCallBackShort, .ShortPar=DEMOD_USB,		.KeyText="USB", .TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_ModSelVKeyCallBackShort, .ShortPar=DEMOD_AM, 		.KeyText="AM", .LongFnc=UiVk_ModSelVKeyToggleAM,.TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_ModSelVKeyCallBackShort, .ShortPar=DEMOD_FM, 		.KeyText="FM", .LongFnc=UiVk_ModSelVKeyToggleFM,.TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_ModSelVKeyCallBackShort, .ShortPar=DEMOD_SAM|(0<<8),.KeyText="SAM", .LongFnc=UiVk_ModSelVKeyToggleSAM,.TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_ModSelVKeyCallBackShort, .ShortPar=DEMOD_SAM|(1<<8),.KeyText="SAM-L", .LongFnc=UiVk_ModSelVKeyToggleSAM,.TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_ModSelVKeyCallBackShort, .ShortPar=DEMOD_SAM|(2<<8),.KeyText="SAM-U", .LongFnc=UiVk_ModSelVKeyToggleSAM,.TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_ModSelVKeyCallBackShort, .ShortPar=DEMOD_DIGI|(1<<8)|(DigitalMode_RTTY<<16), .KeyText="DIGI\nRTTY-L", .LongFnc=UiVk_ModSelVKeyToggleDIGI,.TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_ModSelVKeyCallBackShort, .ShortPar=DEMOD_DIGI|(0<<8)|(DigitalMode_RTTY<<16), .KeyText="DIGI\nRTTY-U", .LongFnc=UiVk_ModSelVKeyToggleDIGI,.TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_ModSelVKeyCallBackShort, .ShortPar=DEMOD_DIGI|(1<<8)|(DigitalMode_BPSK<<16), .KeyText="DIGI\nBPSK-L", .LongFnc=UiVk_ModSelVKeyToggleDIGI,.TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_ModSelVKeyCallBackShort, .ShortPar=DEMOD_DIGI|(0<<8)|(DigitalMode_BPSK<<16), .KeyText="DIGI\nBPSK-U", .LongFnc=UiVk_ModSelVKeyToggleDIGI,.TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
#ifdef USE_FREEDV
		{.ShortFnc=UiVk_ModSelVKeyCallBackShort, .ShortPar=DEMOD_DIGI|(1<<8)|(DigitalMode_FreeDV<<16), .KeyText="DIGI\nFreeDV-L", .LongFnc=UiVk_ModSelVKeyToggleDIGI,.TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
		{.ShortFnc=UiVk_ModSelVKeyCallBackShort, .ShortPar=DEMOD_DIGI|(0<<8)|(DigitalMode_FreeDV<<16), .KeyText="DIGI\nFreeDV-U", .LongFnc=UiVk_ModSelVKeyToggleDIGI,.TextColor=col_Keys_BndSel_npr, .PressedTextColor=col_Keys_BndSel_pr},
#endif
};

const VKeypad Keypad_ModSel480x320={
#ifdef USE_FREEDV
	.NumberOfKeys=15,
#else
	.NumberOfKeys=13,
#endif
	.Rows=3,
	.Columns=5,
	.Keys=Keys_ModSel480x320,
	.KeyWidth=70,
	.KeyHeight=40,
	.KeySpacing=8,
	.Backgr_Wnlarge=4,
	.Backgr_Hnlarge=4,
	.VKeyStateCallBack=UiVk_ModSelVKeyInitTypeDraw,
	.RedrawFunct=UiVk_RedrawModSelVirtualKeys
};

/** @brief 重绘调制方式选择虚拟键盘。 */
void UiVk_RedrawModSelVirtualKeys()
{
	if((ts.VirtualKeysShown_flag) && (ts.VirtualKeyPad==&Keypad_ModSel480x320))
	{
			UiVk_prevFreqEditTextCntr=UiVk_FreqEditTextCntr;
			UiVk_DrawVKeypad();
	}
}

/** @brief 显示或隐藏调制方式选择虚拟键盘。 */
void UiVk_ModSelVirtualKeys()
{
	if(ts.VirtualKeysShown_flag && (ts.VirtualKeyPad==&Keypad_ModSel480x320))
	{
		ts.VirtualKeysShown_flag=false;
		UiSpectrum_Init();
	}
	else
	{
		if(disp_resolution==RESOLUTION_480_320)
			ts.VirtualKeyPad=&Keypad_ModSel480x320;

		UiSpectrum_Clear();
		ts.VirtualKeysShown_flag=true;	//必须在 UiSpectrum_Clear 之后设置，因为该函数会清除此标志
		UiVk_DrawBackGround();
		UiVk_RedrawModSelVirtualKeys();
	}
}
//调制方式选择虚拟键盘结束====================================================
