/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file widget_e4_bar.c
 * @brief 顶部 E4 选项条。见 widget_e4_bar.h,视觉规范见 docs/ui-visual-spec.md。
 *
 * 版式(320x40,整条是 PANEL 底):
 *
 *   ┌────────────────┬──────┬──────┬──────┬──────┐
 *   │ RIT OFFSET     │ AGC  │ IN   │ CMP  │ NB   │  左:当前项卡片(焦点)
 *   │ +120           │  35  │  5   │  4   │  3   │  右:之后的 4 项(循环表)
 *   └────────────────┴──────┴──────┴──────┴──────┘
 *
 * 卡片:NAV 时深青底、名称浅青;SET 时整块琥珀底 + 深色字(琥珀只表示"正在改")。
 *
 * 降花度(一族一个提示色):平表已经按族连续重排,彩色分两头表达:
 *   - **整个格子铺满低饱和族色**(UI_C_*_SOFT)当作底色;
 *   - **缩写用高饱和族色**(UI_C_*),是全格最亮的一点;
 *   - 数值保持中性 TEXT,读数要清晰;当前项卡片左侧一条 2 px 高饱和族色竖条呼应。
 *   - 数值分两档字体:纯数字和 3 字以内的短词(ON/OFF、EXT、CUS、NR…)用 14 px 大字,
 *     其余用 12 px 等宽(理由见 ui-visual-spec.md 第 3 节);两档按基线 y=28 对齐。
 * 同族相邻时几块淡底连成一整片,跨族时换成另一种淡底,不会把顶部切成彩虹。
 *
 * 参数和快捷功能**不做视觉区分**:两类都是整格淡底 + 高饱和缩写。
 * 平表里两边的缩写会撞(NB 既是 NB 强度也是噪声消隐开关),但卡片显示的是
 * 全称,右侧格子只是预览,转到时一眼就能分清 —— 不再靠描边做类型标记。
 *
 * 右边是**循环表**:格子内容永远是"当前项之后第 1..4 项",下标对总项数取模,
 * 没有滚动位置,所以不会卡在尾部也不会整条弹回(见 ui-remake-plan.md 的踩坑记录)。
 */

#include "widget_e4_bar.h"


#include <stdio.h>
#include <string.h>

#include "ui_theme.h"

/* ---------------------------------------------------------------- 版式 */

#define E4_SLOT_COUNT   4

#define E4_INSET        4                       /* 卡片与格子离条边缘的距离 */
#define E4_CARD_X       E4_INSET
#define E4_CARD_W       118
#define E4_ITEM_Y       E4_INSET
#define E4_ITEM_H       (UI_H_E4 - 2 * E4_INSET)    /* 32 */
#define E4_CARD_PAD     7

#define E4_CHIP_W       44
#define E4_CHIP_GAP     4
#define E4_CHIP_X0      (UI_SCREEN_W - E4_INSET - E4_SLOT_COUNT * E4_CHIP_W \
                         - (E4_SLOT_COUNT - 1) * E4_CHIP_GAP)

#define E4_VALUE_LEN    12

/* 格子内竖向:缩写顶到 y=1;数值按基线 y=28 对齐(字体不同,所以顶边不同) */
#define E4_SHORT_Y      1
#define E4_VAL_Y_BIG    17      /* Iosevka 14,字高 11,行框 15(Q 的下伸),基线仍在 28 */
#define E4_VAL_Y_TXT    18      /* Iosevka 12,行框 13,基线在框内 10 */
#define E4_NO_ITEM      0xFF

/* ---------------------------------------------------------------- 状态 */

static lv_obj_t* bar_card;
static lv_obj_t* bar_card_name;
static lv_obj_t* bar_card_value;

static lv_obj_t* bar_chip[E4_SLOT_COUNT];
static lv_obj_t* bar_chip_short[E4_SLOT_COUNT];
static lv_obj_t* bar_chip_value[E4_SLOT_COUNT];
static uint8_t   bar_slot_item[E4_SLOT_COUNT];
static bool      bar_slot_big[E4_SLOT_COUNT];   /* 当前用的是不是 14 px 大字 */

static uint8_t   bar_count;
static int16_t   bar_sel;
static bool      bar_adjusting;

/* ---------------------------------------------------------------- 工具 */

