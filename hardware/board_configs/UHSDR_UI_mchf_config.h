/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **                   一款用于基于 STM32 的 SDR 收发器的强大固件                    **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  许可证:        GNU GPLv3                                                       **
 ************************************************************************************/

#ifndef __UHSDR_UI_MCHF_CONFIG_H
#define __UHSDR_UI_MCHF_CONFIG_H

#if defined(CORTEX_M4)
    #include "stm32f4xx.h"
    #include "core_cm4.h"
#else
    #error McHF boards support only CORTEX_M4 MCU!
#endif

// 将标记的元素放入 CCM 64k 扩展 RAM（不可用于 DMA）
#define __MCHF_SPECIALMEM __attribute__ ((section (".ccm")))

// 在基于 F4 的 mcHF 板卡上未使用（定义为空操作）
// 若使用，则将标记的元素放入可供外设 DMA 访问的内存区域
// 并设置正确的缓存策略
#define __UHSDR_DMAMEM

#ifndef TRX_NAME
    #define TRX_NAME "HF SDR "
#endif // TRX_NAME

#ifndef TRX_ID
    #define TRX_ID ""
#endif // TRX_ID

// 开机启动画面显示的型号名称（第二行，黄色大字）
#ifndef TRX_MODEL_NAME
    #define TRX_MODEL_NAME "6699 SDR"
#endif // TRX_MODEL_NAME

#ifndef TRX_HW_LIC
    #define TRX_HW_LIC ""
    #define TRX_HW_CREATOR ""
#endif

#define SI570_I2C               (&hi2c1)
#define SI5351A_I2C             (&hi2c1)
#define MCP_I2C                 (&hi2c1)

#define CODEC_I2C               (&hi2c2)
#define CODEC_ANA_I2C           (&hi2c2)
#define CODEC_IQ_I2C            (&hi2c2)

#define CODEC_NUM               (1)

// ---------------------------------------------------------------------------
// I/Q 硬件极性修正（0.63 板）
// 若 RX 路径上 I/Q 画反（交换）或某一通道反相，瀑布图会出现镜像、声音镜像/失真。
// 软件里交换 I/Q（或对单路取反）在数学上等效，可同时修正"交换"和"反相"两种情况。
//   0 = 不修正（硬件正确）
//   1 = 交换 RX 模拟路径的 I/Q（TX 路径不受影响）
// 注：USB 数字 IQ 输入(RX_IQ_DIGIQ/RX_IQ_DIG)不经过模拟混频器，不受此开关影响。
// ---------------------------------------------------------------------------
#ifndef IQ_HW_POLARITY_SWAP
#define IQ_HW_POLARITY_SWAP     0
#endif

#define SERIALEEPROM_I2C        (&hi2c2)


// -----------------------------------------------------------------------------
//               端口引脚分配               
// -----------------------------------------------------------------------------
// -----------------------------------------------------------------------------
// ----                         端口 A                                      ----
// -----------------------------------------------------------------------------
// 引脚 0
#define ENC_THREE_CH1           GPIO_PIN_0
#define ENC_THREE_CH1_PIO       GPIOA
// 引脚 1
#define ENC_THREE_CH2           GPIO_PIN_1
#define ENC_THREE_CH2_PIO       GPIOA
// 引脚 2
#define ADC3_FWD                GPIO_PIN_2
#define ADC3_FWD_PIO            GPIOA
// 引脚 3
#define ADC2_RET                GPIO_PIN_3
#define ADC2_RET_PIO            GPIOA
// 引脚 4
#ifdef MCHF_BOARD_0P5
#define TP_IRQ                  GPIO_PIN_14
#else
#define TP_IRQ                  GPIO_PIN_4
#endif
#define TP_IRQ_PIO              GPIOA

#define DAC0                    GPIO_PIN_4
#define DAC0_PIO                GPIOA
// 引脚 5
//#define DAC1                  GPIO_PIN_5
//#define DAC1_SOURCE               GPIO_PinSource5
//#define DAC1_PIO                  GPIOA
// 引脚 6
#define ADC1_PWR                GPIO_PIN_6
#define ADC1_PWR_PIO            GPIOA
// 引脚 7
#define BAND0                   GPIO_PIN_7
#define BAND0_PIO               GPIOA
// 引脚 8
#define BAND1                   GPIO_PIN_8
#define BAND1_PIO               GPIOA
// 引脚 9
#define DEBUG_PRINT             GPIO_PIN_9
#define DEBUG_PRINT_PIO         GPIOA

