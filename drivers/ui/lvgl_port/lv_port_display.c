/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file lv_port_display.c
 * @brief LVGL 显示端口:绘制缓冲 + 零拷贝 flush。
 *
 * 链路:LVGL 在绘制缓冲里按面板字节序(RGB565_SWAPPED)渲染 → flush 里
 * 直接把这整块缓冲交给 SPI DMA → 等传输完成 → 放行 LVGL。
 *
 * 关键点:
 *  - 绘制缓冲必须在主 SRAM(CCM 是 DMA 访问不到的),这里放在 .bss 默认段;
 *  - 不能走 UiLcdHy28_BulkWrite,它会就地 __REV16 把缓冲翻坏,
 *    所以用新增的 UiLcdHy28_BulkWriteRaw;
 *  - flush 返回前必须等 DMA 结束,否则 LVGL 会覆盖正在发送的内存。
 */

#include "lv_port.h"

#ifdef UHSDR_LVGL_P1

#include "lvgl.h"
#include "ui_lcd_hy28.h"
#include "uhsdr_board.h"

/** 条带高度:320x20 一块 = 12.8 KB,整屏刷 12 次。 */
#define LVGL_STRIPE_ROWS    20
#define LVGL_HOR_RES        320
#define LVGL_VER_RES        240

/** LVGL 的绘制缓冲。必须 4 字节对齐,且位于 DMA 可达的主 SRAM。 */
static uint16_t lv_draw_buf[LVGL_HOR_RES * LVGL_STRIPE_ROWS] __attribute__((aligned(4)));

volatile uint32_t UiLvgl_LastFlushCycles = 0;
volatile uint32_t UiLvgl_MaxFlushCycles = 0;

static lv_display_t *lv_disp;

/**
 * @brief flush 回调:把 LVGL 刚渲染好的区域直接推给 SPI DMA。
 *
 * PARTIAL 模式下 px_map 指向的缓冲里正好是这个区域的 w*h 个像素、连续存放,
 * 因此不需要任何中间拷贝。
 */
static void UiLvgl_Flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    const uint32_t t0 = DWT->CYCCNT;

    const uint16_t w = (uint16_t)(area->x2 - area->x1 + 1);
    const uint16_t h = (uint16_t)(area->y2 - area->y1 + 1);

    UiLcdHy28_BulkPixel_OpenWrite((ushort)area->x1, w, (ushort)area->y1, h);
    UiLcdHy28_BulkWriteRaw((uint16_t *)px_map, (uint32_t)w * (uint32_t)h);
    UiLcdHy28_BulkPixel_FinishWrite();

    const uint32_t dt = DWT->CYCCNT - t0;
    UiLvgl_LastFlushCycles = dt;
    if (dt > UiLvgl_MaxFlushCycles)
    {
        UiLvgl_MaxFlushCycles = dt;
    }

    lv_display_flush_ready(disp);
}

void UiLvgl_DisplayInit(void)
{
    lv_disp = lv_display_create(LVGL_HOR_RES, LVGL_VER_RES);

    /* 先定色深:面板要的是高字节在前的 RGB565,让 LVGL 直接按这个顺序渲染 */
    lv_display_set_color_format(lv_disp, LV_COLOR_FORMAT_RGB565_SWAPPED);
    lv_display_set_buffers(lv_disp, lv_draw_buf, NULL, sizeof(lv_draw_buf),
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(lv_disp, UiLvgl_Flush);
}

#else

void UiLvgl_DisplayInit(void)
{
}

volatile uint32_t UiLvgl_LastFlushCycles = 0;
volatile uint32_t UiLvgl_MaxFlushCycles = 0;

#endif
