/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file legacy_desktop.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "legacy_desktop.h"
#include "control_mode.h"
#include "legacy_e4.h"
#include "legacy_encoders.h"
#include "legacy_freq.h"
#include "legacy_meters.h"
#include "legacy_status.h"
#include "decode_text.h"

void UiDriver_LeftBoxDisplay(const uint8_t row, const char *label, bool encoder_active, const char* text, uint32_t color, uint32_t clr_val, bool text_is_value);
void UiDriver_DisplayFilter();
void UiDriver_DebugInfo_DisplayEnable(bool enable);
void UiDriver_SpectrumChangeLayoutParameters();
void UiDriver_DisplayFButton_F1MenuExit();
static void UiDriver_DisplayFButton_F2SnapMeter();
void UiDriver_FButton_F3MemSplit();
void UiDriver_FButton_F4ActiveVFO();
void UiDriver_FButton_F5Tune();
void UiDriver_RefreshEncoderDisplay();
void UiDriver_ModeSpecificDisplayClear(uint8_t dmod_mode, uint8_t digital_mode);
void UiDriver_ModeSpecificDisplayPrepare(uint8_t dmod_mode, uint8_t digital_mode);
void UiDriver_UpdateDemodSpecificDisplayAfterParamChange();
void UiDriver_UpdateDisplayAfterParamChange();
void UiDriver_DisplayDemodMode();
void UiDriver_DisplayFreqStepSize();
void UiDriver_DisplayMemoryLabel();
void UiDriver_DisplayBand(const BandInfo* band);
void UiDriver_CreateMainFreqDisplay();
void UiDriver_CreateFunctionButtons(bool full_repaint);
void UiDriver_CreateDesktop();

static char     ui_memlabel_text[12];

static uint16_t ui_memlabel_clr = 0;

void UiDriver_LeftBoxDisplay(const uint8_t row, const char *label, bool encoder_active,
		const char* text, uint32_t color, uint32_t clr_val, bool text_is_value)
{

	uint32_t label_color = encoder_active?Black:color;

	// 激活元素使用最大可见性配色：橙色背景，黑色文字
	uint32_t bg_color = encoder_active?Orange:Blue;
	uint32_t brdr_color = encoder_active?Orange:Blue;

	uint16_t posX, posY, box_w, box_h;

#ifdef UI_BRD_MCHF
	// MCHF 板使用统一的 LEFTBOX 布局定义
	// 所有框 x=0, w=58，垂直等距排列
	const UiArea_t* box = NULL;
	switch(row)
	{
	case 0: box = &ui_layout_current->LEFTBOX_DSP; break;    // DSP 框 (y=145)
	case 1: box = &ui_layout_current->LEFTBOX_FILTER; break; // 带宽框 (y=159)
	default: box = &ui_layout_current->LEFTBOX_FILTER; break;
	}
	posX = box->x;
	posY = box->y;
	box_w = box->w;
	box_h = box->h;
#else
	// 其他板使用 LEFTBOXES_IND 行列布局
	if(ui_layout_current->LEFTBOXES_MODE==MODE_HORIZONTAL)
	{
		posX=ui_layout_current->LEFTBOXES_IND.x+ (row * ui_layout_current->LEFTBOXES_IND.w);
		posY=ui_layout_current->LEFTBOXES_IND.y;
	}
	else
	{
		posX=ui_layout_current->LEFTBOXES_IND.x;
		posY=ui_layout_current->LEFTBOXES_IND.y + (row * ui_layout_current->LEFTBOXES_IND.h);
	}
	box_w = ui_layout_current->LEFTBOXES_IND.w;
	box_h = ui_layout_current->LEFTBOXES_IND.h;
#endif

	// 绘制外边框 (1px)
	UiLcdHy28_DrawEmptyRect(posX, posY, box_h - 2, box_w - 2, brdr_color);
	// 绘制标签背景并居中显示标签文本
	UiLcdHy28_PrintTextCentered(posX + 1, posY + 1, box_w - 3, label,
			label_color, bg_color, 0);

	// 绘制数值区域背景
	// TODO: 这会引起闪烁,但我现在懒得修
	UiLcdHy28_DrawFullRect(posX + 1, posY + 1 + 12, box_h - 4 - 11, box_w - 3, text_is_value?Black:bg_color);
	if (text_is_value)
	{
		// 数值模式：右对齐显示
		UiLcdHy28_PrintTextRight((posX + box_w - 4), (posY + 1 + ui_layout_current->LEFTBOXES_ROW_2ND_OFF), text,
				clr_val, text_is_value?Black:bg_color, 0);
	}
	else
	{
		// 文本模式：居中显示
		UiLcdHy28_PrintTextCentered((posX + 1), (posY + 1 + ui_layout_current->LEFTBOXES_ROW_2ND_OFF), box_w - 3, text,
				color, bg_color, 0);
	}

}

