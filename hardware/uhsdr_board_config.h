/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                **
 **                                        UHSDR                                   **
 **                   一款用于基于 STM32 的 SDR 收发器的强大固件                   **
 **                                                                                **
 **--------------------------------------------------------------------------------**
 **                                                                                **
 **  描述:          请在此提供描述                                                 **
 **  许可证:        GNU GPLv3                                                      **
 ************************************************************************************/

#ifndef __UHSDR_BOARD_CONFIG_H
#define __UHSDR_BOARD_CONFIG_H

#if defined(UI_BRD_MCHF) && defined(UI_BRD_OVI40)
    #error Only one ui board can be selected: UI_BRD_MCHF, UI_BRD_OVI40
#elif defined(UI_BRD_OVI40)
    #include "UHSDR_UI_ovi40_config.h"
#elif defined(UI_BRD_MCHF)
    #include "UHSDR_UI_mchf_config.h"
#else
    #error One ui board has to be selected: UI_BRD_MCHF, UI_BRD_OVI40
#endif

#if !defined(BOOTLOADER_BUILD)
// 我们希望支持的射频板卡，但引导加载程序在可能的情况下应针对所有板卡进行编译。
// 因此我们不告诉引导加载程序我们实际使用的是哪一块板卡
    #if !defined(RF_BRD_OVI40) && !defined(RF_BRD_MCHF) && !defined(RF_BRD_LAPWING)
        #error At least one rf board must be selected: RF_BRD_MCHF, RF_BRD_OVI40, RF_BRD_LAPWING
    #else
        #if defined(RF_BRD_OVI40)
            #include "UHSDR_RF_ovi40_config.h"
        #endif
        #if defined(RF_BRD_MCHF)
            #include "UHSDR_RF_mchf_config.h"
        #endif
    #endif
#endif

#include "uhsdr_types.h"

//************若板卡配置文件中未设置则使用以下默认值**********//

#if !defined(TRX_NAME)
    #define TRX_NAME "mcHF QRP"
#endif //TRX_NAME

#if !defined(TRX_ID)
    #define TRX_ID "mchf"
#endif // TRX_ID

#if !defined(TRX_MODEL_NAME)
    #define TRX_MODEL_NAME "RS-918Plus"
#endif // TRX_MODEL_NAME

#if !defined(TRX_HW_LIC)
    #define TRX_HW_LIC "CC BY-NC-SA 3.0"
    #define TRX_HW_CREATOR "K. Atanassov, M0NKA, www.m0nka.co.uk"
#endif // TRX_HW_LIC

#if !defined(__MCHF_SPECIALMEM)
    #define __MCHF_SPECIALMEM
#endif

#if !defined(__UHSDR_DMAMEM)
    #define __UHSDR_DMAMEM
#endif

#if !defined(DEVICE_STRING)
    #define DEVICE_STRING TRX_NAME "Transceiver"
#endif

/***
 * 请为所有开关/参数注明其预期功能以及可取的值。
 * 请使用恰当的命名：
 * 对于可以启用或禁用的软件功能，
 * 请使用 USE_<CAPABILITY/FEATURENAME>（功能/特性名称）
 *
 * 这些宏应使用 #define USE_CAPABILITY 来定义，
 * 或者在未启用时保持未定义，以便通过 #ifdef 进行检查
 *
 * 对于相关参数，请勿使用 USE_... 前缀
 *
 * 理想情况下请使用 PAR_<CAPABILITY/FEATURE>_<PARAMETERNAME>（参数名称）（我们目前尚未完全这样做）
 * 请不要在此定义常量或局部参数，这里只应定义那些用户在
 * 配置特定编译变体时需要修改的参数。
 *
 */

// 快速卷积滤波
// 目前仍处于实验阶段 DD4WH, 2018_08_18
//#define USE_CONVOLUTION

// 旧版 LMS 降噪
// 今后可能不会再被使用
//#define OBSOLETE_NR

// 此开关启用基于 LMS 算法的自动陷波滤波器
// 在拥有新的自动陷波滤波方案之前，请保持启用
#define USE_LMS_AUTONOTCH

