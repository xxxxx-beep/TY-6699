/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               mcHF QRP 收发器                                   **
**                             K Atanassov - M0NKA 2014                            **
**                                                                                 **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  许可证:		GNU GPLv3                                                      **
************************************************************************************/
#include "uhsdr_board.h"
#include "uhsdr_rtc.h"

#ifdef STM32F4
#include "stm32f4xx_hal_rtc.h"
#include "stm32f4xx_hal_rtc_ex.h"
#include "stm32f4xx_hal_rcc.h"
#elif defined(STM32H7)
#include "stm32h7xx_hal_rtc.h"
#include "stm32h7xx_hal_rtc_ex.h"
#include "stm32h7xx_hal_rcc.h"
#elif defined(STM32F7)
#include "stm32f7xx_hal_rtc.h"
#include "stm32f7xx_hal_rtc_ex.h"
#include "stm32f7xx_hal_rcc.h"
#endif

#include "rtc.h"

/* 私有宏 */
/* RTC 的内部状态寄存器 */
#define RTC_PRESENCE_REG                   RTC_BKP_DR1
// 之前我们使用的 DR0 也被 HAL 层使用,因此我们改用 DR1

#define RTC_PRESENCE_INIT_VAL              0x0001       // 如果上电后发现此值,我们假设存在电池
#define RTC_PRESENCE_OK_VAL                0x0002       // 然后我们写入此值以记住时钟存在
//#define RTC_PRESENCE_ACK_VAL               0x0003       // 如果上电后发现此值,我们假设用户已启用 RTC
//#define RTC_PRESENCE_NACK_VAL              0x0004       // 如果上电后发现此值,我们假设用户决定不使用 RTC
#ifdef USE_RTC_LSE

/**
 * @brief 配置 LSE 低速外部晶振作为 RTC 时钟源
 */
static void RTC_LSE_Config() {

    RCC_OscInitTypeDef RCC_OscInitStruct;
    RCC_PeriphCLKInitTypeDef PeriphClkInitStruct;

    PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_RTC;

    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSE;
    RCC_OscInitStruct.LSEState = RCC_LSE_ON;

    PeriphClkInitStruct.RTCClockSelection = RCC_RTCCLKSOURCE_LSE;

    HAL_RCC_OscConfig(&RCC_OscInitStruct);

    HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct);

    __HAL_RCC_RTC_ENABLE();

    HAL_RTCEx_BKUPWrite(&hrtc,RTC_PRESENCE_REG,RTC_PRESENCE_OK_VAL);


}

/**
 * @brief 强制复位备份域,完整复位 RTC
 */
void Rtc_FullReset() {
    __HAL_RCC_BACKUPRESET_FORCE();
}
#if 0
/**
 * @brief 配置 LSI 低速内部振荡器作为 RTC 时钟源
 */
static void RTC_LSI_Config() {

    RCC_OscInitTypeDef RCC_OscInitStruct;
    RCC_PeriphCLKInitTypeDef PeriphClkInitStruct;

    PeriphClkInitStruct.PeriphClockSelection = RCC_PERIPHCLK_RTC;

    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSI;
    RCC_OscInitStruct.LSIState = RCC_LSI_ON;

    PeriphClkInitStruct.RTCClockSelection = RCC_RTCCLKSOURCE_LSI;

    HAL_RCC_OscConfig(&RCC_OscInitStruct);

    HAL_RCCEx_PeriphCLKConfig(&PeriphClkInitStruct);

    __HAL_RCC_RTC_ENABLE();

    HAL_RTCEx_BKUPWrite(&hrtc,RTC_PRESENCE_REG,RTC_PRESENCE_OK_VAL);

}
#endif

/**
 * @brief RTC 启动的内部实现
 * @param doClock true 时启动 LSE 时钟振荡器
 */
static void Rtc_StartInternal(bool doClock)
{


    if (doClock)
    {
        // 好的,存在电池,那么现在让我们启动振荡器
        RTC_LSE_Config();
    }
    // 首次启动 RTC
    hrtc.Instance = RTC;
    hrtc.Init.HourFormat = RTC_HOURFORMAT_24;
    hrtc.Init.AsynchPrediv = 127;
    hrtc.Init.SynchPrediv = 255;
    hrtc.Init.OutPut = RTC_OUTPUT_DISABLE;
    hrtc.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
    hrtc.Init.OutPutType = RTC_OUTPUT_TYPE_OPENDRAIN;

    HAL_RTC_Init(&hrtc);
}


/**
 * @brief 启动 RTC(同时启动 LSE 时钟)
 */
void Rtc_Start()
{
    Rtc_StartInternal(true);
}

#endif
/**
 * @brief 判断 RTC 是否已启用
 * @return RTC 已启用返回 true,否则返回 false
 */
