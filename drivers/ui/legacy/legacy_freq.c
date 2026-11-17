/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file legacy_freq.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "legacy_freq.h"
#include "legacy_e4.h"
#include "ui_util.h"

void UiDriver_DisplaySplitFreqLabels();
static void UiDriver_UpdateFreqDisplay(uint64_t dial_freq, uint32_t pos_x_loc, uint32_t pos_y_loc, uint16_t color, uint8_t digit_font);
void UiDriver_UpdateLcdFreq(ulong dial_freq, uint16_t color, uint16_t mode);

void UiDriver_DisplaySplitFreqLabels()
{
	// 是否处于异频(SPLIT)模式?
	const char *split_rx, *split_tx;
	if (!(is_vfo_b()))
	{
		split_rx = "(A) RX>";  // 放置接收频率的识别标记
		split_tx = "(B) TX>";  // 放置发射频率的识别标记
	}
	else
	{
		split_rx = "(B) RX>";  // 放置接收频率的识别标记
		split_tx = "(A) TX>";  // 放置发射频率的识别标记
	}
	UiLcdHy28_PrintText(ui_layout_current->TUNE_SPLIT_MARKER_X - (SMALL_FONT_WIDTH * 5),
			ui_layout_current->TUNE_FREQ.y, split_rx, RX_Grey, Black,
			0);  // 放置接收频率的识别标记
	UiLcdHy28_PrintText(ui_layout_current->TUNE_SPLIT_MARKER_X - (SMALL_FONT_WIDTH * 5),
			ui_layout_current->TUNE_SPLIT_FREQ_Y_TX, split_tx, TX_Grey, Black,
			0);  // 放置发射频率的识别标记
}

static void UiDriver_UpdateFreqDisplay(uint64_t dial_freq, uint32_t pos_x_loc, uint32_t pos_y_loc, uint16_t color, uint8_t digit_font)
{
    uint8_t digits[MAX_DIGITS];
    uint8_t last_non_zero = 0;
    const uint8_t font_width = UiLcdHy28_TextWidth("0",digit_font);

    // 终止数字字符串
    char digit[2];
    digit[1] = 0;

    // 计算各位数字
    uint64_t dial_freq_temp = dial_freq;
    for (uint32_t idx = 0; idx < MAX_DIGITS; idx++)
    {
        digits[idx] = dial_freq_temp % 10;
        dial_freq_temp /= 10;
        if (digits[idx] != 0) last_non_zero = idx;
    }

    const uint16_t group_space = 3* font_width + font_width/2;

    const uint16_t x_right = pos_x_loc + (9* font_width);

    // ---- 第一步:先算出本次每个条目"应该长什么样",暂不画 ----
    // 条目顺序必须与原先的绘制顺序一致:先 UFD_DOT_NUM 个小数点,再 MAX_DIGITS 位数字。
    // 保持这个顺序是为了万一以后换字体导致字符单元互相重叠时,结果仍与整块重画一致。
    char     want_ch[UFD_GLYPH_NUM];
    uint16_t want_clr[UFD_GLYPH_NUM];
    uint16_t want_x[UFD_GLYPH_NUM];

    for (uint32_t idx = 3, slot = 0; idx < MAX_DIGITS; idx+=3, slot++)
    {
        bool noshow = last_non_zero < idx;
        int digit_group = idx / 3; // 每 3 位数字一组

        want_ch[slot] = '.';
        want_clr[slot] = noshow?Black:color;
        if (digit_font != 5)
        {
            want_x[slot] = x_right - (digit_group * group_space) + font_width/2 + 1;
        }
        else
        {
            want_x[slot] = x_right - (digit_group * group_space) + font_width;
        }
    }

    for (uint32_t idx = 0; idx < MAX_DIGITS; idx++)
    {
        int digit_group = idx / 3; // 每 3 位数字一组
        int digit_idx = idx % 3;

        bool noshow = idx > last_non_zero;
        // 不显示前导零,第 0 位除外
        want_ch[UFD_DOT_NUM + idx] = noshow?'0':(char)(0x30 + (digits[idx] & 0x0F));
        want_clr[UFD_DOT_NUM + idx] = noshow?Black:color;
        want_x[UFD_DOT_NUM + idx] = x_right - digit_idx * font_width - (digit_group * group_space);
    }

    // ---- 第二步:找到本显示槽位的缓存 ----
    // 槽位由 (x, y, 字体) 唯一确定;找不到说明是首次绘制或几何变了(SPLIT 切换、
    // 大小字切换、频率字体设置变化),此时整槽重画。
    ufd_cache_t* cache = NULL;
    for (uint32_t i = 0; i < UFD_CACHE_SLOTS; i++)
    {
        if (ufd_cache[i].valid && ufd_cache[i].x == pos_x_loc
                && ufd_cache[i].y == pos_y_loc && ufd_cache[i].font == digit_font)
        {
            cache = &ufd_cache[i];
            break;
        }
    }
    if (cache == NULL)
    {
        // 优先占用空闲槽位;全满则复用 0 号槽位(几何变化时本来就是整槽重画,复用是安全的)
        cache = &ufd_cache[0];
        for (uint32_t i = 0; i < UFD_CACHE_SLOTS; i++)
        {
            if (ufd_cache[i].valid == false)
            {
                cache = &ufd_cache[i];
                break;
            }
        }
        cache->valid = true;
        cache->x = pos_x_loc;
        cache->y = pos_y_loc;
        cache->font = digit_font;
        for (uint32_t i = 0; i < UFD_GLYPH_NUM; i++)
        {
            cache->ch[i] = 0;   // 0 不是任何待画字符(数字是 '0'..'9',小数点是 '.'),保证首次全部重画
            cache->clr[i] = 0;
        }
    }

    // ---- 第三步:只重画与缓存不一致的条目 ----
    for (uint32_t i = 0; i < UFD_GLYPH_NUM; i++)
    {
        if (cache->ch[i] == want_ch[i] && cache->clr[i] == want_clr[i])
        {
            // 屏上已经是这个样子了 —— 不必再推一遍像素。
            // 颜色必须一起比较:前导零是"用 Black 画 '0'"抹掉的,锁频变灰、
            // 调谐受限变黄、失锁变橙、变频器变蓝时都要靠颜色不同触发重画。
            continue;
        }

        digit[0] = want_ch[i];
        UiLcdHy28_PrintText(want_x[i], pos_y_loc, digit, want_clr[i], Black, digit_font);

#ifdef UI_BRD_MCHF
        // 副频率最左侧数字与 E4 状态文字框右边缘有 3 像素重叠,
        // 这里一旦真的画进去,就要请状态框补画,否则它的右边缘会被啃掉。
        UiDriver_E4MarkStatusDirtyIfOverlapped(want_x[i], font_width);
#endif

        cache->ch[i] = want_ch[i];
        cache->clr[i] = want_clr[i];
    }
}

