/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                           mcHF QRP 收发信机                              **
**                      K Atanassov - M0NKA 2014 年                         **
**                                                                                 **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  文件名:                                                                     **
**  描述:                                                                       **
**  最后修改时间:                                                               **
**  许可证:		GNU GPLv3                                                      **
************************************************************************************/

#ifndef __UI_MENU_H
#define __UI_MENU_H

#include "uhsdr_board.h"
//
// 导出函数声明
//
/** @brief 根据选项字符串将颜色值映射到调色板颜色
 *  @param color 原始颜色值
 *  @param options 选项字符串，包含颜色映射的配置信息
 *  @param clr_ptr 指向输出颜色值的指针（volatile）
 */
void UiMenu_MapColors(uint32_t color ,char* options,volatile uint32_t* clr_ptr);


// 支持的模式值
typedef enum
{
    MENU_RENDER_ONLY = 0, // 仅渲染，不改变值
    MENU_PROCESS_VALUE_CHANGE,  // 允许用户修改值
    MENU_PROCESS_VALUE_SETDEFAULT, // 恢复默认值，无用户交互
} MenuProcessingMode_t;

/** @brief 渲染菜单界面
 *  @param mode 菜单处理模式（仅渲染/修改值/设为默认）
 */
void UiMenu_RenderMenu(MenuProcessingMode_t mode);

/** @brief 处理菜单项值的增减（电位器旋转）
 *  @param pot_diff 电位器变化量
 */
void UiMenu_RenderChangeItemValue(int16_t pot_diff);
/** @brief 切换当前选中的菜单项（电位器旋转）
 *  @param pot_diff 电位器变化量
 */
void UiMenu_RenderChangeItem(int16_t pot_diff);

/** @brief Return true when the currently highlighted entry is a menu group. */
bool UiMenu_CurrentItemIsGroup(void);

/** @brief Return true when the currently highlighted entry has an editable value. */
bool UiMenu_CurrentItemIsEditable(void);

/** @brief Expand/collapse the currently highlighted menu group. */
void UiMenu_ActivateCurrentItem(void);

/** @brief Select green navigation or yellow value-edit cursor rendering. */
void UiMenu_SetCursorEditing(bool editing);

#if defined(UHSDR_LVGL_UI)
#include "ui_model.h"
/**
 * @brief 返回上一级(LVGL 菜单,E4 长按):正在改值 → 回到浏览;组内 → 回到顶层。
 * @return false 表示已经在顶层浏览,没有上一级(调用方可以据此退出菜单)
 */
bool UiMenu_Back(void);

/** @brief 把菜单当前页写进模型(ui_menu_nav.c)。 */
void UiMenu_FillView(ui_menu_view_t* v);
#endif
/** @brief 渲染最后一屏菜单 */
void UiMenu_RenderLastScreen(void);
/** @brief 渲染第一屏菜单 */
void UiMenu_RenderFirstScreen(void);
/** @brief 切换到下一屏菜单
 *  @return 若成功切换（非末屏）则返回 true
 */
bool UiMenu_RenderNextScreen(void); // 若屏幕发生切换（即不在末屏）返回 true
/** @brief 切换到上一屏菜单
 *  @return 若成功切换（非首屏）则返回 true
 */
bool UiMenu_RenderPrevScreen(void); // 若屏幕发生切换（即不在首屏）返回 true


enum MENU_INFO_ITEM
{
    INFO_EEPROM,
    INFO_DISPLAY,
    INFO_DISPLAY_CTRL,
#ifdef USE_OSC_SI570
    INFO_SI570,
#endif
	INFO_OSC_NAME,
    INFO_TP,
    INFO_RFBOARD,
    INFO_CPU,
    INFO_FLASH,
    INFO_RAM,
    INFO_FW_VERSION,
    INFO_BL_VERSION,
    INFO_BUILD,
    INFO_RTC,
    INFO_VBAT,
    INFO_LICENCE,
    INFO_HWLICENCE,
    INFO_CODEC,
    INFO_CODEC_TWINPEAKS,
};

/** @brief 获取系统信息项的文本和颜色
 *  @param m_clr_ptr 指向颜色输出的指针
 *  @param info_item 要查询的信息项枚举值
 *  @return 信息项对应的字符串指针
 */
const char* UiMenu_GetSystemInfo(uint32_t* m_clr_ptr, int info_item);
#define MAX_MENUSIZE 14		// 一次显示菜单项的内存分配数，必须大于或等于 ts.Layout->MENUSIZE 的最大值
/*
#ifdef USE_DISP_480_320
//
#define	MENUSIZE							14		// 每页/每屏菜单项数量

//
// 配置菜单起始位置
//
#define POS_MENU_IND_X                      80      // 被修改菜单项描述的 X 坐标
#define POS_MENU_IND_Y                      110     // 被修改首项（顶部）的 Y 坐标
#define POS_MENU_CHANGE_X                   280     // 被修改变量的位置
#define POS_MENU_CURSOR_X                   360     // 指示选中项的光标位置

#else
//
#define	MENUSIZE							6		// 每页/每屏菜单项数量

//
// 配置菜单起始位置
//
#define POS_MENU_IND_X                      60      // 被修改菜单项描述的 X 坐标
#define POS_MENU_IND_Y                      128     // 被修改首项（顶部）的 Y 坐标
#define POS_MENU_CHANGE_X                   244     // 被修改变量的位置
#define POS_MENU_CURSOR_X                   311     // 指示选中项的光标位置
#endif
*/

#endif //__UI_MENU_H
