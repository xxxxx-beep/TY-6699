/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file lv_port.c
 * @brief LVGL 移植层的初始化部分(时基、内存池、DWT 计时)。
 *
 * 两种编译形态:
 *  - 只定义 UHSDR_LVGL_P0:只做 lv_init/lv_deinit,用来量体积,不碰屏幕;
 *  - 定义 UHSDR_LVGL_P1:真正建显示并刷测试画面,见 lv_port_display.c。
 * 两个都没定义时,本文件只产出空函数,LVGL 不会进入镜像。
 */

#include "lv_port.h"

#if defined(UHSDR_LVGL_P0) || defined(UHSDR_LVGL_P1)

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

void UiLvgl_P0SmokeTest(void)
{
    UiLvgl_Init();
    UiLvgl_Deinit();
}

void UiLvgl_TaskHandler(void)
{
    /* 主屏从模型快照取数,值没变就不会产生脏区域 */
    UiScreenMain_Task();

    /* LV_DEF_REFR_PERIOD 已经在 lv_conf 里设成 33ms,这里不用再限流;
       没有脏区域时 LVGL 直接返回,开销可以忽略 */
    lv_timer_handler();
}

#else

/* 两个开关都没打开:不引用 LVGL,整个库会被 gc-sections 剔除 */

void UiLvgl_Init(void)
{
}

void UiLvgl_Deinit(void)
{
}

void UiLvgl_P0SmokeTest(void)
{
}

void UiLvgl_TaskHandler(void)
{
}

#endif
