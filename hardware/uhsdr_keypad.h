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
#ifdef UI_BRD_MCHF
    BUTTON_E4_SWITCH_PRESSED, // 6 - E4 编码器按键，MCHF 上复用原 Step- 的 PC4
#else
    BUTTON_STEPM_PRESSED,     // 6 - 其他 UI 板保持原 Step-
#endif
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

#ifdef UI_BRD_MCHF
/*
 * 兼容旧 UI 驱动：PC4 原先以 Step- 名称使用。新的 MCHF 输入层代码应使用
 * BUTTON_E4_SWITCH_PRESSED；待 UI 状态机迁移完成后可移除此别名。
 */
#define BUTTON_STEPM_PRESSED BUTTON_E4_SWITCH_PRESSED
#endif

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

/** @brief 自上次消费以来至少被按下过一次的按钮位图(说明见 uhsdr_keypad.c)。 */
uint32_t    Keypad_ButtonLatch(void);
/** @brief 清掉某个按钮的"按过"标记。 */
void        Keypad_ButtonLatchConsume( uint32_t button_num );

const char* Keypad_GetLabelOfButton( uint32_t id_button );

#endif
