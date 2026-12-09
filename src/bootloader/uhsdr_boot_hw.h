/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **              基于 STM32 的 SDR 收发信机的功能强大的固件                         **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  文件名:                                                                        **
 **  描述:                                                                          **
 **  最后修改:                                                                      **
 **  许可:		GNU GPLv3                                                            **
 ************************************************************************************/

#ifndef __MCHF_H
#define __MCHF_H

/* 头文件 ------------------------------------------------------------------*/
#include "uhsdr_board_config.h"
#include "uhsdr_board.h"
#include "gpio.h"

typedef enum
{
    LEDGREEN = 0,
    LEDRED = 1,
    PWR_HOLD = 2,
    BACKLIGHT = 3,
    TPCS_PIN = 4
} Led_TypeDef;

typedef enum
{
    BUTTON_BANDM = 0,
    BUTTON_POWER = 1,
    BUTTON_BANDP = 2
} Button_TypeDef;

typedef enum
{
    BUTTON_MODE_GPIO = 0,
    BUTTON_MODE_EXTI = 1
} ButtonMode_TypeDef;

#define LEDn                            5

#define LEDGREEN_PIN                    GPIO_PIN_9
#define LEDGREEN_GPIO_PORT              GPIOB

#define LEDRED_PIN                      GPIO_PIN_12
#define LEDRED_GPIO_PORT                GPIOB

#define POWER_ON_PIN                    GPIO_PIN_8
#define POWER_ON_GPIO_PORT              GPIOC

#define BACKLIGHT_ON_PIN                GPIO_PIN_2
#define BACKLIGHT_ON_GPIO_PORT          GPIOD


#define BUTTONn                         3

// Band- 在本板上是 PB3(见 UHSDR_UI_mchf_config.h 的 BUTTON_BNDM),
// 开机时按住它进入 U 盘升级模式,引导程序必须读取同一引脚。
// 注意:PB3 复位后默认为 JTDO/TRACESWO,配为 GPIO 输入后 SWO 跟踪不可用。
#define BANDM_BUTTON_PIN                GPIO_PIN_3
#define BANDM_BUTTON_GPIO_PORT          GPIOB
#define BANDM_BUTTON_EXTI_IRQn          EXTI3_IRQn

// Band+ 在本板上是 PD14(见 UHSDR_UI_mchf_config.h 的 BUTTON_BNDP),
// 开机时按住它进入板内软件 USB DFU 模式。
#define BANDP_BUTTON_PIN                GPIO_PIN_14
#define BANDP_BUTTON_GPIO_PORT          GPIOD
#define BANDP_BUTTON_EXTI_IRQn          EXTI15_10_IRQn

#if  defined(UI_BRD_MCHF)
#define POWER_BUTTON_PIN                GPIO_PIN_13
#define POWER_BUTTON_GPIO_PORT          GPIOC
#define POWER_BUTTON_EXTI_LINE          EXTI_Line0
#define POWER_BUTTON_EXTI_IRQn          EXTI0_IRQn
#elif  defined(UI_BRD_OVI40)
#define POWER_BUTTON_PIN                GPIO_PIN_2
#define POWER_BUTTON_GPIO_PORT          GPIOG
#define POWER_BUTTON_EXTI_LINE          EXTI_Line0
#define POWER_BUTTON_EXTI_IRQn          EXTI0_IRQn
#endif

/**
 * @brief 初始化指定的 LED/输出引脚为推挽输出模式
 *
 * @param Led 要初始化的 LED/输出引脚标识
 */
void mchfBl_LEDInit(Led_TypeDef Led);
/**
 * @brief 将指定引脚置为高电平
 *
 * @param Led 要操作的 LED/输出引脚标识
 */
void mchfBl_PinOn(Led_TypeDef Led);
/**
 * @brief 将指定引脚置为低电平
 *
 * @param Led 要操作的 LED/输出引脚标识
 */
void mchfBl_PinOff(Led_TypeDef Led);
/**
 * @brief 翻转指定引脚的输出电平
 *
 * @param Led 要操作的 LED/输出引脚标识
 */
void mchfBl_PinToggle(Led_TypeDef Led);
/**
 * @brief 初始化指定按键的 GPIO 引脚
 *
 * @param Button 要初始化的按键标识
 * @param Button_Mode 按键工作模式(GPIO 轮询模式或 EXTI 中断模式)
 */
void mchfBl_ButtonInit(Button_TypeDef Button, ButtonMode_TypeDef Button_Mode);
/**
 * @brief 获取指定按键的当前状态
 *
 * @param Button 要读取的按键标识
 * @return 按键电平状态(0 表示按下,1 表示松开)
 */
uint32_t mchfBl_ButtonGetState(Button_TypeDef Button);

/**
 * @brief 关闭整机电源
 *
 * 将电源保持引脚切换为输入模式以切断电源自锁,随后进入死循环。
 */
void mcHF_PowerOff(void);

/*
 * 仅翻转电源保持引脚,但不会停止程序执行
 */
/**
 * @brief 释放电源保持引脚(停止电源自锁)
 */
static inline void Bootloader_PowerHoldOff()
{
    mchfBl_PinOn(PWR_HOLD);
}

/**
 * @brief 置低电源保持引脚以维持电源自锁
 */
static inline void Bootloader_PowerHoldOn()
{
    mchfBl_PinOff(PWR_HOLD);
}


#endif   /* __MCHF_H 头文件保护宏 */
