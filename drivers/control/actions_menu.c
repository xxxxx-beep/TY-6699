/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file actions_menu.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "actions_menu.h"
#include "control_mode.h"
#include "ui_startup.h"
#include "ui_util.h"

void UiAction_ChangeLowerMeterDownOrSnap();
void UiAction_ChangeLowerMeterUp();
void UiAction_ChangeSpectrumSize();
void UiAction_ChangeSpectrumZoomLevelDown();
void UiAction_ChangeSpectrumZoomLevelUp();
void UiAction_ToggleWaterfallScopeDisplay();
void UiAction_SaveConfigurationToMemory();
void UiAction_ChangeDebugInfoDisplay();
void UiAction_ChangeBacklightBrightness();
void UiAction_ToggleMenuMode();
void UiAction_MenuSetDefaultValue();
void UiAction_MenuRenderPrevScreen();
void UiAction_MenuRenderNextScreen();

void UiAction_ChangeLowerMeterDownOrSnap()
{

	sc.snap = 1;

	// 不在菜单模式时——选择表头模式
//	decr_wrap_uint8(&ts.tx_meter_mode,0,METER_MAX-1);
//	UiDriver_DeleteMeters();
//	UiDriver_CreateMeters();    // 重绘表头
}

void UiAction_ChangeLowerMeterUp()
{
	incr_wrap_uint8(&ts.tx_meter_mode,0,METER_MAX-1);
	// 重绘表头
}

void UiAction_ChangeSpectrumSize()
{
    ts.menu_var_changed = 1;
    if (ts.spectrum_size == SPECTRUM_BIG)
    {
        ts.spectrum_size = SPECTRUM_NORMAL;
    }
    else
    {
        ts.spectrum_size = SPECTRUM_BIG;
    }

}

void UiAction_ChangeSpectrumZoomLevelDown()
{
	ts.menu_var_changed = 1;
	decr_wrap_uint8(&sd.magnify,MAGNIFY_MIN,MAGNIFY_MAX);

}

void UiAction_ChangeSpectrumZoomLevelUp()
{
	ts.menu_var_changed = 1;
	incr_wrap_uint8(&sd.magnify,MAGNIFY_MIN,MAGNIFY_MAX);
}

void UiAction_ToggleWaterfallScopeDisplay()
{
    SpectrumMode_t temp = UiDriver_GetSpectrumMode();

    // 新界面:组合键只在 SCOPE / DUAL 之间切。WFALL 是守听界面,只能从菜单进出
    if (temp == SPECTRUM_WATERFALL)
    {
        return;
    }
    temp = (temp == SPECTRUM_DUAL) ? SPECTRUM_SCOPE : SPECTRUM_DUAL;
    UiDriver_SetSpectrumMode(temp);
    // 初始化频谱显示
}

void UiAction_SaveConfigurationToMemory()
{
	if(ts.txrx_mode == TRX_MODE_RX)	 				// only allow EEPROM write in receive mode
	{
		UiDriver_SaveConfiguration();
		HAL_Delay(3000);

		ts.menu_var_changed = 0;                    // 清除 "EEPROM SAVE IS NECESSARY" 指示
	}
}

void UiAction_ChangeDebugInfoDisplay()
{
	ts.show_debug_info = !ts.show_debug_info;
}

void UiAction_ChangeBacklightBrightness()
{
	incr_wrap_uint8(&ts.lcd_backlight_brightness,LCD_DIMMING_LEVEL_MIN,LCD_DIMMING_LEVEL_MAX);
}

void UiAction_ToggleMenuMode()
{
	if(!ts.mem_disp)	 			// 仅在非存储显示模式下允许
	{
		if(ts.menu_mode == false)	 	// 若尚未进入菜单模式且启动时无需暂停，则进入菜单模式
		{
			ts.menu_mode = true;
			ui_e4_state = UI_E4_MENU_NAV;
			UiMenu_SetCursorEditing(false);
			// BW 键长按进入的带宽调节模式在菜单中停用(退出菜单后回到 ADJ NAV)
			ui_e4_bw_mode = false;
			ui_e4_zoom_mode = false;
			ts.encoder3state = filter_path_change;
			filter_path_change = false;			// 菜单模式下停用
			//
			//
			// 将调节项置灰，并将编码器置于已知状态
			//

			ts.menu_var = 0;
			//
			UiMenu_RenderMenu(MENU_RENDER_ONLY);	// 首次绘制菜单
			UiMenu_RenderMenu(MENU_PROCESS_VALUE_CHANGE);	// 更新第一个菜单项
		}
		else	 	// 已在菜单模式——现在退出
		{
			ts.menu_mode = false;
			UiMenu_SetCursorEditing(false);
			ui_e4_state = UI_E4_NAV;
			filter_path_change = ts.encoder3state;
			// 初始化频谱示波器

			// 将编码器显示恢复为先前的模式
			// 更新带宽显示

		}
	}
}

void UiAction_MenuSetDefaultValue()
{
	UiMenu_RenderMenu(MENU_PROCESS_VALUE_SETDEFAULT);
}

void UiAction_MenuRenderPrevScreen()
{
    UiMenu_RenderPrevScreen();
}

void UiAction_MenuRenderNextScreen()
{
    UiMenu_RenderNextScreen();
}
