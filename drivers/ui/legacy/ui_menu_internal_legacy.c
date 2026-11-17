/*
 * ui_menu_internal.c
 *
 *  Created on: 24.12.2016
 *      Author: danilo
 */

#include "ui_menu.h"
#include "ui_menu_internal.h"
#include "ui_lcd_hy28.h" // for colors!
#include <stdio.h>

// 同时向用户显示 MENUSIZE 个项目。
// 当前渲染代码使用这个全局变量，因为
// 目前仅支持一个活动菜单。

// 由于分辨率会动态变化，必须为最高选项声明一次最多显示的项目数
MenuDisplaySlot menu[MAX_MENUSIZE];

bool init_done = false;
#if !defined(UHSDR_LVGL_UI)
static bool cursor_editing = false;
#endif


// actions [this is an internal, not necessarily complete or accurate sketch of the used algorithms /API
// read the source to find out how it is done. Left for the purpose of explaining the basic idea
// show menu -> was previously displayed -> yes -> simply display all slots
//                                       -> no  -> get first menu group, get first entry, fill first slot, run get next entry until all slots are filled

// find next MenuEntry -> is menu group -> yes -> is unfolded -> yes -> get first item from menu group
//                                                            -> no  -> treat as normal menu entry
//                                      -> is there one more entry in my menu group ? -> yes -> takes this one
//                                                                                      -> no  -> go one level up -> get next entry in this group
//                     -> there is no such entry -> fill with dummy entry

// find prev MenuEntry -> there is prev entry in menu group -> yes -> is this unfolded menu group -> yes -> get last entry of this menu group
//                                                                                                -> no  -> fill slot with entry
//                                                          -> no  -> go one level up -> get prev entry of this level

// unfold menu group -> mark as unfold, run get next entry until all menu display slots are filled
// fold menu group   -> mark as fold,   run get next entry until all menu display slots are filled

// move to next/previous page -> (this is n times prev/next)

// ===================== BEGIN MENU LOW LEVEL MANAGEMENT =====================
const MenuGroupDescriptor* UiMenu_GetParentGroupForEntry(const MenuDescriptor* me)
{
    return me==NULL?NULL:&groups[me->menuId];
}

const MenuGroupDescriptor* UiMenu_GetGroupForGroupEntry(const MenuDescriptor* me)
{
    return me==NULL?NULL:&groups[me->number];
}

bool UiMenu_IsEnabled(const MenuDescriptor *entry)
{
    return entry==NULL?false:(entry->enabled != NULL?*entry->enabled:true);
}


static inline bool UiMenu_IsGroup(const MenuDescriptor *entry)
{
    return entry==NULL?false:entry->kind == MENU_GROUP;
}
static inline bool UiMenu_IsItem(const MenuDescriptor *entry)
{
    return entry==NULL?false:entry->kind == MENU_ITEM;
}
static inline bool UiMenu_IsInfo(const MenuDescriptor *entry)
{
    return entry==NULL?false:entry->kind == MENU_INFO;
}


static inline bool UiMenu_SlotIsEmpty(MenuDisplaySlot* slot)
{
    return slot==NULL?false:slot->entryItem == NULL;
}
static inline bool UiMenu_GroupIsUnfolded(const MenuDescriptor *group)
{
    return group==NULL?false:groups[group->number].state->unfolded;
}
static inline uint16_t UiMenu_MenuGroupMemberCount(const MenuGroupDescriptor* gd)
{
    uint16_t retval = 0;
    if (gd != NULL)
    {
        if (gd->state->count == 0)
        {
            const MenuDescriptor* entry;
            for (entry = gd->entries; entry->kind != MENU_STOP; entry++)
            {
                gd->state->count++;
            }
        }
        retval = gd->state->count;
    }
    return retval;
}

static inline void UiMenu_GroupFold(const MenuDescriptor* entry, bool fold)
{
    if (UiMenu_IsGroup(entry))
    {
        groups[entry->number].state->unfolded = fold == false;
    }
}

static inline const MenuDescriptor* UiMenu_GroupGetLast(const MenuGroupDescriptor *group)
{
    const MenuDescriptor* retval = NULL;
    uint16_t count = UiMenu_MenuGroupMemberCount(group);
    if (count>0)
    {
        retval = &(group->entries[count-1]);
    }
    return retval;
}

