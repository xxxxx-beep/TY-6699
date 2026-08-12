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
#ifndef __UHSDR_UI_OVI40_CONFIG_H
#define __UHSDR_UI_OVI40_CONFIG_H


#if defined(CORTEX_M7)
    #if defined(STM32H743xx)
        #include "stm32h7xx.h"
        #include "core_cm7.h"
    #elif defined(STM32F767xx)
        #include "stm32f7xx.h"
        #include "core_cm7.h"
    #else
        #error Not supported CORTEX_M7 MCU specified.
    #endif
#else
    #error OVI40 boards support only CORTEX_M7 MCU!
#endif //CORTEX_M7

// 在 OVI40 F7/H7 板卡上未使用（定义为空操作）
// 编译器按其默认规则放置标记的元素
#define __MCHF_SPECIALMEM

// 将标记的元素放入可供外设 DMA 访问的内存区域
// 并设置正确的缓存策略
#if defined(STM32H7)
    #define __UHSDR_DMAMEM __attribute__ ((section (".dmamem")))
#else
    #define __UHSDR_DMAMEM
#endif // STM32H7

#if defined(STM32H7)
    #define hdac hdac1
#endif // STM32H7

#define USE_TWO_CHANNEL_AUDIO
#define USE_HMC1023

#if defined(STM32F7)
    #ifndef TRX_NAME
        #define TRX_NAME "OVI40 F7"
    #endif
    #ifndef TRX_ID
        #define TRX_ID "40sdr"
    #endif
#elif defined(STM32H7)
    #ifndef TRX_NAME
        #define TRX_NAME "OVI40 H7"
    #endif
    #ifndef TRX_ID
        #define TRX_ID "ovi40"
    #endif
#endif

#ifndef TRX_HW_LIC
// #define TRX_HW_LIC "???"
// #define TRX_HW_CREATOR "???"
#endif // TRX_HW_LIC

#define SI570_I2C               (&hi2c1)
#define SI5351A_I2C             (&hi2c1)
#define MCP_I2C                 (&hi2c1)

#define CODEC_ANA_I2C               (&hi2c2)
#define CODEC_ANA_SAI               SAI1

#define CODEC_IQ_I2C                (&hi2c4)
#define CODEC_IQ_SAI                SAI2

#define CODEC_NUM               2

#define SERIALEEPROM_I2C            (&hi2c2)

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
#define XADC3_FWD                GPIO_PIN_2
#define XXADC3_FWD_PIO            GPIOA
// 引脚 3
#define ADC2_RET                GPIO_PIN_3
#define ADC2_RET_PIO            GPIOA
// 引脚 4
#define DAC_CH1                 GPIO_PIN_4
#define DAC_CH1_PIO             GPIOA
// 引脚 5
#define DAC_CH2                 GPIO_PIN_5
#define DAC_CH2_PIO             GPIOA
// 引脚 6
#define ADC1_PWR                GPIO_PIN_6
#define ADC1_PWR_PIO            GPIOA
// 引脚 7
// 引脚 8
#define BAND1                   GPIO_PIN_8
#define BAND1_PIO               GPIOA
// 引脚 9
#define TP_CS                   GPIO_PIN_9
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
#define BUTTON_F1               GPIO_PIN_15
#define BUTTON_F1_PIO           GPIOA
//
// -----------------------------------------------------------------------------
// ----                         端口 B                                      ----
// -----------------------------------------------------------------------------
// 引脚 0
#define BUTTON_BNDM             GPIO_PIN_0
#define BUTTON_BNDM_PIO         GPIOB
// 引脚 1
#define TXRX_CNTR                GPIO_PIN_1
#define TXRX_CNTR_PIO            GPIOB
// 引脚 2
#define BUTTON_BNDP             GPIO_PIN_2
#define BUTTON_BNDP_PIO         GPIOB
// 引脚 3
#define BUTTON_M2               GPIO_PIN_3
#define BUTTON_M2_PIO           GPIOB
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
// 引脚 8
#define BUTTON_G2               GPIO_PIN_8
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
#define XBUTTON_G4               GPIO_PIN_0
#define XBUTTON_G4_PIO           GPIOC
// 引脚 1
#define BUTTON_M3               GPIO_PIN_1
#define BUTTON_M3_PIO           GPIOC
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
#define IQ_CLOCK_DIV4_SIG             GPIO_PIN_9
#define IQ_CLOCK_DIV4_SIG_PIO         GPIOC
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
#define XBUTTON_PWR              GPIO_PIN_13
#define XBUTTON_PWR_PIO          GPIOC
// 引脚 14
#define XBUTTON_M1               GPIO_PIN_14
#define XBUTTON_M1_PIO           GPIOC
// 引脚 15
#define XBUTTON_F3               GPIO_PIN_15
#define XBUTTON_F3_PIO           GPIOC

