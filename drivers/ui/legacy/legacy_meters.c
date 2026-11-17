/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file legacy_meters.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "legacy_meters.h"
#include "legacy_status.h"

static void UiDriver_DrawSMeter(uint16_t color);
void UiDriver_DeleteMeters();
void UiDriver_DeleteSMeterLabels();
void UiDriver_DrawPowerMeterLabels();
void UiDriver_DrawSMeterLabels();
void UiDriver_CreateMeters();
static void UiDriver_UpdateMeter(uchar val, uchar warn, uint32_t color_norm, uint8_t meterId);
static void UiDriver_UpdateTopMeterA(uchar val);
void UiDriver_UpdateBtmMeter(float val, uchar warn);
void UiDriver_ShowTxErrorMessages();
void RadioManagement_HandleIqGainAndSMeter();
void UiDriver_HandleSMeter();
void UiDriver_TxMeterGet(uint8_t* val, uint8_t* red, uint8_t* power);
void UiDriver_HandleTXMeters();
#if 0
static void UiDriverUpdateLoMeter(uchar val,uchar active);
#endif

const float S_Meter_Cal_dbm[S_Meter_Cal_Size] =
{
		// dBm 与 S 值的对应关系
		-124.0,	// S0.5
		-121.0,	// S1
		-118.0,	// S1.5
		-115.0,	// S2
		-112.0,	// S2.5
		-109.0,	// S3
		-106.0,	// S3.5
		-103.0,	// S4
		-100.0,	// S4.5
		-97.0,	// S5
		-94.0,	// S5.5
		-91.0,	// S6
		-88.0,	// S6.5
		-85.0,	// S7
		-82.0,	// S7.5
		-79.0,	// S8
		-76.0,	// S8.5
		-73.0,	// S9
		-68.0,	// S9+5
		-63.0,	// +10
		-58.0,	// +15
		-53.0,	// +20
		-48.0,	// +25
		-43.0,	// +30
		-38.0,	// +35
		-33.0,	// +40
		-28.0,	// +45
		-23.0,	// +50
		-18.0,	// +55
		-13.0,	// +60
		-8.0,	// +65
		-3.0,	// +70
		2.0,    // +75
};

static void UiDriver_DrawSMeter(uint16_t color)
{
	// 绘制顶部线
	UiLcdHy28_DrawStraightLineDouble((ui_layout_current->SM_IND.x +  18),(ui_layout_current->SM_IND.y + 20),92,LCD_DIR_HORIZONTAL,color);
	// 在顶部白线上绘制 S 值刻度
	for(uint16_t i = 0; i < 10; i++)
	{
		uint8_t 	v_s;
		// 绘制 S 值文本,仅绘制奇数
		if(i%2)
		{
			v_s = 5;
		}
		else
		{
			v_s = 3;
		}
		// 刻度线
		UiLcdHy28_DrawStraightLineDouble(((ui_layout_current->SM_IND.x + 18) + i*10),((ui_layout_current->SM_IND.y + 20) - v_s),v_s,LCD_DIR_VERTICAL,color);
	}
}

#define BTM_MINUS 14

void UiDriver_DeleteMeters()
{
	UiLcdHy28_DrawFullRect(ui_layout_current->SM_IND.x+1,ui_layout_current->SM_IND.y+1,ui_layout_current->SM_IND.h ,ui_layout_current->SM_IND.w,Black);
}

void UiDriver_DeleteSMeterLabels()
{
	UiLcdHy28_DrawFullRect(ui_layout_current->SM_IND.x+1,ui_layout_current->SM_IND.y+1,21,ui_layout_current->SM_IND.w,Black);
}

