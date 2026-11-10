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

/* ------------------------------------------------------ 配色:中性色阶 */

#define UI_C_BG             0x081018    /**< 屏幕底色           565 (1,4,3)   */
#define UI_C_PANEL          0x102031    /**< 面板               565 (2,8,6)   */
#define UI_C_RAISED         0x182C42    /**< 面板上的格子/徽章  565 (3,11,8)  */
#define UI_C_LINE           0x293852    /**< 分隔线/描边/空段   565 (5,14,10) */
#define UI_C_DIM            0x5A6984    /**< 刻度、单位、不可用 */
#define UI_C_MUTED          0x94A6BD    /**< 次要文字 */
#define UI_C_TEXT           0xEFF3FF    /**< 主文字、频率 */

/* ------------------------------------------------------ 配色:类别色 */

#define UI_C_MODE           0x4A92FF    /**< 解调模式(蓝) */
#define UI_C_BAND           0xA579FF    /**< 频段(紫) */
#define UI_C_DSP            0x18AE6B    /**< AGC/NR/NB/陷波(绿) */
#define UI_C_AUDIO          0xEF8A29    /**< 音频与发射处理(橙) */
#define UI_C_VFO            0x10B6D6    /**< VFO/SPLIT/LOCK/RIT,兼焦点色(青) */
#define UI_C_TX             0xF7595A    /**< 发射、削波、SWR 超限(红) */
#define UI_C_ADJ            0xFFB221    /**< 正在调值(琥珀),不作他用 */
#define UI_C_GOOD           0x39DF84    /**< S9 以上、通过 */
#define UI_C_OFFBAND        0xFFE339    /**< 非业余波段的功率徽章底(亮黄,字用深色);与琥珀 ADJ 拉开色相  565 (31,56,7) */

#define UI_C_ON_FILL_TEXT   UI_C_BG     /**< 彩色实底上的字一律用深色 */

#define UI_C_FOCUS_BG       0x103852    /**< E4 当前项卡片底 */
#define UI_C_FOCUS_TEXT     0x7BE3FF    /**< E4 当前项名称 */
/* 长按进度条的填充色:比所在徽章的底色亮一档,同时保证徽章上的字仍然读得清(对比度约 3~4 : 1) */
#define UI_C_HOLD_CYAN      0x1B6A8A    /**< 青底徽章(E4 NAV/SET、菜单)的填充 */
#define UI_C_HOLD_DARK      0x0E5A73    /**< 面板底徽章(调频率,青字)的填充 */
#define UI_C_HOLD_AMBER     0xB87400    /**< 琥珀底徽章(SPAN,深色字)的填充 */

/*
 * E4 族色的低饱和填充版:类别色按 0.40 压暗,量化到 RGB565。
 *
 * 只用于选项条格子的**整块底色**。不能直接用高饱和的徽章色大面积铺开;
 * 也不能只混进 RAISED 变灰棕 —— 那样缩写再用同族高饱和色就会糊在底上。
 * 压暗保留色相、拉大与亮字的亮度差:一族一色靠"暗底 + 高饱和亮字"两头表达。
 */
#define UI_C_AUDIO_SOFT     0x633410
#define UI_C_DSP_SOFT       0x084529
#define UI_C_VFO_SOFT       0x004952
#define UI_C_MODE_SOFT      0x183863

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
 * E4 右侧格子里的纯数字值(含正负号):Iosevka Term Medium 14 px,只有 0-9 . + - 空格,
 * 字宽 7 px、数字高 11 px。数字没有超长风险,所以比 UI_FONT_E4CHIP 大一档。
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
