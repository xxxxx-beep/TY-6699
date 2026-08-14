/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               mcHF QRP Transceiver                              **
**                             K Atanassov - M0NKA 2014                            **
**                                                                                 **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  File name:                                                                     **
**  Description:                                                                   **
**  Last Modified:                                                                 **
**  Licence:		GNU GPLv3                                                      **
************************************************************************************/

#ifndef __UI_LCD_HY28_H
#define __UI_LCD_HY28_H

#include "uhsdr_types.h"
#include "stm32f4xx_hal.h"


#define RGB(red,green,blue)(uint16_t)(((red>>3)<<11)|((green>>2)<<5)|(blue>> 3))

// 颜色定义，参考 http://www.color-hex.com/
// 选择新颜色并在此声明
//
#define White          		0xFFFF
#define Black          		0x0000
#define Grey           		RGB(0xb8,0xbc,0xa8)	//=0xBDF5
#define Blue           		RGB(0x50,0x50,0xFF)	// 更亮的蓝色	//原始值 - 0x001F =#0000FF
#define Blue2           	0x051F				// =#00A0FF
#define Red            		RGB(0xFF,0x38,0x38)	// 更亮（更易看清）的红色	//原始值 0xF800 =#FF0000
#define	Red2				RGB(0xFF,0x80,0x80)	// 更“亮”的红色（接近粉色）
#define Red3				RGB(0xFF,0xC0,0xC0) // 粉红色、淡红色
#define Magenta        		RGB(0xFF,0x30,0xFF)	// 更亮的洋红色	//原始值 0xF81F =#FF00FF
#define Green          		0x07E0				// =#00FF00
#define Cyan           		0x7FFF
#define Yellow          	RGB(0xFF,0xFF,0x20)	// 更偏黄且更亮	//原始值 - 0xFFE0 =#FFFF00

#define Orange				RGB(0xFF,0xA8,0x20)	// 更偏橙且更亮	//原始值 - RGB(0xF6,0xA0,0x1A)
#define Cream				RGB(0xED,0xE7,0xD7)

#define Grey1				RGB(0x80,0x80,0x80)
#define Grey2				RGB(0xC0,0xC0,0xC0)
#define Grey3				RGB(0xA6,0xA8,0xAD)
#define Grey4				RGB(0x40,0x40,0x40)
#define Grey5               RGB(0x60,0x60,0x60)
#define	Grey6				RGB(0x78,0x78,0x78)

#define	RX_Grey				RGB(0xb8,0xdb,0xa8)	// 略带绿色的灰色
#define TX_Grey				RGB(0xe8,0xad,0xa0)	// 略带红色的灰色（实际上更偏洋红）

#define SMALL_FONT_WIDTH            8
#define LARGE_FONT_WIDTH            16


#define LCD_DIR_HORIZONTAL	0x0000
#define LCD_DIR_VERTICAL	0x0001

#define GRADIENT_STEP			8

#define TOUCHSCREEN_NO_MIRROR_NOFLIP	0
#define TOUCHSCREEN_X_MIRROR_NOFLIP		1
#define TOUCHSCREEN_Y_MIRROR_NOFLIP		2
#define TOUCHSCREEN_XY_MIRROR_NOFLIP	3
#define TOUCHSCREEN_NO_MIRROR_FLIPXY	4
#define TOUCHSCREEN_X_MIRROR_FLIPXY		5
#define TOUCHSCREEN_Y_MIRROR_FLIPXY		6
#define TOUCHSCREEN_XY_MIRROR_FLIPXY	7


// ----------------------------------------------------------

typedef enum
{
    DISPLAY_NONE = 0,
    DISPLAY_HY28A_SPI,
    DISPLAY_HY28B_SPI,
    DISPLAY_HY28B_PARALLEL,
    DISPLAY_RA8875_SPI,
    DISPLAY_RA8875_PARALLEL,
    DISPLAY_ILI9486_PARALLEL,
    DISPLAY_RPI_SPI,
    DISPLAY_HY32D_PARALLEL_SSD1289,
    DISPLAY_ST7789V_SPI,

	// keep this always at the end of the enum
	DISPLAY_NUM
} mchf_display_types_t;

typedef struct  {
    uint16_t reg;
    uint16_t val;
} RegisterValue_t;

typedef struct  RegisterValueSetInfo_s {
    const RegisterValue_t* addr;
    size_t size;
} RegisterValueSetInfo_t;

#define REGVAL_DATA (0xffff) // 指示应使用 WriteData 写入该值，而不是 WriteReg
#define REGVAL_DELAY (0x0000) // 指示该值应作为毫秒延迟使用，而不是调用 WriteReg

typedef struct
{
    mchf_display_types_t display_type;
    const char* name;
    uint16_t (*ReadDisplayId)(void);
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
    GPIO_TypeDef* spi_cs_port;
    uint16_t      spi_cs_pin;
    uint16_t      is_spi:1;
    uint16_t      spi_speed:1;
} uhsdr_display_info_t;


