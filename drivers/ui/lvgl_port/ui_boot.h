/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file ui_boot.h
 * @brief LVGL 启动画面:品牌区 + 可滚动的硬件自检日志 + 进度条。
 *
 * 只在构建时定义了 UHSDR_LVGL_BOOT 才有实际动作,否则所有函数都是空实现
 * (原文本启动画面继续由 UiDriver_StartUpScreenInit() 绘制)。
 *
 * 用法:在 UiDriver_StartUpScreenInit() 里调用 UiBoot_Init() 建屏,之后每完成
 * 一项硬件探测就调用对应的 UiBoot_LogXxx(),最后由 UiDriver_StartUpScreenFinish()
 * 调用 UiBoot_Finish() 收尾。
 */

#ifndef __UI_BOOT_H
#define __UI_BOOT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** 日志行的状态,决定最右侧的符号与配色。 */
typedef enum
{
    UI_BOOT_ST_OK = 0,  /**< 通过:绿色对勾 */
    UI_BOOT_ST_FAIL,    /**< 失败:红色叉 */
    UI_BOOT_ST_INFO,    /**< 提示:琥珀色感叹号 */
    UI_BOOT_ST_COUNT
} UiBootStatus_t;

/** 建立 LVGL 启动画面并点亮背光。重复调用无副作用。 */
void UiBoot_Init(void);

/** 追加一行自检日志:名称、取值/结果、状态。 */
void UiBoot_Log(const char* name, const char* value, UiBootStatus_t status);

/** 记录 RAM 容量(读取 ts.ramsize)。 */
void UiBoot_LogRam(void);

/** 记录显示屏型号与嗅探到的控制器 ID。 */
void UiBoot_LogDisplay(void);

/** 记录配置存储类型(读取 ts.configstore_in_use / ts.ee_init_stat)。 */
void UiBoot_LogConfig(void);

/** 记录音频编解码器探测结果(读取 ts.codec_present)。 */
void UiBoot_LogCodec(void);

/** 记录引导程序版本;低于 5.0.1 记为失败。 */
void UiBoot_LogBootloader(const char* version);

/** 记录本振型号与在位情况(读取 osc)。 */
void UiBoot_LogOsc(void);

/** 记录外部温度传感器(MCP9801)在位情况。 */
void UiBoot_LogTcxo(bool present);

/** 记录 SWR 桥电阻改造是否完成。 */
void UiBoot_LogSwr(bool mod_ok);

/** 记录 PA 偏置值(读取 ts.pa_bias)。 */
void UiBoot_LogPaBias(void);

/** 收尾:进度走满、底部状态定稿,然后停留 hold_ms 毫秒。 */
void UiBoot_Finish(bool ok, const char* msg, uint32_t hold_ms);

/** 启动画面是否已经建立(供调用方判断是否需要走旧文本启动画面)。 */
bool UiBoot_IsActive(void);

/**
 * @brief 拆掉启动画面,把它占的 LVGL 对象还给内存池。
 *
 * 主界面建立之前调用。LVGL 的池子只有 LV_MEM_SIZE 那么大,启动画面的
 * 十几行日志(每行 4 个对象)留着不放,后面的桌面就分不到内存了。
 * 重复调用无副作用;没有建立过启动画面时也是空操作。
 */
void UiBoot_Release(void);

#ifdef __cplusplus
}
#endif

#endif /* __UI_BOOT_H */