static inline const MenuDescriptor* UiMenu_GroupGetFirst(const MenuGroupDescriptor *group)
{
    const MenuDescriptor* retval = NULL;
    uint16_t count = UiMenu_MenuGroupMemberCount(group);
    if (count>0)
    {
        retval = group->entries;
    }
    return retval;
}

const MenuDescriptor* UiMenu_GetNextEntryInGroup(const MenuDescriptor* me)
{
    const MenuDescriptor* retval = NULL;

    if (me != NULL)
    {
        const MenuGroupDescriptor* group_ptr = UiMenu_GetParentGroupForEntry(me);
        for (const MenuDescriptor* nxt = me + 1; UiMenu_GroupGetLast(group_ptr)>= nxt; nxt++)
        {
            if (UiMenu_IsEnabled(nxt))
            {
                retval = nxt;
                break;
            }
        }
    }
    return retval;
}



const MenuDescriptor* UiMenu_GetPrevEntryInGroup(const MenuDescriptor* me)
{
    const MenuGroupDescriptor* group_ptr = UiMenu_GetParentGroupForEntry(me);
    const MenuDescriptor* retval = NULL;
    if (me != NULL && me != &group_ptr->entries[0])
    {
        for (const MenuDescriptor* prv = me - 1; prv >= &group_ptr->entries[0]; prv--)
        {
            if (UiMenu_IsEnabled(prv))
            {
                retval = prv;
                break;
            }
        }
    }
    return retval;
}



const MenuDescriptor* UiMenu_GetParentForEntry(const MenuDescriptor* me)
{
    const MenuDescriptor* retval = NULL;
    if (me != NULL)
    {
        const MenuGroupDescriptor* gd = UiMenu_GetParentGroupForEntry(me);
        if (gd->parent != NULL)
        {
            if (gd->state->me == NULL )
            {
                const MenuGroupDescriptor* gdp = &groups[gd->parent->menuId];
                uint16_t count = UiMenu_MenuGroupMemberCount(gdp);
                uint16_t idx;
                for(idx = 0; idx < count; idx++)
                {
                    if ((gdp->entries[idx].kind == MENU_GROUP) && (gdp->entries[idx].number == me->menuId))
                    {
                        gd->state->me = &gdp->entries[idx];
                        break;
                    }
                }
            }
            retval = gd->state->me;
        }
    }
    return retval;
}

/*
 * @returns true if this is the last ACTIVE entry in the menu group
 */
static inline bool UiMenu_IsLastActiveItemInMenuGroup(const MenuDescriptor* here)
{
    const MenuGroupDescriptor* gd = UiMenu_GetParentGroupForEntry(here);
    const MenuDescriptor* lastActive = UiMenu_GroupGetLast(gd);

    for (; lastActive != NULL && UiMenu_IsEnabled(lastActive) == false && lastActive != here; lastActive = UiMenu_GetPrevEntryInGroup(lastActive)  )
    {
        // 此处无需执行任何操作
    }
    return lastActive == here;
}
static inline bool UiMenu_IsFirstInMenuGroup(const MenuDescriptor* here)
{
    const MenuGroupDescriptor* gd = UiMenu_GetParentGroupForEntry(here);
    return UiMenu_GroupGetFirst(gd) == here;
}


// ===================== END MENU LOW LEVEL MANAGEMENT =====================


// ===================== BEGIN MENU ITERATION STRATEGY =====================
// 以下代码实现了遍历菜单结构的特定策略

// 辅助函数
const MenuDescriptor* UiMenu_FindNextEntryInUpperLevel(const MenuDescriptor* here)
{
    const MenuDescriptor* next = NULL, *focus = here;
    if (here != NULL)
    {
        while(focus != NULL && next == NULL)
        {
            // 我们有一个父菜单组，当前条目属于子菜单组，
            // 无论当前菜单组是否折叠，都需要获取包含菜单组中的下一个条目
            next = UiMenu_GetNextEntryInGroup(UiMenu_GetParentForEntry(focus));
            if (next == NULL)
            {
                focus = UiMenu_GetParentForEntry(focus);
            }
        }
    }
    return next;
}

