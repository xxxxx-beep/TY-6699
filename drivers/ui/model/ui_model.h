/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file ui_model.h
 * @brief 界面模型层:把收发信机状态压成一帧读数,供视图层消费。
 *
 * 分层的规矩(与 docs/ui-remake-plan.md 一致):
 *
 *   model  只知道 ts / df / ads / sm 这些全局量,不知道 LVGL,也不知道 LCD;
 *   view   只知道 ui_model_t,不直接读全局量,更不落笔到面板;
 *   input  只把硬件事件变成动作,动作改状态,谁都不画。
 *
 * 这一层存在的理由:旧代码里 "算出该显示什么"(取数)和 "怎么画到屏上"
 * (落笔)是缠在一起的 —— 例如 UiDriver_DisplayFreqStepSize() 既算步进文本,
 * 又画下划线,还读 ui_layout_current。只要两者还在一个函数里,换渲染器就等于重写
 * 整个文件,而且新界面迟早会和旧界面算出不一样的数字。
 *
 * 所以取数集中到这里,视图只吃快照。
 *
 * 目前(还在 P2.1)快照由 UiDriver_TaskHandler_MainTasks() 每轮主循环刷一次,
 * 消费者是空 —— 旧渲染器仍然自己取数。等 P2.3 主界面写出来,它就直接读
 * UiModel_Current()。
 */

#ifndef __UI_MODEL_H
#define __UI_MODEL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** 底栏功能按键数量(F1..F5)。 */
#define UI_MODEL_FBUTTON_COUNT  5

/** 解码文本条的缓冲长度(含结尾 0),与旧界面的文本消息行同长。 */
#define UI_MODEL_DECODE_LEN     52

/* 编号存入 EEPROM,新增选项时保留已有值。 */
enum
{
    UI_SP_STYLE_FILL = 0,
    UI_SP_STYLE_LINE = 1,
    UI_SP_STYLE_BARS = 2,
    UI_SP_STYLE_SOLID_BARS = 3,
    UI_SP_STYLE_COUNT
};

enum
{
    UI_SP_PALETTE_THEME = 0,
    UI_SP_PALETTE_PHOSPHOR = 1,
    UI_SP_PALETTE_VIOLET = 2,
    UI_SP_PALETTE_RED = 3,
    UI_SP_PALETTE_AMBER = 4,
    UI_SP_PALETTE_BLUE = 5,
    UI_SP_PALETTE_THERMAL = 6,
    UI_SP_PALETTE_GRAY = 7,
    UI_SP_PALETTE_ORANGE = 8,
    UI_SP_PALETTE_GOLD = 9,
    UI_SP_PALETTE_LIME = 10,
    UI_SP_PALETTE_TEAL = 11,
    UI_SP_PALETTE_SKY = 12,
    UI_SP_PALETTE_INDIGO = 13,
    UI_SP_PALETTE_MAGENTA = 14,
    UI_SP_PALETTE_PINK = 15,
    UI_SP_PALETTE_COUNT
};

#define UI_SP_STYLE_DEFAULT   UI_SP_STYLE_SOLID_BARS
#define UI_SP_PALETTE_DEFAULT UI_SP_PALETTE_RED

enum
{
    UI_WF_PALETTE_FOLLOW = 0,
    UI_WF_PALETTE_THEME = 1,
    UI_WF_PALETTE_PHOSPHOR = 2,
    UI_WF_PALETTE_VIOLET = 3,
    UI_WF_PALETTE_THERMAL = 4,
    UI_WF_PALETTE_GRAY = 5,
    UI_WF_PALETTE_RED = 6,
    UI_WF_PALETTE_AMBER = 7,
    UI_WF_PALETTE_BLUE = 8,
    UI_WF_PALETTE_ORANGE = 9,
    UI_WF_PALETTE_GOLD = 10,
    UI_WF_PALETTE_LIME = 11,
    UI_WF_PALETTE_TEAL = 12,
    UI_WF_PALETTE_SKY = 13,
    UI_WF_PALETTE_INDIGO = 14,
    UI_WF_PALETTE_MAGENTA = 15,
    UI_WF_PALETTE_PINK = 16,
    UI_WF_PALETTE_COUNT
};

/* 热图端点取频谱配色的主色。 */
#define UI_HEATMAP_COLD_DEFAULT UI_SP_PALETTE_BLUE
#define UI_HEATMAP_HOT_DEFAULT  UI_SP_PALETTE_RED