void UiDriver_DrawPowerMeterLabels()
{

    const uint16_t y_pos = (ui_layout_current->SM_IND.y + 5);
    const uint16_t x_pos = (ui_layout_current->SM_IND.x + 18);

    const int32_t maxW = ((mchf_pa.max_power > 5000) ? mchf_pa.max_power : 5000)  / 1000;

    // 获取以 0.5W 步进取下一个整数值的功率增量
    const float32_t PWR_INCR = (maxW % 5 == 0)? (maxW/10.0) : ((float32_t)maxW/5+1)/2.0  ; //.

	// 起始文本

	UiLcdHy28_PrintText(x_pos - 12 , y_pos,"P" , White, Black, 4);
	UiLcdHy28_PrintText(x_pos + 167, y_pos," W", White, Black, 4);

	// 绘制中线
	UiLcdHy28_DrawStraightLineDouble(x_pos, y_pos + 15, 170, LCD_DIR_HORIZONTAL, White);

	// 在中间白线上绘制刻度
	for(int i = 0; i < 12; i++)
	{

		uint16_t pwr_val = i * PWR_INCR;

        char    num[4];

		if(pwr_val < 10)
		{
			num[0] = pwr_val + 0x30;
			num[1] = 0;
		}
		else if (pwr_val < 100)
		{
			num[0] = pwr_val/10 + 0x30;
			num[1] = pwr_val%10 + 0x30;
			num[2] = 0;
		}
        else if (pwr_val < 1000)
        {
            num[0] = pwr_val/100 + 0x30;
            num[1] = (pwr_val%100)/10 + 0x30;
            num[2] = pwr_val%10 + 0x30;
            num[3] = 0;
        }
		else
		{
		    num[0] = 0; // 较大数值不显示数值
		}
		const int dw = UiLcdHy28_TextWidth(num,4);

		// 每隔一个数值才以数字形式显示,
		// 使用偶数索引
		if(i%2 == 0)
		{
			UiLcdHy28_PrintText((x_pos - dw/2 + i*15), y_pos, num, White,Black,4);
		}

		// 刻度线,偶数索引的刻度线较短以便给数字留出空间
		uint8_t v_s= (i%2 != 0)? 3 : 5;

		UiLcdHy28_DrawStraightLineDouble((x_pos + i*15),(y_pos + 15) - v_s, v_s, LCD_DIR_VERTICAL, White);
	}


}

void UiDriver_DrawSMeterLabels()
{
	uchar   i,v_s;
	char    num[20];

	// 绘制顶部线
	UiLcdHy28_DrawFullRect((ui_layout_current->SM_IND.x +  18),(ui_layout_current->SM_IND.y + 20),2,92,White);
	UiLcdHy28_DrawFullRect((ui_layout_current->SM_IND.x +  113),(ui_layout_current->SM_IND.y + 20),2,75,Green);

	// 起始文本
	UiLcdHy28_PrintText(((ui_layout_current->SM_IND.x + 18) - 12),(ui_layout_current->SM_IND.y +  5),"S",  White,Black,4);

	// 结尾文本
	UiLcdHy28_PrintText((ui_layout_current->SM_IND.x + 185),(ui_layout_current->SM_IND.y + 5), "dB",Green,Black,4);


	num[1] = 0;
	// 在顶部白线上绘制 S 值刻度
	for(i = 0; i < 10; i++)
	{
		num[0] = i + 0x30;

		// 绘制 S 值文本,仅绘制奇数
		if(i%2)
		{
			UiLcdHy28_PrintText(((ui_layout_current->SM_IND.x + 18) - 4 + i*10),(ui_layout_current->SM_IND.y + 5),num,White,Black,4);
			v_s = 5;
		}
		else
			v_s = 3;

		// 刻度线
		UiLcdHy28_DrawStraightLineDouble(((ui_layout_current->SM_IND.x + 18) + i*10),((ui_layout_current->SM_IND.y + 20) - v_s),v_s,LCD_DIR_VERTICAL,White);
	}

	num[1] = 0x30;
	num[2] = 0x00;
	// 在顶部绿线上绘制 S 值刻度
	for(i = 0; i < 4; i++)
	{
		// 准备文本
		num[0] = i*2 + 0x30;

		if(i)
		{
			// 绘制文本
			UiLcdHy28_PrintText(((ui_layout_current->SM_IND.x + 108) - 6 + i*20),(ui_layout_current->SM_IND.y + 5),num,Green,Black,4);

			// 绘制竖线
			UiLcdHy28_DrawStraightLineDouble(((ui_layout_current->SM_IND.x + 108) + i*20),(ui_layout_current->SM_IND.y + 15),5,LCD_DIR_VERTICAL,Green);
		}
	}

}

