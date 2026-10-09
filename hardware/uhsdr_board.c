/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               mcHF QRP 收发器                                    **
**                             K Atanassov - M0NKA 2014                            **
**                                                                                 **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  文件名:                                                                         **
**  描述:                                                                           **
**  最后修改:                                                                       **
**  许可证:		GNU GPLv3                                                      **
************************************************************************************/

#include "uhsdr_board.h"
#include "ui_configuration.h"
#include "ui_lcd_hy28.h"
#include <stdio.h>

#include "uhsdr_hw_i2c.h"
#include "uhsdr_rtc.h"

#include "ui_driver.h"

#include "ui_rotary.h"

#include "codec.h"

#include "soft_tcxo.h"
//
// Eeprom 项
#include "uhsdr_flash.h"
#include "adc.h"
#include "dac.h"

#include "uhsdr_keypad.h"
#include "osc_si5351a.h"

// 收发器状态公共结构
__IO __MCHF_SPECIALMEM TransceiverState ts;


/**
 * @brief 初始化板载 LED  GPIO 引脚
 */
static void Board_Led_Init(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure;

    GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStructure.Pull = GPIO_PULLUP;
    GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_LOW;

    GPIO_InitStructure.Pin = GREEN_LED;
    HAL_GPIO_Init(GREEN_LED_PIO, &GPIO_InitStructure);

    GPIO_InitStructure.Pin = RED_LED;
    HAL_GPIO_Init(RED_LED_PIO, &GPIO_InitStructure);
}



/**
 * @brief 初始化 RX/TX 控制引脚
 */
static void Board_TxRxCntrPin_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;


    GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStructure.Pull = GPIO_PULLDOWN;
    GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_LOW;

    // RX/TX 控制引脚初始化
    GPIO_InitStructure.Pin = TXRX_CNTR;
    HAL_GPIO_Init(TXRX_CNTR_PIO, &GPIO_InitStructure);
}

/**
 * @brief 初始化数模转换器（DAC）
 */
static void Board_Dac_Init(void)
{

#ifdef UI_BRD_OVI40
    HAL_DAC_Start(&hdac,DAC_CHANNEL_1);
    HAL_DAC_SetValue(&hdac,DAC_CHANNEL_1,DAC_ALIGN_8B_R,0);
    // 音频功放音量置零
#endif
    HAL_DAC_Start(&hdac,DAC_CHANNEL_2);
    HAL_DAC_SetValue(&hdac,DAC_CHANNEL_2,DAC_ALIGN_8B_R,0);

}

/**
 * @brief 初始化模数转换器（ADC）
 */
static void Board_Adc_Init(void)
{
    // ADC 初始化，用于输入电压检测
    HAL_ADC_Start(&hadc1);
    // ADC 初始化，用于天线正向功率检测
    HAL_ADC_Start(&hadc2);
    // ADC 初始化，用于天线反向功率检测
    HAL_ADC_Start(&hadc3);
}

/**
 * @brief 初始化断电控制引脚
 */
static void Board_PowerDown_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    GPIO_InitStructure.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStructure.Pull = GPIO_NOPULL;
    GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_LOW;

    GPIO_InitStructure.Pin = POWER_DOWN;
    HAL_GPIO_Init(POWER_DOWN_PIO, &GPIO_InitStructure);

    // 设置初始状态 — 低电平以启用主稳压器
    GPIO_ResetBits(POWER_DOWN_PIO,POWER_DOWN);
}

// 频段控制 GPIO 设置
//
// -------------------------------------------
// 	 BAND		BAND0		BAND1		BAND2
//
//	 80m		1			1			x
//	 40m		1			0			x
//	 20/30m		0			0			x
//	 15-10m		0			1			x
//
// -------------------------------------------
//
/**
 * @brief 初始化波段控制 GPIO 引脚
 */
static void Board_BandCntr_Init(void)
{
#ifdef UI_BRD_MCHF
    // FIXME: 这里也应使用 HAL Init，这样可以处理多端口情况
    GPIO_InitTypeDef GPIO_InitStructure;

    GPIO_InitStructure.Mode 	= GPIO_MODE_OUTPUT_PP;
    GPIO_InitStructure.Pull 	= GPIO_NOPULL;
    GPIO_InitStructure.Speed 	= GPIO_SPEED_LOW;

    GPIO_InitStructure.Pin = BAND0|BAND1|BAND2;
    HAL_GPIO_Init(BAND0_PIO, &GPIO_InitStructure);
#endif
    // 设置初始状态 — 低电平（20米波段）
    GPIO_ResetBits(BAND0_PIO,BAND0);
    GPIO_ResetBits(BAND1_PIO,BAND1);

    // 锁存继电器线脉冲驱动，低电平有效，故置高以禁用
    GPIO_SetBits(BAND2_PIO,BAND2);
}

