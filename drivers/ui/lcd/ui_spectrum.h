/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
#ifndef __UI_SPECTRUM_H
#define __UI_SPECTRUM_H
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
**  Licence:      GNU GPLv3                                                      **
************************************************************************************/

#include "uhsdr_board.h"
#include "uhsdr_types.h"
#include "audio_driver.h"
#include "arm_const_structs.h"
#include "ui_lcd_layouts.h"

typedef struct
{
    UiArea_t full;
    UiArea_t draw;
    UiArea_t title;
    UiArea_t scope;
    UiArea_t graticule;
    UiArea_t wfall;
} SpectrumAreas_t;


/** 初始化频谱显示。 */
void UiSpectrum_Init(void);
/** 清除频谱显示。 */
void UiSpectrum_Clear(void);
/** 重绘频谱显示。 */
void UiSpectrum_Redraw(void);
/** 清除已存储的瀑布图数据。 */
void UiSpectrum_WaterfallClearData(void);
/** 计算滤波器带宽及其显示左侧位置。 */
void UiSpectrum_CalculateDisplayFilterBW(float32_t* width_pixel_, float32_t* left_filter_border_pos_);
/** 显示当前滤波器带宽。 */
void UiSpectrum_DisplayFilterBW(void);

/** 显示或隐藏 CW 捕获显示。 */
void UiSpectrum_InitCwSnapDisplay (bool visible);
/** 重置频谱处理和显示状态。 */
void UiSpectrum_ResetSpectrum(void);
/** 检查是否应使用新的网格位置。 */
uint16_t UiSprectrum_CheckNewGraticulePos(uint16_t new_y);

// 频谱显示的每格分贝设置
enum
{
    DB_DIV_UNUSED = 0,
    DB_DIV_5,
    DB_DIV_7,
    DB_DIV_10,
    DB_DIV_15,
    DB_DIV_20,
    S_1_DIV,
    S_2_DIV,
    S_3_DIV,
    SCOPE_SCALE_NUM
};

#define DB_DIV_ADJUST_MIN                   DB_DIV_5
#define DB_DIV_ADJUST_MAX                   S_3_DIV
#define DB_DIV_ADJUST_DEFAULT               DB_DIV_10


// 选择瀑布图调色板的枚举
enum
{
    WFALL_GRAY = 0,
    WFALL_HOT_COLD,
    WFALL_RAINBOW,
    WFALL_BLUE,
    WFALL_GRAY_INVERSE,
    WFALL_COLOR_NUM
};
//
#define WATERFALL_COLOR_MIN                 0
#define WATERFALL_COLOR_MAX                 (WFALL_COLOR_NUM-1)
#define WATERFALL_COLOR_DEFAULT             WFALL_GRAY
//
#define WATERFALL_STEP_SIZE_MIN             1
#define WATERFALL_STEP_SIZE_MAX             5
#define WATERFALL_STEP_SIZE_DEFAULT         2
//
#define WATERFALL_OFFSET_MIN                60
#define WATERFALL_OFFSET_MAX                140
#define WATERFALL_OFFSET_DEFAULT            100
//
#define WATERFALL_CONTRAST_MIN              10
#define WATERFALL_CONTRAST_MAX              225
#define WATERFALL_CONTRAST_DEFAULT          120
//
#define WATERFALL_SPEED_MIN                 0
#define WATERFALL_SPEED_MAX                 30
#define WATERFALL_SPEED_DEFAULT 10
//
#define WATERFALL_NOSIG_ADJUST_MIN          10
#define WATERFALL_NOSIG_ADJUST_MAX          30
#define WATERFALL_NOSIG_ADJUST_DEFAULT      20

//
#define WATERFALL_SPEED_WARN        1//5
#define WATERFALL_SPEED_WARN1       3//9
//
// 瀑布图尺寸设置常量
//
enum
{
    SPECTRUM_NORMAL=0,
    SPECTRUM_BIG
};

enum
{
    FFT_WINDOW_RECTANGULAR=0,
    FFT_WINDOW_COSINE,
    FFT_WINDOW_BARTLETT,
    FFT_WINDOW_WELCH,
    FFT_WINDOW_HANN,
    FFT_WINDOW_HAMMING,
    FFT_WINDOW_BLACKMAN,
    FFT_WINDOW_NUTTALL,
    FFT_WINDOW_MAX
};

