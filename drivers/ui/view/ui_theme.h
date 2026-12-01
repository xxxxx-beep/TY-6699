/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file ui_theme.h
 * @brief 视图层的配色与版式常量。
 *
 * 只放"长什么样"的东西,不放任何行为。视图代码里出现的魔数都应该能在这里
 * 找到出处 —— 否则改一次主题就得满工程 grep。
 *
 * 约定(踩过的坑,见 docs/ui-remake-plan.md):
 *  - 大块背景一律纯色。LVGL 9.6 的软件渲染器在 PARTIAL 模式下画大对象的
 *    bg_grad 不会真正铺满刷新条带,会把上一条带的残留推给面板;
 *  - 控件一律 lv_obj_remove_style_all() 之后自己摆,不用主题默认的圆角/阴影。
 */

#ifndef __UI_THEME_H
#define __UI_THEME_H

#include "lvgl.h"
#include "ui_model.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 视觉规范见 docs/ui-visual-spec.md。所有颜色已对齐到 RGB565 可精确表示的值,
 * 写在这里的就是面板上实际出现的颜色。
 *
 * 规则:色相 = 类别(不表示状态);状态靠填充(激活 = 彩底深字,未激活 = 面板底);
 *       琥珀只表示"正在改",红只表示发射/告警。
 */

/*
 * 主题:暗色 / 浅色两套调色板,数值见 ui_theme.c。
 *
 * UI_C_* 读的是"当前调色板"(ui_pal),换主题 = 换掉 ui_pal 的内容再重建屏幕,
 * 已经建好的控件不会自己变色。所以 UI_C_* 不是编译期常量:
 *   - 不能用在 case 标签和 #if 里;
 *   - 静态表要存颜色就存地址(&UI_C_xxx),用的时候再取值。
 *
 * 主屏频谱的底色与主题一致,3D 瀑布使用暗底。
 */

/** 主题编号;数值存进配置(EEPROM_UI_THEME),不要改。 */
#define UI_THEME_DARK       0
#define UI_THEME_LIGHT      1
#define UI_THEME_COUNT      2

typedef struct
{
    /* 中性色阶 */
    uint32_t bg;            /**< 屏幕底色 */
    uint32_t panel;         /**< 面板 */
    uint32_t raised;        /**< 面板上的格子/徽章 */
    uint32_t line;          /**< 分隔线/描边/空段 */
    uint32_t dim;           /**< 刻度、单位、不可用 */
    uint32_t muted;         /**< 次要文字 */
    uint32_t text;          /**< 主文字、频率 */

    /* 类别色:既当面板上的字色,也当激活徽章的实底(上面的字用 on_fill_text) */
    uint32_t mode;          /**< 解调模式(蓝) */
    uint32_t band;          /**< 频段(紫) */
    uint32_t dsp;           /**< AGC/NR/NB/陷波(绿) */
    uint32_t audio;         /**< 音频与发射处理(橙) */
    uint32_t vfo;           /**< VFO/SPLIT/LOCK/RIT,兼焦点色(青) */
    uint32_t tx;            /**< 发射、削波、SWR 超限(红) */
    uint32_t adj;           /**< 正在调值(琥珀),不作他用 */
    uint32_t good;          /**< S9 以上、通过 */
    uint32_t offband;       /**< 非业余波段的功率徽章底;与琥珀 ADJ 拉开色相 */

    uint32_t on_fill_text;  /**< 彩色实底上的字 */

    uint32_t focus_bg;      /**< E4 当前项卡片底 */
    uint32_t focus_text;    /**< E4 当前项名称 */
    /* 长按进度条的填充色:和所在徽章的底色拉开一档,同时保证徽章上的字仍然读得清 */
    uint32_t hold_cyan;     /**< 青底徽章(E4 NAV/SET、菜单)的填充 */
    uint32_t hold_dark;     /**< 面板底徽章(调频率,青字)的填充 */
    uint32_t hold_amber;    /**< 琥珀底徽章(SPAN)的填充 */

    /* E4 族色的低饱和填充版,只用于选项条格子的整块底色(缩写用同族高饱和色) */
    uint32_t audio_soft;
    uint32_t dsp_soft;
    uint32_t vfo_soft;
    uint32_t mode_soft;

    /* CB 屏 */
    uint32_t cb_app;        /**< "CB" 徽章底色 */
    uint32_t seg_ghost;     /**< 7 段数码管不亮的段(只做残影,比面板略深即可) */
    uint32_t seg_on_vfo;    /**< 7 段数码管亮段:接收(VFO 色,浅色主题要压暗才读得清) */
    uint32_t seg_on_tx;     /**< 7 段数码管亮段:发射 */

    /* 频谱画布的中性色,随主题切换。 */
    uint32_t sp_bg;         /**< 频谱区底色 */
    uint32_t sp_grid;       /**< 横向 dB 网格 */
    uint32_t sp_div;        /**< 频谱与瀑布之间的分隔线 */
    uint32_t sp_mark;       /**< 调谐线 */
    uint32_t sp_label;      /**< 频率刻度字 */
} ui_palette_t;