/**
 * @brief 初始化触摸屏 GPIO 引脚
 */
static void Board_Touchscreen_Init()
{
    GPIO_InitTypeDef GPIO_InitStructure;

    GPIO_InitStructure.Mode 	= GPIO_MODE_INPUT;
    GPIO_InitStructure.Pull 	= GPIO_PULLUP;
    GPIO_InitStructure.Speed 	= GPIO_SPEED_FREQ_VERY_HIGH;

    GPIO_InitStructure.Pin = TP_IRQ;
    HAL_GPIO_Init(TP_IRQ_PIO, &GPIO_InitStructure);

    GPIO_InitStructure.Mode 	= GPIO_MODE_OUTPUT_PP;

    GPIO_InitStructure.Pin = TP_CS;
    HAL_GPIO_Init(TP_CS_PIO, &GPIO_InitStructure);

    GPIO_SetBits(TP_CS_PIO, TP_CS);
}

/**
 * @brief 最小化板级初始化
 *
 * 使系统进入显示屏和触摸屏（以及其他一些功能）可用的状态，
 * 检测连接的射频硬件类型，然后让应用程序开始运行。
 */
void Board_InitMinimal()
{
    // 启用所有端口的时钟
    __GPIOA_CLK_ENABLE();
    __GPIOB_CLK_ENABLE();
    __GPIOC_CLK_ENABLE();
    __GPIOD_CLK_ENABLE();
    __GPIOE_CLK_ENABLE();

    // LED 初始化
    Board_Led_Init();
    Board_RedLed(LED_STATE_ON);

    // 硬件上电
    Board_PowerDown_Init();

  // 从这里开始
    // 滤波器控制线
    Board_BandCntr_Init();

    // 触摸屏 SPI 控制信号初始化
    // TODO: 移至 CubeMX 配置
    Board_Touchscreen_Init();

    // 初始化本振
    Osc_Init();

    // 到这里：如果我们找出 MiniTRX SPI 白屏的原因，代码可移至 init_full()

    // TODO: 似乎某些 SPI 显示屏需要一些时间才能启动...
    // 液晶屏初始化
    UiLcdHy28_Init();

    // 在此处检测并设置正确的射频板类型
    ts.rf_board = Si5351a_IsPresent()?FOUND_RF_BOARD_OVI40:FOUND_RF_BOARD_MCHF;

}

/**
 * @brief 完整板级初始化
 *
 * 初始化非必需的硬件组件，供应用程序后续使用。
 */
void Board_InitFull()
{

#ifdef UI_BRD_MCHF
    // 在 STM32F4 MCHF 界面板上，只有使用 SPI 显示屏时才能使用内部 RTC。
    if (ts.display->use_spi == true)
#endif
    {
        ts.rtc_present = Rtc_isEnabled();
#ifdef USE_RTC_LSE
        // 开机自动启动 RTC:检测到备用电池(备份寄存器在断电后仍保持)
        // 时直接启动 LSE 振荡器与 RTC,无需再通过 "RTC Start" 菜单手动确认
        if (ts.vbat_present)
        {
            Rtc_Start();
            ts.rtc_present = true;
        }
#endif
    }
#ifdef UI_BRD_MCHF
    // 在初始化 GPIO 之前，我们需要先确定使用哪种键盘布局。
    // 此时必须已调用显示初始化和 RTC 初始化
    // 这样才能确定使用哪种布局。
    if (ts.rtc_present)
    {
        Keypad_SetLayoutRTC_MCHF();
    }
#endif

    // 根据按键映射 bm 初始化键盘硬件
    Keypad_KeypadInit();

#ifdef UI_BRD_MCHF
    // MCHF 单编码器布局：仅保留 E4/频率编码器（TIM8，PC6/PC7）。
    // UiRotaryFreqEncoderInit() 会释放启动早期配置过的 E1-E3 定时器与 GPIO。
    UiRotaryFreqEncoderInit();
#else
    // 其他 UI 板保持原有四编码器硬件布局。
    UiRotaryFreqEncoderInit();
    UiRotaryEncoderOneInit();
    UiRotaryEncoderTwoInit();
    UiRotaryEncoderThreeInit();
#endif

    // 初始化数模转换器
    Board_Dac_Init();

    // 启用所有模数转换器
    Board_Adc_Init();
}