/**
 * @brief 界面元素的类别。视图按类别取色(色相 = 类别,见 docs/ui-visual-spec.md),
 *        模型只说"这是什么",不说"画成什么颜色"。
 */
typedef enum
{
    UI_CAT_NONE = 0,    ///< 无类别(显示、杂项)
    UI_CAT_MODE,        ///< 解调与数字模式、电键
    UI_CAT_BAND,        ///< 频段
    UI_CAT_DSP,         ///< AGC / NR / NB / 陷波 / 滤波器
    UI_CAT_AUDIO,       ///< 音频与发射处理
    UI_CAT_VFO,         ///< VFO / RIT / 调谐
} ui_category_t;

/** @brief 底栏按键的语义状态(由旧调色板颜色翻译而来)。 */
typedef enum
{
    UI_FBTN_NORMAL = 0, ///< 普通可用
    UI_FBTN_ACTIVE,     ///< 功能处于打开状态(SPLIT 开、菜单有未存改动…)
    UI_FBTN_ALERT,      ///< 发射相关的激活(TUNE 中、宏录制中)
    UI_FBTN_DISABLED,   ///< 不可用或关闭
} ui_fbtn_state_t;


/* ------------------------------------------------------------ E4 面板 */

/*
 * E4 编码器的选项表本来长在 ui_driver.c 里,并用 #ifdef UI_BRD_MCHF 圈着。
 * 它们是纯数据(名字 + 索引),没有状态,所以搬到模型层:视图要按名字铺一条
 * 横向的选项条,而视图不允许 include ui_driver.h。
 *
 * 光标的当前位置仍然由 ui_driver.c 里的 E4 状态机持有(它同时被编码器输入和
 * 菜单逻辑读写,搬动面太大),模型每帧向它要一次,写进下面的 ui_e4_view_t。
 */
/**
 * @brief E4 ADJ 模式可调整参数枚举
 *
 * 定义 ADJ (调整) 模式下所有可通过编码器调整的参数。
 * 参数按功能分组排列，部分参数仅在特定条件下可用。
 */
typedef enum
{
    E4_ADJ_AF_GAIN = 0,   ///< 音频增益 (AF Gain)
    E4_ADJ_RF_GAIN,       ///< RF 增益 / FM 静噪阈值
    E4_ADJ_RIT,           ///< RIT 偏移 (仅接收模式)
    E4_ADJ_INPUT_GAIN,    ///< 输入增益 (MIC/LINE)
    E4_ADJ_TX_COMP,       ///< 发射压缩器等级
    E4_ADJ_NB_LEVEL,      ///< 噪声抑制器 (NB) 强度
    E4_ADJ_NR_LEVEL,      ///< 降噪 (NR) 强度
    E4_ADJ_BASS,          ///< 低音增益
    E4_ADJ_TREBLE,        ///< 高音增益
    E4_ADJ_NOTCH_FREQ,    ///< 手动陷波频率
    E4_ADJ_PEAK_FREQ,     ///< 峰值滤波频率
    E4_ADJ_CW_SPEED,      ///< CW 键控速度 (WPM)
    E4_ADJ_SIDETONE,      ///< 侧音增益
    E4_ADJ_RTTY_SPEED,    ///< RTTY 速度
    E4_ADJ_RTTY_SHIFT,    ///< RTTY 频移
    E4_ADJ_PSK_SPEED,     ///< PSK 速度
    E4_ADJ_CB_REGION,     ///< CB 制式(仅 CB 模式;CEPT/FCC/DE/PL/UK)
    E4_ADJ_COUNT          ///< 参数总数
} UiE4AdjustId;

/**
 * @brief E4 QCK 模式快捷功能枚举
 *
 * 定义 QCK (快捷) 模式下所有可用的快捷功能。
 * 这些功能提供快速访问常用设置的途径。
 */
typedef enum
{
    E4_QCK_NB = 0,        ///< 噪声抑制器开关
    E4_QCK_DSP,           ///< DSP 模式切换
    E4_QCK_INPUT,         ///< 发射输入源选择
    E4_QCK_MACRO,         ///< 宏按键
    E4_QCK_KEYER_MODE,    ///< 键控模式
    E4_QCK_DIGITAL_MODE,  ///< 数字模式选择
    E4_QCK_FILTER,        ///< 滤波器选择
    E4_QCK_DYNAMIC_TUNE,  ///< 动态调谐
    /* 频段(BND)和频谱显示(SCP)已从平表移除:这两个各有专用功能键,
       留在编码器平表里只是重复入口,还把色板切成两个单项目族。 */
    E4_QCK_COUNT          ///< 功能总数
} UiE4QuickId;