#ifdef MCHF_BOARD_0P5
#define TP_CS                   GPIO_PIN_13
#else
#define TP_CS                   GPIO_PIN_9
#endif
#define TP_CS_PIO               GPIOA
// 引脚 10
#define BAND2                   GPIO_PIN_10
#define BAND2_PIO               GPIOA
// 引脚 11
// USB DFU
//
// 引脚 12
// USB DFU
//
//
// 引脚 13
// SWDIO
// 引脚 14
// SWCLK
//
//
// 引脚 15
#define CODEC_I2S_WS            GPIO_PIN_15
#define CODEC_I2S_WS_PIO        GPIOA
//
// -----------------------------------------------------------------------------
// ----                         端口 B                                      ----
// -----------------------------------------------------------------------------
// 引脚 0（原 PB0，改为 PB3）
#define BUTTON_BNDM             GPIO_PIN_3
#define BUTTON_BNDM_PIO         GPIOB
// 引脚 1
#define TXRX_CNTR                GPIO_PIN_1
#define TXRX_CNTR_PIO            GPIOB
// 引脚 2（原 PB2，改为 PD14）
#define BUTTON_BNDP             GPIO_PIN_14
#define BUTTON_BNDP_PIO         GPIOD
// 引脚 3
//无实际功能，避让到PE5
#define BUTTON_M2               GPIO_PIN_5
#define BUTTON_M2_PIO           GPIOE
// 引脚 4
#define ENC_ONE_CH1             GPIO_PIN_4
#define ENC_ONE_CH1_PIO         GPIOB
// 引脚 5
#define ENC_ONE_CH2             GPIO_PIN_5
#define ENC_ONE_CH2_PIO         GPIOB
// 引脚 6
#define I2C1_SCL_PIN            GPIO_PIN_6
#define I2C1_SCL_GPIO           GPIOB
// 引脚 7
#define I2C1_SDA_PIN            GPIO_PIN_7
#define I2C1_SDA_GPIO           GPIOB
// 引脚 8 （原 PB8，改为 PB0）
#define BUTTON_G2               GPIO_PIN_0
#define BUTTON_G2_PIO           GPIOB
// 引脚 9
#define GREEN_LED               GPIO_PIN_9
#define GREEN_LED_PIO           GPIOB
// 引脚 10
#define I2C2_SCL_PIN            GPIO_PIN_10
#define I2C2_SCL_GPIO           GPIOB
// 引脚 11
#define I2C2_SDA_PIN            GPIO_PIN_11
#define I2C2_SDA_GPIO           GPIOB
// 引脚 12
#define RED_LED                 GPIO_PIN_12
#define RED_LED_PIO             GPIOB
// 引脚 13
#define LCD_SCK                 GPIO_PIN_13
#define LCD_SCK_PIO             GPIOB
// 引脚 14
// USB HOST
//
// 引脚 15
// USB HOST
//
//
// -----------------------------------------------------------------------------
// ----                         端口 C                                      ----
// -----------------------------------------------------------------------------
// 引脚 0
#define BUTTON_G4               GPIO_PIN_0
#define BUTTON_G4_PIO           GPIOC
// 引脚 1
//无实际功能，避让到PE5
#define BUTTON_M3               GPIO_PIN_5
#define BUTTON_M3_PIO           GPIOE
// 引脚 2
#define LCD_MISO                GPIO_PIN_2
#define LCD_MISO_PIO            GPIOC
// 引脚 3
#define LCD_MOSI                GPIO_PIN_3
#define LCD_MOSI_PIO            GPIOC
// 引脚 4
#define BUTTON_STEPM            GPIO_PIN_4
#define BUTTON_STEPM_PIO        GPIOC
// 引脚 5
#define BUTTON_STEPP            GPIO_PIN_5
#define BUTTON_STEPP_PIO        GPIOC
// 引脚 6
#define FREQ_ENC_CH1            GPIO_PIN_6
#define FREQ_ENC_CH1_PIO        GPIOC
// 引脚 7
#define FREQ_ENC_CH2            GPIO_PIN_7
#define FREQ_ENC_CH2_PIO        GPIOC
// 引脚 8
#define POWER_DOWN              GPIO_PIN_8
#define POWER_DOWN_PIO          GPIOC
// 引脚 9
#define CODEC_CLOCK             GPIO_PIN_9
#define CODEC_CLOCK_PIO         GPIOC
// 引脚 10
#define CODEC_I2S_SCK           GPIO_PIN_10
#define CODEC_I2S_SCK_PIO       GPIOC
// 引脚 11
#define CODEC_I2S_SDI           GPIO_PIN_11
#define CODEC_I2S_SDI_PIO       GPIOC
// 引脚 12
#define CODEC_I2S_SDO           GPIO_PIN_12
#define CODEC_I2S_SDO_PIO       GPIOC
// 引脚 13
#define BUTTON_PWR              GPIO_PIN_13
#define BUTTON_PWR_PIO          GPIOC
// 引脚 14
#define BUTTON_M1               GPIO_PIN_14
#define BUTTON_M1_PIO           GPIOC
// 引脚 15
#define BUTTON_F3               GPIO_PIN_15
#define BUTTON_F3_PIO           GPIOC
//无实际功能，避让到PE5
#define BUTTON_M1_RTC           GPIO_PIN_5
#define BUTTON_M1_PIO_RTC       GPIOE
// 引脚 15
#define BUTTON_F3_RTC           GPIO_PIN_15
#define BUTTON_F3_PIO_RTC       GPIOD