/**
 * @brief 处理最终断电流程和延时
 */
void Board_HandlePowerDown() {
    static ulong    powerdown_delay = 0;

    if(ts.powering_down)        // 是否正在断电？
    {
        powerdown_delay++;      // 是 — 执行断电延时
        if(powerdown_delay > POWERDOWN_DELAY_COUNT)     // 是否到了断电时间
        {
            Board_Powerdown();
            // 永远不会执行到此处
        }
    }
}
/**
 * @brief 立即切断电源保持并等待用户松开电源按钮
 * @return 永不返回
 */
void Board_Powerdown()
{
    // 将此引脚设为输入并加上拉配置
    // 这样似乎能更可靠地处理断电
    // 在 F7 上通过将电压提升到足够高的电平来实现。
    // 简单地将输出置高在这里不起作用
    // 但在 F4 上是可行的。

    GPIO_InitTypeDef GPIO_InitStructure;

    GPIO_InitStructure.Mode = GPIO_MODE_INPUT;
    GPIO_InitStructure.Pull = GPIO_PULLUP;
    GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_LOW;

    GPIO_InitStructure.Pin = POWER_DOWN;
    HAL_GPIO_Init(POWER_DOWN_PIO, &GPIO_InitStructure);

    // 禁用所有中断
    __disable_irq();

    // 禁用系统滴答定时器中断
    HAL_SuspendTick();

    // 将时钟恢复为默认状态
    HAL_RCC_DeInit();

    // 清除中断使能寄存器和中断挂起寄存器
    const size_t icer_count = sizeof(NVIC->ICER)/sizeof(NVIC->ICER[0]);

    for (size_t i = 0; i <icer_count; i++)
    {
        NVIC->ICER[i]=0xFFFFFFFF;
        NVIC->ICPR[i]=0xFFFFFFFF;
    }

    Board_GreenLed(LED_STATE_OFF);
    UiLcdHy28_BacklightEnable(false);

    for(;;) { asm("nop"); }
    // 从这里再也回不去了...
}

/**
 * @brief 板级后初始化
 *
 * 在从持久化存储（即 EEPROM 或 FLASH）加载配置数据之后调用一次。
 */
void Board_PostInit(void)
{
    // 设置系统滴答中断
    // 当前仅用于界面驱动处理
    ///mchf_board_set_system_tick_value();

    // PTT 控制
    Board_TxRxCntrPin_Init();

    if (ts.rtc_present)
    {
        Rtc_SetPpm(ts.rtc_calib);
    }
}

/**
 * @brief 重启系统
 */
void Board_Reboot()
{
    ///Si570_ResetConfiguration();       // 将 SI570 恢复为出厂默认值
    *(__IO uint32_t*)(SRAM2_BASE) = 0x55;
    __DSB();
#if defined(STM32F7) || defined(STM32H7)
    SCB_CleanDCache();
#endif
    NVIC_SystemReset();         // 重启 mcHF
}

// #pragma GCC optimize("O0")

static volatile bool busfault_detected;

#define TEST_ADDR_192 (0x20000000 + 0x0001FFFC)
#define TEST_ADDR_256 (0x20000000 + 0x0002FFFC)
#define TEST_ADDR_512 (0x20000000 + 0x0005FFFC)

// 以下函数主要参考 http://stackoverflow.com/questions/23411824/determining-arm-cortex-m3-ram-size-at-run-time

/**
 * @brief 总线故障异常处理函数（裸函数）
 *
 * 发生总线故障时增加 PC 值跳过故障指令，
 * 用于运行时内存检测。
 */