void UiDriver_CreateMeters()
{
	uchar 	i;
	char	num[20];
	int		col;

	UiLcdHy28_DrawEmptyRect(ui_layout_current->SM_IND.x,ui_layout_current->SM_IND.y,ui_layout_current->SM_IND.h,ui_layout_current->SM_IND.w + 2,Grey);

	if (ts.txrx_mode == TRX_MODE_RX)
	{
		UiDriver_DrawSMeterLabels();
	}
	else
	{
		UiDriver_DrawPowerMeterLabels();
	}

	if(ts.tx_meter_mode == METER_SWR)
	{
		UiLcdHy28_PrintText(((ui_layout_current->SM_IND.x + 18) - 12),(ui_layout_current->SM_IND.y + 59 - BTM_MINUS),"SWR",Red2,Black,4);

		// 绘制 SWR 指示的底部线
		UiLcdHy28_DrawStraightLineDouble((ui_layout_current->SM_IND.x + 18),(ui_layout_current->SM_IND.y + 55 - BTM_MINUS), 62,LCD_DIR_HORIZONTAL,White);
		UiLcdHy28_DrawStraightLineDouble((ui_layout_current->SM_IND.x + 83),(ui_layout_current->SM_IND.y + 55 - BTM_MINUS),105,LCD_DIR_HORIZONTAL,Red);
		col = White;

		// 在中间白线上绘制 S 值刻度
		for(i = 0; i < 12; i++)
		{
			if(i > 6) col = Red;

			if(!(i%2))
			{
				if(i)
				{
					num[0] = i/2 + 0x30;
					num[1] = 0;

					// 文本
					UiLcdHy28_PrintText(((ui_layout_current->SM_IND.x + 18) - 3 + i*10),(ui_layout_current->SM_IND.y + 59 - BTM_MINUS),num,White,Black,4);

					UiLcdHy28_DrawStraightLineDouble(((ui_layout_current->SM_IND.x + 18) + i*10),((ui_layout_current->SM_IND.y + 55 - BTM_MINUS) - 2),2,LCD_DIR_VERTICAL,col);
				}
				else
				{
					UiLcdHy28_DrawStraightLineDouble(((ui_layout_current->SM_IND.x + 18) + i*10),((ui_layout_current->SM_IND.y + 55 - BTM_MINUS) - 7),7,LCD_DIR_VERTICAL,col);
				}
			}
		}
	}
	else if(ts.tx_meter_mode == METER_ALC)
	{
		UiLcdHy28_PrintText(((ui_layout_current->SM_IND.x + 18) - 12),(ui_layout_current->SM_IND.y + 59 - BTM_MINUS),"ALC",Yellow,Black,4);


		UiLcdHy28_DrawStraightLineDouble((ui_layout_current->SM_IND.x + 18),(ui_layout_current->SM_IND.y + 55 - BTM_MINUS), 62,LCD_DIR_HORIZONTAL,White);
		UiLcdHy28_DrawStraightLineDouble((ui_layout_current->SM_IND.x + 83),(ui_layout_current->SM_IND.y + 55 - BTM_MINUS),105,LCD_DIR_HORIZONTAL,Red);

		col = White;

		// 在中线上绘制刻度
		for(i = 0; i < 17; i++)
		{
			if(i > 6) col = Red;
			if(!(i%2))
			{
				if(i)
				{
					snprintf(num,20,"%d",(i*2));
					// 文本
					UiLcdHy28_PrintText(((ui_layout_current->SM_IND.x + 18) - 3 + i*10),(ui_layout_current->SM_IND.y + 59 - BTM_MINUS),num,White,Black,4);

					UiLcdHy28_DrawStraightLineDouble(((ui_layout_current->SM_IND.x + 18) + i*10),((ui_layout_current->SM_IND.y + 55 - BTM_MINUS) - 2),2,LCD_DIR_VERTICAL,col);
				}
				else
				{
					UiLcdHy28_DrawStraightLineDouble(((ui_layout_current->SM_IND.x + 18) + i*10),((ui_layout_current->SM_IND.y + 55 - BTM_MINUS) - 7),7,LCD_DIR_VERTICAL,col);
				}
			}
		}
	}
	else if(ts.tx_meter_mode == METER_AUDIO)
	{
		UiLcdHy28_PrintText(((ui_layout_current->SM_IND.x + 18) - 12),(ui_layout_current->SM_IND.y + 59 - BTM_MINUS),"AUD",Cyan,Black,4);

		// 绘制 SWR 指示的底部线
		UiLcdHy28_DrawStraightLineDouble((ui_layout_current->SM_IND.x + 18),(ui_layout_current->SM_IND.y + 55 - BTM_MINUS), 108,LCD_DIR_HORIZONTAL,White);
		UiLcdHy28_DrawStraightLineDouble((ui_layout_current->SM_IND.x + 129),(ui_layout_current->SM_IND.y + 55 - BTM_MINUS),59,LCD_DIR_HORIZONTAL,Red);
		col = White;

		// 在中线上绘制刻度
		for(i = 0; i < 17; i++)
		{
			if(i > 10) col = Red;
			if(!(i%2))
			{
				if(i)
				{
					snprintf(num,20,"%d",(i*2)-20);
					// 文本
					UiLcdHy28_PrintText(((ui_layout_current->SM_IND.x + 18) - 3 + i*10),(ui_layout_current->SM_IND.y + 59 - BTM_MINUS),num,White,Black,4);

					UiLcdHy28_DrawStraightLineDouble(((ui_layout_current->SM_IND.x + 18) + i*10),((ui_layout_current->SM_IND.y + 55 - BTM_MINUS) - 2),2,LCD_DIR_VERTICAL,col);
				}
				else
				{
					UiLcdHy28_DrawStraightLineDouble(((ui_layout_current->SM_IND.x + 18) + i*10),((ui_layout_current->SM_IND.y + 55 - BTM_MINUS) - 7),7,LCD_DIR_VERTICAL,col);
				}
			}
		}
	}
	// 绘制表头
	UiDriver_UpdateTopMeterA(34);
	UiDriver_UpdateTopMeterA(0);
	UiDriver_UpdateBtmMeter(34, 34);
	UiDriver_UpdateBtmMeter(0, 34);

}