/** 当前调色板。只由 UiTheme_Select() 改。 */
extern ui_palette_t ui_pal;

/**
 * @brief 切换主题(只换调色板,不碰控件)。
 * @return 真的换了返回 true,调用方据此重建屏幕。
 */
bool UiTheme_Select(uint8_t theme);

/** @brief 当前调色板是哪一套。 */
uint8_t UiTheme_Active(void);

#define UI_SP_WF_STOPS 6

typedef struct
{
    uint32_t pass;
    uint32_t pass_grid;
    /* [0] 通带外,[1] 通带内。 */
    uint32_t fill[2];
    uint32_t halo[2];
    uint32_t trace[2];
    uint32_t waterfall[UI_SP_WF_STOPS];  /**< 从底色到最强信号 */
} ui_spectrum_colors_t;

const ui_spectrum_colors_t* UiTheme_SpectrumColors(uint8_t palette, uint8_t theme);
/** 瀑布菜单编号转为配色编号，FOLLOW 使用当前频谱配色。 */
uint8_t UiTheme_WaterfallSpectrumPalette(uint8_t palette, uint8_t spectrum_palette);
const uint32_t* UiTheme_WaterfallColors(uint8_t palette, uint8_t spectrum_palette, uint8_t theme);
void UiTheme_BuildWaterfallLut(uint16_t lut[256], const uint32_t colors[UI_SP_WF_STOPS]);
/** 电平 0..255 → RGB565。主题或端点配色改变时刷新返回的表。 */
const uint16_t* UiTheme_HeatmapLut(uint8_t theme, uint8_t cold, uint8_t hot);

/* ------------------------------------------------------ 配色:中性色阶 */

#define UI_C_BG             (ui_pal.bg)
#define UI_C_PANEL          (ui_pal.panel)
#define UI_C_RAISED         (ui_pal.raised)
#define UI_C_LINE           (ui_pal.line)
#define UI_C_DIM            (ui_pal.dim)
#define UI_C_MUTED          (ui_pal.muted)
#define UI_C_TEXT           (ui_pal.text)

/* ------------------------------------------------------ 配色:类别色 */

#define UI_C_MODE           (ui_pal.mode)
#define UI_C_BAND           (ui_pal.band)
#define UI_C_DSP            (ui_pal.dsp)
#define UI_C_AUDIO          (ui_pal.audio)
#define UI_C_VFO            (ui_pal.vfo)
#define UI_C_TX             (ui_pal.tx)
#define UI_C_ADJ            (ui_pal.adj)
#define UI_C_GOOD           (ui_pal.good)
#define UI_C_OFFBAND        (ui_pal.offband)

#define UI_C_ON_FILL_TEXT   (ui_pal.on_fill_text)

#define UI_C_FOCUS_BG       (ui_pal.focus_bg)
#define UI_C_FOCUS_TEXT     (ui_pal.focus_text)
#define UI_C_HOLD_CYAN      (ui_pal.hold_cyan)
#define UI_C_HOLD_DARK      (ui_pal.hold_dark)
#define UI_C_HOLD_AMBER     (ui_pal.hold_amber)