__attribute__ ((naked)) void BusFault_Handler(void) {
  /* 裸函数，确保执行下面的汇编代码时堆栈指针正确 */

  // 切勿清除总线故障激活标志 — 这会导致硬故障！

  /* 相反，我们必须增加 PC 的值，这样返回时就不会回到同一条指令。
   *
   * 寄存器入栈顺序如下：r0,r1,r2,r3,r12,lr,pc,xPSR
   * http://infocenter.arm.com/help/index.jsp?topic=/com.arm.doc.ddi0337e/Babedgea.html
   *
   * 所以我们需要 PC — 第 6 个 * 4 字节 = 24
   *
   * 然后加 2 — 这很危险，因为我们假设操作码是 2 字节，但也可能是 4 字节。
   */
  asm("mov r3, %0\n mov r2,#1\n str r2,[r3,#0]\n" : : "l" (&busfault_detected) );
  // 我们将 busfault_detected 置 1 —> 如果发生总线故障，说明此处没有内存。


  __asm__(
      "ldr r0, [sp, #24]\n"  // 加载 PC 值
      "add r0, #2\n"         // 加 2 — 危险，参见上文
      "str r0, [sp, #24]\n"  // 保存 PC 值回栈
      "bx lr\n"              // 返回（函数为裸函数，必须显式返回）
  );
}


/**
 * @brief 测试指定地址处是否有内存
 * @param where 要测试的内存地址指针（必须 4 字节对齐）
 * @return 如果地址处有内存返回 true，否则返回 false
 * @note 谨慎使用，地址必须 4 字节对齐。
 *       需要配套的总线故障处理程序！！！！
 */

__attribute__ ((noinline)) bool is_ram_at(volatile uint32_t* where) {
    bool retval;
    // 我们依赖 BusFault_Handler 在发生总线故障时将 r4 设为 0（即 false）。
    // 这段代码确实不够好，因为很容易被破坏。该函数不能被优化
    // 否则会破坏这种方法。

    uint32_t oldval;
    busfault_detected = false;
    oldval = *where;

    if (*where == oldval+1) {
        *where = oldval;
    }
    retval = busfault_detected == false;
    busfault_detected = false;
    return retval;
}

/**
 * @brief 获取可用内存大小
 * @return 可用 RAM 大小（单位：KB）
 */
uint32_t Board_RamSizeGet() {
    uint32_t retval = 0;
    // 启用总线故障
    // 现在如果访问不存在的内存会触发总线故障
    // 而不是硬故障
    // 这将在指定地址无内存时运行我们特殊的总线故障处理程序
    // 
#if defined(STM32F4) || defined(STM32F7)
    SCB->SHCSR |= SCB_SHCSR_BUSFAULTENA_Msk;
    if (is_ram_at((volatile uint32_t*)TEST_ADDR_512)){
        retval=512;
    } else if (is_ram_at((volatile uint32_t*)TEST_ADDR_256)){
        retval=256;
    } else if (is_ram_at((volatile uint32_t*)TEST_ADDR_192)){
        retval=192;
    }
    // 现在禁用总线故障
    // 如果访问错误地址，将像往常一样触发硬故障
    SCB->SHCSR &= ~SCB_SHCSR_BUSFAULTENA_Msk;
#elif defined(STM32H7)
    //  TODO 让它检测真正可用的 RAM
    retval = 512;
#else
    #warning Unkown processor, cannot determine ramsize
    retval = 0;
#endif
    return retval;
}


/**
 * @brief 检测可用内存大小
 *
 * 确定可用的 RAM 容量。仅支持 192KB 和 256KB 的 STM32F4 型号。
 * 该方法有效但有一些假设前提。如果不知道自己在做什么请勿修改！
 * 谨慎使用！
 */
void Board_RamSizeDetection() {
    // 启用总线故障
    // 现在如果访问不存在的内存会触发总线故障
    // 而不是硬故障
    // 这将在指定地址无内存时运行我们特殊的总线故障处理程序
    // 
    ts.ramsize = Board_RamSizeGet();
}


/**
 * @brief 触发波段滤波器继电器锁存脉冲
 */
static void Board_BandFilterPulseRelays()
{
    // FIXME: 用 HAL_Delay 替换 non_os_delay
    GPIO_ResetBits(BAND2_PIO, BAND2);
    // TODO: 根据数据手册检查是否可以降至 10ms
    // HAL_Delay(20);
    non_os_delay();
    GPIO_SetBits(BAND2_PIO, BAND2);
}

/**
 * @brief 将四组低通/带通滤波器之一切换到收发信号路径中
 * @param group 滤波器组：0=80米波段，1=40米波段，2=20米波段，3=10米波段
 */
