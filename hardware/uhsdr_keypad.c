/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **                    适用于基于 STM32 的 SDR 收发器的强大固件                     **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  许可证:        GNU GPLv3                                                       **
 ************************************************************************************/
#include <assert.h>

#include "uhsdr_board_config.h"
#include "uhsdr_keypad.h"
#include "gpio.h"

// 按键映射结构
// 表示一个可通过 GPIO 按下的物理按键
typedef struct
{
    GPIO_TypeDef*   keyPort;
    uint16_t        keyPin;
    uint16_t        button_id;
    const char*     label;

} Keypad_KeyPhys_t;

// 表示一个逻辑按钮
typedef struct
{
    uint16_t        button_id;
    const char*     label;
} UhsdrButtonLogical_t;

typedef struct
{
    const Keypad_KeyPhys_t* map;
    uint32_t num;
} UhsdrHwKey_t;

const Keypad_KeyPhys_t* bm_set_normal;
#ifdef UI_BRD_MCHF
const Keypad_KeyPhys_t* bm_set_rtc;
#endif

// -------------------------------------------------------
// 跨端口按钮映射的常量声明
// - 移动按钮位置时请更新!!!
// 此数组中的顺序与功能方面无关
const Keypad_KeyPhys_t bm_set_normal_arr[] =
{
        {BUTTON_M2_PIO,     BUTTON_M2,      BUTTON_M2_PRESSED,      "S3"},
        {BUTTON_G3_PIO,     BUTTON_G3,      BUTTON_G3_PRESSED,      "S2"},
        {BUTTON_G2_PIO,     BUTTON_G2,      BUTTON_G2_PRESSED,      "S1"},
        {BUTTON_BNDM_PIO,   BUTTON_BNDM,    BUTTON_BNDM_PRESSED,    "S4"},
        {BUTTON_G4_PIO,     BUTTON_G4,      BUTTON_G4_PRESSED,      "S5"},
        {BUTTON_M3_PIO,     BUTTON_M3,      BUTTON_M3_PRESSED,      "S6"},
#ifdef UI_BRD_MCHF
        {BUTTON_STEPM_PIO,  BUTTON_STEPM,   BUTTON_E4_SWITCH_PRESSED, "E4SW"},
#else
        {BUTTON_STEPM_PIO,  BUTTON_STEPM,   BUTTON_STEPM_PRESSED,   "S7"},
#endif
        {BUTTON_STEPP_PIO,  BUTTON_STEPP,   BUTTON_STEPP_PRESSED,   "S8"},
        {BUTTON_M1_PIO,     BUTTON_M1,      BUTTON_M1_PRESSED,      "S9"},
        {BUTTON_F3_PIO,     BUTTON_F3,      BUTTON_F3_PRESSED,      "S10"},
        {BUTTON_F1_PIO,     BUTTON_F1,      BUTTON_F1_PRESSED,      "S11"},
        {BUTTON_F2_PIO,     BUTTON_F2,      BUTTON_F2_PRESSED,      "S12"},
        {BUTTON_F4_PIO,     BUTTON_F4,      BUTTON_F4_PRESSED,      "S13"},
        {BUTTON_BNDP_PIO,   BUTTON_BNDP,    BUTTON_BNDP_PRESSED,    "S14"},
        {BUTTON_F5_PIO,     BUTTON_F5,      BUTTON_F5_PRESSED,      "S15"},
        {BUTTON_G1_PIO,     BUTTON_G1,      BUTTON_G1_PRESSED,      "S16"},
        {BUTTON_PWR_PIO,    BUTTON_PWR,     BUTTON_PWR_PRESSED,     "S17"},
#ifdef UI_BRD_OVI40
        {BUTTON_E1_PIO,     BUTTON_E1,      BUTTON_E1_PRESSED,      "E1"},
        {BUTTON_E2_PIO,     BUTTON_E2,      BUTTON_E2_PRESSED,      "E2"},
        {BUTTON_E3_PIO,     BUTTON_E3,      BUTTON_E3_PRESSED,      "E3"},
        {BUTTON_E4_PIO,     BUTTON_E4,      BUTTON_E4_PRESSED,      "E4"},
        {BUTTON_S18_PIO,    BUTTON_S18,     BUTTON_L1_PRESSED,      "S18"},
        {BUTTON_S19_PIO,    BUTTON_S19,     BUTTON_F6_PRESSED,      "S19"},
#endif
        // 这必须是最后一个条目
        {NULL,              0,              0,                      NULL}
};