#define UI_C_AUDIO_SOFT     (ui_pal.audio_soft)
#define UI_C_DSP_SOFT       (ui_pal.dsp_soft)
#define UI_C_VFO_SOFT       (ui_pal.vfo_soft)
#define UI_C_MODE_SOFT      (ui_pal.mode_soft)

/* ------------------------------------------------ 旧名(P2.3 迁移后删除) */

#define UI_COL_BG           UI_C_BG
#define UI_COL_BAR          UI_C_PANEL
#define UI_COL_ACCENT       UI_C_VFO
#define UI_COL_ADJ          UI_C_ADJ
#define UI_COL_TEXT         UI_C_TEXT
#define UI_COL_MUTED        UI_C_MUTED
#define UI_COL_DIM          UI_C_DIM
#define UI_COL_CHIP         UI_C_RAISED
#define UI_COL_CARD         UI_C_FOCUS_BG
#define UI_COL_CARD_NAME    UI_C_FOCUS_TEXT
#define UI_COL_VALUE        UI_C_TEXT
#define UI_COL_LINE         UI_C_LINE

/* ---------------------------------------------------------------- 版式 */

#define UI_SCREEN_W         320
#define UI_SCREEN_H         240

#define UI_MARGIN           4           /**< 屏幕左右外边距 */
#define UI_RADIUS_PANEL     4
#define UI_RADIUS_CHIP      3
#define UI_BADGE_H          16
#define UI_BADGE_PAD        5

/* 纵向分配(频谱优先),y 为起点、h 为高度,首尾相接正好 240 */
#define UI_Y_E4             0
#define UI_H_E4             40
#define UI_Y_METER          40
#define UI_H_METER          22
#define UI_Y_STATUS         62
#define UI_H_STATUS         18
#define UI_Y_FREQ           80
#define UI_H_FREQ           42
#define UI_Y_SUB            122
#define UI_H_SUB            18
#define UI_Y_SPECTRUM       140
#define UI_H_SPECTRUM       80
#define UI_Y_FKEYS          220
#define UI_H_FKEYS          20

/* 解码文本条:盖在频谱区底边(只在 CW 解码 / RTTY / BPSK 时出现,P4 的频谱要相应让出) */
#define UI_H_DECODE         20
#define UI_Y_DECODE         (UI_Y_SPECTRUM + UI_H_SPECTRUM - 2 - UI_H_DECODE)

#define UI_FREQ_SIDE_X      246        /**< 主频率右侧徽章区的起点;RX/TX 徽章右端、副行 E4 状态徽章右端都对齐到屏幕右边距 */
#define UI_FKEY_W           (UI_SCREEN_W / 5)

/* 菜单屏(下钻分页),见 docs/ui-visual-spec.md 第 7 节;同样首尾相接正好 240 */
#define UI_MENU_Y_SUMMARY   0           /**< 收发信机摘要条 */
#define UI_MENU_H_SUMMARY   22
#define UI_MENU_Y_HEADER    22          /**< 面包屑 + 位置 */
#define UI_MENU_H_HEADER    20
#define UI_MENU_Y_LIST      42          /**< 8 行 × 22 px = 176 */
#define UI_MENU_ROW_H       22
#define UI_MENU_ROW_W       302         /**< 右边留给 3 px 滚动指示 */
#define UI_MENU_SCROLL_X    311
#define UI_MENU_SCROLL_W    3

/* ---------------------------------------------------------------- 字体 */

#define UI_FONT_TINY        (&lv_font_montserrat_12)
#define UI_FONT_SMALL       (&lv_font_montserrat_14)
#define UI_FONT_MID         (&lv_font_montserrat_20)
#define UI_FONT_LARGE       (&lv_font_montserrat_28)
/**
 * 主频率:Barlow Bold Italic 36 px 子集(只有 0-9 . + - 空格),数字用字体自带的
 * tnum 字形并统一成 19 px 格宽。生成方法见 support/fonts/make_tabular_font.py。
 */