/* 名字/类别/映射表见 ui_model_e4.c。 */

/*
 * 选项是一条按族连续排的平表,不再有二级菜单。
 *
 * 顺序(族内先参数后快捷):音频与增益 0..6 / DSP 与滤波 7..14 /
 * 调谐 VFO 15..17(含 CB 制式)/ 模式与键控 18..24,一共 25 项。这样右侧 4 格大多整段
 * 同族,"一族一个提示色"才看得出来(实测平均 1.50 族/屏,重排前是 2.77)。
 *
 * 位置下标 = 显示顺序,不等于 ADJ/QCK 枚举值。取值、改值、适用性判断
 * 一律经 UiModel_E4ItemId() / UiModel_E4ItemIsQuick() 映射,不要再用
 * index >= E4_ADJ_COUNT 来分派。
 */
#define UI_E4_ITEM_COUNT    (E4_ADJ_COUNT + E4_QCK_COUNT)

/**
 * @brief 编码器(E4)此刻在管什么。顺序与 UiDriver_CheckSingleEncoder() 的分派一致:
 *        BW > SPAN > TUNE(含守听界面)> 菜单 / 选项条。主屏频率块右上的徽章显示它。
 */
typedef enum
{
    UI_E4_MODE_NAV = 0, ///< 浏览选项条
    UI_E4_MODE_SET,     ///< 调当前项的值
    UI_E4_MODE_TUNE,    ///< 调频率
    UI_E4_MODE_BW,      ///< 只调接收带宽
    UI_E4_MODE_SPAN,    ///< 调频谱显示宽度
    UI_E4_MODE_MENU_NAV,///< 浏览菜单
    UI_E4_MODE_MENU_SET,///< 调菜单项的值
    UI_E4_MODE_COUNT
} ui_e4_mode_t;

/** 选项条需要的最小状态。 */
typedef struct
{
    bool     active;     /**< 条上是否显示高亮(菜单、调谐、带宽模式时为 false) */
    uint8_t  cursor;     /**< 当前选中项(0..count-1) */
    uint8_t  count;      /**< 项目总数 */
    bool     adjusting;  /**< 正在 SET(调值)而不是 NAV(浏览) */
    ui_e4_mode_t mode;   /**< 编码器当前控制对象;和 active/adjusting 不同,任何状态下都有值 */
    uint16_t hold_pm;    /**< E4 按键长按进度 0..1000(千分比);1000 = 马上触发长按,0 = 没在按/长按无动作 */
    /**
     * 可用性位掩码:bit i = 位置 i 当前可用(光标能停上去)。
     *
     * 右侧 4 格必须按这个掩码往后找"接下来真正能转到的项",不能直接按位置
     * 连续取 —— 不可用项会被 UiDriver_E4NextApplicable() 跳过,两种顺序对不上
     * 时列表里就会出现转不到的格子(旧面板就是按掩码取的)。0 表示未知,按全可用处理。
     */
    uint32_t usable;
} ui_e4_view_t;

/** 平表的项目数(UI_E4_ITEM_COUNT)。 */
uint8_t UiModel_E4ItemCount(void);
/** 该项是否是快捷功能(查映射表,不能用下标跟 E4_ADJ_COUNT 比)。 */
bool UiModel_E4ItemIsQuick(uint8_t index);
/**
 * @brief 显示位置 → 对应的 E4_ADJ_* / E4_QCK_* 枚举值。
 *
 * 平表按族重排后位置下标不再等于枚举值。取值、改值、适用性判断都要先经
 * 这里换算,再配合 UiModel_E4ItemIsQuick() 决定走 ADJ 还是 QCK 分支。
 */
uint8_t UiModel_E4ItemId(uint8_t index);
/** 短名称(3~4 字符),选项条上每个格子的文字。 */
const char* UiModel_E4ItemShort(uint8_t index);
/** 长名称(完整描述),左上卡片显示的就是它。 */
const char* UiModel_E4ItemLong(uint8_t index);
/** 该项属于哪一类(视图据此着色)。 */
ui_category_t UiModel_E4ItemCategory(uint8_t index);
/**
 * @brief 某个 E4 项目当前值的短串("ON" / "12" / "MIC 5" …)。
 * @param buf 输出缓冲
 * @param len 缓冲长度(含结尾 0)
 */
void UiModel_E4ItemValue(uint8_t index, char* buf, uint32_t len);