void UiDriver_DisplayFilter()
{
	const char* filter_ptr;

#ifdef UI_BRD_MCHF
	// mcHF/RS-918:BW 键长按进入带宽调节模式时点亮 FILTER 框,
	// 表示 E4 编码器当前只调这个框的带宽。
	// (原方案是 filter_path_change + 第三编码器,但 mcHF 没有 E1~E3,
	//  UiDriver_CheckSingleEncoder() 取代了 ENC1/2/3 的轮询。)
	const bool encoder_active = ui_e4_bw_mode;
#else
	const bool encoder_active = filter_path_change;
#endif
	uint32_t font_clr= encoder_active?Black:White;

	const char *filter_names[2];

	AudioFilter_GetNamesOfFilterPath(ts.filter_path,filter_names);
	if (filter_names[1] != NULL)
	{
		filter_ptr = filter_names[1];
	}
	else
	{
		filter_ptr = " ";
	}

	UiDriver_LeftBoxDisplay(1,filter_names[0],encoder_active,filter_ptr,font_clr, font_clr,false);
}

void UiDriver_DebugInfo_DisplayEnable(bool enable)
{

	UiLcdHy28_PrintText(ui_layout_current->DEBUG_X,ui_layout_current->LOADANDDEBUG_Y,enable?"enabled":"       ",Green,Black,0);

	if (enable == false)
	{
		UiLcdHy28_PrintText(ui_layout_current->LOAD_X,ui_layout_current->LOADANDDEBUG_Y,"     ",White,Black,0);
	}

	ts.show_debug_info = enable;

}

void UiDriver_SpectrumChangeLayoutParameters()
{
	UiSpectrum_WaterfallClearData();
	AudioDriver_SetProcessingChain(ts.dmod_mode, false);


	if (ts.menu_mode == false)
	{
		UiSpectrum_Init();      // 初始化频谱示波
	}
}

void UiDriver_DisplayFButton_F1MenuExit()
{
	const char* cap;
	uint32_t color;

	UiModel_GetFButtonLabel(1, &cap, &color);
	UiDriver_DrawFButtonLabel(1, cap, color);
}

static void UiDriver_DisplayFButton_F2SnapMeter()
{
	const char* cap;
	uint32_t color;

	UiModel_GetFButtonLabel(2, &cap, &color);
	UiDriver_DrawFButtonLabel(2,cap,color);
}

void UiDriver_FButton_F3MemSplit()
{
	const char* cap;
	uint32_t color;

	UiModel_GetFButtonLabel(3, &cap, &color);
	UiDriver_DrawFButtonLabel(3, cap, color);
}

void UiDriver_FButton_F4ActiveVFO()
{
	const char* cap;
	uint32_t color;

	UiModel_GetFButtonLabel(4, &cap, &color);
	UiDriver_DrawFButtonLabel(4, cap, color);
}

void UiDriver_FButton_F5Tune()
{
	const char* cap;
	uint32_t color;

	UiModel_GetFButtonLabel(5, &cap, &color);
	UiDriver_DrawFButtonLabel(5, cap, color);
}

void UiDriver_RefreshEncoderDisplay()
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderPanel();
#else
	UiDriver_DisplayEncoderOneMode();
	UiDriver_DisplayEncoderTwoMode();
	UiDriver_DisplayEncoderThreeMode();
#endif
}

void UiDriver_ModeSpecificDisplayClear(uint8_t dmod_mode, uint8_t digital_mode)
{
	switch(dmod_mode)
	{
	case DEMOD_CW:
		DecodeText_Clear();
		CwDecoder_WpmDisplayClearOrPrepare(false);
		UiSpectrum_InitCwSnapDisplay(false);
		break;
	case DEMOD_DIGI:
	{
		switch(digital_mode)
		{
		case DigitalMode_RTTY:
		case DigitalMode_BPSK:
			DecodeText_Clear();
			UiSpectrum_InitCwSnapDisplay(false);
			break;
		default:
			break;
		}
	}
	break;
	case DEMOD_AM:
	case DEMOD_SAM:
		UiSpectrum_InitCwSnapDisplay(false);
	break;

	default:
		break;
	}
}