#define SMETER_MAX_LEVEL 33

static MeterState meters[METER_NUM];

static void UiDriver_UpdateMeter(uchar val, uchar warn, uint32_t color_norm, uint8_t meterId)
{
    assert(meterId < METER_NUM);

	uint8_t from_warn = 255;

	// 限制表值
	if(val > SMETER_MAX_LEVEL)
	{
		val = SMETER_MAX_LEVEL;
	}
	if (warn == 0)
	{
		warn = SMETER_MAX_LEVEL+1;    // warn == 0 时永不警告
	}

	if(warn != meters[meterId].last_warn)
	{
		if (warn < meters[meterId].last_warn)
		{
			from_warn = warn;
		}
		else
		{
			from_warn = meters[meterId].last_warn;
		}
	}


	if(val != meters[meterId].last || from_warn != 255)
	{
	    uint8_t from, to;

		// 判断是需要绘制更多方块还是删除一些方块
		if (val > meters[meterId].last)
		{
			// 我们将绘制更多激活的方块
			from = meters[meterId].last;
			to = val+1;

		}
		else
		{
			from = val;
			to   = meters[meterId].last+1;
		}
		if (from_warn < from)
		{
			from = from_warn;
		}

		// 绘制指示表
		// 我们从不绘制零值,因此最小从 1 开始
		if (from == 0)
		{
			from = 1;
		}

	    uint32_t col = color_norm;
	    // 开始时:使用请求的颜色值

	    // 以下代码负责短线段的位置和大小
        // 以及绘制

        // 表条将位于两个位置中的哪一个
        const uint16_t ypos = meterId==METER_TOP?(ui_layout_current->SM_IND.y + 28):(ui_layout_current->SM_IND.y + 51 - BTM_MINUS);
        // 线段
        const uint8_t v_s = 3; // 线段长度

		for(int i = from; i < to; i++)
		{
			if (i>val)
			{
				col = Grid;    // 切换为删除颜色
			}
			if((i >= warn) && warn && col != Grid)    // 电平是否超过"警告"颜色?("warn"为零时禁用警告)
			{
				col = Red2;                 // 是 - 超过该值的以红色显示
			}

			UiLcdHy28_DrawStraightLineTriple(((ui_layout_current->SM_IND.x + 18) + i*(v_s + 2)),(ypos - v_s),v_s,LCD_DIR_VERTICAL,col);
		}

		meters[meterId].last = val;
		meters[meterId].last_warn = warn;
	}
}

