/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file lv_port.c
 * @brief LVGL 移植层的初始化部分(时基、内存池、DWT 计时)。
 *
 * 显示本身见 lv_port_display.c。
 */

#include "lv_port.h"


#include "lvgl.h"
#include "uhsdr_board.h"
#include "screen_main.h"

/**
 * @brief LVGL 的毫秒时基。直接借用 HAL 的 SysTick 计数,不额外开中断。
 */
static uint32_t UiLvgl_TickGet(void)
{
    return HAL_GetTick();
}

/**
 * @brief 打开 DWT 周期计数器,用于测量 flush 的真实耗时。
 *
 * HAL_GetTick 只有 1 ms 分辨率,而一个 320x20 条带的传输是 5 ms 量级,
 * 必须用 168 MHz 的周期计数器才看得清。
 */
static void UiLvgl_EnableCycleCounter(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

void UiLvgl_Init(void)
{
    UiLvgl_EnableCycleCounter();
    lv_init();
    lv_tick_set_cb(UiLvgl_TickGet);
}

void UiLvgl_Deinit(void)
{
    lv_deinit();
}

void UiLvgl_TaskHandler(void)
{
    /* 主屏从模型快照取数,值没变就不会产生脏区域 */
    UiScreenMain_Task();

    /* LV_DEF_REFR_PERIOD 已经在 lv_conf 里设成 33ms,这里不用再限流;
       没有脏区域时 LVGL 直接返回,开销可以忽略 */
    lv_timer_handler();
}