// 引脚 15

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
#define XBUTTON_F1               GPIO_PIN_6
#define XBUTTON_F1_PIO           GPIOD
// 引脚 7
#define LCD_CSA                 GPIO_PIN_7
#define LCD_CSA_PIO             GPIOD
// 引脚 8
#define LCD_D13                 GPIO_PIN_8
#define LCD_D13_PIO             GPIOD
// 引脚 9
#define LCD_D14                 GPIO_PIN_9
#define LCD_D14_PIO             GPIOD
// 引脚 10
#define LCD_D15                 GPIO_PIN_10
#define LCD_D15_PIO             GPIOD
// 引脚 11
//SAI 接口：SAI2_SD_A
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
// 引脚 2
#define BUTTON_F2               GPIO_PIN_2
#define BUTTON_F2_PIO           GPIOE
// 引脚 3
#define BUTTON_F4               GPIO_PIN_3
#define BUTTON_F4_PIO           GPIOE
// 引脚 4
#define BUTTON_G3               GPIO_PIN_4
#define BUTTON_G3_PIO           GPIOE
// 引脚 5
#define BUTTON_F5               GPIO_PIN_5
#define BUTTON_F5_PIO           GPIOE
// 引脚 6
#define XBUTTON_G1               GPIO_PIN_6
#define XBUTTON_G1_PIO           GPIOE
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
#define LCD_D8                  GPIO_PIN_11
#define LCD_D8_PIO              GPIOE
// 引脚 12
#define LCD_D9                  GPIO_PIN_12
#define LCD_D9_PIO              GPIOE
// 引脚 13
#define LCD_D10                 GPIO_PIN_13
#define LCD_D10_PIO             GPIOE
// 引脚 14
#define LCD_D11                 GPIO_PIN_14
#define LCD_D11_PIO             GPIOE
// 引脚 15
#define LCD_D12                 GPIO_PIN_15
#define LCD_D12_PIO             GPIOE

// -----------------------------------------------------------------------------
// ----                         端口 F                                      ----
// -----------------------------------------------------------------------------
// 引脚 0
#define BUTTON_M1               GPIO_PIN_0
#define BUTTON_M1_PIO           GPIOF

// 引脚 1
// 引脚 2
#define ADC3_FWD                GPIO_PIN_3
#define ADC3_FWD_PIO            GPIOF
// 引脚 3
// 引脚 4
// 引脚 5
#define BUTTON_E2               GPIO_PIN_5
#define BUTTON_E2_PIO           GPIOF
// 引脚 6
// 引脚 7
// 引脚 8
// 引脚 9
// 引脚 10
#define BUTTON_E3               GPIO_PIN_10
#define BUTTON_E3_PIO           GPIOF
// 引脚 11
#define BUTTON_S19              GPIO_PIN_11
#define BUTTON_S19_PIO          GPIOF
// 引脚 12
#define BLUE_LED                GPIO_PIN_12
#define BLUE_LED_PIO            GPIOF
// 引脚 13
#define BUTTON_E1               GPIO_PIN_13
#define BUTTON_E1_PIO           GPIOF
// 引脚 14
// 引脚 15
#define BUTTON_F3               GPIO_PIN_15
#define BUTTON_F3_PIO           GPIOG

#define BUTTON_F3_RTC           GPIO_PIN_15
#define BUTTON_F3_PIO_RTC       GPIOG

// -----------------------------------------------------------------------------
// ----                         端口 G                                      ----
// -----------------------------------------------------------------------------
// 引脚 0
#define BAND0                   GPIO_PIN_0
#define BAND0_PIO               GPIOG
// 引脚 1
#define BAND3                   GPIO_PIN_1
#define BAND3_PIO               GPIOG
// 引脚 2
#define BUTTON_PWR              GPIO_PIN_2
#define BUTTON_PWR_PIO          GPIOG
// 引脚 3
#define LCD_RS                  GPIO_PIN_3
#define LCD_RS_PIO              GPIOG
// 引脚 4
#define TP_IRQ                  GPIO_PIN_4
#define TP_IRQ_PIO              GPIOG
// 引脚 5
#define AUDIO_PA_EN             GPIO_PIN_5
#define AUDIO_PA_EN_PIO         GPIOG
// 引脚 6
#define BUTTON_G1               GPIO_PIN_6
#define BUTTON_G1_PIO           GPIOG
// 引脚 7
#define BUTTON_E4               GPIO_PIN_7
#define BUTTON_E4_PIO           GPIOG
// 引脚 8
#define AUDIO_MIC_BIAS          GPIO_PIN_8
#define AUDIO_MIC_BIAS_PIO      GPIOG
// 引脚 9
// 引脚 10
// 引脚 11
#define BUTTON_G4               GPIO_PIN_11
#define BUTTON_G4_PIO           GPIOG
// 引脚 12
// 引脚 13
// 引脚 14
// 引脚 15

// 端口 H
// 引脚 1
#define BUTTON_S18              GPIO_PIN_1
#define BUTTON_S18_PIO          GPIOH

#endif // __UHSDR_UI_OVI40_CONFIG_H