static void UiDriver_UpdateTopMeterA(uchar val)
{
	uint32_t clr;
	UiMenu_MapColors(ts.meter_colour_up,NULL,&clr);
	UiDriver_UpdateMeter(val,0,clr,METER_TOP);
}

void UiDriver_UpdateBtmMeter(float val, uchar warn)
{
	uint32_t clr;
	UiMenu_MapColors(ts.meter_colour_down,NULL,&clr);
	if (val < 0)
	{
		val = 0;
	}
	if (val > S_METER_MAX)
	{
		val = S_METER_MAX;
	}
	UiDriver_UpdateMeter(val,warn,clr,METER_BTM);
}

void UiDriver_ShowTxErrorMessages()
{
    // 如果功率因子为零(== 无输出功率)
    // 或有效偏置为 0(== 无输出或输出严重失真),
    // 则告知操作员
	const bool no_tx_power = ts.tx_power_factor == 0.0;
	const bool no_bias = (ts.dmod_mode != DEMOD_CW && ts.pa_bias == 0) || (ts.dmod_mode == DEMOD_CW && ts.pa_cw_bias == 0 && ts.pa_bias == 0);
	

    if (RadioManagement_IsTxDisabled() == false && (no_tx_power || no_bias))
    {
        UiDriver_DisplayMessageStart();
		int display_time = 3000;
		
        const uint16_t scope_middle_y = sd.Slayout->full.h/2+sd.Slayout->full.y;
        
		const char* txp = NULL;
		
		if (no_bias && no_tx_power) 
		{ 
			txp = "No TX power and no bias.\nCheck PA calibration!";
		} 
		else if (no_bias) 
		{
			txp = "PA BIAS is 0.\nAdjust Bias before TX!";
		} 
		else if (no_tx_power)
		{
			txp = "PA TX Power Factor is 0.\nAdjust TX power for band!";
		}
		
		if(ts.menu_mode)
		{
			// 我们假定在菜单模式下 tune 用于功率校准
			if (ts.tune)
			{
				// 如果已设置偏置,则禁用错误消息显示。
				if (no_bias == false)
				{
					txp = NULL;
				}
				else
				{
					txp = "PA BIAS is 0.\nAdjust Bias before TX!";
				}
			}
			else
			{
				// 更短的显示时间
				display_time = 1000;
			}
		}
    	
		if (display_time > 0 && txp != NULL)
		{
        	UiLcdHy28_PrintTextCentered(sd.Slayout->full.x, scope_middle_y-6, sd.Slayout->full.w,txp,Red,Black,0);

        	HAL_Delay(display_time);
		}
        UiDriver_DisplayMessageStop();
    }
}