void UiDriver_ModeSpecificDisplayPrepare(uint8_t dmod_mode, uint8_t digital_mode)
{
	switch(dmod_mode)
	{
	case DEMOD_CW:
	    if (ts.cw_decoder_enable == true)
	    {
	        CwDecoder_WpmDisplayClearOrPrepare(true);
	    }
	    if(cw_decoder_config.snap_enable == true && ts.dmod_mode == DEMOD_CW)
	    {
	    	UiSpectrum_InitCwSnapDisplay(true);
	    }
		break;
	case DEMOD_DIGI:
	{
		switch(digital_mode)
		{
		case DigitalMode_RTTY:
		case DigitalMode_BPSK:
			DecodeText_Clear();
		    if(cw_decoder_config.snap_enable == true)
		    {
		    	UiSpectrum_InitCwSnapDisplay(true);
		    }
			break;
		default:
			break;
		}
	}
	break;
	case DEMOD_AM:
	case DEMOD_SAM:
	    if(cw_decoder_config.snap_enable == true)
	    {
	    	UiSpectrum_InitCwSnapDisplay(true);
	    }
	break;

	default:
		break;
	}
}

void UiDriver_UpdateDemodSpecificDisplayAfterParamChange()
{
    // 清除旧模式特定的显示内容
    UiDriver_ModeSpecificDisplayClear(ui_driver_state.dmod_mode,ui_driver_state.digital_mode);
    // 准备新模式中使用的模式相关 UI 元素
    UiDriver_ModeSpecificDisplayPrepare(ts.dmod_mode,ts.digital_mode);
    ui_driver_state.dmod_mode = ts.dmod_mode;
    ui_driver_state.digital_mode = ts.digital_mode;
}

void UiDriver_UpdateDisplayAfterParamChange()
{
    // TODO 也许应该拆分此函数,在执行通用处理"之前"进行清除,
    // 之后再做准备,但目前这种方式也能工作
	if (UiDriver_IsDemodModeChange())
	{
	    UiDriver_UpdateDemodSpecificDisplayAfterParamChange();
	}

	// 以下是始终存在的 UI 元素
	UiDriver_FrequencyUpdateLOandDisplay(false);   // 不检查编码器,更新频率显示

	UiDriver_DisplayDemodMode();

	UiDriver_DisplayMemoryLabel();

	UiDriver_DisplayFilter();    // 确保屏幕上的数字带宽指示已更新

	UiSpectrum_DisplayFilterBW();  // 更新屏幕上的滤波器带宽指示(图形化)

	UiDriver_RefreshEncoderDisplay();

	if(ts.menu_mode)    // 是否处于菜单模式?
	{
		UiMenu_RenderMenu(MENU_RENDER_ONLY);    // 是,切换模式时更新显示
	}

}

void UiDriver_DisplayDemodMode()
{
	// 清除控件
	const char* txt = UiModel_GetDemodModeText();
	uint16_t clr_fg = White,clr_bg = Blue;

	/*
	 * FM 的底色不只取决于模式,还取决于静噪/亚音突发状态,所以这段颜色逻辑
	 * 留在落笔这一侧;文本本身由 UiModel_GetDemodModeText() 统一给出。
	 */
	if (ts.dmod_mode == DEMOD_FM)
	{
		if(ts.txrx_mode == TRX_MODE_RX)
		{
			if(ads.fm_conf.squelched == false)
			{
				// 音频是否未被静噪?
				if((ads.fm_conf.subaudible_tone_detected) && (ts.fm_subaudible_tone_det_select))
				{
					// 亚音频解码是否启用且正在检测到音调?
					clr_fg =  Black;
					clr_bg = Red2;	// 未静噪、音频通过 - 改变颜色!
				}
				else  	// 音调解码器已禁用 - 仅静噪
				{
					clr_fg = Black;
					clr_bg = White;	// 未静噪、音频通过 - 改变颜色,但与音调检测时不同
				}
			}
		}
		else if(ts.txrx_mode == TRX_MODE_TX)	 	// 处于发射模式?
		{
			if(ads.fm_conf.tone_burst_active)	 		// 是 - 亚音突发是否激活?
			{
				clr_fg = Black;
				clr_bg = Yellow;	// 是,将"FM"显示为黄色
			}
		}
	}

	UiLcdHy28_PrintTextCentered(ui_layout_current->DEMOD_MODE_MASK.x,ui_layout_current->DEMOD_MODE_MASK.y,ui_layout_current->DEMOD_MODE_MASK.w,txt,clr_fg,clr_bg,0);

#ifdef UI_BRD_MCHF
	// 本框的填充范围到 x=156(PrintTextCentered 会补齐左右两侧背景),
	// 与 E4 状态文字框 (x=151..238, y=79..93) 重叠 6 像素 —— 这是 320x240
	// 布局既有的冲突。上面这一画会啃掉 "TUN 100 kHz" 左边 6 像素。
	//
	// 原先靠"状态文字每 10ms 被重画一次"自愈;现在状态框做了去重(文字没变就不重画),
	// 所以必须在这里立刻补画一次,让"文字可读"优先于"蓝框背景完整的 6 个像素"。
	// 这也是唯一会画进状态框的其它元素,所以修复点就放在这里,不做全局广播。
	UiDriver_E4RenderStatus();
#endif

	UiDriver_DisplayModulationType();
}