typedef struct
{
    uint8_t display_type;           // 显示屏类型的存在性/标识
    uint16_t DeviceCode;      		// LCD 标识码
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

/** 获取指定显示屏类型的显示信息。 */
const uhsdr_display_info_t* UiLcdHy28_DisplayInfoGet(mchf_display_types_t display_type);

/** 使用指定颜色清空 LCD。 */
void 	UiLcdHy28_LcdClear(ushort Color);

/** 在指定位置打印文本并返回渲染宽度。 */
uint16_t UiLcdHy28_PrintText(uint16_t Xpos, uint16_t Ypos, const char *str,const uint32_t Color, const uint32_t bkColor, uchar font);
/** 在指定位置右对齐打印文本。 */
uint16_t UiLcdHy28_PrintTextRight(uint16_t Xpos, uint16_t Ypos, const char *str,const uint32_t Color, const uint32_t bkColor, uchar font);
/** 在边界框内居中打印文本。 */
uint16_t UiLcdHy28_PrintTextCentered(const uint16_t bbX,const uint16_t bbY,const uint16_t bbW,const char* txt,uint32_t clr_fg,uint32_t clr_bg,uint8_t font);

/** 返回文本字符串的像素宽度。 */
uint16_t UiLcdHy28_TextWidth(const char *str, uchar font);
/** 返回所选字体的像素高度。 */
uint16_t UiLcdHy28_TextHeight(uint8_t font);

/** 绘制直线。 */
void 	UiLcdHy28_DrawStraightLine(ushort Xpos, ushort Ypos, ushort Length, uchar Direction,ushort color);
/** 绘制两像素宽的直线。 */
void    UiLcdHy28_DrawStraightLineDouble(ushort Xpos, ushort Ypos, ushort Length, uchar Direction,ushort color);
/** 绘制三像素宽的直线。 */
void    UiLcdHy28_DrawStraightLineTriple(ushort Xpos, ushort Ypos, ushort Length, uchar Direction,ushort color);
/** 绘制带颜色渐变的水平线。 */
void 	UiLcdHy28_DrawHorizLineWithGrad(ushort Xpos, ushort Ypos, ushort Length,ushort gradient_start);

/** 绘制空心矩形。 */
void 	UiLcdHy28_DrawEmptyRect(ushort Xpos, ushort Ypos, ushort Height, ushort Width, ushort color);
/** 绘制底部按钮矩形。 */
void 	UiLcdHy28_DrawBottomButton(ushort Xpos, ushort Ypos, ushort Height, ushort Width,ushort color);
/** 绘制填充矩形。 */
void 	UiLcdHy28_DrawFullRect (ushort Xpos, ushort Ypos, ushort Height, ushort Width, ushort color);

/** 绘制一个彩色像素。 */
void 	UiLcdHy28_DrawColorPoint(ushort x, ushort y, ushort color);

/** 打开批量像素写入区域。 */
void    UiLcdHy28_BulkPixel_OpenWrite(ushort x, ushort width, ushort y, ushort height);
/** 关闭当前批量像素写入区域。 */
void    UiLcdHy28_BulkPixel_CloseWrite(void);
/** 在当前批量区域写入一个像素。 */
void 	UiLcdHy28_BulkPixel_Put(uint16_t pixel);
/** 在当前批量区域写入像素缓冲区。 */
void    UiLcdHy28_BulkPixel_PutBuffer(uint16_t* pixel_buffer, uint32_t len);
/** 刷新缓冲的批量像素数据。 */
void    UiLcdHy28_BulkPixel_BufferFlush(void);

/** 初始化 LCD 控制器。 */
uint8_t 	UiLcdHy28_Init(void);

/** 启用或禁用 LCD 背光。 */
void    UiLcdHy28_BacklightEnable(bool on);

typedef struct
{
    uint8_t state;

    uint16_t xraw;
    uint16_t yraw;
    int16_t xraw_m1;
    int16_t xraw_m2;
    int16_t yraw_m1;
    int16_t yraw_m2;
    int16_t focus_xprev;
    int16_t focus_yprev;
    //int32_t xraw_avgBuff;
    //int32_t yraw_avgBuff;
    int16_t hr_x;
    int16_t hr_y;
    uint16_t xraw_prev;
    uint16_t yraw_prev;
    int32_t cal[6];
    bool present;

} mchf_touchscreen_t;


#define TP_DATASETS_VALID		0x04   // 标记为有效所需的相同数据集数量
#define TP_DATASETS_WAIT		0x01   // 已接收第一个数据集
#define TP_DATASETS_PROCESSED	0xff
#define TP_DATASETS_NONE		0x00

extern mchf_touchscreen_t mchf_touchscreen;

/** 检测触摸屏按下事件。 */
void    UiLcdHy28_TouchscreenDetectPress(void);
/** 读取触摸屏坐标。 */
void 	UiLcdHy28_TouchscreenReadCoordinates(void);
/** 判断是否存在可处理的触摸屏坐标。 */
bool    UiLcdHy28_TouchscreenHasProcessableCoordinates(void);
/** 初始化触摸屏并设置镜像模式。 */
void    UiLcdHy28_TouchscreenInit(uint8_t mirror);


/*
// FIXME: 此处必须采用其他处理方式；当前无法始终读取
// uhsdr_board.h 中的配置，但由于依赖关系，无法在顶部包含该文件
#ifdef USE_DISP_480_320
    #define MAX_X  480
    #define MAX_Y  320
#elif defined(USE_DISP_800_480)
    #define MAX_X  800
    #define MAX_Y  480
#else
    #ifdef Simulate320_240_on_480_320
        #define MAX_X  480
        #define MAX_Y  320
    #else
        #define MAX_X  320
        #define MAX_Y  240
    #endif
#endif
*/
#endif