void RadioManagement_HandleIqGainAndSMeter()
{
    if(ts.txrx_mode == TRX_MODE_RX)
    {
        RadioManagement_HandleRxIQSignalCodecGain();

        // 低通 IIR 滤波器
        // Wheatley 2011：两个具有不同时间常数的平均器
        // 类似一阶 RC 滤波单元的单元素 IIR 滤波器
        // 但会根据信号是增大（attack）还是减小（decay），
        // 使用两个不同的时间常数（ALPHA = 1 - e^(-T/Tau)）
        // 我们将 Alpha 值放大 100 倍，以便在菜单项中配置 attack 和 decay 的速度时具有可用范围（1 到 100）

        const float32_t alpha_scale_inv = 0.01;
        float32_t attackAlpha = sm.config.alphaSplit.AttackAlpha *alpha_scale_inv;

        float32_t decayAlpha = sm.config.alphaSplit.DecayAlpha *alpha_scale_inv;
        sm.AttackAvedbm =   (1.0 - attackAlpha) * sm.AttackAvedbm   + attackAlpha * sm.dbm_cur;
        sm.DecayAvedbm =    (1.0 - decayAlpha)  * sm.DecayAvedbm    + decayAlpha  * sm.dbm_cur;
        sm.AttackAvedbmhz = (1.0 - attackAlpha) * sm.AttackAvedbmhz + attackAlpha * sm.dbmhz_cur;
        sm.DecayAvedbmhz =  (1.0 - decayAlpha)  * sm.DecayAvedbmhz  + decayAlpha  * sm.dbmhz_cur;

        if (sm.AttackAvedbm > sm.DecayAvedbm)
        { // 若 attack 平均值更大，则信号必然在增大
            sm.dbm = sm.AttackAvedbm; // 使用 attack 平均值作为输出
            sm.DecayAvedbm = sm.AttackAvedbm; // 将 decay 平均值设为 attack 平均值，供下次使用
        }
        else
        { // 信号在减小，因此使用 decay 平均值
            sm.dbm = sm.DecayAvedbm;
        }

        if (sm.AttackAvedbmhz > sm.DecayAvedbmhz)
        { // 若 attack 平均值更大，则信号必然在增大
            sm.dbmhz = sm.AttackAvedbmhz; // 使用 attack 平均值作为输出
            sm.DecayAvedbmhz = sm.AttackAvedbmhz; // 将 decay 平均值设为 attack 平均值，供下次使用
        }
        else
        { // 信号在减小，因此使用 decay 平均值
            sm.dbmhz = sm.DecayAvedbmhz;
        }
    }
}

void UiDriver_HandleSMeter()
{

	// 仅在接收模式下
	if(ts.txrx_mode == TRX_MODE_RX)
	{
        // A/D 发生削波时，使 S 表的一部分变红
        //
		{
			static bool         clip_indicate = 0;

			const float *S_Meter_Cal_Ptr = S_Meter_Cal_dbm;
			uint32_t s_count = 0;

            // 查找对应的信号电平
			for (
					s_count = 1;
					(sm.dbm >= S_Meter_Cal_Ptr[s_count]) && (s_count < S_Meter_Cal_Size);
					s_count++)
			{
                // 此处无需操作
			}

            sm.s_count = s_count; // 保留该值供 CAT 电平读取

            if(ads.adc_clip) // 是否发生削波？
			{
                if(!clip_indicate) // 此前是否已检测到削波？
				{
                    UiDriver_DrawSMeter(Red); // 将 S 表第一部分设为红色，以指示 A/D 过载
                    clip_indicate = true; // 设置标志，表示检测到削波并已更改屏幕（防止连续重绘）
				}
                ads.adc_clip = false; // 重置削波检测标志
			}
            else // 未发生削波？
			{
                if(clip_indicate) // 自上次执行此代码以来是否发生过削波？
                {
                    UiDriver_DrawSMeter(White); // 是——恢复 S 表为白色
                    clip_indicate = false; // 清除表示发生过削波的标志
				}
			}

            // 确保 S 表始终显示某个值！
			UiDriver_UpdateTopMeterA((s_count>0) ? s_count : 1);
            UiDriver_DisplayDbm();
		}
	}
}

static uint8_t ui_tx_meter_val;         ///< 底部电平条读数 0..32