void UiDriver_DisplayFreqStepSize()
{
#ifdef UI_BRD_MCHF
	UiDriver_E4RenderStatus();
	return;
#endif

	static	bool	step_line = 0;	// 用于指示步进指示线的存在

	const uint16_t font_width = is_splitmode()?SMALL_FONT_WIDTH:LARGE_FONT_WIDTH;
    const uint16_t x_pos = is_splitmode()?ui_layout_current->TUNE_SPLIT_FREQ_X:ui_layout_current->TUNE_FREQ.x;
    const uint16_t x_right = x_pos + (9* font_width);
	const uint32_t color = ts.tune_step?Cyan:White;		// 这是否为按住产生的"临时"步进大小?
	const uint32_t stepsize_background = (ts.flags1 & FLAGS1_DYN_TUNE_ENABLE)?Blue:Black;
	// 动态调谐激活 -> 是,显示在 Grey3 上

	if(step_line)	 	// 如果曾画过指示步进大小的下划线,则将其移除
	{
        const int32_t space_l = 3*(LARGE_FONT_WIDTH * 3 + LARGE_FONT_WIDTH/2); //3 个数字加半宽的小数点
        const int32_t space_s = 3*(SMALL_FONT_WIDTH * 3 + SMALL_FONT_WIDTH/2); //3 个数字加半宽的小数点

		UiLcdHy28_DrawStraightLineDouble(ui_layout_current->TUNE_FREQ.x,(ui_layout_current->TUNE_FREQ.y + 24),space_l,LCD_DIR_HORIZONTAL,Black);
		UiLcdHy28_DrawStraightLineDouble(ui_layout_current->TUNE_SPLIT_FREQ_X,(ui_layout_current->TUNE_FREQ.y + 24),space_s,LCD_DIR_HORIZONTAL,Black);
	}

	// 清空旧的步进大小
	// UiLcdHy28_DrawFullRect(POS_TUNE_STEP_X,POS_TUNE_STEP_Y-1,POS_TUNE_STEP_MASK_H,POS_TUNE_STEP_MASK_W,stepsize_background);

	char step_name[10];
	UiModel_GetStepName(step_name, sizeof(step_name));

	const int32_t pow10 = (df.tuning_step > 0) ? (int32_t)log10f(df.tuning_step) : 0;
	const int32_t digit_group = pow10/3;
	const int32_t digit_idx = pow10%3;

	UiLcdHy28_PrintTextCentered(ui_layout_current->TUNE_STEP.x,ui_layout_current->TUNE_STEP.y,ui_layout_current->TUNE_STEP.w,step_name,color,stepsize_background,0);

	if((ts.freq_step_config & FREQ_STEP_SHOW_MARKER) && pow10 < MAX_DIGITS)          // 是否启用频率步进标记线?
	{

	    const int32_t group_space = (font_width * 3) + font_width/2; //3 个数字加半宽的小数点

	    const uint32_t line_pos =  x_right -  digit_idx * font_width - (digit_group * group_space);

	    UiLcdHy28_DrawStraightLineDouble(line_pos, (ui_layout_current->TUNE_FREQ.y + 24),font_width,LCD_DIR_HORIZONTAL,White);
	    step_line = 1;	// 指示已在步进大小下方画过线
	}
	else	// 标记线未启用
	{
	    step_line = 0;	// 之后无需擦除"步进大小"标记线
	}
}