enum
{
	Redraw_SCOPE=1,
	Redraw_WATERFALL=2
};


//#define FFT_WINDOW_DEFAULT                  FFT_WINDOW_BLACKMAN

#define SPECTRUM_SIZE_DEFAULT               SPECTRUM_BIG   // RS-918: 频谱显示默认大尺寸


// 频谱范围工作常量

#define SPECTRUM_SCOPE_SPEED_MIN			0	// 频谱范围速度最小值
#define SPECTRUM_SCOPE_SPEED_MAX			30	// 频谱范围速度最大值
#define SPECTRUM_SCOPE_SPEED_DEFAULT		5
//
#define SPECTRUM_FILTER_MIN			1	// 最小滤波器设置
#define	SPECTRUM_FILTER_MAX			20	// 最大滤波器设置
#define SPECTRUM_FILTER_DEFAULT		4	// 默认滤波器设置
//
#define	SPECTRUM_SCOPE_AGC_MIN				1	// 频谱范围 AGC 速率设置最小值
#define	SPECTRUM_SCOPE_AGC_MAX				50	// 频谱范围 AGC 速率设置最大值
#define	SPECTRUM_SCOPE_AGC_DEFAULT			25	// 频谱范围 AGC 速率默认设置
//
#define SPECTRUM_SCOPE_NOSIG_ADJUST_MIN		10
#define SPECTRUM_SCOPE_NOSIG_ADJUST_MAX		30
#define	SPECTRUM_SCOPE_NOSIG_ADJUST_DEFAULT		20


#define	SPECTRUM_AGC_SCALING				25	// 屏幕频谱 AGC 调节值的缩放因子

#define	SCOPE_PREAMP_GAIN					1000//200	// FFT 前的放大倍数，用于克服数学噪声底

#define INIT_SPEC_AGC_LEVEL					-80	// 频谱/瀑布图显示的 AGC 初始偏移

#define	NUMBER_WATERFALL_COLOURS			64		// 瀑布图调色板中的颜色数量


#ifdef USE_DISP_320_240
    #define WATERFALL_MAX_LINES WATERFALL_MAX_SIZE
#endif


// FIXME：这是临时方案
// 该值需要不小于最长的频谱范围宽度（适用于多种分辨率）
// 按分辨率从高到低排列

// 320x240：频谱缓冲区宽度上限
#define SPECTRUM_WIDTH_MAX 480

