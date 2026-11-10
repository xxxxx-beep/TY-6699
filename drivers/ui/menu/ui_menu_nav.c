/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file ui_menu_nav.c
 * @brief LVGL 界面(UHSDR_LVGL_UI)下的菜单导航:下钻分页。
 *
 * 旧菜单(ui_menu_internal.c)是"槽位 + 就地展开"的树:所有组排在一条长列表里,
 * 组标题行转编码器展开/折叠,每次变化直接往面板写字。新界面改成:
 *
 *   顶层(9 个组) ──短按──▶ 组内条目(一页 UI_MENU_ROWS 行) ──短按──▶ 改值
 *                ◀──长按──                              ◀──短按/长按──
 *
 * 本文件只管"光标在哪、这一页是哪几行、每行的值是什么",结果写进
 * ui_menu_view_t,由 view/screen_menu.c 画。值的格式化与修改仍然是
 * ui_menu.c 里那个大 switch(UiMenu_UpdateItem),一行没动。
 *
 * 对外接口和旧渲染器同名(UiMenu_RenderChangeItem / UiMenu_RenderNextScreen …),
 * 所以 ui_driver.c 的调用点不用分两套;新增的只有 UiMenu_Back() 与
 * UiMenu_FillView()。
 */

#include "uhsdr_board.h"

#if defined(UHSDR_LVGL_UI)

#include <stdio.h>
#include <string.h>

#include "ui_menu.h"
#include "ui_menu_internal.h"
#include "ui_lcd_hy28.h"        /* 旧调色板常量(White/Red/…),只用来翻译成语义 */
#include "ui_model.h"

/** 菜单树最多几层(顶层 + 组;留一层余量给将来的子组)。 */
#define NAV_DEPTH_MAX       3
/** 光标不动时,本页读数(温度、电压…)多久重取一次。 */
#define NAV_REFRESH_MS      250

typedef struct
{
    uint8_t  group;     /**< groups[] 下标 */
    uint16_t index;     /**< 光标在本组可见条目里的序号 */
    uint16_t first;     /**< 本页第一行的序号 */
} NavLevel;

static NavLevel nav_stack[NAV_DEPTH_MAX];
static uint8_t  nav_depth;          /**< nav_stack[nav_depth] 是当前层 */
static bool     nav_editing;
static bool     nav_dirty = true;
static uint32_t nav_refresh_ms;

/* ------------------------------------------------------------ 列表 */

/** 这一行要不要出现在列表里(分隔线、空行、被禁用的条目都不出现)。 */
static bool nav_visible(const MenuDescriptor* e)
{
    switch (e->kind)
    {
    case MENU_ITEM:
    case MENU_GROUP:
    case MENU_INFO:
    case MENU_TEXT:
        return UiMenu_IsEnabled(e);
    default:
        return false;
    }
}

static uint16_t nav_count(uint8_t group)
{
    uint16_t n = 0;
    for (const MenuDescriptor* e = groups[group].entries; e->kind != MENU_STOP; e++)
    {
        n += nav_visible(e) ? 1 : 0;
    }
    return n;
}

/** 本组第 idx 个可见条目;越界返回 NULL。 */
static const MenuDescriptor* nav_entry(uint8_t group, uint16_t idx)
{
    for (const MenuDescriptor* e = groups[group].entries; e->kind != MENU_STOP; e++)
    {
        if (nav_visible(e))
        {
            if (idx == 0)
            {
                return e;
            }
            idx--;
        }
    }
    return NULL;
}

static NavLevel* nav_cur(void)
{
    return &nav_stack[nav_depth];
}

static const MenuDescriptor* nav_current_entry(void)
{
    return nav_entry(nav_cur()->group, nav_cur()->index);
}

/** 光标或总数变了之后,把 index / first 拉回合法范围,并让光标保持在页内。 */
static void nav_clamp(void)
{
    NavLevel* l = nav_cur();
    const uint16_t n = nav_count(l->group);

    if (n == 0)
    {
        l->index = 0;
        l->first = 0;
        return;
    }
    if (l->index >= n)
    {
        l->index = n - 1;
    }

    /* 按整页对齐:PREV/NEXT 翻的是整页,光标走出页就跟着翻 */
    l->first = (uint16_t)((l->index / UI_MENU_ROWS) * UI_MENU_ROWS);
}

/** 找到某个组在父表里的那一行(拿它的名字当标题)。 */
static const MenuDescriptor* nav_group_entry(uint8_t group)
{
    const MenuDescriptor* parent = groups[group].parent;
    if (parent == NULL)
    {
        return NULL;
    }
    for (const MenuDescriptor* e = parent; e->kind != MENU_STOP; e++)
    {
        if (e->kind == MENU_GROUP && e->number == group)
        {
            return e;
        }
    }
    return NULL;
}