bool Rtc_isEnabled()
{
    bool retval = false;
#ifdef USE_RTC_LSE

    // FIXME: H7 移植
#ifndef STM32H7
    __HAL_RCC_PWR_CLK_ENABLE();
#else
    __HAL_RCC_RTC_CLK_ENABLE();
#endif

    HAL_PWR_EnableBkUpAccess();

    __HAL_RCC_RTC_ENABLE();

    if (__HAL_RCC_GET_FLAG(RCC_FLAG_LSERDY) != RESET)
    {
        // 由于外部振荡器正在运行,我们很可能检测到了正在运行的 RTC 或能够运行 RTC 的系统;
        retval = true;
    }

    switch(HAL_RTCEx_BKUPRead(&hrtc,RTC_PRESENCE_REG))
    {
    case 0:
        // 0 -> 备份 RAM 已清除 -> 无电池或已复位
        // 如果下次启动时我们在备份寄存器中找到 RTC_PRESENCE_INIT_VAL
        // 我们就知道存在电池。
        HAL_RTCEx_BKUPWrite(&hrtc,RTC_PRESENCE_REG,RTC_PRESENCE_INIT_VAL);
        break;
    case RTC_PRESENCE_OK_VAL:
        retval = true;
        ts.vbat_present = true;
        break;
    case RTC_PRESENCE_INIT_VAL:
        ts.vbat_present = true;
        break;
    default:
        // TODO: 其他任何值都是问题,因为是谁写入了不同的值?肯定不是这段代码!
        break;
    }
#endif
    return retval;
}

/**
 * @brief 设置 RTC 的平滑校准值
 * @param ppm 校准值,单位为 ppm,范围 RTC_CALIB_PPM_MIN 到 RTC_CALIB_PPM_MAX
 * @return 设置成功返回 true,超出范围返回 false
 */
bool Rtc_SetPpm(int16_t ppm)
{
    bool retval = false;
    if (ppm >= RTC_CALIB_PPM_MIN && ppm <= RTC_CALIB_PPM_MAX)
    {
        uint32_t calm;
        uint32_t calp;
        float64_t ppm2pulses = rint((float64_t)ppm * 1.048576); //  = (32 * 32768) / 1000.0000
        if (ppm2pulses <= 0.0) // 注意,0ppm 时我们必须确保不设置 calp
        {
            calm = - ppm2pulses;
            calp = RTC_SMOOTHCALIB_PLUSPULSES_RESET;
        }
        else
        {
            calm = 512 - ppm2pulses;
            if (calm > 512)
            {
                calm = 0;
            }
            calp = RTC_SMOOTHCALIB_PLUSPULSES_SET;
        }
        HAL_RTCEx_SetSmoothCalib(&hrtc,RTC_SMOOTHCALIB_PERIOD_32SEC,calp,calm);

        retval = true;
    }
    return retval;
}

/**
  * @brief 获取 RTC 当前时间。这是对无法工作的 HAL_RTC_GetTime() 函数的替代/
  * @param hrtc: 指向 RTC_HandleTypeDef 结构体的指针,其中包含
  *                RTC 的配置信息。
  * @param sTime: 指向时间结构体的指针
  * @param Format: 指定输入参数的格式。
  *          此参数可为以下值之一:
  *            @arg RTC_FORMAT_BIN: 二进制数据格式
  *            @arg RTC_FORMAT_BCD: BCD 数据格式
  * @note 由于某些 STM32F407 芯片明显存在缺陷,SubSeconds 等无法使用,因此不会被读取。
  *        在我的 STM32F407 上读取 SSR 肯定会停止 RTC 影子寄存器,并引发其他问题。
  *        可能不同的硬件没有这个问题,但我们本来也不需要亚秒。
  * @note 在 HAL_RTC_GetTime() 之后必须调用 HAL_RTC_GetDate() 来解锁
  *        高阶日历影子寄存器中的值,以确保时间与日期值之间的一致性。
  *        读取 RTC 当前时间会锁定日历影子寄存器中的值,直到读取当前日期为止。
  * @retval HAL 状态
  */

// 我们需要这个变量让编译器满意并保留对 DR 的读取
static volatile uint32_t dr_dummy ;

void Rtc_GetTime(RTC_HandleTypeDef *hrtc, RTC_TimeTypeDef *sTime, uint32_t Format)
{
  uint32_t tmpreg = 0U;


  /* 检查参数 */
  assert_param(IS_RTC_FORMAT(Format));

  /* 从对应寄存器获取亚秒结构体字段 */
  // 见上文:
  sTime->SubSeconds = (uint32_t)(hrtc->Instance->SSR);
  //sTime->SubSeconds = 0;

  /* 从对应寄存器字段获取 SecondFraction 结构体字段*/
  sTime->SecondFraction = (uint32_t)(hrtc->Instance->PRER & RTC_PRER_PREDIV_S);
  // sTime->SecondFraction = 0;

  /* 获取 TR 寄存器 */
  tmpreg = (uint32_t)(hrtc->Instance->TR & RTC_TR_RESERVED_MASK);

  dr_dummy = (uint32_t)hrtc->Instance->DR;

  /* 用读取的参数填充结构体字段 */
  sTime->Hours = (uint8_t)((tmpreg & (RTC_TR_HT | RTC_TR_HU)) >> 16U);
  sTime->Minutes = (uint8_t)((tmpreg & (RTC_TR_MNT | RTC_TR_MNU)) >>8U);
  sTime->Seconds = (uint8_t)(tmpreg & (RTC_TR_ST | RTC_TR_SU));
  sTime->TimeFormat = (uint8_t)((tmpreg & (RTC_TR_PM)) >> 16U);

  /* 检查输入参数的格式 */
  if(Format == RTC_FORMAT_BIN)
  {
    /* 将时间结构体参数转换为二进制格式 */
    sTime->Hours = (uint8_t)RTC_Bcd2ToByte(sTime->Hours);
    sTime->Minutes = (uint8_t)RTC_Bcd2ToByte(sTime->Minutes);
    sTime->Seconds = (uint8_t)RTC_Bcd2ToByte(sTime->Seconds);
  }
}