void Board_SelectLpfBpf(uint8_t group)
{
    // -------------------------------------------
    //   BAND       BAND0       BAND1       BAND2
    //
    //   80m        1           1           x
    //   40m        1           0           x
    //   20/30m     0           0           x
    //   15-10m     0           1           x
    //
    // ---------------------------------------------
    // 设置低通滤波器：
    // 分组设置继电器，先内部组，后外部组
    // 通过 BAND2 线上的两个脉冲改变状态，然后保持空闲
    //
    // 然后
    //
    // 设置带通滤波器
    // BPF 滤波器的恒定线电平状态，
    // 始终在最后 — 在 LPF 切换之后
    switch(group)
    {
    case 0:
    {
        // 内部组 — 置位（高/低）
        GPIO_SetBits(BAND0_PIO, BAND0);
        GPIO_ResetBits(BAND1_PIO, BAND1);

        Board_BandFilterPulseRelays();

        // 外部组 — 置位（高/高）
        GPIO_SetBits(BAND0_PIO, BAND0);
        GPIO_SetBits(BAND1_PIO, BAND1);

        Board_BandFilterPulseRelays();

        // 带通滤波器
        GPIO_SetBits(BAND0_PIO, BAND0);
        GPIO_SetBits(BAND1_PIO, BAND1);

        break;
    }

    case 1:
    {
        // 内部组 — 置位（高/低）
        GPIO_SetBits(BAND0_PIO, BAND0);
        GPIO_ResetBits(BAND1_PIO, BAND1);

        Board_BandFilterPulseRelays();

        // 外部组 — 复位（低/高）
        GPIO_ResetBits(BAND0_PIO, BAND0);
        GPIO_SetBits(BAND1_PIO, BAND1);

        Board_BandFilterPulseRelays();

        // 带通滤波器
        GPIO_SetBits(BAND0_PIO, BAND0);
        GPIO_ResetBits(BAND1_PIO, BAND1);

        break;
    }

    case 2:
    {
        // 内部组 — 复位（低/低）
        GPIO_ResetBits(BAND0_PIO, BAND0);
        GPIO_ResetBits(BAND1_PIO, BAND1);

        Board_BandFilterPulseRelays();

        // 外部组 — 复位（低/高）
        GPIO_ResetBits(BAND0_PIO, BAND0);
        GPIO_SetBits(BAND1_PIO, BAND1);

        Board_BandFilterPulseRelays();

        // 带通滤波器
        GPIO_ResetBits(BAND0_PIO, BAND0);
        GPIO_ResetBits(BAND1_PIO, BAND1);

        break;
    }

    case 3:
    {
        // 内部组 — 复位（低/低）
        GPIO_ResetBits(BAND0_PIO, BAND0);
        GPIO_ResetBits(BAND1_PIO, BAND1);

        Board_BandFilterPulseRelays();

        // 外部组 — 置位（高/高）
        GPIO_SetBits(BAND0_PIO, BAND0);
        GPIO_SetBits(BAND1_PIO, BAND1);

        Board_BandFilterPulseRelays();

        // 带通滤波器
        GPIO_ResetBits(BAND0_PIO, BAND0);
        GPIO_SetBits(BAND1_PIO, BAND1);

        break;
    }

    default:
        break;
    }

}

/**
 * @brief 获取引导加载程序版本字符串
 * @return 引导加载程序版本字符串指针
 */
const char* Board_BootloaderVersion()
{
    const char* outs = "Unknown BL";

    // 在引导加载程序内存中搜索字符串 "Version: "
    // 假设引导加载程序从 0x8000000 开始，后面跟着虚拟 eeprom
    // 虚拟 eeprom 从 EEPROM_START_ADDRESS 开始
    for(uint8_t* begin = (uint8_t*)0x8000000; begin < (uint8_t*)EEPROM_START_ADDRESS-8; begin++)
    {
        if (memcmp("Version: ",begin,9) == 0)
        {
            outs = (const char*)&begin[9];
            break;
        }
        else
        {
            if (memcmp("M0NKA 2",begin,7) == 0)
            {
                if (begin[11] == 0xb5)
                {
                    outs = "M0NKA 0.0.0.9";
                    break;
                }
                else if (begin[11] == 0xd1)
                {
                    outs = "M0NKA 0.0.0.14";
                    break;
                }
            }
        }
    }
    return outs;
}

/**
 * @brief 通过 DAC 通道 2 设置 LM2931CDG（U18）的功放偏置电压
 * @param bias 偏置值（8位右对齐）
 */