// 为 STM32F4 节省处理器时间
// 将低通抽取滤波器从 199 抽头改为 89 抽头
// 由于它们以 48ksps 运行，这可以显著降低处理开销
#ifdef STM32F4
//#define USE_SMALL_HILBERT_DECIMATION_FILTERS
#endif

// 为 STM32F4 节省处理器时间
// 将低通抽取滤波器从 199 抽头改为 89 抽头
// 由于它们以 48ksps 运行，这可以显著降低处理开销
// 这仅对带有 SPI 的 STM32F4 有意义！
// 在这些机器上启用 NR 及其他功能时，界面会变慢……
// 因此我们应在这类机器上启用小型抽取滤波器

/**
 * 该参数会禁用某些特性/功能，以便使
 * 192k RAM / 512k flash 的 STM32F4 机器获得最小的编译体积。除非你拥有此类机器，否则请保持禁用。
 */
// #define IS_SMALL_BUILD

#if !defined(IS_SMALL_BUILD)
    #define USE_8bit_FONT
    #define USE_PREDEFINED_WINDOW_DATA

    // 选项
    // 在 IS_SMALL_BUILD 下不会自动包含 USE_FREEDV，因为它会占用大量内存
    // （RAM 和 flash 均如此）
    #define USE_FREEDV
#endif // IS_SMALL_BUILD

// 一些特殊开关
//#define   DEBUG_BUILD
//#define   DEBUG_FREEDV

// 启用后，替代的（即更新、更好的）降噪将生效
// 这是目前的标准 NR（2018 年 2 月）
#define USE_ALTERNATE_NR

// 你可以选择在外部定义受支持的 GFX 驱动列表
// 如果只定义了 EXTERNAL_USE_GFX_CONFIG 而未定义任何 USE_GFX_...
// 你将得到一个使用虚拟显示驱动的无显示系统
#ifndef EXTERNAL_USE_GFX_CONFIG
    #define USE_GFX_ILI932x
    //#define USE_GFX_ILI9486
    #define USE_GFX_ST7789V
    // SSD1289 支持尚不可用，目前还需要同时启用 USE_GFX_ILI932x。
    // #define USE_GFX_SSD1289
    // 本工程固定 320x240 布局（E4 单编码器），不再启用 480x320 相关代码路径
    // #define USE_DISP_480_320
    #if defined(STM32F7) || defined(STM32H7)
      #define USE_GFX_RA8875
    #endif
#endif

#define USE_FFT_1024

// 选项
#define USE_RTTY_PROCESSOR

// 选项
#define USE_USBHOST
#ifdef USE_USBHOST
    // 与 USBHOST 相关的其他“开关”请仅在此处定义！
    // #define USE_USBDRIVE
    #define USE_USBKEYBOARD
#endif


// 使用 STM32 内部 RTC，外接石英晶体，
// 并将 M1 和 F3 连接到 PD14 和 PD15（LCD 的 D0 和 D1），而非 PC14 和 PC15（32768 Hz 石英晶体本应连接的引脚）
#define USE_RTC_LSE

// 可以启用多个振荡器，但只会使用最先检测到的振荡器
// 即目前一台收发器仅支持单个振荡器。
// 支持基于 SI570 的本振
#define USE_OSC_SI570
// 支持基于 SI5351 的本振
#define USE_OSC_SI5351A
// 支持 DUC/DDC 板卡
#define USE_OSC_DUCDDC

// 使用基于闪存的配置存储的选项
#define USE_CONFIGSTORAGE_FLASH

// 选项：若定义此项，高优先级任务将在 PendSV 中断上下文中执行，
// 这使这些任务的完成优先于那些实时性要求较低、运行时间较长的“普通”用户控制任务
// （例如显示屏重绘）。
// 通常情况下应当定义此项，但若出现问题，可能希望让高优先级任务不与普通任务并发执行，
// 此时可将其注释掉并观察问题是否消失。当然，
// 这也可能引发其他问题。
#define USE_PENDSV_FOR_HIGHPRIO_TASKS