/* ------------------------------------------------------------ 菜单(P3) */

/*
 * 菜单是两层:顶层 9 个组,组里是条目(ui_menu_structure.c 里没有更深的嵌套)。
 * 新界面按"下钻分页"显示:一页只放一个组,一页 UI_MENU_ROWS 行。
 *
 * 模型只给出"当前这一页上的 8 行",不给整张表 —— 视图是固定 8 行对象的
 * 复用列表,条目再多也不多占 LVGL 池子。版式见 docs/ui-visual-spec.md 第 7 节。
 */
#define UI_MENU_ROWS        8
#define UI_MENU_VALUE_LEN   20

/** @brief 菜单行的种类(对应 MENU_KIND)。 */
typedef enum
{
    UI_MENU_ROW_EMPTY = 0,  ///< 这一行没有东西(组的最后一页不满 8 行)
    UI_MENU_ROW_GROUP,      ///< 顶层的组入口:右侧显示条目数和 ›
    UI_MENU_ROW_ITEM,       ///< 可编辑条目
    UI_MENU_ROW_INFO,       ///< 只读读数(System Info)
    UI_MENU_ROW_TEXT,       ///< 纯文字(Hall of Fame)
} ui_menu_row_kind_t;

/**
 * @brief 值的语义样式。旧菜单靠值的颜色表达这些意思,模型把颜色翻译回语义:
 *        Orange = 当前模式下不生效,Red = 危险/极端设置,Green = 正常/已开启。
 */
typedef enum
{
    UI_MENU_VAL_NORMAL = 0,
    UI_MENU_VAL_INACTIVE,   ///< 旧 Orange:设了也暂时不起作用
    UI_MENU_VAL_WARN,       ///< 旧 Red:危险或极端设置
    UI_MENU_VAL_GOOD,       ///< 旧 Green
    UI_MENU_VAL_SWATCH,     ///< 颜色选择项:值左边画一块 swatch_rgb 色块
} ui_menu_val_style_t;

typedef struct
{
    ui_menu_row_kind_t  kind;
    const char*         label;                      /**< 指向 flash 里的菜单表,静态 */
    char                value[UI_MENU_VALUE_LEN];   /**< 已去掉旧渲染器用来右对齐的前导空格 */
    ui_menu_val_style_t style;
    uint32_t            swatch_rgb;                 /**< style == SWATCH 时的颜色(0xRRGGBB) */
    uint16_t            count;                      /**< kind == GROUP 时:组里的条目数 */
} ui_menu_row_t;

typedef struct
{
    bool        open;           /**< 菜单打开中(与 menu_mode 同值) */
    uint8_t     depth;          /**< 0 = 顶层(组列表),1 = 组内 */
    const char* title;          /**< 当前组的名字;顶层为 NULL */
    uint16_t    index;          /**< 光标在本页所属列表里的序号(0 起) */
    uint16_t    total;          /**< 本列表的总行数 */
    uint16_t    first;          /**< row[0] 在列表里的序号,视图据此画滚动指示 */
    uint8_t     cursor_row;     /**< 光标在 row[] 里的位置(0..UI_MENU_ROWS-1) */
    bool        editing;        /**< 正在改值(E4 MENU_SET) */
    ui_menu_row_t row[UI_MENU_ROWS];
} ui_menu_view_t;