LV_FONT_DECLARE(ui_font_freq36)
#define UI_FONT_FREQ        (&ui_font_freq36)
/**
 * E4 右侧未选中格子的数值:Iosevka Term Medium 12 px,ASCII 0x20-0x7E,
 * 字宽 6 px(44 px 的格子放 7 个字符)。许可证见 fonts/OFL-Iosevka.txt。
 */
LV_FONT_DECLARE(ui_font_e4chip12)
#define UI_FONT_E4CHIP      (&ui_font_e4chip12)
/**
 * E4 右侧格子里的短值:Iosevka Term Medium 14 px,收 0-9 . + - 空格和大写 A-Z,
 * 字宽 7 px、字高 11 px(行框 15,Q 的尾巴要伸到基线下面)。短值没有超长风险,
 * 所以比 UI_FONT_E4CHIP 大一档。
 */
LV_FONT_DECLARE(ui_font_e4num14)
#define UI_FONT_E4NUM       (&ui_font_e4num14)


/* ---------------------------------------------------------------- 工具 */

/**
 * @brief 建一个不带主题样式的纯色矩形(背景不透明)。
 *
 * @param x,y 相对父对象的左上角
 * @param w,h 尺寸,-1 表示 LV_SIZE_CONTENT
 */
lv_obj_t* UiTheme_Box(lv_obj_t* parent, int x, int y, int w, int h, uint32_t color);

/** @brief 同 UiTheme_Box,带圆角。 */
lv_obj_t* UiTheme_Panel(lv_obj_t* parent, int x, int y, int w, int h, uint32_t color, int radius);

/**
 * @brief 建一个左对齐的标签,默认小号字体。
 */
lv_obj_t* UiTheme_Label(lv_obj_t* parent, int x, int y, int w, uint32_t color);

/**
 * @brief 建一个徽章:单个标签对象,自带底色、圆角与内边距,高 UI_BADGE_H。
 * @param w 宽度;0 表示随文字
 */
lv_obj_t* UiTheme_Badge(lv_obj_t* parent, int x, int y, int w);

/**
 * @brief 设置徽章的文字与配色。三者都没变时什么也不做(不会置脏)。
 */
void UiTheme_BadgeSet(lv_obj_t* badge, const char* text, uint32_t bg, uint32_t fg);

/** @brief 只在文字真变了时才改标签,避免无谓的重排与置脏。 */
void UiTheme_LabelSet(lv_obj_t* label, const char* text);

/** @brief 只在颜色真变了时才改文字颜色。 */
void UiTheme_LabelColor(lv_obj_t* label, uint32_t color);

/** @brief 只在颜色真变了时才改背景色。 */
void UiTheme_BgColor(lv_obj_t* obj, uint32_t color);

/** @brief 只在可见性真变了时才改(重复 remove HIDDEN 会每帧置脏)。 */
void UiTheme_SetHidden(lv_obj_t* obj, bool hidden);

/** @brief 类别 → 类别色(色相 = 类别)。 */
static inline uint32_t UiTheme_CatColor(ui_category_t cat)
{
    switch (cat)
    {
    case UI_CAT_MODE:  return UI_C_MODE;
    case UI_CAT_BAND:  return UI_C_BAND;
    case UI_CAT_DSP:   return UI_C_DSP;
    case UI_CAT_AUDIO: return UI_C_AUDIO;
    case UI_CAT_VFO:   return UI_C_VFO;
    default:           return UI_C_MUTED;
    }
}

/** @brief 类别 → 低饱和填充色(E4 格子底部色带专用)。 */
static inline uint32_t UiTheme_CatColorSoft(ui_category_t cat)
{
    switch (cat)
    {
    case UI_CAT_MODE:  return UI_C_MODE_SOFT;
    case UI_CAT_DSP:   return UI_C_DSP_SOFT;
    case UI_CAT_AUDIO: return UI_C_AUDIO_SOFT;
    case UI_CAT_VFO:   return UI_C_VFO_SOFT;
    default:           return UI_C_RAISED;
    }
}

#ifdef __cplusplus
}
#endif

#endif /* __UI_THEME_H */
