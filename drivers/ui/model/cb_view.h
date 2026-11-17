/**
 * @file cb_view.h
 * @brief CB 模式界面快照。
 *
 * 由 ui_model.c 从 CB 控制层的状态(cb_state.h)填写,经 UiModel_CbCurrent() 取用;
 * 视图(screen_cb.c)只读这份快照,不碰 ts / df / cb。
 * 不放进 ui_model_t 是为了避免头文件循环(本文件要用 ui_model.h 里的类别与按键状态类型)。
 *
 * 字段只描述"该显示什么",不描述"画成什么颜色"——配色由视图按类别决定。
 */

#ifndef __CB_VIEW_H
#define __CB_VIEW_H

#include <stdbool.h>
#include <stdint.h>

#include "ui_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/** E4 选项条最多显示几项(CB 子集)。 */
#define CB_E4_MAX       20
/** 邻近信道条的格数(当前信道在正中)。 */
#define CB_NEIGHBORS    5
/** S 表段数,和主屏电平表一致。 */
#define CB_METER_SEGS   30

typedef struct
{
    const char*   short_name;   /**< 格子上的缩写 */
    const char*   long_name;    /**< 左侧卡片上的全称 */
    ui_category_t cat;          /**< 决定族色 */
    char          value[10];    /**< 当前值 */
} cb_e4_item_t;

typedef struct
{
    uint8_t  channel;           /**< 信道号(1..80,和地区表一致) */
    uint8_t  level;             /**< 活动强度 0..100(取自 FFT 在该信道带宽内的能量) */
} cb_neighbor_t;

typedef struct
{
    /* ---- 信道 ---- */
    uint8_t     channel;        /**< 当前信道号 */
    uint32_t    freq_hz;        /**< 当前信道频率 */
    const char* region_text;    /**< "CEPT 40" / "DE 80" / "UK 27/81" … */
    const char* mode_text;      /**< "AM" / "FM" / "USB" / "LSB" */
    char        power_text[8];  /**< "4W" / "1W" */
    bool        reg_b;          /**< 工作在信道寄存器 B(对应 SDR 的 VFO B) */
    uint8_t     other_channel;  /**< 另一个寄存器的信道 */
    uint32_t    other_freq_hz;

    /* ---- 状态旗标(只显示开着的) ---- */
    bool        emergency;      /**< 当前是紧急信道(9 号) */
    bool        favorite;       /**< 当前信道在收藏里 */
    bool        scan;           /**< 正在扫描 */
    bool        dual_watch;     /**< 双守 A/B */
    bool        roger;          /**< 尾音开 */
    bool        lock;           /**< 频率锁 */

    /* ---- 收发 ---- */
    bool        tx;             /**< 正在发射 */
    bool        busy;           /**< 静噪已打开(有信号) */
    uint8_t     s_seg;          /**< 接收:S 表亮几段(0..CB_METER_SEGS) */
    const char* s_text;         /**< 接收读数 "S7" / "S9+10"(静态串) */
    uint8_t     sql_seg;        /**< 静噪门限落在第几段(0 = 静噪关) */
    bool        sql_adjusting;  /**< E4 正在调静噪(门限标记变琥珀) */
    uint8_t     po_seg;         /**< 发射:输出功率段数 */
    const char* po_text;        /**< 发射读数 "3.8W"(静态串) */

    /* ---- 邻近信道条 ---- */
    cb_neighbor_t nb[CB_NEIGHBORS];

    /* ---- E4 选项条(CB 子集,已按可用性过滤) ---- */
    uint8_t      e4_count;
    uint8_t      e4_cursor;
    bool         e4_adjusting;
    ui_e4_mode_t e4_mode;       /**< 编码器当前管什么(NAV/SET/TUNE=选信道/菜单…),状态徽章用 */
    uint16_t     e4_hold_pm;    /**< E4 键长按进度 0..1000 */
    cb_e4_item_t e4[CB_E4_MAX];

    /* ---- 底栏 ---- */
    char            fkey_text[UI_MODEL_FBUTTON_COUNT][8];
    ui_fbtn_state_t fkey_state[UI_MODEL_FBUTTON_COUNT];

    /* ---- 设备状态(状态行,E4 状态徽章右侧,和 SDR 副行同一份数据) ---- */
    uint16_t    supply_cv;      /**< 电源电压,0.01 V;低于门限视为没有读数 */
    bool        rtc_valid;      /**< 有 RTC 且在工作 */
    uint8_t     rtc_h;          /**< RTC 时 */
    uint8_t     rtc_m;          /**< RTC 分 */
    uint8_t     rtc_s;          /**< RTC 秒 */
} ui_cb_view_t;

/** 收发信机的两种平行模式(PC13 短按切换);与 cb_state.h 的 APP_MODE_* 数值一致。 */
typedef enum
{
    UI_APP_SDR = 0,
    UI_APP_CB,
} ui_app_mode_t;

/** 最近一帧的 CB 快照(UiModel_Tick() 每轮刷新;SDR 模式下内容无意义)。 */
const ui_cb_view_t* UiModel_CbCurrent(void);

#ifdef __cplusplus
}
#endif

#endif /* __CB_VIEW_H */