// 选项：在中断中处理发射/接收切换，可提供极低延迟的切换
// 实验性功能！！！
#define USE_HIGH_PRIO_PTT

// 选项：IQ 信号通路现在使用 24bit 采样与编解码器进行收发，而非默认的 16bit。会略微增加 RAM 占用（+0.5 - 1k）。
// 最终将同时适用于单编解码器和双编解码器配置。
#define USE_32_IQ_BITS
#define USE_32_AUDIO_BITS

// 选项：不再为存储位置使用频段名称、也不再仅启用当前射频板卡所支持的频段存储，
// 而是使用所有可用的存储位置
// 这会将显示的存储名称由 Bnd<Wavelength> 改为 Mem<Num>
#ifdef RF_BRD_LAPWING
    #define USE_MEMORY_MODE
    #define DEFAULT_MEMORY_FREQ (1240000000)
#endif

// 目前：这些值是固定的。
#define IQ_SAMPLE_RATE (48000)
#define AUDIO_SAMPLE_RATE (48000)

// 许多代码都假定该频率
// 为 1500 Hz，因此请勿修改
#define IQ_INTERRUPT_FREQ (1500)

// 我们一次处理一个 DMA 采样块
// 块大小应为 2 的幂
// 许多代码都以这些块为单位处理信息
#define IQ_BLOCK_SIZE (IQ_SAMPLE_RATE/IQ_INTERRUPT_FREQ)
#define AUDIO_BLOCK_SIZE (AUDIO_SAMPLE_RATE/IQ_INTERRUPT_FREQ)

// 用于基于 DMA 中断的时钟同步
#define SAMPLES_PER_DMA_CYCLE   (IQ_BLOCK_SIZE)
#define SAMPLES_PER_CENTISECOND (IQ_SAMPLE_RATE/100)


#ifdef STM32F4
    #define USE_SIMPLE_FREEDV_FILTERS
    #define USE_FREEDV_1600
#else
    #define USE_FREEDV_700D
#endif


#if (IQ_SAMPLE_RATE) != 48000
    #error Only 48k sample frequency supported (yet).
#endif
#if (IQ_BLOCK_SIZE * 1500) != IQ_SAMPLE_RATE
    #error Audio Interrupt Frequency must be 1500.
#endif
#if (IQ_SAMPLE_RATE/IQ_BLOCK_SIZE) != (AUDIO_SAMPLE_RATE/AUDIO_BLOCK_SIZE)
    #error IQ Interrupt frequency must be idential to Audio Interrupt Frequency
#endif


//******************************配置逻辑检查************************************//

#if !defined(USE_OSC_SI570) && !defined(USE_OSC_SI5351A) && !defined(USE_OSC_DUCDDC)
    #error At least one of supported oscillators should be enabled.
#endif

#if !defined(USE_PENDSV_FOR_HIGHPRIO_TASKS) && defined(USE_HIGH_PRIO_PTT)
#error USE_HIGH_PRIO_PTT requires USE_PENDSV_FOR_HIGHPRIO_TASKS
#endif

#if defined(USE_32_IQ_BITS) && CODEC_NUM == 1
    #define USE_32_AUDIO_BITS
#endif

#if !defined(USE_GFX_ILI932x) && !defined(USE_GFX_ILI9486) && !defined(USE_GFX_ST7789V)
#warning Both USE_GFX_ILI932x and USE_GFX_ILI9486 and USE_GFX_ST7789V are disabled, no display driver will be available!
#endif

#if defined(UI_BRD_MCHF) && defined(USE_TWO_CHANNEL_AUDIO)
#error UI_BRD_MCHF does not permit USE_TWO_CHANNEL_AUDIO
#endif

#if CODEC_NUM == 1 && (defined(USE_32_IQ_BITS) &&  !defined(USE_32_AUDIO_BITS)) || (!defined(USE_32_IQ_BITS) &&  defined(USE_32_AUDIO_BITS))
#error With only one codec bit width of iq and audio must match, either define both USE_32_IQ_BITS and USE_32_AUDIO_BITS or none
#endif

#endif
