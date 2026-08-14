/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                               mcHF QRP 收发信机                                 **
 **                             K Atanassov - M0NKA 2014                            **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  文件名:                                                                        **
 **  描述:                                                                          **
 **  最后修改:                                                                      **
 **  许可:		GNU GPLv3                                                          **
 ************************************************************************************/

// 公共
#include "uhsdr_board.h"
#include "ui_driver.h"
#include "stdlib.h"
#include "ui_rotary.h"
#include "tim.h"
// ------------------------------------------------
// 编码器 1-4 数组
__IO EncoderSelection		encSel[4];

typedef struct
{
 GPIO_TypeDef* pio;
 uint16_t pin;
 uint8_t af;
} pin_t;


typedef struct  {
    TIM_TypeDef* tim;
    TIM_HandleTypeDef * htim;
    pin_t pin[2];

} encoder_io_t;

const encoder_io_t encoderIO[4] =
{
        {
                .tim = TIM3,
                .htim = &htim3,
                .pin =
                {
                    { ENC_ONE_CH1_PIO, ENC_ONE_CH1, GPIO_AF2_TIM3 } ,
                    { ENC_ONE_CH2_PIO, ENC_ONE_CH2, GPIO_AF2_TIM3 }
                }
        },
        {
                .tim = TIM4,
                .htim = &htim4,
                .pin =
                {
                    { ENC_TWO_CH1_PIO, ENC_TWO_CH1, GPIO_AF2_TIM4 } ,
                    { ENC_TWO_CH2_PIO, ENC_TWO_CH2, GPIO_AF2_TIM4 }
                }
        },
        {
                .tim = TIM5,
                .htim = &htim5,
                .pin =
                {
                    { ENC_THREE_CH1_PIO, ENC_THREE_CH1, GPIO_AF2_TIM5 } ,
                    { ENC_THREE_CH2_PIO, ENC_THREE_CH2, GPIO_AF2_TIM5 }
                }
        },
        {
                .tim = TIM8,
                .htim = &htim8,
                .pin =
                {
                    { FREQ_ENC_CH1_PIO, FREQ_ENC_CH1, GPIO_AF3_TIM8 } ,
                    { FREQ_ENC_CH2_PIO, FREQ_ENC_CH2, GPIO_AF3_TIM8 }
                }
        }
};

/**
 * @brief   初始化指定 ID 的旋转编码器
 * @details 复位编码器状态变量并将硬件定时器配置为正交编码器接口,
 *          然后启动 TIM 编码器模式(通道 1 和通道 2)。
 * @param   id 编码器索引,取值参见 enum EncoderId(ENC1、ENC2、ENC3、ENCFREQ)
 */
void UiRotaryEncoderInit(uint8_t id)
{
#ifdef UI_BRD_MCHF
    // MCHF 单编码器硬件布局只允许启动 E4/ENCFREQ（TIM8，PC6/PC7）。
    // 保留 ENC1-ENC3 的 ID 与旧接口，避免上层尚未迁移的读取代码越界或崩溃。
    if (id != ENCFREQ)
    {
        return;
    }
#endif

    const encoder_io_t* encIO = &encoderIO[id];
    // 初始化编码器状态
    encSel[id].value_old      = 0;
    encSel[id].value_new          = ENCODER_RANGE;
    encSel[id].de_detent          = 0;
    encSel[id].tim                = encIO->tim;
    HAL_TIM_Encoder_Start(encIO->htim, TIM_CHANNEL_1 | TIM_CHANNEL_2);

#if 0
    GPIO_InitTypeDef            GPIO_InitStructure;

    GPIO_InitStructure.Mode  = GPIO_MODE_AF_PP;
    GPIO_InitStructure.Speed = GPIO_SPEED_LOW;
    GPIO_InitStructure.Pull  = GPIO_PULLUP;

    for (uint32_t pinIdx = 0; pinIdx < 2; pinIdx++)
    {
        GPIO_InitStructure.Alternate = encIO->pin[pinIdx].af;
        GPIO_InitStructure.Pin = encIO->pin[pinIdx].pin;
        GPIO_Init(encIO->pin[pinIdx].pio, &GPIO_InitStructure);
    }


    TIM_TimeBaseInitTypeDef     TIM_TimeBaseStructure;

    TIM_TimeBaseStructure.TIM_Period = (ENCODER_RANGE/ENCODER_LOG_D) + (ENCODER_FLICKR_BAND*2); // 量程 + 3 + 3
    TIM_TimeBaseStructure.TIM_Prescaler = 0;
    TIM_TimeBaseStructure.TIM_ClockDivision = 0;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;

    TIM_EncoderInterfaceConfig(encIO->tim,TIM_EncoderMode_TI12,TIM_ICPolarity_Falling,TIM_ICPolarity_Falling);

    TIM_TimeBaseInit(encIO->tim, &TIM_TimeBaseStructure);
    TIM_Cmd(encIO->tim, ENABLE);
#endif
}


/**
 * @brief 初始化频率编码器(ENCFREQ)
 */