//
// -----------------------------------------------------------------------------
// ----                         端口 D                                      ----
// -----------------------------------------------------------------------------
// 引脚 0
#define LCD_D2                  GPIO_PIN_0
#define LCD_D2_PIO              GPIOD
// 引脚 1
#define LCD_D3                  GPIO_PIN_1
#define LCD_D3_PIO              GPIOD
// 引脚 2
#define LCD_BACKLIGHT           GPIO_PIN_2
#define LCD_BACKLIGHT_PIO       GPIOD
// 引脚 3
#define LCD_RESET               GPIO_PIN_3
#define LCD_RESET_PIO           GPIOD
// 引脚 4
#define LCD_RD                  GPIO_PIN_4
#define LCD_RD_PIO              GPIOD
// 引脚 5
#define LCD_WR                  GPIO_PIN_5
#define LCD_WR_PIO              GPIOD
// 引脚 6
#define BUTTON_F1               GPIO_PIN_6
#define BUTTON_F1_PIO           GPIOD
// 引脚 7
#define LCD_CSA                 GPIO_PIN_7
#define LCD_CSA_PIO             GPIOD
// 引脚 8
#define LCD_D15                 GPIO_PIN_8
#define LCD_D15_PIO             GPIOD
// 引脚 9
#define LCD_D16                 GPIO_PIN_9
#define LCD_D16_PIO             GPIOD
// 引脚 10
#define LCD_D17                 GPIO_PIN_10
#define LCD_D17_PIO             GPIOD
// 引脚 11
#define LCD_RS                  GPIO_PIN_11
#define LCD_RS_PIO              GPIOD
// 引脚 12
#define ENC_TWO_CH1             GPIO_PIN_12
#define ENC_TWO_CH1_PIO         GPIOD
// 引脚 13
#define ENC_TWO_CH2             GPIO_PIN_13
#define ENC_TWO_CH2_PIO         GPIOD
// 引脚 14
#define LCD_D0                  GPIO_PIN_14
#define LCD_D0_PIO              GPIOD
// 引脚 15
#define LCD_D1                  GPIO_PIN_15
#define LCD_D1_PIO              GPIOD
//
// -----------------------------------------------------------------------------
// ----                         端口 E                                      ----
// -----------------------------------------------------------------------------
// 引脚 0
#define PADDLE_DAH              GPIO_PIN_0
#define PADDLE_DAH_PIO          GPIOE
// 引脚 1
#define PADDLE_DIT              GPIO_PIN_1
#define PADDLE_DIT_PIO          GPIOE
// 附加 DIT 输入：PB8 与 PE1 并联，任一引脚接地都视为按下 DIT
#define PADDLE_DIT2             GPIO_PIN_8
#define PADDLE_DIT2_PIO         GPIOB
// 引脚 2
#define BUTTON_F2               GPIO_PIN_2
#define BUTTON_F2_PIO           GPIOE
// 引脚 3
#define BUTTON_F4               GPIO_PIN_3
#define BUTTON_F4_PIO           GPIOE
// 引脚 4
#define BUTTON_G3               GPIO_PIN_4
#define BUTTON_G3_PIO           GPIOE
// 引脚 14（原 PE5，改为 PC1）
#define BUTTON_F5               GPIO_PIN_1
#define BUTTON_F5_PIO           GPIOC
// 引脚 6
#define BUTTON_G1               GPIO_PIN_6
#define BUTTON_G1_PIO           GPIOE
// 引脚 7
#define LCD_D4                  GPIO_PIN_7
#define LCD_D4_PIO              GPIOE
// 引脚 8
#define LCD_D5                  GPIO_PIN_8
#define LCD_D5_PIO              GPIOE
// 引脚 9
#define LCD_D6                  GPIO_PIN_9
#define LCD_D6_PIO              GPIOE
// 引脚 10
#define LCD_D7                  GPIO_PIN_10
#define LCD_D7_PIO              GPIOE
// 引脚 11
#define LCD_D10                 GPIO_PIN_11
#define LCD_D10_PIO             GPIOE
// 引脚 12
#define LCD_D11                 GPIO_PIN_12
#define LCD_D11_PIO             GPIOE
// 引脚 13
#define LCD_D12                 GPIO_PIN_13
#define LCD_D12_PIO             GPIOE
// 引脚 14
#define LCD_D13                 GPIO_PIN_14
#define LCD_D13_PIO             GPIOE
// 引脚 15
#define LCD_D14                 GPIO_PIN_15
#define LCD_D14_PIO             GPIOE

#endif // __UHSDR_UI_MCHF_CONFIG_H