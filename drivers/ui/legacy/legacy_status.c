/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file legacy_status.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "legacy_status.h"
#include "ui_startup.h"

void UiDriver_DisplayMessageStart();
void UiDriver_DisplayMessageStop();
void UiDriver_DisplayModulationType();
void UiDriver_DisplayPowerLevel();
void UiDriver_DisplayDbm();
void UiDriver_CreateVoltageDisplay();
void UiDriver_DisplayVoltage();
bool UiDriver_HandleVoltage();
void UiDriver_CreateTemperatureDisplay();
static void UiDriver_DisplayTemperature(int temp);
void UiDriver_HandleLoTemperature();

#define COL_PWR_IND                 		White

void UiDriver_DisplayMessageStart()
{
    UiSpectrum_Clear();
}

void UiDriver_DisplayMessageStop()
{
    if(ts.menu_mode)
    {
        UiMenu_RenderMenu(MENU_RENDER_ONLY);    // 更新菜单显示,菜单显示已被消息覆盖
    }
    else
    {
        UiSpectrum_Init();          // 不在菜单模式,重绘频谱/示波显示
    }
}

void UiDriver_DisplayModulationType()
{

	ushort bgclr = Blue;
	ushort color = digimodes[ts.digital_mode].enabled?White:Grey2;
	char txt_empty[]="       ";
	char txt_SSB[]="SSB";
	char txt_CW[]="CW";

	// 根据解调模式选择显示文本
	const char* txt;
	switch(ts.dmod_mode)
	{
	case DEMOD_DIGI:
	    {
	        txt = digimodes[ts.digital_mode].label;
	    }
		break;
	case DEMOD_LSB:
	case DEMOD_USB:
		txt = txt_SSB;
		break;
	case DEMOD_CW:
		txt = txt_CW;
		break;
	default:
		txt = txt_empty;
	}

    // 绘制框线和文本
#ifdef UI_BRD_MCHF
	// MCHF 板：使用 LEFTBOX_DIGMODE 布局 (x=0, y=188, w=58)
	UiLcdHy28_DrawStraightLine(ui_layout_current->LEFTBOX_DIGMODE.x,(ui_layout_current->LEFTBOX_DIGMODE.y - 1),ui_layout_current->LEFTBOX_DIGMODE.w,LCD_DIR_HORIZONTAL,bgclr);
	UiLcdHy28_PrintTextCentered(ui_layout_current->LEFTBOX_DIGMODE.x,ui_layout_current->LEFTBOX_DIGMODE.y,ui_layout_current->LEFTBOX_DIGMODE.w,txt,color,bgclr,0);
#else
	// 其他板：使用 DIGMODE 布局
	UiLcdHy28_DrawStraightLine(ui_layout_current->DIGMODE.x,(ui_layout_current->DIGMODE.y - 1),ui_layout_current->DIGMODE.w,LCD_DIR_HORIZONTAL,bgclr);
	UiLcdHy28_PrintTextCentered(ui_layout_current->DIGMODE.x,ui_layout_current->DIGMODE.y,ui_layout_current->DIGMODE.w,txt,color,bgclr,0);
#endif
}

void UiDriver_DisplayPowerLevel()
{
    uint16_t fg_clr = White;
    char txt[5];

    UiModel_FormatPower(txt,sizeof(txt),ts.power);

    uint16_t bg_clr = Blue; // 正常工作

    if (RadioManagement_IsTxDisabled() == true)
    {
        // 我们不会发射，功率无关
        bg_clr = Grey;
    }
    else if (ts.tx_power_factor == 0)
    {
        // 功率因数为 0 时不会产生任何输出
        // 可能是 PA 未校准
        bg_clr = Red;
    }
    else if (ts.power_modified == true)
    {
        // 发射功率 p，功率无关
        bg_clr = Orange;
    }

	UiLcdHy28_PrintTextCentered((ui_layout_current->PW_IND.x),(ui_layout_current->PW_IND.y),ui_layout_current->PW_IND.w,txt,fg_clr,bg_clr,0);
}