const BandGenInfo bandGenInfo[] =
{
		{150000, 285000, "LW" },
		{525000, 1605000, "MW" },
		{2300000, 2495000, "120m" },
		{3200000, 3400000, "90m" },
		{3900000, 4000000, "75m" },
		{4750000, 5060000, "60m" },
		{5950000, 6200000, "49m" },
		{7300000, 7350000, "41m" },
		{9400000, 9900000, "31m" },
		{11600000, 12100000, "25m" },
		{13570000, 13870000, "22m" },
		{15100000, 15800000, "19m" },
		{17480000, 17900000, "16m" },
		{18900000, 19020000, "15m" },
		{21450000, 21750000, "13m" },
		{25670000, 26100000, "11m" },
		{26965000, 27405000, "11m" },
		{ 0,  0,             "Gen" }
};

void UiDriver_DisplayMemoryLabel()
{
	char txt[12];
	uint32_t col = White;
	// 增量刷新缓存要求内容确定:下面两个分支必然有一个会填满 txt,
	// 但仍先置空,避免任何情况下把未初始化内容缓存下来。
	txt[0] = '\0';
	if (ts.band->band_mode < MAX_BAND_NUM && ts.cat_band_index == 255)
	{

#ifdef USE_MEMORY_MODE
	    // 启用所有频段内存,不使用频段名称
        snprintf(txt,12,"Mem%02d   ", ts.band->band_mode);
#else
        // 每个内存有其指定的频段,将其用作频段
        snprintf(txt,12,"Bnd%s   ", ts.band->name);
#endif
	}
	if (ts.cat_band_index != 255)		// 由于"CAT 运行在沙箱中",没有激活的频段存储位置
	{
		snprintf(txt,12,"  CAT   ");
	}
	txt[8]='\0'; // "Bnd" + 4 位数字 + "m" = 最多 8 个字符。确保字符串长度不会超过该值。

	// 标签内容只由 ts.band / ts.cat_band_index 决定,换波段才会变;
	// 但本函数在调谐期间会被 100Hz 调用,每次重画 8 个字符(约 768 像素
	// ≈ 1.2ms 的 SPI 时间)。内容与颜色都没变就直接返回,不碰屏幕。
	// 该单元格(320x240 下 x=253..316, y=64..75)与其它元素互不重叠,核对过:
	// 同一行的 PW_IND(x=116..157)、dBm 单元格(x=161..240)都在它左边;
	// 上方 S 表只到 y=58,下方副频率/DEMOD/E4 状态框都从 y=79 起。
	// 因此"不重画"不会让别处画上去的内容残留。
	if (ui_memlabel_valid && ui_memlabel_clr == col && strcmp(ui_memlabel_text, txt) == 0)
	{
		return;
	}
	UiLcdHy28_PrintText(ui_layout_current->MEMORYLABEL.x,  ui_layout_current->MEMORYLABEL.y,txt,col,Black,0);
	snprintf(ui_memlabel_text, sizeof(ui_memlabel_text), "%s", txt);
	ui_memlabel_clr = col;
	ui_memlabel_valid = true;
}

void UiDriver_DisplayBand(const BandInfo* band)
{

	if (band != NULL)
	{
	    const char* bandName;
	    bool print_bc_name = true;

		uint16_t col = Orange; // 非广播频段的默认颜色

		// 仅当我们不在业余频段内时,才检查广播频段的名称
		if (RadioManagement_IsGenericBand(band))
		{
		    int idx;
			for (idx = 0; bandGenInfo[idx].start !=0; idx++)
			{
				if (df.tune_old >= bandGenInfo[idx].start && df.tune_old < bandGenInfo[idx].end)
				{
					break; // 找到匹配
				}
			}

			if (bandGenInfo[idx].start !=0)
			{
				// 如果频率位于广播频段内,以黄色显示广播频段名称
				col = Yellow;
			}

			if  (bandGenInfo[idx].start == 26965000)
			{
				col = Blue;		// CB(民用)无线电 == 蓝色
			}

			if (idx == ts.bc_band)
			{
				print_bc_name = false;
			}

			ts.bc_band =idx;

			bandName = bandGenInfo[idx].name;
		}
		else
		{
			print_bc_name = true;
			bandName = band->name;
			ts.bc_band = 0xff;
		}
		if (print_bc_name)
		{
			UiLcdHy28_DrawFullRect(ui_layout_current->BAND_MODE_MASK.x,ui_layout_current->BAND_MODE_MASK.y,ui_layout_current->BAND_MODE_MASK.h,ui_layout_current->BAND_MODE_MASK.w,Black);
			UiLcdHy28_PrintTextRight(ui_layout_current->BAND_MODE.x + 5*8,ui_layout_current->BAND_MODE.y,bandName,col,Black,0);
		}
	}
}