const MenuDescriptor* UiMenu_FindLastEntryInLowerLevel(const MenuDescriptor* here)
{
    const MenuDescriptor *last = here;
    while (UiMenu_IsGroup(here) && UiMenu_GroupIsUnfolded(here) && here == last)
    {
        const MenuDescriptor* last = UiMenu_GroupGetLast(UiMenu_GetGroupForGroupEntry(here));
        if (last)
        {
            here = last;
        }
    }
    return here;
}


// 主要策略函数
/*
 * 策略：提供菜单条目的“虚拟”扁平列表；菜单组展开或折叠时，动态插入或移除列表成员。
 * 外部代码仅通过 next/prev 操作进行导航。
 *
 */
/*
 * @brief 获取下一个菜单条目。若菜单组已展开，菜单组条目之后的下一个条目就是该组的第一个条目
 *
 */
const MenuDescriptor* UiMenu_NextMenuEntry(const MenuDescriptor* here)
{
    const MenuDescriptor* next = NULL;

    if (here != NULL)
    {
        if (UiMenu_IsGroup(here))
        {
            // 当前是菜单组条目

            if (UiMenu_GroupIsUnfolded(here))
            {
                const MenuGroupDescriptor* group = &groups[here->number];
                next = UiMenu_GroupGetFirst(group);
                if (next == NULL)
                {
                    // 这是一个空菜单组，理论上不应发生，
                    // 但这里仍作相应处理
                    next = UiMenu_FindNextEntryInUpperLevel(here);
                }
            }
            else
            {
                // 菜单组已折叠，因此按普通条目处理
                next = UiMenu_GetNextEntryInGroup(here);
            }
        }
        if (next == NULL)
        {
            // 当前位于普通条目、折叠菜单组或空菜单组（这些情况均按普通条目处理）
            // 这里只有三种情况：
            //   - 菜单最后一个条目：用空白条目填充下一个槽位并返回 false
            //   - 下一个条目是普通条目（菜单组或条目无区别）：直接使用该条目
            //   - 当前是菜单组最后一个条目：上移并在父菜单中递归查找下一个条目

            if (UiMenu_IsLastActiveItemInMenuGroup(here))
            {
                // 需要父菜单，以便获取当前菜单组条目之后的条目
                // 如果找不到父组，说明当前位于顶层且已是最后一个菜单条目，
                // 因此不存在后续条目
                next = UiMenu_FindNextEntryInUpperLevel(here);
            }
            else
            {
                next =  UiMenu_GetNextEntryInGroup(here);
            }
        }
    }
    return next;
}


/*
 * @brief 获取上一个菜单条目。若当前位于菜单组第一个条目，则显示上一个菜单组的最后一个条目或上一个菜单项目
 *
 */
const MenuDescriptor* UiMenu_PrevMenuEntry(const MenuDescriptor* here)
{
    const MenuDescriptor* prev = NULL;


    if (here != NULL)
    {
        if (UiMenu_IsFirstInMenuGroup(here))
        {
            // 上移一级并获取上一个条目
            // 如果是第一个条目，则再上移一级……
            // 若不是第一个条目，则获取上一个条目
            //     若是普通条目或折叠菜单，则处理完成
            //     若是展开的菜单条目，则获取最后一个条目
            //           若是普通条目或折叠菜单，则处理完成
            //           若是展开的菜单条目，则获取最后一个条目
            prev = UiMenu_GetParentForEntry(here);
        }
        else
        {
            prev = UiMenu_GetPrevEntryInGroup(here);
            if (UiMenu_IsGroup(prev) && UiMenu_GroupIsUnfolded(prev))
            {
                prev = UiMenu_FindLastEntryInLowerLevel(prev);
            }
        }
    }
    return prev;
}



bool UiMenu_FillSlotWithEntry(MenuDisplaySlot* here, const MenuDescriptor* entry)
{
    bool retval = false;
    if (entry != NULL)
    {
        here->entryItem = entry;
        retval = true;
    }
    else
    {
        here->entryItem = NULL;
    }
    return retval;
}