/** 一帧界面状态。全部是值,没有指针指向可变状态(字符串除外,见注释)。 */
typedef struct
{
    /* ---------------------------------------------------------- 频率 */
    uint32_t dial_freq;         /**< 拨盘频率(Hz),即 df.tune_new */
    uint64_t disp_freq;         /**< 实际显示频率:含变频器换算与 CW 侧音偏移 */
    bool     transverter;       /**< 本次显示频率是否经过变频器换算 */
    bool     freq_lock;         /**< 频率锁定 */
    bool     split;             /**< 异频(SPLIT)模式 */
    bool     vfo_b;             /**< 当前工作在 VFO B */
    uint64_t other_freq;        /**< 另一个 VFO 的显示频率(Hz),0 表示无效 */

    /* ------------------------------------------------------ 模式与频段 */
    const char* mode_text;      /**< "USB" / "LSB" / "CW-U" / "SAM-L" … */
    const char* band_name;      /**< "20m" / "LW" …(指向波段表,静态) */
    bool        in_ham_band;    /**< 拨盘频率落在业余波段内;带外(通用段)为 false。ts.band 永远是最近的真实波段,不能用它判断 */
    char        step_text[10];  /**< "100Hz" / "1kHz" … */
    uint32_t    step_hz;        /**< 调谐步进(Hz),视图据此给对应数位画下划线 */
    const char* filter_text;    /**< 当前滤波器带宽名 "2.4k"(静态表) */
    bool        filter_adjusting; /**< 带宽调节模式:E4 正在调这个滤波器 */

    /* ---------------------------------------------------------- 功率 */
    uint32_t power_mw;          /**< 当前发射功率设定(mW),0 表示满功率 */
    char     power_text[8];     /**< "5W" / "50mW" / "FULL" */

    /* ------------------------------------------------------ 系统状态 */
    uint16_t supply_cv;         /**< 电源电压,单位 0.01 V;低于 5.00 V 视为没有读数(台架供电/分压器未接) */
    bool     rtc_valid;         /**< 有 RTC 且在工作;否则下面三个时间字段无意义 */
    uint8_t  rtc_h;             /**< RTC 时(0..23) */
    uint8_t  rtc_m;             /**< RTC 分 */
    uint8_t  rtc_s;             /**< RTC 秒 */

    /* ------------------------------------------------------ 收发与界面 */
    bool     tx_active;         /**< 正在发射 */
    bool     menu_mode;         /**< 菜单打开中 */
    uint8_t  app_mode;          /**< 0 = SDR,1 = CB(与 cb_state.h 的 APP_MODE_* 同值);决定整屏用主屏还是 CB 屏 */
    uint8_t  theme;             /**< 界面主题 0 = 暗色,1 = 浅色(UI_THEME_*,ui_theme.h);变了视图要重建 */

    /* ---------------------------------------------------------- S 表 */
    float    smeter_dbm;        /**< 当前信号电平 */
    uint8_t  s_count;           /**< 折算后的 S 值(0..S_METER_MAX) */
    bool     adc_clip;          /**< A/D 削波标志 */

    /* -------------------------------------------------- 发射表(三选一) */
    uint8_t  tx_meter_mode;     /**< 0=SWR 1=AUD 2=ALC,与 ts.tx_meter_mode 同值 */
    uint8_t  tx_meter_value;    /**< 底部电平条读数(0..32),接收时为 0 */
    uint8_t  tx_meter_red;      /**< 从这点开始变红(0..32) */
    uint8_t  fwd_power_unit;    /**< 正向功率(0..32,满刻度约 10.7 W) */

    /* -------------------------------------------------------- E4 面板 */
    ui_e4_view_t e4;            /**< 顶部选项条要显示的内容 */

    /* ---------------------------------------------------------- 菜单 */
    ui_menu_view_t menu;        /**< 菜单当前页;菜单关着时 open 为 false */

    /* ------------------------------------------- 解码文本条(CW / RTTY / BPSK) */
    bool     decode_on;         /**< 当前模式有文本解码(CW 解码器打开,或 RTTY/BPSK) */
    bool     cw_wpm_on;         /**< 显示 CW 速度(CW 模式且解码器打开) */
    uint8_t  cw_wpm;            /**< 解码器估计的速度,0 表示还没锁定 */
    char     decode_text[UI_MODEL_DECODE_LEN]; /**< 最近解出的字符,最新的在末尾 */

    /* ---------------------------------------- 调谐指示(旧界面的绿色 SNAP 框) */
    bool     snap_on;           /**< 当前模式有调谐指示(SNAP 打开,且是 CW / AM / SAM / RTTY / BPSK) */
    bool     snap_valid;        /**< 最近 1 s 内检测到过载波;否则只显示刻度 */
    int16_t  snap_delta_hz;     /**< 载波 − 拨盘(Hz,已含 CW 侧音偏移);正 = 载波偏高,往上调 */

    /* ------------------------------------------- 频谱参照物(相对频谱中心 DC,Hz) */
    int16_t  sp_pass_lo_hz;     /**< 当前滤波器通带下沿;LSB 为负,AM/SAM/FM 两边对称 */
    int16_t  sp_pass_hi_hz;     /**< 通带上沿 */
    int16_t  sp_mark_hz;        /**< 调谐线位置:CW 在 ±侧音处(信号该落的地方),其余模式为 0 */
    uint16_t sp_span_pm;        /**< 显示宽度,占整条 FFT 带宽的千分比(0 视为 500);1000 = 整条 */
    bool     sp_zoom_adjusting; /**< 正在调宽度:视图显示"SPAN"提示 */
    bool     sp_waterfall;      /**< 主屏频谱下面带瀑布(菜单 Spectrum Type = DUAL) */
    bool     watch_screen;      /**< 整屏 3D 瀑布守听界面(Spectrum Type = WFALL);只有频率、瀑布、频谱 */
    uint8_t  sp_style;          /**< 主屏频谱画法(UI_SP_STYLE_*) */
    uint8_t  sp_palette;        /**< 频谱配色(UI_SP_PALETTE_*) */
    uint8_t  wf_palette;        /**< 瀑布配色(UI_WF_PALETTE_*) */
    bool     sp_heatmap;        /**< 频谱按电平着色 */
    bool     wf_heatmap;        /**< 瀑布按电平着色 */
    uint8_t  heatmap_cold;      /**< 热图低电平颜色(UI_SP_PALETTE_*) */
    uint8_t  heatmap_hot;       /**< 热图高电平颜色(UI_SP_PALETTE_*) */

    /* ---------------------------------------------------------- 底栏 */
    char     fbtn_text[UI_MODEL_FBUTTON_COUNT][8];   /**< 已拷贝,不引用宏缓冲 */
    uint32_t fbtn_color[UI_MODEL_FBUTTON_COUNT];     /**< 旧调色板值(RGB565),旧渲染器用 */
    ui_fbtn_state_t fbtn_state[UI_MODEL_FBUTTON_COUNT]; /**< 语义状态,新视图用 */
    bool     fbtn_valid[UI_MODEL_FBUTTON_COUNT];
} ui_model_t;

