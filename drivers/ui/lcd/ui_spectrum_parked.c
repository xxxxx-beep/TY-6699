/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file ui_spectrum_parked.c
 * @brief 频谱引擎下线期间的空壳。
 *
 * 只有在 CMake 里打开 UHSDR_LVGL_UI 时才参与编译(ui_spectrum.c 同时被移出
 * 构建)。它做两件事:
 *
 *  1. 定义 `sd` —— 菜单和 ui_driver.c 仍然会读 sd.magnify / sd.Slayout 之类的
 *     标量字段,所以这个符号不能消失;
 *  2. 把 ui_spectrum.h 里那组接口变成空实现,让调用方不必到处写 #ifdef。
 *
 * 为什么值得单独开一个文件:真正占 RAM 的不是这些函数,而是 `SpectrumDisplay`
 * 里那几块缓冲(FFT 环形缓冲、IQ 样本、瀑布图,合计约 34 KB)。它们在
 * ui_spectrum.h 里被 UHSDR_LVGL_UI 关掉了,所以这里的 `sd` 只有几百字节。
 * 剩下的 34 KB 就这样从镜像里彻底消失,而不是"分配了但不用"。
 *
 * P4 用 LVGL 重做频谱时,按下面的顺序收拾:
 *   - 把 ui_spectrum.c 放回构建、把本文件移出;
 *   - 恢复 ui_spectrum.h 里被关掉的那几块缓冲(或换成 LVGL 的 canvas 缓冲);
 *   - 恢复 audio_driver.c 里 AudioDriver_SpectrumCopyIqBuffers() 的函数体;
 *   - 去掉 ui_driver.c 顶部对 UiSpectrum_* 的宏屏蔽。
 */

#include "ui_spectrum.h"

#if defined(UHSDR_LVGL_UI)

/*
 * 未使用的静态版面,只为了让 sd.Slayout 不是野指针。
 *
 * ui_driver.c 里有几处直接解引用 sd.Slayout->full(发射功率告警、保存配置的
 * 提示框都用它算屏幕中线)。频谱引擎下线后没有人给这个指针赋值,必须给个
 * 落点 —— 全零即可:那些调用最终都落在被屏蔽的落笔函数上,坐标是多少无所谓。
 */
static SpectrumAreas_t ui_spectrum_parked_layout;

SpectrumDisplay sd =
{
    .Slayout = &ui_spectrum_parked_layout,
};

void UiSpectrum_Init(void)
{
}

void UiSpectrum_Clear(void)
{
}

void UiSpectrum_Redraw(void)
{
}

void UiSpectrum_WaterfallClearData(void)
{
}

void UiSpectrum_DisplayFilterBW(void)
{
}

void UiSpectrum_InitCwSnapDisplay(bool visible)
{
    (void)visible;
}

void UiSpectrum_ResetSpectrum(void)
{
}

void UiSpectrum_CalculateDisplayFilterBW(float32_t* width_pixel_,
                                         float32_t* left_filter_border_pos_)
{
    /* 调用方拿到 0 就会画一条零宽的带宽线 —— 反正它画在空白的频谱区上 */
    if (width_pixel_ != NULL)
    {
        *width_pixel_ = 0.0f;
    }

    if (left_filter_border_pos_ != NULL)
    {
        *left_filter_border_pos_ = 0.0f;
    }
}

uint16_t UiSprectrum_CheckNewGraticulePos(uint16_t new_y)
{
    return new_y;
}

#endif /* UHSDR_LVGL_UI */