const Keypad_KeyPhys_t* bm_set_normal = &bm_set_normal_arr[0];

#ifdef UI_BRD_MCHF
const Keypad_KeyPhys_t bm_set_rtc_arr[] =
{
        // RTC 改装的替代映射
        {BUTTON_M2_PIO,         BUTTON_M2,      BUTTON_M2_PRESSED,      "S3"},
        {BUTTON_G3_PIO,         BUTTON_G3,      BUTTON_G3_PRESSED,      "S2"},
        {BUTTON_G2_PIO,         BUTTON_G2,      BUTTON_G2_PRESSED,      "S1"},
        {BUTTON_BNDM_PIO,       BUTTON_BNDM,    BUTTON_BNDM_PRESSED,    "S4"},
        {BUTTON_G4_PIO,         BUTTON_G4,      BUTTON_G4_PRESSED,      "S5"},
        {BUTTON_M3_PIO,         BUTTON_M3,      BUTTON_M3_PRESSED,      "S6"},
        {BUTTON_STEPM_PIO,      BUTTON_STEPM,   BUTTON_E4_SWITCH_PRESSED, "E4SW"},
        {BUTTON_STEPP_PIO,      BUTTON_STEPP,   BUTTON_STEPP_PRESSED,   "S8"},
        {BUTTON_M1_PIO_RTC,     BUTTON_M1_RTC,  BUTTON_M1_PRESSED,      "S9"},
        {BUTTON_F3_PIO_RTC,     BUTTON_F3_RTC,  BUTTON_F3_PRESSED,      "S10"},
        {BUTTON_F1_PIO,         BUTTON_F1,      BUTTON_F1_PRESSED,      "S11"},
        {BUTTON_F2_PIO,         BUTTON_F2,      BUTTON_F2_PRESSED,      "S12"},
        {BUTTON_F4_PIO,         BUTTON_F4,      BUTTON_F4_PRESSED,      "S13"},
        {BUTTON_BNDP_PIO,       BUTTON_BNDP,    BUTTON_BNDP_PRESSED,    "S14"},
        {BUTTON_F5_PIO,         BUTTON_F5,      BUTTON_F5_PRESSED,      "S15"},
        {BUTTON_G1_PIO,         BUTTON_G1,      BUTTON_G1_PRESSED,      "S16"},
        {BUTTON_PWR_PIO,        BUTTON_PWR,     BUTTON_PWR_PRESSED,     "S17"},

        // 这必须是最后一个条目
        {NULL,                  0,              0,                      NULL},
};

const Keypad_KeyPhys_t* bm_set_rtc = &bm_set_rtc_arr[0];
#endif

// 所有支持的逻辑按钮
// 此列表中的顺序必须与枚举中的
// 顺序一致
const UhsdrButtonLogical_t buttons[BUTTON_NUM] =
{
        {BUTTON_M2_PRESSED,     "M2"},     // 0 / S3
        {BUTTON_G3_PRESSED,     "G3"},     // 1 / S2
        {BUTTON_G2_PRESSED,     "G2"},     // 2 / S1
        {BUTTON_BNDM_PRESSED,   "Band-"},   // 3 / S4
        {BUTTON_G4_PRESSED,     "G4"},     // 4 / S5
        {BUTTON_M3_PRESSED,     "M3"},     // 5 / S6
#ifdef UI_BRD_MCHF
        {BUTTON_E4_SWITCH_PRESSED, "E4 Switch"}, // 6 / PC4 (原 Step-)
#else
        {BUTTON_STEPM_PRESSED,  "Step-"},  // 6 / S7
#endif
        {BUTTON_STEPP_PRESSED,  "Step+"},  // 7 / S8
        {BUTTON_M1_PRESSED,     "M1"},     // 8 / S9
        {BUTTON_F3_PRESSED,     "F3"},     // 9 / S10
        {BUTTON_F1_PRESSED,     "F1"},     // 10 / S11
        {BUTTON_F2_PRESSED,     "F2"},     // 11 / S12
        {BUTTON_F4_PRESSED,     "F4"},     // 12 / S13
        {BUTTON_BNDP_PRESSED,   "Band+"},   // 13 / S14
        {BUTTON_F5_PRESSED,     "F5"},     // 14 / S15
        {BUTTON_G1_PRESSED,     "G1"},     // 15 / S16
        {BUTTON_PWR_PRESSED,    "Power"},       // 16 / S17 电源按钮
#ifdef UI_BRD_OVI40
        {BUTTON_E1_PRESSED,     "E1" },
        {BUTTON_E2_PRESSED,     "E2" },
        {BUTTON_E3_PRESSED,     "E3" },
        {BUTTON_E4_PRESSED,     "E4" },
        {BUTTON_F6_PRESSED,     "F6" },
        {BUTTON_L1_PRESSED,     "L1" },
#endif
};

