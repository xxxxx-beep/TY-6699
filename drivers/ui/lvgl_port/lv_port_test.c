/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file lv_port_test.c
 * @brief P1 的验证画面:只证明"能刷、刷得对、刷得够快",不接管现有界面。
 *
 * 画面上有:
 *  - 8 条标准色竖条:颜色顺序不对(比如红蓝互换)说明字节序配错了;
 *  - 一行文字:说明 LVGL 版本与条带高度;
 *  - 一行耗时:最近一次 flush 与历史最大 flush 的毫秒数;
 *  - 一个来回移动的小方块:肉眼判断流畅度。
 */

#include "lv_port.h"

#ifdef UHSDR_LVGL_P1_TEST

#include <stdio.h>

#include "lvgl.h"
#include "ui_lcd_hy28.h"
#include "uhsdr_board.h"

/* 红 绿 蓝 白 黑 青 品红 黄 —— 标准彩条顺序 */
static const uint32_t test_bar_colors[8] = {
    0xFF0000, 0x00FF00, 0x0000FF, 0xFFFFFF,
    0x000000, 0x00FFFF, 0xFF00FF, 0xFFFF00
};

/** 在当前屏幕上画好测试图案,返回需要每帧更新的两个对象。 */
static void UiLvgl_BuildPattern(lv_obj_t **timing_label, lv_obj_t **mover)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(scr, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_screen_load(scr);

    for (uint8_t i = 0; i < 8; i++)
    {
        lv_obj_t *bar = lv_obj_create(scr);
        lv_obj_remove_style_all(bar);
        lv_obj_set_size(bar, 40, 160);
        lv_obj_set_pos(bar, (int32_t)i * 40, 0);
        lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(bar, lv_color_hex(test_bar_colors[i]), 0);
    }

    lv_obj_t *info = lv_label_create(scr);
    lv_label_set_text(info, "LVGL 9.6  320x240  stripe 20");
    lv_obj_set_style_text_color(info, lv_color_white(), 0);
    lv_obj_set_pos(info, 6, 166);

    *timing_label = lv_label_create(scr);
    lv_obj_set_style_text_color(*timing_label, lv_color_hex(0x00FF00), 0);
    lv_obj_set_pos(*timing_label, 6, 190);

    *mover = lv_obj_create(scr);
    lv_obj_remove_style_all(*mover);
    lv_obj_set_size(*mover, 20, 20);
    lv_obj_set_style_bg_opa(*mover, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(*mover, lv_color_hex(0x00FFFF), 0);
    lv_obj_set_pos(*mover, 0, 214);
}

void UiLvgl_P1TestScreen(void)
{
    /* 启动流程里背光还没开,测试期间得自己开,否则屏是黑的 */
    UiLcdHy28_BacklightEnable(true);

    UiLvgl_Init();
    UiLvgl_DisplayInit();

    lv_obj_t *timing_label = NULL;
    lv_obj_t *mover = NULL;
    UiLvgl_BuildPattern(&timing_label, &mover);

    const uint32_t start = HAL_GetTick();
    uint32_t last_text_ms = 0;
    int32_t mover_x = 0;
    int32_t mover_dir = 3;
    char buf[64];

    while ((HAL_GetTick() - start) < 2000U)
    {
        lv_timer_handler();

        /* 方块来回移动,用来肉眼看流畅度 */
        mover_x += mover_dir;
        if (mover_x > 300)
        {
            mover_x = 300;
            mover_dir = -3;
        }
        else if (mover_x < 0)
        {
            mover_x = 0;
            mover_dir = 3;
        }
        lv_obj_set_pos(mover, mover_x, 214);

        /* 每 200 ms 刷新一次耗时文字,避免文字本身主导开销 */
        const uint32_t now = HAL_GetTick();
        if (now - last_text_ms >= 200U)
        {
            last_text_ms = now;
            snprintf(buf, sizeof(buf), "flush %lu us   max %lu us",
                     (unsigned long)(UiLvgl_LastFlushCycles / 168U),
                     (unsigned long)(UiLvgl_MaxFlushCycles / 168U));
            lv_label_set_text(timing_label, buf);
        }

        HAL_Delay(5);
    }

    UiLvgl_Deinit();
}

#else

void UiLvgl_P1TestScreen(void)
{
}

#endif