#if !defined(UHSDR_LVGL_UI)
/*
 * 以下是旧渲染器:槽位式就地展开的菜单 + 直接往面板写字。
 * LVGL 界面(UHSDR_LVGL_UI)下整段不编译,同名接口由 ui_menu_nav.c 提供
 * (下钻分页,数据交给 ui_model,由 view/screen_menu.c 画)。
 */
// DISPLAY SPECIFIC CODE BEGIN
void UiMenu_DisplayValue(const char* value,uint32_t clr,uint16_t pos)
{
    UiLcdHy28_PrintTextRight(ui_layout_current->MENU_CURSOR_X - 4, ui_layout_current->MENU_IND.y + (pos * 12), value, clr, Black, 0);       // 是，普通位置
}
static void UiMenu_DisplayLabel(const char* label,uint32_t clr,uint16_t pos)
{
    UiLcdHy28_PrintText(ui_layout_current->MENU_IND.x, ui_layout_current->MENU_IND.y + (12*(pos)),label,clr,Black,0);
}
static void UiMenu_DisplayCursor(const char* label,uint32_t clr,uint16_t pos)
{
    UiLcdHy28_PrintText(ui_layout_current->MENU_CURSOR_X, ui_layout_current->MENU_IND.y + (12*(pos)),label,clr,Black,0);
}
// DISPLAY SPECIFIC CODE END


void UiMenu_MoveCursor(uint32_t newpos)
{
    static uint32_t oldpos = 999;  // 选项光标的旧 y 位置
    if(oldpos != 999)         // 是否保存了先前光标的位置？
    {
        UiMenu_DisplayCursor(" ", Black, oldpos);
    }
    oldpos = newpos;   // save position of new "old" cursor position
    if (newpos != 999)
    {
        UiMenu_DisplayCursor("<", cursor_editing ? Yellow : Green, newpos);
    }
}

void UiMenu_SetCursorEditing(bool editing)
{
    cursor_editing = editing;
    if (ts.menu_mode && ui_layout_current->MENUSIZE != 0)
    {
        int32_t pos = ts.menu_item % ui_layout_current->MENUSIZE;
        if (pos < 0) pos += ui_layout_current->MENUSIZE;
        UiMenu_MoveCursor((uint32_t)pos);
    }
}


static void UiMenu_UpdateHWInfoLines(uchar index, MenuProcessingMode_t mode, int pos)
{
    uint32_t m_clr;
    const char* outs = UiMenu_GetSystemInfo(&m_clr, index);
    UiMenu_DisplayValue(outs,m_clr,pos);
}

/**
 * @brief Display and and change line items
 * @param select item to display/change
 * @param mode 0=display/update 1=change item 3=set default
 * @param pos (0-5) use this line as position
 */
static void UiMenu_UpdateLines(uint16_t select, MenuProcessingMode_t mode, int pos)
{
    char options[32];
    const char* txt_ptr = NULL; // 若已填充则使用此字符串显示，否则使用选项
    uint32_t clr = White;       // color used it display of adjusted options

    int var; // 菜单项目值的变化量


    if(mode == MENU_RENDER_ONLY)        // 当前是否处于更新/显示模式？
    {
        var = 0;        // 防止修改变量
    }
    else                // 这是“修改”模式
    {
        var = ts.menu_var;      // 编码器产生的变化量
        ts.menu_var = 0;        // 清除编码器变化检测值
    }

    strcpy(options, "ERROR");   // 预先填入以捕获错误情况

    UiMenu_UpdateItem(select, mode, pos, var, options,&txt_ptr , &clr);

    if (txt_ptr == NULL)
    {
        txt_ptr = options;
    }
    UiMenu_DisplayValue(txt_ptr,clr,pos);
    if(mode == MENU_PROCESS_VALUE_CHANGE)       // Shifted over
    {
        UiMenu_MoveCursor(pos);
    }
    return;
}

/*
 * 在指定菜单位置渲染菜单条目
 */
