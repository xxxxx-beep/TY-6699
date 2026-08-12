/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **                    适用于基于 STM32 的 SDR 收发器的强大固件                     **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  许可证:        GNU GPLv3                                                       **
 ************************************************************************************/
#ifndef __UHSDR_KEYPAD_H
#define __UHSDR_KEYPAD_H

// 逻辑按钮定义
enum
{
    BUTTON_M2_PRESSED = 0,  // 0
    BUTTON_G3_PRESSED,  	// 1
    BUTTON_G2_PRESSED,  	// 2
    BUTTON_BNDM_PRESSED,    // 3
    BUTTON_G4_PRESSED,  	// 4
    BUTTON_M3_PRESSED,  	// 5
    BUTTON_STEPM_PRESSED,   // 6
    BUTTON_STEPP_PRESSED,   // 7
    BUTTON_M1_PRESSED,  	// 8
    BUTTON_F3_PRESSED,  	// 9 - 按下与释放在 UiDriverProcessFunctionKeyClick() 中处理
    BUTTON_F1_PRESSED,  	// 10 - 按下与释放在 UiDriverProcessFunctionKeyClick() 中处理
    BUTTON_F2_PRESSED,  	// 11 - 按下与释放在 UiDriverProcessFunctionKeyClick() 中处理
    BUTTON_F4_PRESSED,  	// 12 - 按下与释放在 UiDriverProcessFunctionKeyClick() 中处理
    BUTTON_BNDP_PRESSED,    // 13
    BUTTON_F5_PRESSED,  	// 14 - 按下与释放在 UiDriverProcessFunctionKeyClick() 中处理
    BUTTON_G1_PRESSED,  	// 15
    BUTTON_PWR_PRESSED,   // 16 - 用于按下与释放
    TOUCHSCREEN_ACTIVE, 	// 17 - 触摸屏被触摸,必须是 BUTTON_NUM 之前的最后一个条目,
#ifdef UI_BRD_OVI40
    BUTTON_F6_PRESSED,      // 我们多了一个功能按钮
    BUTTON_E1_PRESSED,      // 编码器 1 单击
    BUTTON_E2_PRESSED,      // 编码器 1 单击
    BUTTON_E3_PRESSED,      // 编码器 1 单击
    BUTTON_E4_PRESSED,      // 编码器 1 单击
    BUTTON_L1_PRESSED,		// 又多了一个功能按钮
#endif
    //      初始化代码依赖于此
    BUTTON_NUM, // 我们定义了多少个按钮
    BUTTON_NOP // 用于无功能的按钮
};

void        Keypad_KeypadInit(void);

#ifdef UI_BRD_MCHF
// 此函数仅在带 RTC 的 MCHF 上调用,因为按键布局不同
void        Keypad_SetLayoutRTC_MCHF(void);
#endif

bool        Keypad_IsButtonPressed( uint32_t button_num );
bool        Keypad_IsAnyButtonPressed(void);
bool        Keypad_IsKeyPressed( uint32_t key_num );
bool        Keypad_IsAnyKeyPressed(void);

void        Keypad_Scan(void);

uint32_t    Keypad_KeyStates(void);
uint32_t    Keypad_ButtonStates(void);
const char* Keypad_GetLabelOfButton( uint32_t id_button );

#endif
