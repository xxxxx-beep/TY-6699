/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file uhsdr_display.h
 * @brief 显示屏的硬件属性(中立头,不允许依赖界面层)。
 *
 * 核心层(audio_filter、uhsdr_board、uhsdr_main)只需要知道"当前装的是哪种屏、
 * 是不是 SPI 接口"这类硬件事实。这些定义原来放在 drivers/ui/lcd/ui_lcd_hy28.h,
 * 导致核心层反向包含界面头。界面层可以包含本头;本头不得包含 drivers/ui/ 下
 * 任何文件。
 */
#ifndef UHSDR_DISPLAY_H
#define UHSDR_DISPLAY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "stm32f4xx_hal.h"

/** 支持的显示屏控制器型号。 */
typedef enum
{
    DISPLAY_NONE = 0,
    DISPLAY_HY28A_SPI,
    DISPLAY_HY28B_SPI,
    DISPLAY_HY28B_PARALLEL,
    DISPLAY_ILI9486_PARALLEL,
    DISPLAY_RPI_SPI,
    DISPLAY_HY32D_PARALLEL_SSD1289,
    DISPLAY_ST7789V_SPI,

    // keep this always at the end of the enum
    DISPLAY_NUM
} mchf_display_types_t;

/** 一条 LCD 寄存器初始化项。 */
typedef struct
{
    uint16_t reg;
    uint16_t val;
} RegisterValue_t;

/** 一组 LCD 寄存器初始化项。 */
typedef struct RegisterValueSetInfo_s
{
    const RegisterValue_t* addr;
    size_t size;
} RegisterValueSetInfo_t;

/**
 * @brief 当前显示屏的硬件属性。
 *
 * 只包含核心层也可能读取的字段;界面层需要的额外信息(如显示名、函数表)
 * 由界面自己维护或放在 uhsdr_display_info_t 中。
 */
typedef struct
{
    uint8_t display_type;           // 显示屏类型的存在性/标识
    uint16_t DeviceCode;            // LCD 标识码
    bool use_spi;
    int16_t lcd_cs;
    uint16_t MAX_X;
    uint16_t MAX_Y;
    GPIO_TypeDef* lcd_cs_pio;
    const RegisterValueSetInfo_t* reg_info;
    void (*SetActiveWindow) (uint16_t XLeft, uint16_t XRight, uint16_t YTop, uint16_t YBottom);
    void (*SetCursorA)( unsigned short Xpos, unsigned short Ypos );
    void (*WriteRAM_Prepare) (void);
    void (*WriteDataSpiStart_Prepare)(void);
    void (*WriteIndexSpi_Prepare)(void);
    void (*WriteReg)(unsigned short LCD_Reg, unsigned short LCD_RegValue);
    uint16_t (*ReadReg)( uint16_t LCD_Reg);
    void (*DrawStraightLine)(uint16_t x, uint16_t y, uint16_t Length, uint8_t Direction,uint16_t color);
    void (*DrawFullRect)(uint16_t Xpos, uint16_t Ypos, uint16_t Height, uint16_t Width ,uint16_t color);
    void (*DrawColorPoint)(uint16_t Xpos, uint16_t Ypos, uint16_t point);
} mchf_display_t;

extern mchf_display_t mchf_display;

#endif /* UHSDR_DISPLAY_H */