void UiMenu_UpdateMenuEntry(const MenuDescriptor* entry, MenuProcessingMode_t mode, uint8_t pos)
{
    uint32_t  m_clr;
    m_clr = Yellow;
    char out[40];

    char blank[40] = "                                     ";
    blank[ui_layout_current->MENU_TEXT_SIZE_MAX-1]=0;
//#else
//    const char blank[34] = "                               ";
//#endif

    if (entry != NULL && (entry->kind == MENU_ITEM || entry->kind == MENU_GROUP || entry->kind == MENU_INFO || entry->kind == MENU_TEXT) )
    {
        if (mode == MENU_RENDER_ONLY)
        {
            uint16_t level = 0;
            const MenuDescriptor* parent = entry;
            do
            {
                parent = UiMenu_GetParentForEntry(parent);
                level++;
            }
            while (parent != NULL);
            level--;

            // level = 3;
            // uint16_t labellen = strlen(entry->id)+strlen(entry->label) + 1;
            uint16_t labellen = level+strlen(entry->label);
            // snprintf(out,34,"%s-%s%s",entry->id,entry->label,(&blank[labellen>33?33:labellen]));
//#ifdef USE_DISP_480_320
            //snprintf(out,ts.40,"%s%s%s",(&blank[level>5?37-5:37-level]),entry->label,(&blank[labellen>39?39:labellen]));
            snprintf(out,ui_layout_current->MENU_TEXT_SIZE_MAX,"%s%s%s",
            		(&blank[level>5?ui_layout_current->MENU_TEXT_SIZE_MAX-8:ui_layout_current->MENU_TEXT_SIZE_MAX-3-level]),
					entry->label,(&blank[labellen>ui_layout_current->MENU_TEXT_SIZE_MAX-1?ui_layout_current->MENU_TEXT_SIZE_MAX-1:labellen]));

  //         snprintf(out,34,"%s%s%s",(&blank[level>5?31-5:31-level]),entry->label,(&blank[labellen>33?33:labellen]));

            UiMenu_DisplayLabel(out,m_clr,pos);
        }
        switch(entry->kind)
        {
        case MENU_ITEM:
            // TODO: Better Handler Selection with need for change in this location to add new handlers
            UiMenu_UpdateLines(entry->number,mode,pos);
            break;
        case MENU_INFO:
            UiMenu_UpdateHWInfoLines(entry->number,mode,pos);
            break;
        case MENU_TEXT:
            break;
        case MENU_GROUP:
            if (mode == MENU_PROCESS_VALUE_CHANGE)
            {
                bool old_state = UiMenu_GroupIsUnfolded(entry);
                if (ts.menu_var < 0 )
                {
                	UiMenu_GroupFold(entry, !(ts.flags2 & FLAGS2_UI_INVERSE_SCROLLING));
                }
                if (ts.menu_var > 0 )
                {
                	UiMenu_GroupFold(entry, ts.flags2 & FLAGS2_UI_INVERSE_SCROLLING);
                }
                if (old_state != UiMenu_GroupIsUnfolded(entry))
                {
                    int idx;
                    for (idx = pos+1; idx < ui_layout_current->MENUSIZE; idx++)
                    {
                        UiMenu_FillSlotWithEntry(&menu[idx],UiMenu_NextMenuEntry(menu[idx-1].entryItem));
                        UiMenu_UpdateMenuEntry(menu[idx].entryItem, MENU_RENDER_ONLY, idx);
                    }
                }
                ts.menu_var = 0;
            }

            UiMenu_DisplayValue(
                    UiMenu_GroupIsUnfolded(entry)?"HIDE":"SHOW",
                    m_clr,pos);
            break;
        }
    }
    else
    {
        UiMenu_DisplayLabel(blank,m_clr,pos);
    }
    if (mode == MENU_PROCESS_VALUE_CHANGE)
    {
        UiMenu_MoveCursor(pos);
    }
}

void UiMenu_DisplayInitSlots(const MenuDescriptor* entry)
{
    int idx;
    for (idx=0; idx < ui_layout_current->MENUSIZE; idx++)
    {
        UiMenu_FillSlotWithEntry(&menu[idx],entry);
        entry = UiMenu_NextMenuEntry(entry);
    }
}
void UiMenu_DisplayInitSlotsBackwards(const MenuDescriptor* entry)
{
    int idx;
    for (idx=ui_layout_current->MENUSIZE; idx > 0; idx--)
    {
        UiMenu_FillSlotWithEntry(&menu[idx-1],entry);
        entry = UiMenu_PrevMenuEntry(entry);
    }
}