void Board_SetPaBiasValue(uint16_t bias)
{
    // 设置 DAC 通道 1 DHR12L 寄存器
    // DAC_SetChannel2Data(DAC_Align_8b_R,bias);
    HAL_DAC_SetValue(&hdac, DAC_CHANNEL_2, DAC_ALIGN_8B_R, bias);

}

/**
 * @brief 设置绿色 LED 状态
 * @param state LED 状态：LED_STATE_ON、LED_STATE_OFF 或其他值切换
 */
void Board_GreenLed(ledstate_t state)
{
    switch(state)
    {
    case LED_STATE_ON:
        GPIO_SetBits(GREEN_LED_PIO, GREEN_LED);
        break;
    case LED_STATE_OFF:
        GPIO_ResetBits(GREEN_LED_PIO, GREEN_LED);
        break;
    default:
        GPIO_ToggleBits(GREEN_LED_PIO, GREEN_LED);
        break;
    }
}

/**
 * @brief 设置红色 LED 状态
 * @param state LED 状态：LED_STATE_ON、LED_STATE_OFF 或其他值切换
 */
void Board_RedLed(ledstate_t state)
{
    switch(state)
    {
    case LED_STATE_ON:
        GPIO_SetBits(RED_LED_PIO, RED_LED);
        break;
    case LED_STATE_OFF:
        GPIO_ResetBits(RED_LED_PIO, RED_LED);
        break;
    default:
        GPIO_ToggleBits(RED_LED_PIO, RED_LED);
        break;
    }
}

#ifdef UI_BRD_OVI40
/**
 * @brief 设置蓝色 LED 状态
 * @param state LED 状态：LED_STATE_ON、LED_STATE_OFF 或其他值切换
 */
void Board_BlueLed(ledstate_t state)
{
    switch(state)
    {
    case LED_STATE_ON:
        GPIO_SetBits(BLUE_LED_PIO, BLUE_LED);
        break;
    case LED_STATE_OFF:
        GPIO_ResetBits(BLUE_LED_PIO, BLUE_LED);
        break;
    default:
        GPIO_ToggleBits(BLUE_LED_PIO, BLUE_LED);
        break;
    }
}
#endif
/**
 * @brief 设置硬件 PTT 线，切换 mcHF 板的信号路径在接收和发射配置之间
 * @param tx_enable  true 为发射路径，false 为接收路径
 */
void Board_EnableTXSignalPath(bool tx_enable)
{
    // 为了使切换尽可能无噪声，确保切换前编解码器线路输出静音/输出为零
    if (tx_enable)
    {
        GPIO_SetBits(TXRX_CNTR_PIO,TXRX_CNTR);     // 发射开启，切换编解码器音频路径
        // 天线方向输出
        // 带通滤波器方向输出（U1,U2）
        // PTT 光耦 LED 开启（ACC 端口）（U6）
        // QSD 混频器输出禁用（U15）
        // QSE 混频器输出使能（U17）
        // 编解码器线路输入来自 mcHF 线路输入插座（U3）
        // 编解码器线路输出连接至 QSE 混频器（IQ 输出）（U3a）
    }
    else
    {
        GPIO_ResetBits(TXRX_CNTR_PIO,TXRX_CNTR); // 发射关闭
        // 天线方向输入
        // 带通滤波器方向输入（U1,U2）
        // PTT 光耦 LED 关闭（ACC 端口）（U6）
        // QSD 混频器输出使能（U15）
        // QSE 混频器输出禁用（U17）
        // 编解码器线路输入来自射频板 QSD 混频器（IQ 输入）（U3）
        // 编解码器线路输出与 QSE 混频器断开连接（IQ 输出）（U3a）
    }
}

/**
 * @brief 检测名为 DAH 的硬件触点是否按下
 * @return 如果按下返回 true，否则返回 false
 */
bool Board_PttDahLinePressed() {
    return  !HAL_GPIO_ReadPin(PADDLE_DAH_PIO,PADDLE_DAH);
}

/**
 * @brief 检测名为 DIT 的硬件触点是否按下
 * @return 如果按下返回 true，否则返回 false
 * @note PE1 与 PB8 并联作为 DIT 输入，任一引脚为低电平都视为按下
 */
bool Board_DitLinePressed() {
    return  !HAL_GPIO_ReadPin(PADDLE_DIT_PIO,PADDLE_DIT)
#ifdef PADDLE_DIT2
         || !HAL_GPIO_ReadPin(PADDLE_DIT2_PIO,PADDLE_DIT2)
#endif
            ;
}