void UiRotaryFreqEncoderInit(void)
{
#ifdef UI_BRD_MCHF
    // CubeMX 启动代码会先配置 TIM3/TIM4/TIM5。单编码器 MCHF 在这里释放
    // E1-E3 的定时器时钟和 GPIO，使 PB4/PB5、PD12/PD13、PA0/PA1 不再
    // 作为编码器输入运行。
    HAL_TIM_Encoder_DeInit(&htim3);
    HAL_TIM_Encoder_DeInit(&htim4);
    HAL_TIM_Encoder_DeInit(&htim5);
#endif

    ///RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM8, ENABLE);
    UiRotaryEncoderInit(ENCFREQ);
}

/**
 * @brief 旧版 ENC1 初始化兼容入口；单编码器布局中不启动硬件
 */
void UiRotaryEncoderOneInit(void)
{
    ///RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    UiRotaryEncoderInit(ENC1);
}

/**
 * @brief 旧版 ENC2 初始化兼容入口；单编码器布局中不启动硬件
 */
void UiRotaryEncoderTwoInit(void)
{
    ///RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);
    UiRotaryEncoderInit(ENC2);
}

/**
 * @brief 旧版 ENC3 初始化兼容入口；单编码器布局中不启动硬件
 */
void UiRotaryEncoderThreeInit(void)
{
    ///RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM5, ENABLE);
    UiRotaryEncoderInit(ENC3);
}


/**
 * @brief   读取指定编码器自上次读取以来的计数变化量
 * @details 从定时器计数器读取当前值,处理上溢/下溢回绕,
 *          并执行软件去定位(de-detent)处理后返回差值。
 * @param   encId 编码器索引,取值参见 enum EncoderId
 * @return  编码器计数差值;无变化或 ID 无效时返回 0
 */
int UiDriverEncoderRead(const uint32_t encId)
{
    bool no_change = false;
    int pot_diff = 0;
    int32_t delta;

    // ENC1-ENC3 在单编码器布局中不会启动；其 tim 保持为 NULL。
    // 旧 UI 代码在完成迁移前仍可能轮询这些 ID，此时安全地返回无变化。
    if (encId < ENC_MAX && encSel[encId].tim != NULL)
    {
        encSel[encId].value_new = encSel[encId].tim->CNT;

        if (encSel[encId].value_old != encSel[encId].value_new)
        {
        	// 检查上溢/下溢跨越
        	delta=encSel[encId].value_new - encSel[encId].value_old;
        	if(delta>(ENCODER_RANGE/2))
        	{
        		delta-=ENCODER_RANGE+1;
        	}
        	else if(delta<-(ENCODER_RANGE/2))
        	{
        		delta+=ENCODER_RANGE+1;
        	}
        }
        else
        {
        	no_change = true;
        }


        // 软件去定位(de-detent)处理
        // 保留此代码,但认为它没有用处,因为我们的编码器(定位点数)=(每圈步数)。03.06.2018 SP9BSL

        if (no_change == false)
        {
            encSel[encId].de_detent+=abs(delta);// 修正后的定位行为
            // 双重计数现在会被处理 - 不会丢失计数!
            if (encSel[encId].de_detent < USE_DETENTED_VALUE)
            {
                encSel[encId].value_old = encSel[encId].value_new;  // 更新并跳过
                no_change = true;
            }
            else
            {
                encSel[encId].de_detent = 0;
            }
        }
        // 编码器值转换为差值
        if (no_change == false)
        {
            pot_diff = delta;
            encSel[encId].value_old = encSel[encId].value_new;
        }
    }
    return pot_diff;
}

// 仅暂时保留以供参考。

/*

int UiDriverEncoderRead(const uint32_t encId)
{
    bool no_change = false;
    int pot_diff = 0;

    if (encId < ENC_MAX)
    {
        encSel[encId].value_new = encSel[encId].tim->CNT;
        // 忽略低值抖动
        if (encSel[encId].value_new < ENCODER_FLICKR_BAND)
        {
            no_change = true;
        }
        else if (encSel[encId].value_new >
                 (ENCODER_RANGE / ENCODER_LOG_D) + ENCODER_FLICKR_BAND)
        {
            no_change = true;
        }
        else if (encSel[encId].value_old == encSel[encId].value_new)
        {
            no_change = true;
        }

        // 软件去定位(de-detent)处理

        if (no_change == false)
        {
            encSel[encId].de_detent+=abs(encSel[encId].value_new - encSel[encId].value_old);// 修正后的定位行为
            // 双重计数现在会被处理 - 不会丢失计数!
            if (encSel[encId].de_detent < USE_DETENTED_VALUE)
            {
                encSel[encId].value_old = encSel[encId].value_new;  // 更新并跳过
                no_change = true;
            }
            else
            {
                encSel[encId].de_detent = 0;
            }
        }
        // 编码器值转换为差值
        if (no_change == false)
        {
            pot_diff = encSel[encId].value_new - encSel[encId].value_old;
            encSel[encId].value_old = encSel[encId].value_new;
        }
    }
    return pot_diff;
}
  */