/*
 * @returns 如果至少移动了一个槽位则返回 true，否则表示未发生变化
 */
bool UiMenu_DisplayMoveSlotsBackwards(int16_t change)
{
    int idx;
    int dist = (change % ui_layout_current->MENUSIZE);
    int screens = change / ui_layout_current->MENUSIZE;
    bool retval = false; // n
    for (idx = 0; idx < screens; idx++)
    {
        const MenuDescriptor *prev = UiMenu_PrevMenuEntry(menu[0].entryItem);
        if (prev != NULL)
        {
            retval = true;
            UiMenu_DisplayInitSlotsBackwards(prev);
        }
        else
        {
            // 到此停止，因为没有更多的上一个元素。
            // TODO: 决定是否循环，此时应获取最后一个元素并
            // 从那里继续。
            dist = 0;
            break;
        }
    }

    if (dist != 0)
    {
        retval = true;
        for (idx = ui_layout_current->MENUSIZE-dist; idx > 0; idx--)
        {
            UiMenu_FillSlotWithEntry(&menu[ui_layout_current->MENUSIZE-idx],menu[ui_layout_current->MENUSIZE-(dist+idx)].entryItem);
        }

        for (idx = ui_layout_current->MENUSIZE-dist; idx >0; idx--)
        {
            UiMenu_FillSlotWithEntry(&menu[idx-1],UiMenu_PrevMenuEntry(menu[idx].entryItem));
        }
    }
    return retval;
}
/*
 * @returns 如果至少移动了一个槽位则返回 true，否则表示未发生变化
 */
bool UiMenu_DisplayMoveSlotsForward(int16_t change)
{
    int idx;
    int dist = (change % ui_layout_current->MENUSIZE);
    int screens = change / ui_layout_current->MENUSIZE;
    bool retval = false;
    // 首先跳过若干屏幕。必须逐个遍历菜单结构
    // 以遵守展开/折叠状态等规则。
    for (idx = 0; idx < screens; idx++)
    {
        const MenuDescriptor *next = UiMenu_NextMenuEntry(menu[ui_layout_current->MENUSIZE-1].entryItem);
        if (next != NULL)
        {
            UiMenu_DisplayInitSlots(next);
            retval = true;
        }
        else
        {
            // 到此停止
            // TODO: 循环？
            dist = 0;
            break;
        }
    }
    if (dist != 0)
    {
        retval = true;
        for (idx = 0; idx < ui_layout_current->MENUSIZE-dist; idx++)
        {
            UiMenu_FillSlotWithEntry(&menu[idx],menu[dist+idx].entryItem);
        }
        for (idx = ui_layout_current->MENUSIZE-dist; idx < ui_layout_current->MENUSIZE; idx++)
        {
            UiMenu_FillSlotWithEntry(&menu[idx],UiMenu_NextMenuEntry(menu[idx-1].entryItem));
        }
    }
    return retval;
}


/*
 * @brief 显示并修改菜单项目
 * @param mode   0=显示全部，1=更新当前项目，3=恢复所选项目的默认设置
 *
 */
void UiMenu_RenderMenu(MenuProcessingMode_t mode)
{
    if (init_done == false )
    {
        UiMenu_DisplayInitSlots(groups[MENU_START_IDX].entries);
        init_done = true;
    }
    // UiMenu_DisplayMoveSlotsForward(6);
    // UiMenu_DisplayMoveSlotsForward(3);
    // UiMenu_DisplayMoveSlotsBackwards(10);
    switch (mode)
    {
    case MENU_RENDER_ONLY:  // (re)draw all labels and values
    {
        int idx;
        for (idx = 0; idx < ui_layout_current->MENUSIZE; idx++)
        {
            UiMenu_UpdateMenuEntry(menu[idx].entryItem,mode, idx);
        }
        UiMenu_MoveCursor(ts.menu_item%ui_layout_current->MENUSIZE);		//redraw of cursor
    }
    break;

    case MENU_PROCESS_VALUE_SETDEFAULT:
    case MENU_PROCESS_VALUE_CHANGE:
    {
        // 换到下一屏（并在末尾与开头之间双向循环）
        if (ts.menu_item >= ui_layout_current->MENUSIZE)
        {
            if (UiMenu_RenderNextScreen() == false)
            {
                UiMenu_RenderFirstScreen();
            }
        }
        else if (ts.menu_item < 0)
        {
            if (UiMenu_RenderPrevScreen() == false)
            {
                UiMenu_RenderLastScreen();
            }

        }

        ts.menu_item%=ui_layout_current->MENUSIZE;
        if (ts.menu_item < 0) ts.menu_item+=ui_layout_current->MENUSIZE;

        uint16_t current_item = ts.menu_item%ui_layout_current->MENUSIZE;
        UiMenu_UpdateMenuEntry(menu[current_item].entryItem,mode, current_item);
    }
    break;
    default:
        break;
    }
}