// 频谱显示
typedef struct SpectrumDisplay
{
#if !defined(UHSDR_LVGL_UI)
    /*
     * 下面这几块是整个固件里最大的一坨静态 RAM(合计约 34 KB,链接时被
     * __MCHF_SPECIALMEM 放进 CCM 段):FFT 环形缓冲 4 KB、IQ 样本 4 KB、
     * 幅值与平均各 2 KB、瀑布图环形缓冲 20 KB。
     *
     * UHSDR_LVGL_UI 打开时频谱引擎整体不参与编译(ui_spectrum.c 被移出构建,
     * 由 ui_spectrum_parked.c 顶上),这些数组随之消失 —— 这就是"释放老界面
     * 占用的 RAM"里最主要的那一笔。结构体里剩下的标量仍然保留,因为菜单和
     * ui_driver.c 还要读 sd.magnify / sd.Slayout 之类的字段。
     *
     * P4 用 LVGL 重做频谱时,这几块缓冲会以画布的形式重新出现。
     */
    // 采样缓冲区
    float32_t   FFT_RingBuffer[FFT_IQ_BUFF_LEN];
    float32_t   FFT_Samples[FFT_IQ_BUFF_LEN];
    float32_t   FFT_MagData[SPEC_BUFF_LEN];
    float32_t   FFT_AVGData[SPEC_BUFF_LEN];     // IIR 低通滤波后的 FFT 缓冲区数据
    // 频谱像素数据
    uint16_t    Old_PosData[SPECTRUM_WIDTH_MAX];
#endif

    // 已存储 FFT 的中心频率。4 字节,而且 audio_driver.c 在频谱下线后仍会写它,
    // 所以留在结构体里,不跟上面那几块大缓冲一起关掉。
    uint32_t    FFT_frequency;

    uint32_t   samp_ptr;
    // 当前数据指针
    volatile bool    reading_ringbuffer;
    // 如果用户层代码需要读取环形缓冲区，只需设置此标志，音频驱动将停止写入缓冲区。
    // 这会丢失一些采样，但应该不会造成问题。
    // 如果不希望如此，则需要为环形缓冲区增加少量额外空间（一个音频驱动采样块），
    // 这样在读取时就有足够空间写入数据。


    // x 轴垂直网格线的地址
    ushort  vert_grid_id[SPECTRUM_SCOPE_GRID_VERT_COUNT-1];
    uint16_t vert_grid; // x 轴垂直网格线之间的距离

    // x 轴水平网格线的地址
    ushort  horz_grid_id[16];
    uint8_t upper_horiz_gridline;  // 使用的网格线数量

    // 状态机当前状态
    uchar   state;

    // 初始化完成标志
    uchar   enabled;

    // 频谱显示 AGC 使用的变量
    uint8_t   magnify;          // 2^magnify == 缩放倍数，最大为 5

    uint16_t    spec_len;
    uint16_t    fft_iq_len;
    const arm_cfft_instance_f32 * cfft_instance;

    float   display_offset;     // 频谱范围的“垂直”偏移，瀑布图的增益调节
    float   agc_rate;           // 频谱显示的 AGC 速率
    float   db_scale;           // 每格分贝的缩放因子

    ushort  wfall_line_update;  // 用于设置瀑布图每次更新的行数
    float   wfall_contrast;     // 用于调节瀑布图对比度

    uint16_t waterfall_colours[NUMBER_WATERFALL_COLOURS+1];  // 瀑布图数据的颜色调色板
    // uint8_t (*waterfall)[SPECTRUM_WIDTH];
    uint8_t repeatWaterfallLine;                // 瀑布图数组数据行数不足时的行重复计数
#if !defined(UHSDR_LVGL_UI)
    // uint8_t  waterfall[WATERFALL_MAX_LINES*SPECTRUM_WIDTH];
    uint8_t  waterfall[(WATERFALL_HEIGHT+10)*256];    // 用于存储瀑布图数据的环形缓冲区；扩展瀑布图时记得增大此值
    uint32_t waterfall_frequencies[(WATERFALL_HEIGHT+10)]; // 预留的频率存储空间；每行存储其中心频率
#endif
    //uint8_t wfall_DrawDirection;
    uint32_t wfall_line;        // 瀑布图数据当前行的指针
    uint32_t wfall_size;        // 瀑布图数据的垂直尺寸（存储的 FFT 结果数量）
    //uint16_t wfall_disp_lines;
    uint32_t wfall_ystart;

    uint32_t scope_size;
    uint32_t scope_ystart;

    float32_t hz_per_pixel;        // 频谱中每个像素对应的赫兹数
    float32_t rx_carrier_pos;      // 当前接收频率载波的位置（像素）
    float32_t marker_offset[SPECTRUM_MAX_MARKER];   // 当前发射频率载波相对接收载波的偏移（像素）

    float32_t marker_pos[SPECTRUM_MAX_MARKER];      // 当前发射频率载波的位置（像素）
    uint16_t  marker_line_pos_prev[SPECTRUM_MAX_MARKER]; // 屏幕坐标中载波线的上一次 x 轴位置，0xffff 表示在屏幕外
    uint16_t  marker_num; // 当前标记线数量
    uint16_t  marker_num_prev; // 上一次标记线数量

    uint32_t   scope_centre_grid_colour_active;    // 频谱范围中心网格线的活动颜色
    uint32_t   scope_grid_colour_active;   // 频谱范围网格的活动颜色

    uint16_t old_left_filter_border_pos;
    uint16_t old_right_filter_border_pos;
    uint8_t RedrawType;
    SpectrumAreas_t* Slayout;
} SpectrumDisplay;

// 频谱显示
extern SpectrumDisplay      sd;

#define MinimumScopeSize 24
#define MinimumWaterfallSize 16


#endif