void UiDriver_DisplayDbm()
{
    // TODO: 移至 UI 驱动程序
    bool display_something = false;
    static long oldVal=99999;
    static uint8_t dBmShown=0;
    if( ts.txrx_mode == TRX_MODE_RX)
    {
        long val;
        const char* unit_label;

        switch(ts.display_dbm)
        {
        case DISPLAY_S_METER_DBM:
            display_something = true;
            val = sm.dbm;
            unit_label = "dBm   ";
            break;
        case DISPLAY_S_METER_DBMHZ:
            display_something = true;
            val = sm.dbmhz;
            unit_label = "dBm/Hz";
            break;
        }

        if ((display_something == true) && (val!=oldVal))
        {
            char txt[12];
            snprintf(txt,12,"%4ld      ", val);
            UiLcdHy28_PrintText(ui_layout_current->DisplayDbm.x,ui_layout_current->DisplayDbm.y,txt,White,Blue,0);
            UiLcdHy28_PrintText(ui_layout_current->DisplayDbm.x+SMALL_FONT_WIDTH * 4,ui_layout_current->DisplayDbm.y,unit_label,White,Blue,4);
            oldVal=val;     // 防止对相同内容进行无用重绘
            dBmShown=1;     // 表示已显示 dBm，擦除函数需要时可将其清除
        }
    }

    // 清除显示，因为当前未显示 dBm 或 dBm/Hz，或者处于发射模式
    if ((display_something == false) && (dBmShown==1))
    {
        UiLcdHy28_DrawFullRect(ui_layout_current->DisplayDbm.x, ui_layout_current->DisplayDbm.y, 15, SMALL_FONT_WIDTH * 10 , Black);
        dBmShown=0;     // 表示 dBm 已擦除
        oldVal=99999;   // 强制在用户启用 dBm 显示时刷新
    }
}

void UiDriver_CreateVoltageDisplay() {
	// 创建电压显示
	UiLcdHy28_PrintTextCentered (ui_layout_current->PWR_IND.x,ui_layout_current->PWR_IND.y,ui_layout_current->LEFTBOXES_IND.w,   "--.- V",  COL_PWR_IND,Black,0);
}

void UiDriver_DisplayVoltage()
{
	uint32_t low_power_threshold = ((ts.low_power_config & LOW_POWER_THRESHOLD_MASK) + LOW_POWER_THRESHOLD_OFFSET) * 10;
	// 是否检测到电压变化？

	uint32_t col = COL_PWR_IND;  // 假定电压正常，因此设置正常颜色

	if (pwmt.voltage < low_power_threshold + 50)
	{
		col = Red;
	}
	else if (pwmt.voltage < low_power_threshold + 100)
	{
		col = Orange;
	}
	else if (pwmt.voltage < low_power_threshold + 150)
	{
		col = Yellow;
	}

	static uint8_t voltage_blink = 0;
	// 即将因低电压关机时，让电压以 1 Hz 闪烁
	if (pwmt.undervoltage_detected == true && voltage_blink < 1 )
	{
		col = Black;
	}
	voltage_blink++;
	if (voltage_blink == 2)
	{
		voltage_blink = 0;
	}

	char digits[6];
	snprintf(digits,6,"%2ld.%02ld",pwmt.voltage/100,pwmt.voltage%100);
	UiLcdHy28_PrintText(ui_layout_current->PWR_IND.x,ui_layout_current->PWR_IND.y,digits,col,Black,0);
}

bool UiDriver_HandleVoltage()
{
	bool retval = false;
    // 若设为 true，表示发生了与用户相关的事件，应更新显示。

	// 收集采样值
	if(pwmt.p_curr < POWER_SAMPLES_CNT)
	{
        // 加入累加器
		pwmt.pwr_aver = pwmt.pwr_aver + HAL_ADC_GetValue(&hadc1);
		pwmt.p_curr++;
	}
	else
	{

        // 获取平均值
		uint32_t val_p  = ((pwmt.pwr_aver/POWER_SAMPLES_CNT) * (ts.voltmeter_calibrate + 900))/2500;

		// 重置累加器
		pwmt.p_curr     = 0;
		pwmt.pwr_aver   = 0;


		retval = pwmt.voltage != val_p;

		pwmt.voltage = val_p;

		/*
		 * 读数低到不可能维持运行(5.00 V 以下)时,不要按"电池欠压"处理。
		 *
		 * 两种情况会读到这么低:台架上用调试板/外部 5 V 供电(电压分压器根本
		 * 没被点亮),或者分压器没接。这时如果走欠压关机流程,会把 POWER_DOWN
		 * 拉掉 —— 5 V 还在,板子进入半供电状态,SWD 直接失联(现象就是
		 * "cannot read IDR"),得拔电重来。
		 *
		 * 真电池欠压是 9~11 V 那一档,离这个门限很远,不会误伤。
		 */
#define VOLTAGE_MEASUREMENT_FLOOR	500		/* 0.01 V → 5.00 V */

		if (val_p < VOLTAGE_MEASUREMENT_FLOOR)
		{
			pwmt.undervoltage_detected = false;
			ts.low_power_shutdown_time = ts.sysclock + LOW_POWER_SHUTDOWN_DELAY_TIME;

			return retval;
		}


		uint32_t low_power_threshold = ((ts.low_power_config & LOW_POWER_THRESHOLD_MASK) + LOW_POWER_THRESHOLD_OFFSET) * 10;
		bool low_power_shutdown_enabled = (ts.low_power_config & LOW_POWER_ENABLE_MASK) == LOW_POWER_ENABLE;

		if (low_power_shutdown_enabled && (val_p < low_power_threshold ))
		{
            // 电压过低，需要进行指示
			pwmt.undervoltage_detected = true;
			retval = true;

			if (ts.txrx_mode == TRX_MODE_RX)
			{
                if (ts.sysclock > ts.low_power_shutdown_time )         // 仅在接收模式下允许关机
				{
					UiDriver_PowerDownCleanup(true);
				}
			}
			else
			{
				ts.low_power_shutdown_time = ts.sysclock + LOW_POWER_SHUTDOWN_DELAY_TIME;
                // 发射模式下延长等待时间，避免关机
                // 发射刚结束就关机，并给电池一些“恢复”时间
			}
		}
		else
		{
			if (pwmt.undervoltage_detected == true)
			{
				retval = true;
				pwmt.undervoltage_detected = false;
				Board_GreenLed(LED_STATE_ON);
			}
			ts.low_power_shutdown_time = ts.sysclock + LOW_POWER_SHUTDOWN_DELAY_TIME;
		}
	}

	return retval;
}