void UiMenu_RenderChangeItemValue(int16_t pot_diff)
{
    if(pot_diff < 0)
    {
        ts.menu_var--;      // increment selected item
    }
    else
    {
        ts.menu_var++;      // decrement selected item
    }
    UiMenu_RenderMenu(MENU_PROCESS_VALUE_CHANGE);        // perform update of selected item
}

bool UiMenu_CurrentItemIsGroup(void)
{
    if (ts.menu_item < 0 || ui_layout_current->MENUSIZE == 0)
    {
        return false;
    }

    const uint16_t current_item = (uint16_t)ts.menu_item % ui_layout_current->MENUSIZE;
    return menu[current_item].entryItem != NULL && UiMenu_IsGroup(menu[current_item].entryItem);
}

bool UiMenu_CurrentItemIsEditable(void)
{
    if (ts.menu_item < 0 || ui_layout_current->MENUSIZE == 0)
    {
        return false;
    }

    const uint16_t current_item = (uint16_t)ts.menu_item % ui_layout_current->MENUSIZE;
    return menu[current_item].entryItem != NULL && UiMenu_IsItem(menu[current_item].entryItem);
}

void UiMenu_ActivateCurrentItem(void)
{
    if (UiMenu_CurrentItemIsGroup())
    {
        ts.menu_var = UiMenu_GroupIsUnfolded(menu[(uint16_t)ts.menu_item % ui_layout_current->MENUSIZE].entryItem) ? -1 : 1;
        UiMenu_RenderMenu(MENU_PROCESS_VALUE_CHANGE);
        ts.menu_var = 0;
    }
}

void UiMenu_RenderChangeItem(int16_t pot_diff)
{
	if(ts.flags2 & FLAGS2_UI_INVERSE_SCROLLING)
	{
		pot_diff = -pot_diff;
	}
    if(pot_diff < 0)
    {
    	ts.menu_item--;
    }
    else  if(pot_diff > 0)
    {
    	ts.menu_item++;
    }
    ts.menu_var = 0;            // 清除用于修改菜单项目的变量
    UiMenu_RenderMenu(MENU_PROCESS_VALUE_CHANGE);      // 更新该菜单项目
}

void UiMenu_RenderLastScreen()
{
    while (menu[ui_layout_current->MENUSIZE-1].entryItem != NULL && UiMenu_NextMenuEntry(menu[ui_layout_current->MENUSIZE-1].entryItem) != NULL )
    {
        UiMenu_DisplayMoveSlotsForward(ui_layout_current->MENUSIZE);
    }
    UiMenu_RenderMenu(MENU_RENDER_ONLY);
}

void UiMenu_RenderFirstScreen()
{
    init_done = false;
    UiMenu_RenderMenu(MENU_RENDER_ONLY);
}

bool UiMenu_RenderNextScreen()
{
    bool retval = UiMenu_DisplayMoveSlotsForward(ui_layout_current->MENUSIZE);
    if (retval)
    {
        UiMenu_RenderMenu(MENU_RENDER_ONLY);
    }
    return retval;
}

bool UiMenu_RenderPrevScreen()
{
    bool retval = UiMenu_DisplayMoveSlotsBackwards(ui_layout_current->MENUSIZE);
    if (retval)
    {
        UiMenu_RenderMenu(MENU_RENDER_ONLY);
    }
    return retval;
}

#endif /* !UHSDR_LVGL_UI */