static uint8_t ui_tx_meter_red = 13;    ///< 红色阈值

static uint8_t ui_tx_power_val;         ///< 正向功率 0..32

void UiDriver_TxMeterGet(uint8_t* val, uint8_t* red, uint8_t* power)
{
    if (val != NULL)
    {
        *val = ui_tx_meter_val;
    }
    if (red != NULL)
    {
        *red = ui_tx_meter_red;
    }
    if (power != NULL)
    {
        *power = ui_tx_power_val;
    }
}

void UiDriver_HandleTXMeters()
{
	// 仅在发射模式下
	if(ts.txrx_mode != TRX_MODE_TX)
	{
        swrm.vswr_dampened = 0; // 不在发射模式时重置平均读数
		swrm.fwd_pwr_avg = -1;
		swrm.rev_pwr_avg = -1;

        swrm.p_curr   = 0;
        swrm.fwd_calc = 0;
        swrm.rev_calc = 0;
        swrm.high_vswr_detected = false;

        ui_tx_meter_val = 0;
        ui_tx_power_val = 0;

	}
	else
	{
		static uint8_t    old_power_level = 99;

		if(swrm.high_vswr_detected == true)
		{
			Board_RedLed(LED_STATE_TOGGLE);
		}

        // 显示正向和反向功率（毫瓦）——用于校准（若已启用）
		if(swrm.pwr_meter_disp)
		{
            if((swrm.fwd_pwr_avg < 0) || (ts.power_level != old_power_level)) // 若为零（例如复位）或功率等级改变，则用当前值初始化
			{
				swrm.fwd_pwr_avg = swrm.fwd_pwr;
			}
			else
			{
                swrm.fwd_pwr_avg = (swrm.fwd_pwr_avg * (1-PWR_DAMPENING_FACTOR)) + swrm.fwd_pwr * PWR_DAMPENING_FACTOR; // 对正向功率读数应用 IIR 平滑
			}

            if((swrm.rev_pwr_avg < 0) || (ts.power_level != old_power_level)) // 若为零（例如复位）或功率等级改变，则用当前值初始化
			{
				swrm.rev_pwr_avg = swrm.rev_pwr;
			}
			else
			{
                swrm.rev_pwr_avg = (swrm.rev_pwr_avg * (1-PWR_DAMPENING_FACTOR)) + swrm.rev_pwr * PWR_DAMPENING_FACTOR; // 对反向功率读数应用 IIR 平滑
			}

        old_power_level = ts.power_level; // 更新功率等级变化检测器
		}

		{
			char txt[16];
			const char* txp = NULL;
			if (swrm.pwr_meter_disp)
			{
                snprintf(txt,16, "%5d,%5d", (int)(swrm.fwd_pwr_avg*1000), (int)(swrm.rev_pwr_avg*1000)); // 缩放为毫瓦以显示功率
                txp = txt;
                swrm.pwr_meter_was_disp = 1; // 表示功率表曾经显示
            }
            else if(swrm.pwr_meter_was_disp) // 数值显示之前是否启用、现在又禁用了？
            {
                txp = "           ";            // 是——用空格覆盖数值功率表显示区域
                swrm.pwr_meter_was_disp = 0; // 清除标志，避免再次执行
			}
			if (txp != NULL)
			{
				UiLcdHy28_PrintText(ui_layout_current->PWR_NUM_IND.x, ui_layout_current->PWR_NUM_IND.y,
                            txp, Grey, Black, 0);
			}
		}


		// 执行可选的表头读数
		float   btm_mtr_val = 0.0;
		uint32_t btm_mtr_red_level = 13;


		if(ts.tx_meter_mode == METER_SWR)
		{
            if(swrm.fwd_pwr >= SWR_MIN_CALC_POWER) // 正向功率是否足够高以进行有效 VSWR 计算？
            {
                // 低于此功率等级时不执行操作/冻结旧数据
                if(swrm.vswr_dampened < 1) // 首次进入时初始化平均值（例如 VSWR < 1，刚从发射返回接收）
				{
					swrm.vswr_dampened = swrm.vswr;
				}
				else
				{
					swrm.vswr_dampened = swrm.vswr_dampened * (1 - VSWR_DAMPENING_FACTOR) + swrm.vswr * VSWR_DAMPENING_FACTOR;
				}
                btm_mtr_val = swrm.vswr_dampened * 4; // 每个 VSWR 单位对应四个点
			}
		}
		else if(ts.tx_meter_mode == METER_ALC)
		{
            btm_mtr_val = ads.alc_val; // 获取发射 ALC 值
            btm_mtr_val *= btm_mtr_val; // 求平方
            btm_mtr_val = log10f(btm_mtr_val); // 获取 log10
            btm_mtr_val *= -10; // 转换为分贝并反转符号，然后缩放到表值
		}
		else if(ts.tx_meter_mode == METER_AUDIO)
		{
            btm_mtr_val = ads.peak_audio/10000; // 获取发射音频峰值副本（最大参考值 = 30000）
            ads.peak_audio = 0; // 重置峰值检测
            btm_mtr_val *= btm_mtr_val; // 求平方
            btm_mtr_val = log10f(btm_mtr_val); // 获取 log10
            btm_mtr_val *= 10; // 转换为分贝并缩放到表值
            btm_mtr_val += 11; // 表值偏移

            btm_mtr_red_level = 22; // 设置“红色”阈值
		}

        // 计算并显示射频功率读数
        UiDriver_UpdateTopMeterA(swrm.fwd_pwr * 3);
        // 显示选定的底部表值
        UiDriver_UpdateBtmMeter(btm_mtr_val, btm_mtr_red_level);   // 更新电平表并设置“红色”阈值

        /* 同一批读数存一份给 LVGL 视图(旧渲染器在上面已经用完了) */
        {
            float v = btm_mtr_val;

            if (v < 0.0f)
            {
                v = 0.0f;
            }
            if (v > (float)SMETER_MAX_LEVEL)
            {
                v = (float)SMETER_MAX_LEVEL;
            }
            ui_tx_meter_val = (uint8_t)v;

            v = swrm.fwd_pwr * 3.0f;
            if (v < 0.0f)
            {
                v = 0.0f;
            }
            if (v > (float)SMETER_MAX_LEVEL)
            {
                v = (float)SMETER_MAX_LEVEL;
            }
            ui_tx_power_val = (uint8_t)v;

            ui_tx_meter_red = (btm_mtr_red_level > SMETER_MAX_LEVEL)
                    ? SMETER_MAX_LEVEL : (uint8_t)btm_mtr_red_level;
        }
	}
}