/* ------------------------------------------------------------ 取值 */

/** 去掉旧渲染器为右对齐垫的前后空格,拷进 dst。 */
static void nav_copy_trimmed(char* dst, size_t len, const char* src)
{
    while (*src == ' ')
    {
        src++;
    }
    size_t n = strlen(src);
    while (n > 0 && src[n - 1] == ' ')
    {
        n--;
    }
    if (n >= len)
    {
        n = len - 1;
    }
    memcpy(dst, src, n);
    dst[n] = '\0';
}

static uint32_t nav_rgb565_to_888(uint32_t c)
{
    const uint32_t r = (c >> 11) & 0x1F;
    const uint32_t g = (c >> 5) & 0x3F;
    const uint32_t b = c & 0x1F;
    return (((r << 3) | (r >> 2)) << 16) | (((g << 2) | (g >> 4)) << 8) | ((b << 3) | (b >> 2));
}

/**
 * @brief 调一次 UiMenu_UpdateItem,把结果翻译成一行。
 * @param mode RENDER_ONLY 只取值;PROCESS_VALUE_CHANGE / SETDEFAULT 会改值
 * @param var  改值时的增量(±1)
 */
static void nav_item(const MenuDescriptor* e, MenuProcessingMode_t mode, int var,
                     ui_menu_row_t* row)
{
    char options[32];
    const char* txt = NULL;
    uint32_t clr = White;

    strcpy(options, "ERROR");
    (void)UiMenu_TakeValueIsColor();
    UiMenu_UpdateItem(e->number, mode, 0, var, options, &txt, &clr);
    const bool is_color = UiMenu_TakeValueIsColor();

    if (row == NULL)
    {
        return;
    }

    nav_copy_trimmed(row->value, sizeof(row->value), (txt != NULL) ? txt : options);

    if (is_color)
    {
        row->style      = UI_MENU_VAL_SWATCH;
        row->swatch_rgb = nav_rgb565_to_888(clr);
    }
    else if (clr == Orange)
    {
        row->style = UI_MENU_VAL_INACTIVE;     /* 当前模式下不生效 */
    }
    else if (clr == Red)
    {
        row->style = UI_MENU_VAL_WARN;
    }
    else if (clr == Green)
    {
        row->style = UI_MENU_VAL_GOOD;
    }
    else
    {
        row->style = UI_MENU_VAL_NORMAL;
    }
}

static void nav_fill_row(const MenuDescriptor* e, ui_menu_row_t* row)
{
    memset(row, 0, sizeof(*row));
    if (e == NULL)
    {
        return;
    }

    row->label = e->label;

    switch (e->kind)
    {
    case MENU_GROUP:
        row->kind  = UI_MENU_ROW_GROUP;
        row->count = nav_count((uint8_t)e->number);
        break;
    case MENU_ITEM:
        row->kind = UI_MENU_ROW_ITEM;
        nav_item(e, MENU_RENDER_ONLY, 0, row);
        break;
    case MENU_INFO:
    {
        uint32_t clr = White;
        row->kind = UI_MENU_ROW_INFO;
        nav_copy_trimmed(row->value, sizeof(row->value), UiMenu_GetSystemInfo(&clr, e->number));
        break;
    }
    default:
        row->kind = UI_MENU_ROW_TEXT;
        break;
    }
}

/* ------------------------------------------------------------ 对外:给模型 */

/**
 * @brief 把当前页写进 v。每轮主循环由模型调用。
 *
 * 行的内容要调 UiMenu_UpdateItem 才拿得到,所以只在导航/改值之后,或者光标
 * 不动时每 NAV_REFRESH_MS 毫秒重取一次 —— 本页里可能有电压、温度这类活读数。
 */
void UiMenu_FillView(ui_menu_view_t* v)
{
    /* 条目的 enabled 开关可能在别处被改(例如换了本振),列表随之变短 */
    nav_clamp();

    const NavLevel* l = nav_cur();
    const MenuDescriptor* ge = nav_group_entry(l->group);

    v->open       = true;
    v->depth      = nav_depth;
    v->title      = (ge != NULL) ? ge->label : NULL;
    v->index      = l->index;
    v->total      = nav_count(l->group);
    v->first      = l->first;
    v->cursor_row = (uint8_t)(l->index - l->first);
    v->editing    = nav_editing;

    const uint32_t now = HAL_GetTick();
    if (nav_dirty == false && (now - nav_refresh_ms) < NAV_REFRESH_MS)
    {
        return;
    }
    nav_dirty      = false;
    nav_refresh_ms = now;

    for (uint8_t i = 0; i < UI_MENU_ROWS; i++)
    {
        nav_fill_row(nav_entry(l->group, (uint16_t)(l->first + i)), &v->row[i]);
    }
}

/* ------------------------------------------------------------ 对外:旧接口 */