static lv_obj_t* e4_make_chip(lv_obj_t* parent, uint8_t slot)
{
    const int x = E4_CHIP_X0 + slot * (E4_CHIP_W + E4_CHIP_GAP);
    lv_obj_t* chip = UiTheme_Panel(parent, x, E4_ITEM_Y, E4_CHIP_W, E4_ITEM_H,
                                   UI_C_RAISED, UI_RADIUS_CHIP);

    lv_obj_t* s = UiTheme_Label(chip, 0, E4_SHORT_Y, E4_CHIP_W, UI_C_MUTED);
    lv_obj_set_style_text_font(s, UI_FONT_TINY, 0);
    lv_obj_set_style_text_align(s, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_text(s, "");

    lv_obj_t* v = UiTheme_Label(chip, 0, E4_VAL_Y_TXT, E4_CHIP_W, UI_C_TEXT);
    lv_obj_set_style_text_font(v, UI_FONT_E4CHIP, 0);   /* 窄体等宽,长值才放得下 */
    lv_obj_set_style_text_align(v, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(v, LV_LABEL_LONG_CLIP);
    lv_label_set_text(v, "");

    bar_chip_short[slot] = s;
    bar_chip_value[slot] = v;
    bar_slot_item[slot]  = E4_NO_ITEM;
    bar_slot_big[slot]   = false;       /* 新建的标签是小字,缓存必须一起复位 */

    return chip;
}

/** @brief 值是不是纯数字(只含 0-9 . + -,且至少一位数字);"MIC 5"、"ON"、"-" 都不算。 */
static bool e4_is_numeric(const char* s)
{
    bool digit = false;

    for (; *s != '\0'; s++)
    {
        if (*s >= '0' && *s <= '9')
        {
            digit = true;
        }
        else if (*s != '+' && *s != '-' && *s != '.')
        {
            return false;
        }
    }

    return digit;
}

/**
 * @brief 值能不能整串用大一档(14 px)显示:纯数字,或者 3 字以内的短词。
 *
 * 14 px 版收了 0-9 . + - 空格和大写 A-Z,所以这里只放行这些字符;
 * 小写、别的符号、以及超过 3 字的(MIC 5、IAMB-B、STRAIGHT)一律回 12 px 版,
 * 顺带保证不会画出缺字方框。
 */
static bool e4_use_big_font(const char* s)
{
    if (e4_is_numeric(s))
    {
        return true;
    }

    uint8_t len = 0;
    for (; s[len] != '\0'; len++)
    {
        const char c = s[len];
        const bool in_font = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z')
                             || c == '+' || c == '-' || c == '.' || c == ' ';
        if (in_font == false)
        {
            return false;
        }
    }

    return (len > 0U) && (len <= 3U);
}

/** @brief 从 cur 往后找下一个可用项(跳过掩码里空着的位置)。
 *
 * 和 UiDriver_E4NextApplicable() 同一个语义,保证列表顺序 = 转动顺序。
 * 整圈都不可用时退回"位置 +1",避免死循环。
 */
static uint8_t e4_advance_usable(uint8_t cur, uint32_t mask)
{
    uint8_t item = cur;

    for (uint8_t tries = 0; tries < bar_count; tries++)
    {
        item = (uint8_t)((item + 1U) % bar_count);
        if (mask & (1UL << item))
        {
            return item;
        }
    }

    return (uint8_t)((cur + 1U) % bar_count);
}

/** @brief 往某一格里装一项:外观只在换项时改,数值每次比一下字符串。 */
static void e4_set_slot(uint8_t slot, uint8_t item)
{
    if (bar_slot_item[slot] != item)
    {
        bar_slot_item[slot] = item;

        const uint32_t cat = UiTheme_CatColor(UiModel_E4ItemCategory(item));
        lv_obj_t* chip     = bar_chip[slot];

        lv_label_set_text(bar_chip_short[slot], UiModel_E4ItemShort(item));
        /* 高饱和给缩写(全格最亮的一点),低饱和给格子整块底色 */
        UiTheme_LabelColor(bar_chip_short[slot], cat);
        UiTheme_BgColor(chip, UiTheme_CatColorSoft(UiModel_E4ItemCategory(item)));

        /* 所有格子一视同仁:整格铺满族色淡底,不描边、不区分参数/快捷 */
        lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
    }

    char value[E4_VALUE_LEN];
    UiModel_E4ItemValue(item, value, sizeof(value));

    /* 数字和 ON/OFF 用大一档的字体并上移到基线对齐;只在切换时才改样式 */
    const bool big = e4_use_big_font(value);
    if (big != bar_slot_big[slot])
    {
        bar_slot_big[slot] = big;
        lv_obj_set_style_text_font(bar_chip_value[slot], big ? UI_FONT_E4NUM : UI_FONT_E4CHIP, 0);
        lv_obj_set_y(bar_chip_value[slot], big ? E4_VAL_Y_BIG : E4_VAL_Y_TXT);
    }

    UiTheme_LabelSet(bar_chip_value[slot], value);
}

/* ---------------------------------------------------------------- 对外 */

void UiE4Bar_Create(lv_obj_t* parent)
{
    if (bar_card != NULL)
    {
        return;
    }

    UiTheme_Box(parent, 0, UI_Y_E4, UI_SCREEN_W, UI_H_E4, UI_C_PANEL);

    /* --- 左边:当前项卡片 --- */
    bar_card = UiTheme_Panel(parent, E4_CARD_X, E4_ITEM_Y, E4_CARD_W, E4_ITEM_H,
                             UI_C_FOCUS_BG, UI_RADIUS_PANEL);
    /* NAV 时卡片左侧一条族色竖条,和右侧格子的淡底呼应;SET 时整块琥珀,条隐藏 */
    lv_obj_set_style_border_side(bar_card, LV_BORDER_SIDE_LEFT, 0);

    bar_card_name = UiTheme_Label(bar_card, E4_CARD_PAD, 2, E4_CARD_W - 2 * E4_CARD_PAD,
                                  UI_C_FOCUS_TEXT);
    lv_obj_set_style_text_font(bar_card_name, UI_FONT_TINY, 0);
    lv_label_set_long_mode(bar_card_name, LV_LABEL_LONG_DOT);

    bar_card_value = UiTheme_Label(bar_card, E4_CARD_PAD, 13, E4_CARD_W - 2 * E4_CARD_PAD,
                                   UI_C_TEXT);
    lv_obj_set_style_text_font(bar_card_value, UI_FONT_MID, 0);
    lv_label_set_long_mode(bar_card_value, LV_LABEL_LONG_CLIP);

    /* --- 右边:固定 4 格,内容按光标取模现填 --- */
    for (uint8_t slot = 0; slot < E4_SLOT_COUNT; slot++)
    {
        bar_chip[slot] = e4_make_chip(parent, slot);
    }

    bar_count     = UiModel_E4ItemCount();
    bar_sel       = -1;
    bar_adjusting = false;
}

void UiE4Bar_Update(const ui_e4_view_t* view)
{
    if (bar_card == NULL || view == NULL || bar_count == 0)
    {
        return;
    }

    /*
     * 菜单、调谐、带宽模式下这条不动(冻结在最后一次画的内容)。
     * 例外:控件刚建好、还没填过(bar_sel < 0)时必须填一遍,否则 CB → SDR、
     * 调谐状态下重建主屏后,条上只有 "Text" 占位符。
     */
    if (view->active == false && bar_sel >= 0)
    {
        return;
    }

    const uint8_t sel = (uint8_t)(view->cursor % bar_count);

    if ((int16_t)sel != bar_sel || view->adjusting != bar_adjusting)
    {
        bar_sel       = (int16_t)sel;
        bar_adjusting = view->adjusting;

        /* 名称用全大写的小字做"标题",数值用大字 —— 调值时眼睛只需要看数值 */
        char name[24];
        const char* src = UiModel_E4ItemLong(sel);
        size_t i = 0;
        for (; src[i] != '\0' && i < sizeof(name) - 1; i++)
        {
            const char c = src[i];
            name[i] = (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
        }
        name[i] = '\0';
        lv_label_set_text(bar_card_name, name);

        UiTheme_BgColor(bar_card, view->adjusting ? UI_C_ADJ : UI_C_FOCUS_BG);
        UiTheme_LabelColor(bar_card_name, view->adjusting ? UI_C_ON_FILL_TEXT : UI_C_FOCUS_TEXT);
        UiTheme_LabelColor(bar_card_value, view->adjusting ? UI_C_ON_FILL_TEXT : UI_C_TEXT);

        /* 族色左侧竖条:NAV 显示,SET 收起来让琥珀块完整 */
        if (view->adjusting)
        {
            lv_obj_set_style_border_width(bar_card, 0, 0);
        }
        else
        {
            lv_obj_set_style_border_width(bar_card, 2, 0);
            lv_obj_set_style_border_color(bar_card,
                    lv_color_hex(UiTheme_CatColor(UiModel_E4ItemCategory(sel))), 0);
        }
    }

    /*
     * 右侧 4 格 = 光标之后**能转到的**第 1..4 项。
     *
     * 不能直接按位置连续取:光标转动会跳过不适用项(例如 NB 没开时 NB 强度
     * 停不上去),按位置取模就会摆出转不到的格子 —— 停在 AGC 时右边四格全是
     * NB/NR/MNT/PEK 那种。usable 为 0(旧快照/预览没填)时按全可用兜底。
     */
    uint32_t mask = (view->usable != 0u) ? view->usable : 0xFFFFFFFFu;
    mask &= (bar_count >= 32u) ? 0xFFFFFFFFu : ((1UL << bar_count) - 1UL);

    uint8_t next = sel;
    for (uint8_t slot = 0; slot < E4_SLOT_COUNT; slot++)
    {
        next = e4_advance_usable(next, mask);
        e4_set_slot(slot, next);
    }

    char value[E4_VALUE_LEN];
    UiModel_E4ItemValue(sel, value, sizeof(value));
    UiTheme_LabelSet(bar_card_value, value);
}

void UiE4Bar_Forget(void)
{
    bar_card = NULL;
}