#if 0
static void UiDriverUpdateLoMeter(uchar val,uchar active)
{
	static int last_active = 99;
	static uint32_t last_active_val = 99;
	uchar 	i,v_s = 3;
	int		clr = White;

	if (last_active != active)
	{
		last_active = active;
		last_active_val = val;
		// 全部重绘
		for(i = 1; i < 26; i++)
		{
			if (active)
			{
				clr = val==i?Blue:White;
			}
			else
			{
				clr = Grey;
			}
			UiLcdHy28_DrawStraightLineTriple(((POS_TEMP_IND_X + 1) + i*4),((POS_TEMP_IND_Y + 21) - v_s),v_s,LCD_DIR_VERTICAL,clr);
		}
	}
	else if (active && (last_active_val != val))
	{
		// 局部重绘
		if (val>1 && val < 26) {
			UiLcdHy28_DrawStraightLineTriple(((POS_TEMP_IND_X + 1) + val*4),((POS_TEMP_IND_Y + 21) - v_s),v_s,LCD_DIR_VERTICAL,Blue);
		}
		if (last_active_val>1 && last_active_val < 26) {
			UiLcdHy28_DrawStraightLineTriple(((POS_TEMP_IND_X + 1) + last_active_val*4),((POS_TEMP_IND_Y + 21) - v_s),v_s,LCD_DIR_VERTICAL,White);
		}
		last_active_val = val;
	}
}
#endif