void UiDriver_UpdateLcdFreq(ulong dial_freq, uint16_t color, uint16_t mode)
{
	if(ts.frequency_lock)
	{
		// 频率已锁定 - 更改显示颜色
		color = Grey;
	}

	if(mode == UFM_AUTOMATIC)
	{
	    mode = is_splitmode() ? UFM_SMALL_RX : UFM_LARGE;
		// 是否处于"异频(split)"模式?
		// 是 - 更新上方小数字(接收频率)
		// 否 - 使用普通大小的大数字
	}

	bool transverter_active = false;
	uint64_t disp_freq = UiModel_GetDisplayFrequency(dial_freq, mode, &transverter_active);

	if (transverter_active)
	{
		color = Blue2;
	}

    uint16_t       pos_y_loc;
    uint16_t       pos_x_loc;
    uint8_t     digit_font;


	switch(mode)
	{
	case UFM_SMALL_RX:
		digit_font = 0;
		pos_y_loc = ui_layout_current->TUNE_FREQ.y;
		pos_x_loc = ui_layout_current->TUNE_SPLIT_FREQ_X;
		break;
	case UFM_SMALL_TX:					// 下方位置的小数字
		digit_font = 0;
		pos_y_loc = ui_layout_current->TUNE_SPLIT_FREQ_Y_TX;
		pos_x_loc = ui_layout_current->TUNE_SPLIT_FREQ_X;
		break;
	case UFM_SECONDARY:
		digit_font = 0;
		pos_y_loc = ui_layout_current->TUNE_SFREQ.y;
		pos_x_loc = ui_layout_current->TUNE_SFREQ.x;
		break;
	case UFM_LARGE:
	default:			// 默认:普通大小(大)数字
#ifdef USE_8bit_FONT
		digit_font=ts.FreqDisplayFont==0?1:5;
#else
		digit_font = 1;
#endif
		pos_y_loc = ui_layout_current->TUNE_FREQ.y;
		pos_x_loc = ui_layout_current->TUNE_FREQ.x;
	}

	// 在 SAM 模式下,绝不显示任何 RIT 等,而是
	// 使用小显示区显示 PLL 已锁定的载波频率
	if(ts.dmod_mode == DEMOD_SAM && (mode == UFM_SMALL_RX || mode == UFM_SECONDARY))
	{
		digit_font = 0;
		pos_y_loc = ui_layout_current->TUNE_SFREQ.y;
		pos_x_loc = ui_layout_current->TUNE_SFREQ.x;
		disp_freq += ads.carrier_freq_offset;
		color = Yellow;
	}

    UiDriver_UpdateFreqDisplay(disp_freq, pos_x_loc, pos_y_loc, color, digit_font);
}