void UiDriver_CreateMainFreqDisplay()
{
    // TODO: 调整 ui_layout_current->TUNE_FREQ.x 以匹配 10 位数字显示方案,可简化代码
    const uint16_t font_width = LARGE_FONT_WIDTH;
    const uint16_t x_right = ui_layout_current->TUNE_FREQ.x + (9* font_width);
    const int32_t group_space = (font_width * 3) + font_width/2; //3 个数字加半宽的小数点
    const uint32_t box_width =  font_width + (3 * group_space); // 3 x 每组 3 个数字加小数点 + 1 x 单个数字 == 10 位数字

    UiLcdHy28_DrawFullRect(x_right - box_width,ui_layout_current->TUNE_FREQ.y,24, box_width, Black);
    // 清空大数字频率显示区,该区也是异频(SPLIT)模式的最大显示区域

    // 这一整条频率数字带刚刚被抹黑,频率数字缓存必须失效。
    // 最容易漏掉的场景:退出 SPLIT 时,大字区被小字数字和 "(A) RX>" 之类
    // 的标签覆盖过,若不强制整块重画,大字会因为"内容没变"而永远不回来。
    UiDriver_InvalidateDisplayCaches();

    UiDriver_FButton_F3MemSplit();
	if((is_splitmode()))	 	// 是否处于异频(SPLIT)模式?
	{
		UiDriver_DisplaySplitFreqLabels();
	}
	UiDriver_DisplayFreqStepSize();
}

void UiDriver_CreateFunctionButtons(bool full_repaint)
{
	// 创建底栏
	if(full_repaint)
	{
		for (int i = 0; i < 5; i++)
		{
			UiLcdHy28_DrawBottomButton((ui_layout_current->BOTTOM_BAR.x + (ui_layout_current->BOTTOM_BAR.w+1)*i),(ui_layout_current->BOTTOM_BAR.y - 4),ui_layout_current->BOTTOM_BAR.h,ui_layout_current->BOTTOM_BAR.w,Grey);
		}
	}

	// F1 按键
	UiDriver_DisplayFButton_F1MenuExit();

	// F2 按键
	UiDriver_DisplayFButton_F2SnapMeter();

	// F3 按键
	UiDriver_FButton_F3MemSplit();

	// F4 按键
	UiDriver_FButton_F4ActiveVFO();

	// F5 按键
	UiDriver_FButton_F5Tune();
}

void UiDriver_CreateDesktop()
{
#if defined(UHSDR_LVGL_UI)
	/*
	 * 旧桌面已经下线,主界面由 LVGL 接管(UiScreenMain_Create)。
	 * 增量刷新缓存全部作废,免得将来恢复旧渲染器时停在空白上。
	 */
	UiDriver_InvalidateDisplayCaches();
	UiScreenMain_Create();
#else
	// 关闭背光 - 隐藏启动徽标
	UiLcdHy28_BacklightEnable(false);

	// 清屏
	UiLcdHy28_LcdClear(Black);

	// 屏幕刚被整体清空,所有增量刷新缓存必须失效,否则频率数字、内存标签、
	// E4 状态框会因为"内容和缓存一样"而跳过重画,停在空白上。
	// 开机画面、按键测试、触摸校准最终都汇聚到本函数,所以这里是唯一需要的入口。
	UiDriver_InvalidateDisplayCaches();

	// 频率
	UiDriver_CreateMainFreqDisplay();

	// 功能按键
	UiDriver_CreateFunctionButtons(true);

	// S 表
	UiDriver_CreateMeters();

	if (UiDriver_GetSpectrumMode() == SPECTRUM_BLANK)
	{
	    UiDriver_SetSpectrumMode(SPECTRUM_DUAL);
	}

	//UiSpectrum_GetSpectrumGraticule()->y=ts.graticulePowerupYpos;
	// 频谱示波
	UiSpectrum_Init();
	//*(volatile uint32_t*)(0x20000000 + 0x0002FFFC) = 123;


	UiDriver_RefreshEncoderDisplay();

	// 功率等级
	UiDriver_DisplayPowerLevel();


	UiDriver_CreateVoltageDisplay();

	UiDriver_CreateTemperatureDisplay();

	// 设置正确的频率
	UiDriver_FrequencyUpdateLOandDisplay(true);

	UiDriver_UpdateDisplayAfterParamChange();

	// 打开背光 - 仅在所有内容绘制完成后
	UiLcdHy28_BacklightEnable(true);
#endif /* UHSDR_LVGL_UI */
}