#define TEMP_DATA 43

void UiDriver_CreateTemperatureDisplay()
{
	const char *label, *txt;
	uint32_t label_color, txt_color;

	bool enabled = lo.sensor_present == true && RadioManagement_TcxoIsEnabled();

	label = "TCXO";
	label_color = Black;

    // 顶部区域——名称和温度显示
	UiLcdHy28_DrawEmptyRect(ui_layout_current->TEMP_IND.x, ui_layout_current->TEMP_IND.y,13,109,Grey);

	if (enabled)
	{
		txt = RadioManagement_TcxoIsFahrenheit()?"*---.-F":"*---.-C";
		txt_color = Grey;
	}
	else
	{
		if (SoftTcxo_IsSupported() == false)
		{
			// 当前 LO(Si5351A)自带 TCXO,固件不做温度补偿,
			// 因此没有温度读数可显示,不是故障
			txt = "*  N/A ";
			txt_color = Grey;
		}
		else if (lo.sensor_present == false)
		{
			txt = "SENSOR!";
			txt_color = Red;
		}
		else
		{
			txt = "*  OFF ";
			txt_color = Grey;
		}
	}

    // 标签
    UiLcdHy28_PrintText((ui_layout_current->TEMP_IND.x + 1), (ui_layout_current->TEMP_IND.y + 1),label,label_color,Grey,0);
    // 锁定指示器
    UiLcdHy28_PrintText(ui_layout_current->TEMP_IND.x + TEMP_DATA,(ui_layout_current->TEMP_IND.y + 1), txt,txt_color,Black,0); // 显示基础字符串
}

static void UiDriver_DisplayTemperature(int temp)
{
	static int last_disp_temp = -100;
	uint32_t clr =  RadioManagement_TcxoGetMode() ==TCXO_ON ? Blue:Red;

	UiLcdHy28_PrintText(ui_layout_current->TEMP_IND.x + TEMP_DATA,(ui_layout_current->TEMP_IND.y + 1),"*",clr,Black,0);

	if (temp != last_disp_temp)
	{
		char out[10];
		char* txt_ptr;
		if((temp < 0) || (temp > 1000))  // 温度是否超出范围？
		{
			txt_ptr = "RANGE!";
		}
		else {
			last_disp_temp = temp;

			int32_t ttemp = last_disp_temp;
			if(RadioManagement_TcxoIsFahrenheit())
			{
			ttemp = ((ttemp *9)/5) + 320;			// 乘以 1.8 并加上 32 度
			}
			snprintf(out,10,"%3ld.%1ld",ttemp/10,(ttemp)%10);
			txt_ptr = out;
		}
		UiLcdHy28_PrintText(ui_layout_current->TEMP_IND.x + TEMP_DATA + SMALL_FONT_WIDTH*1,(ui_layout_current->TEMP_IND.y + 1),txt_ptr,Grey,Black,0);
	}
}

void UiDriver_HandleLoTemperature()
{
	if (SoftTcxo_HandleLoTemperatureDrift())
	{
		UiDriver_DisplayTemperature(lo.temp/1000); // 精度为 0.1，由最低位表示
	}
}