// 初始按键映射是默认映射
UhsdrHwKey_t hwKeys = { .map = &bm_set_normal_arr[0], .num = 0 };

// FIXME? 我们会在中断中改变这些的状态吗?也许标记为 volatile 更安全?
uint32_t buttonStates; // 逻辑按钮
uint32_t keyStates; // 硬件扫描按键

/*
 * "刚按下去"的按钮位图(边沿,不是电平)。
 *
 * 为什么需要:LVGL 刷一帧能占住主循环上百毫秒(3D 瀑布那屏尤其明显),
 * 一次几十毫秒的单击可能整个落在两次状态机取样之间,状态机只看到"已经松开",
 * 这次按键就丢了。这里记录按下的边沿,让状态机补一次短按。
 *
 * 只记边沿、不记电平,是关键:按电平记的话,按住期间每轮扫描都会重新置位,
 * 状态机处理完一次单击后还会剩一个残留位,于是同一次按键被认成两次。
 * 扫描在音频中断里以 1500 Hz 跑(见 UiDriver_Callback_AudioISR),所以
 * "按下—松开都发生在主循环卡住期间"也能被记下来。
 */
uint32_t buttonStatesLatch;
/** 消抖后的按钮电平(只用来产生"按下沿")。 */
static uint32_t kp_stable;
/** 每个按钮连续偏离消抖电平的扫描次数。 */
static uint8_t  kp_cnt[BUTTON_NUM];
/** 消抖所需的连续扫描次数:1500 Hz 下 5 次约 3 ms,短于最窄的人工按压。 */
#define KP_SCAN_DEBOUNCE    5u

#ifdef UI_BRD_MCHF
/**
 * @brief 切换到 RTC 版 MCHF 的按键布局,此函数仅在带 RTC 的 UI_MCHF_BRD 上调用,因为按键布局不同
 */
void Keypad_SetLayoutRTC_MCHF()
{
    hwKeys.map = &bm_set_rtc[0];
}
#endif

/**
 * @brief 判断指定逻辑按钮是否被按下
 * @param button_num 逻辑按钮编号
 * @return 被按下返回 true,否则返回 false
 */
bool Keypad_IsButtonPressed(uint32_t button_num)
{
    return ((1 << button_num) & buttonStates) != 0;
}

/**
 * @brief 判断是否有任何逻辑按钮被按下
 * @return 有按钮被按下返回 true,否则返回 false
 */
bool Keypad_IsAnyButtonPressed()
{
    return buttonStates != 0;
}

/**
 * @brief 判断指定硬件按键是否被按下
 * @param key_num 硬件按键编号
 * @return 被按下返回 true,否则返回 false
 */
bool Keypad_IsKeyPressed(uint32_t key_num)
{
    return ((1 << key_num) & keyStates) != 0;
}

/**
 * @brief 判断是否有任何硬件按键被按下
 * @return 有按键被按下返回 true,否则返回 false
 */
bool Keypad_IsAnyKeyPressed()
{
    return keyStates != 0;
}
/**
 * @brief 获取硬件按键状态位图
 * @return 硬件按键状态位图
 */
uint32_t Keypad_KeyStates()
{
    return keyStates;
}
/**
 * @brief 获取逻辑按钮状态位图
 * @return 逻辑按钮状态位图
 */
uint32_t Keypad_ButtonStates()
{
    return buttonStates;
}

/**
 * @brief 基于给定按键映射初始化按键硬件
 *
 */