/**
 * @brief 从全局状态取一帧,写进 model。
 *
 * 只读全局量,不产生副作用(除了宏按键标签的缓存 —— 那是旧代码就有的行为,
 * 见 UiModel_GetFButtonLabel 的说明)。
 */
void UiModel_Refresh(ui_model_t* model);

/** 最近一次刷新出来的那一帧。主界面写出来之前,它是空的(全零)。 */
const ui_model_t* UiModel_Current(void);

/**
 * @brief 刷新 UiModel_Current() 背后的那一份快照。
 *
 * 每轮主循环(约 12~25Hz)调用。P2.1 阶段还没有消费者,先让这条路径跑起来:
 * 它同时也是"取数不出错"的唯一验证点(旧渲染器仍在用同一批取数函数)。
 */
void UiModel_Tick(void);

/* -------------------------------------------------------------- 取数函数 */
/*
 * 下面几个是纯计算,没有副作用,旧渲染器和将来的 LVGL 视图共用同一份实现。
 * 它们被拆出来之前分别长在 UiDriver_UpdateLcdFreq()、UiDriver_DisplayDemodMode()、
 * UiDriver_DisplayFreqStepSize() 和 F1..F5 那五个标签函数里。
 */

/** 当前解调模式的显示文本(USB / LSB / CW-U / SAM-L / FM-W …)。 */
const char* UiModel_GetDemodModeText(void);

/**
 * @brief 把当前调谐步进写成 "100Hz" / "1kHz" / "1MHz" 这样的短串。
 * @param buf     输出缓冲
 * @param buf_len 缓冲长度(含结尾 0)
 */
void UiModel_GetStepName(char* buf, uint32_t buf_len);

/**
 * @brief 算出屏幕上应当显示的频率(Hz),含变频器换算与 CW 侧音偏移。
 * @param dial_freq   拨盘频率(Hz)
 * @param mode        UpdateFrequencyMode_t
 * @param transverter 输出,可为 NULL:本次是否走了变频器换算
 */
uint64_t UiModel_GetDisplayFrequency(uint32_t dial_freq, uint16_t mode, bool* transverter);

/**
 * @brief 取 F1..F5 底栏按键的标签文字与颜色。
 * @param button_num 1..5
 * @param cap        输出:标签文字(静态串,或宏按键的标签缓冲)
 * @param color      输出:标签颜色(旧桌面的调色板值)
 * @return 序号有效时返回 true
 */
bool UiModel_GetFButtonLabel(uint8_t button_num, const char** cap, uint32_t* color);

/**
 * @brief 把功率值写成 "5W" / "50mW" / "FULL"。
 * @param txt     输出缓冲
 * @param txt_len 缓冲长度(含结尾 0)
 * @param power_mW 功率(mW),0 表示满功率
 */
void UiModel_FormatPower(char* txt, size_t txt_len, uint32_t power_mW);

#ifdef __cplusplus
}
#endif

#endif /* __UI_MODEL_H */
