/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file lv_port.c
 * @brief LVGL 移植层(P0:仅冒烟测试)。
 *
 * 为什么要这一步:LVGL 是静态库,没有被引用时链接器一个符号都不会拉进来,
 * 关闭状态下的体积增量自然是 0,但这并不能说明打开后要花多少空间。
 * 所以 P0 提供一个"打开开关就调用一次 lv_init/lv_deinit"的路径,
 * 让链接器把 core/draw/字体这些真正会用到的东西全部拉进镜像,
 * 从而得到一个可信的地板价。
 *
 * 注意:这里刻意不调用 lv_timer_handler(),也不创建 display,
 * 所以屏幕上不会出现任何变化。
 */

#include "lv_port.h"

#ifdef UHSDR_LVGL_P0

#include "lvgl.h"

void UiLvgl_P0SmokeTest(void)
{
    /* volatile 防优化:确保 lv_init/lv_deinit 真的被执行,不会被内联掉 */
    static volatile bool lvgl_was_initialized;

    lv_init();
    lvgl_was_initialized = lv_is_initialized();
    (void)lvgl_was_initialized;
    lv_deinit();
}

#else

void UiLvgl_P0SmokeTest(void)
{
    /* 未开启测量开关:不引用 LVGL,整个库会被 gc-sections 剔除 */
}

#endif