void Keypad_KeypadInit()
{
    UhsdrHwKey_t* keyMap = &hwKeys;
    GPIO_InitTypeDef GPIO_InitStructure;

    // 公共初始化
    GPIO_InitStructure.Mode = GPIO_MODE_INPUT;
    GPIO_InitStructure.Speed = GPIO_SPEED_FREQ_LOW;
    GPIO_InitStructure.Pull = GPIO_PULLUP;

    // 根据公共结构体声明初始化所有硬件 GPIO
    for(keyMap->num = 0; keyMap->map[keyMap->num].keyPort != NULL; keyMap->num++)
    {
        GPIO_InitStructure.Pin = keyMap->map[keyMap->num].keyPin;
        HAL_GPIO_Init(keyMap->map[keyMap->num].keyPort, &GPIO_InitStructure);
    }
}

/**
 * @brief 按键硬件直接访问读取,返回按键是否被按下
 */
static bool Keypad_GetKeyGPIOState(const Keypad_KeyPhys_t* key)
{
    return HAL_GPIO_ReadPin(key->keyPort, key->keyPin) == 0;
}

/**
 * @brief 扫描所有已知的物理按钮并将其映射到逻辑按钮状态,
 * 必须在处理按键按下之前调用。
 */
void Keypad_Scan()
{
    /*
     * 这个函数现在会被音频中断(1500 Hz)和主循环同时调用,
     * 扫描 + 边沿计算必须是一段不被切开的临界区,否则可能算出一个假的边沿,
     * 表现就是"按一次认成两次"。20 来个 GPIO 读,关中断只有几微秒。
     */
    const uint32_t primask = __get_PRIMASK();
    __disable_irq();

    for (uint32_t key_num = 0; key_num < hwKeys.num; key_num++)
    {
        if (Keypad_GetKeyGPIOState(&hwKeys.map[key_num]))
        {
            // 正常模式下 - 返回按键值
            SET_BIT( buttonStates, ( 1 << hwKeys.map[key_num].button_id ));
            SET_BIT( keyStates, ( 1 << key_num ));
        }
        else
        {
            CLEAR_BIT( buttonStates, ( 1 << hwKeys.map[key_num].button_id ));
            CLEAR_BIT( keyStates, ( 1 << key_num ));
        }
    }

    /*
     * 按下的边沿:只记"新按下去",按住期间不会重复置位。
     *
     * 但机械抖动的上升沿也是边沿 —— 1500 Hz 采样会把几毫秒的抖动全看见,
     * 一次按压能抖出好几个沿,状态机处理完第一个,剩下的就变成"多出来的单击"。
     * 所以边沿取自消抖后的电平:同一电平要连续 kp_scan_cnt 次扫描才算数。
     * buttonStates 本身仍然是原始电平,旧代码一直按原始电平用。
     */
    for (uint32_t i = 0; i < BUTTON_NUM; i++)
    {
        const uint32_t bit = 1u << i;

        if ((buttonStates & bit) != (kp_stable & bit))
        {
            if (++kp_cnt[i] >= KP_SCAN_DEBOUNCE)
            {
                kp_cnt[i] = 0;
                kp_stable ^= bit;

                if ((kp_stable & bit) != 0u)
                {
                    buttonStatesLatch |= bit;   /* 消抖后的按下沿 */
                }
            }
        }
        else
        {
            kp_cnt[i] = 0;
        }
    }

    if (primask == 0u)
    {
        __enable_irq();
    }
}

/**
 * @brief "按过"位图:自上次消费以来至少被按下过一次的按钮。
 */
uint32_t Keypad_ButtonLatch(void)
{
    return buttonStatesLatch;
}

/**
 * @brief 清掉某个按钮的"按过"标记(状态机处理完这次按下后调用)。
 */
void Keypad_ButtonLatchConsume(uint32_t button_num)
{
    /* 读改写要原子:ISR 里的 Keypad_Scan 可能同时在置位别的位 */
    const uint32_t primask = __get_PRIMASK();
    __disable_irq();
    buttonStatesLatch &= ~(1u << button_num);
    if (primask == 0u)
    {
        __enable_irq();
    }
}

/**
 * @brief 获取指定逻辑按钮的标签名称
 * @param id_button 逻辑按钮编号
 * @return 按钮标签字符串
 */
const char* Keypad_GetLabelOfButton( uint32_t id_button )
{
    assert( id_button < sizeof( buttons ) / sizeof( UhsdrButtonLogical_t ));
    return buttons[ id_button ].label;
}