void UiMenu_RenderMenu(MenuProcessingMode_t mode)
{
    const MenuDescriptor* e = nav_current_entry();

    if (mode != MENU_RENDER_ONLY && e != NULL && e->kind == MENU_ITEM)
    {
        /* 旧代码在菜单打开时会以 ts.menu_var 调一次 VALUE_CHANGE;沿用同一个变量 */
        const int var = ts.menu_var;
        ts.menu_var = 0;
        nav_item(e, mode, var, NULL);
    }
    nav_dirty = true;
}

void UiMenu_RenderChangeItemValue(int16_t pot_diff)
{
    const MenuDescriptor* e = nav_current_entry();
    if (e != NULL && e->kind == MENU_ITEM)
    {
        nav_item(e, MENU_PROCESS_VALUE_CHANGE, (pot_diff < 0) ? -1 : 1, NULL);
    }
    ts.menu_var = 0;
    nav_dirty = true;
}

void UiMenu_RenderChangeItem(int16_t pot_diff)
{
    if (ts.flags2 & FLAGS2_UI_INVERSE_SCROLLING)
    {
        pot_diff = -pot_diff;
    }

    NavLevel* l = nav_cur();
    const uint16_t n = nav_count(l->group);
    if (n == 0 || pot_diff == 0)
    {
        return;
    }

    /* 组内首尾相接,和旧菜单一样 */
    if (pot_diff < 0)
    {
        l->index = (l->index == 0) ? (uint16_t)(n - 1) : (uint16_t)(l->index - 1);
    }
    else
    {
        l->index = (uint16_t)((l->index + 1U) % n);
    }
    nav_clamp();
    ts.menu_var = 0;
    nav_dirty = true;
}

bool UiMenu_CurrentItemIsGroup(void)
{
    const MenuDescriptor* e = nav_current_entry();
    return e != NULL && e->kind == MENU_GROUP;
}

bool UiMenu_CurrentItemIsEditable(void)
{
    const MenuDescriptor* e = nav_current_entry();
    return e != NULL && e->kind == MENU_ITEM;
}

void UiMenu_ActivateCurrentItem(void)
{
    const MenuDescriptor* e = nav_current_entry();
    if (e == NULL || e->kind != MENU_GROUP || nav_depth + 1 >= NAV_DEPTH_MAX)
    {
        return;
    }

    nav_depth++;
    nav_stack[nav_depth].group = (uint8_t)e->number;
    nav_stack[nav_depth].index = 0;
    nav_stack[nav_depth].first = 0;
    nav_editing = false;
    nav_dirty = true;
}

bool UiMenu_Back(void)
{
    if (nav_editing)
    {
        nav_editing = false;
        nav_dirty = true;
        return true;
    }
    if (nav_depth > 0)
    {
        nav_depth--;        /* 上一层的光标还停在刚才进来的那个组上 */
        nav_dirty = true;
        return true;
    }
    return false;
}

void UiMenu_SetCursorEditing(bool editing)
{
    nav_editing = editing && UiMenu_CurrentItemIsEditable();
    nav_dirty = true;
}

void UiMenu_RenderFirstScreen(void)
{
    nav_cur()->index = 0;
    nav_clamp();
    nav_dirty = true;
}

void UiMenu_RenderLastScreen(void)
{
    const uint16_t n = nav_count(nav_cur()->group);
    nav_cur()->index = (n > 0) ? (uint16_t)(n - 1) : 0;
    nav_clamp();
    nav_dirty = true;
}

/** 翻页:光标在页内的行号不变,落到新页上同一行(新页不够长就停在最后一项)。 */
static bool nav_page(int dir)
{
    NavLevel* l = nav_cur();
    const uint16_t n = nav_count(l->group);
    const uint16_t row = (uint16_t)(l->index - l->first);

    if (dir < 0)
    {
        if (l->first == 0)
        {
            return false;
        }
        l->index = (uint16_t)(l->first - UI_MENU_ROWS + row);
    }
    else
    {
        if ((uint32_t)l->first + UI_MENU_ROWS >= n)
        {
            return false;
        }
        l->index = (uint16_t)(l->first + UI_MENU_ROWS + row);
    }
    nav_editing = false;
    nav_clamp();
    nav_dirty = true;
    return true;
}

bool UiMenu_RenderNextScreen(void)
{
    return nav_page(1);
}

bool UiMenu_RenderPrevScreen(void)
{
    return nav_page(-1);
}

/* 旧渲染器的落笔接口:ui_menu.c 里几个"Working…"提示还会调它。新界面不画。 */
void UiMenu_DisplayValue(const char* value, uint32_t clr, uint16_t pos)
{
    (void)value;
    (void)clr;
    (void)pos;
}

#endif /* UHSDR_LVGL_UI */
