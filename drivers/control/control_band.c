/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file control_band.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "control_band.h"
#include "ui_util.h"

void UiDriver_HandlePowerLevelChange(const BandInfo* band, uint8_t power_level);
void UiDriver_HandleBandButtons(uint16_t button);
void UiDriver_PressHoldStep(uchar is_up);
void UiDriver_InitBandSet();
void UiDriver_InitFrequency();
void UiDriver_DisplayBandForFreq(uint32_t freq);
void UiDriver_UpdateFrequency(bool force_update, enum UpdateFrequencyMode_t mode);
void UiDriver_ChangeTuningStep(uchar is_up);
static void UiDriver_ApplyBandSelection(uint16_t vfo_sel, uint8_t new_band_index, uint32_t new_freq);
void UiDriver_SelectBandMemory(uint16_t vfo_sel, uint8_t new_band_index);
void UiDriver_SelectBandPreset(uint16_t vfo_sel, uint8_t new_band_index);
static uint8_t UiDriver_NextBandByPreset(uint32_t current_tune, bool is_up);
static void UiDriver_ChangeBand(bool is_up);

void UiDriver_HandlePowerLevelChange(const BandInfo* band, uint8_t power_level)
{
	if (RadioManagement_SetPowerLevel(band,power_level))
	{
		if (ts.menu_mode)
		{
			UiMenu_RenderMenu(MENU_RENDER_ONLY);
		}
	}
}

void UiDriver_HandleBandButtons(uint16_t button)
{

	static const bool BAND_DOWN = false;
	static const bool BAND_UP = true;

	bool buttondirSwap = (ts.flags1 & FLAGS1_SWAP_BAND_BTN)?true:false;

	bool dir;

	if (button == BUTTON_BNDM)
	{
		dir = buttondirSwap ? BAND_UP : BAND_DOWN;
	}
	else
	{
		dir = buttondirSwap ? BAND_DOWN : BAND_UP;
	}

	UiDriver_ChangeBand(dir);
}

void UiDriver_PressHoldStep(uchar is_up)
{
	ulong	minus_idx, plus_idx;

	switch(df.selected_idx)	 		// 根据当前步进大小选择合适的"备用"步进大小
	{
	case T_STEP_1HZ_IDX:	// 1Hz 步进
	case T_STEP_10HZ_IDX:	// 10Hz 步进
		minus_idx = T_STEP_1HZ_IDX;		// 使用 1 Hz 作为小步进
		plus_idx = T_STEP_1KHZ_IDX;		// 使用 1 kHz 作为大步进
		break;
	case T_STEP_100HZ_IDX:	// 100Hz 步进
		minus_idx = T_STEP_10HZ_IDX;		// 使用 10 Hz 作为小步进
		plus_idx = T_STEP_1KHZ_IDX;		// 使用 1 kHz 作为大步进
		break;
	case T_STEP_10KHZ_IDX:	// 10 kHz 步进
	case T_STEP_100KHZ_IDX:	// 100 kHz 步进
		minus_idx = T_STEP_100HZ_IDX;	// 使用 100 Hz 作为小步进
		plus_idx = T_STEP_100KHZ_IDX;	// 使用 100 kHz 作为大步进
		break;
	case T_STEP_1KHZ_IDX:	// 1 kHz 步进
	default:
		minus_idx = T_STEP_10HZ_IDX;	// 使用 10 Hz 作为小步进
		plus_idx = T_STEP_10KHZ_IDX;	// 使用 10 kHz 作为大步进
		break;
	}

	if(!is_up)	 		// 临时减小步进大小
	{
		ts.tune_step = STEP_PRESS_MINUS;
		ts.tune_step_idx_holder = df.selected_idx;
		if(df.selected_idx)
			df.tuning_step	= tune_steps[minus_idx];
		df.selected_idx = minus_idx;
	}
	else	 			// 临时增大步进大小
	{
		ts.tune_step = STEP_PRESS_PLUS;
		ts.tune_step_idx_holder = df.selected_idx;
		df.tuning_step	= tune_steps[plus_idx];
		df.selected_idx = plus_idx;
	}
	//
	// 更新显示
}

void UiDriver_InitBandSet()
{
    // TODO: 根据检测到的 RF 板功能进行此设置
    // 设置启用的频段
    uint32_t min_osc = osc->getMinFrequency();
    uint32_t max_osc = osc->getMaxFrequency();

    // 首先,我们根据报告的调谐频率范围为接收启用所有频段
    // 请注意,这可能启用了实际无法使用的频段,
    // 因为硬件的其他限制(如 LPF/BPF 限制等)
    // 可能生效。例如,标准 MCHF RF 的接收 BPF/LPF
    // 将 32 MHz 以上的接收限制掉了。

    // PA 本身有自己的限制,在发射前会进行检查,
    // 因此我们在此不关心这些限制

    for(int i = 0; i < MAX_BANDS; i++)
    {
        const BandInfo* bi = RadioManagement_GetBandInfo(i);
        band_enabled[i] = RadioManagement_IsBandSelectable(bi)
                && (bi->tune >= min_osc)
                && (bi->tune <= max_osc)
                && (bi->size <= (max_osc - bi->tune));
    }

    switch (ts.rf_board)
    {
    case FOUND_RF_BOARD_MCHF:
        // 此处可根据额外的硬件功能启用或禁用,
        // 但这应谨慎使用
        /*
        band_enabled[BAND_MODE_23] = false;
        band_enabled[BAND_MODE_70] = false;
        band_enabled[BAND_MODE_2] = false;
        band_enabled[BAND_MODE_4] = false;
        band_enabled[BAND_MODE_6] = false;
        band_enabled[BAND_MODE_630] = false;
        band_enabled[BAND_MODE_2200] = false;
        */
        break;
    case FOUND_RF_BOARD_OVI40:
        /*
        band_enabled[BAND_MODE_23] = false;
        band_enabled[BAND_MODE_70] = false;
        */
        break;
    }

	const char* test = Board_BootloaderVersion();
	char res = 0;
	for (int i=0; i<20;i++)			// 查找 bootloader 字符串中的最后一个字符
	{
		if(test[i] == 0)
		{
			res = test[i-1];
			break;
		}
	}
	if(res == 0x61)					// 如果是 "a" ==> DF8OE 版本,启用所有频段
	{
  		for(int i = 0; i < MAX_BANDS; i++)
  		{
			band_enabled[i] = RadioManagement_IsBandSelectable(RadioManagement_GetBandInfo(i));
  		}
	}
}

void UiDriver_InitFrequency()
{
	// 清除频段值数组
	for(int i = 0; i < MAX_BANDS; i++)
	{
		vfo[VFO_A].band[i].dial_value = 0xFFFFFFFF;	// 清除拨盘值
		vfo[VFO_A].band[i].decod_mode = DEMOD_USB; 	// 清除解码模式
        vfo[VFO_A].band[i].digital_mode = DigitalMode_None;   // 清除数字模式
		vfo[VFO_B].band[i].dial_value = 0xFFFFFFFF;  // 清除拨盘值
		vfo[VFO_B].band[i].decod_mode = DEMOD_USB;   // 清除解码模式
        vfo[VFO_B].band[i].digital_mode = DigitalMode_None;   // 清除数字模式
	}

	// 较低频段默认为 LSB 模式
	// TODO: 此处需要检查,现在一些更低的频段具有更高的编号
	for(int i = 0; i < 4; i++)
	{
		vfo[VFO_A].band[i].decod_mode = DEMOD_LSB;
		vfo[VFO_B].band[i].decod_mode = DEMOD_LSB;
	}

	// 初始化频率相关的对外公开状态(设置不同的值以便执行 LCD 更新)
	df.tune_old 	= 0;
	df.tune_new 	= 3500001;
	df.selected_idx = T_STEP_1KHZ_IDX; 		// 1 kHz 启动步进
	df.tuning_step	= tune_steps[df.selected_idx];
	df.temp_factor	= 0;
	df.temp_factor_changed = false;
	df.temp_enabled = 0;		// TCXO 的启动状态

	UiDriver_InitBandSet();
}

void UiDriver_DisplayBandForFreq(uint32_t freq)
{
	// 此处我们维护上次显示频段的本地状态
    const BandInfo* band = RadioManagement_GetBand(freq);

    // ---- 频率是唯一事实来源:ts.band 跟随频率推导 ----
    // 这里用的是 GetClosestBand() 而不是上面的 GetBand():
    //   GetBand()        带外返回 Gen,服务于"当前实际情况"的显示/计算(band_effective)。
    //   GetClosestBand() 永远返回一个真实业余波段,服务于"应当使用哪套波段设置"的推导。
    // 因此 Bnd 标签不会出现 "Gen";"不在业余波段"的提示由 276,107 处的派生波段框
    // (UiDriver_DisplayBand,显示 Gen / 11m / 31m 等)承担,两者分工不同,不要合并。
    const BandInfo* bnd = RadioManagement_GetClosestBand(freq);
    if (bnd != ts.band)
    {
        ts.band = bnd;

        // 派生波段框 (UiDriver_DisplayBand, 276,107) 会在大字频率最右侧数字的
        // 背景列(第 275 列)上刷 Black —— 目前是黑刷黑、看不出问题,但这是
        // "借了频率数字的缓存假设"的写法。换波段本来就只发生在跨波段时,
        // 这里顺手让显示缓存失效,换波段后整块重画一次,彻底不留隐患。
        // 先失效再重画,否则下面 DisplayMemoryLabel() 会白画两遍。

        // 刷新 "Bnd20m" 标签
        // 刷新 E4 QCK 面板的 BND 行
    }

    // 发射频段是否确实发生了变化?
    // 或者我们是否处于通用频段(即发射频段之外)
    // 注意:ts.band_effective 不能删除,也不能用 ts.band 替代 —— uhsdr_main.c 把它
    // 初始化为 NULL,用于强制开机后第一次重绘波段名与功率;且 Gen 时 IsGenericBand()
    // 为真,广播段名(随频率变化)与功率需要持续重画。
	if(band != ts.band_effective || RadioManagement_IsGenericBand(band))
	{
		// 是,用当前频段更新显示
		UiDriver_HandlePowerLevelChange(band, ts.power_level); // 频段变化时同时校验功率等级
	}
	ts.band_effective = band;
}

void UiDriver_UpdateFrequency(bool force_update, enum UpdateFrequencyMode_t mode)
{

	uint32_t		dial_freq;
	bool        lo_change_not_pending = true;

	if(mode == UFM_SMALL_TX)
		// 是否正在更新发射频率(小显示、下方显示)?
	{
		dial_freq = RadioManagement_GetTXDialFrequency();

		// 使用 si570 代码检查频率是否可调谐,但不实际调谐到该频率。
		(void)RadioManagement_ValidateFrequencyForTX(dial_freq);

	}
	else
	{
		dial_freq = df.tune_new;

		lo_change_not_pending =  RadioManagement_ChangeFrequency(force_update, dial_freq, ts.txrx_mode);
	}

	if (mode == UFM_SMALL_RX && ts.txrx_mode == TRX_MODE_TX )
		// 此处不显示发射频率(即 dial_freq),因此不能使用 dial_freq
	{
		dial_freq = RadioManagement_GetRXDialFrequency();

		// 使用 si570 代码检查频率是否可调谐,但不实际调谐到该频率。
		// lo_result = RadioManagement_ValidateFrequencyForTX(dial_freq);
	}

	// 派生波段框(Gen / 11m 等)由 UiDriver_DisplayBandForFreq 按频率推导
	if (lo_change_not_pending && mode != UFM_SMALL_TX)
	{
		UiDriver_DisplayBandForFreq(dial_freq);
	}
}

void UiDriver_ChangeTuningStep(uchar is_up)
{
    const int8_t step = is_up ? +1 : -1;

	int32_t idx = df.selected_idx;

	int8_t idx_limit = T_STEP_MAX_STEPS;

	if((!ts.xvtr_adjust_flag) && (!ts.xverter_mode))
	{
		// 普通频率调谐开放到 1 MHz；10 MHz 仍仅用于变频器调整。
		idx_limit = T_STEP_10MHZ_IDX;
	}

	idx = (idx + step + idx_limit) % idx_limit;

	df.tuning_step	= tune_steps[idx];
	df.selected_idx = idx;

	// 更新屏幕上的步进显示

}

static void UiDriver_ApplyBandSelection(uint16_t vfo_sel, uint8_t new_band_index, uint32_t new_freq)
{
		if(vfo_sel >= VFO_MAX || new_band_index >= MAX_BANDS || !band_enabled[new_band_index])
		{
			return;
		}

		// TODO: 与 UiDriverProcessFunctionKeyClick 中约第 2053 行的代码非常相似
		df.tune_new = new_freq;

		bool new_lsb = RadioManagement_CalculateCWSidebandMode();

		uint16_t new_dmod_mode = vfo[vfo_sel].band[new_band_index].decod_mode;
		uint16_t new_digital_mode = vfo[vfo_sel].band[new_band_index].digital_mode;

		bool isNewDigitalMode = ts.digital_mode != new_digital_mode && new_dmod_mode == DEMOD_DIGI;


		// 由于切换频段可能产生可闻的咔哒/噗声,此处需要静音
		RadioManagement_MuteTemporarilyRxAudio();

		ts.digital_mode = new_digital_mode;

		if(ts.dmod_mode != new_dmod_mode || (new_dmod_mode == DEMOD_CW && ts.cw_lsb != new_lsb) || isNewDigitalMode)
		{
			// 更新模式
			ts.cw_lsb = new_lsb;
			RadioManagement_SetDemodMode(new_dmod_mode);
		}

		// 最后通过设置相应的 bandInfo 来更新
		// 对外公开标志
		ts.band = RadioManagement_GetBandInfo(new_band_index);

		// 因为模式/滤波器可能已改变
}

void UiDriver_SelectBandMemory(uint16_t vfo_sel, uint8_t new_band_index)
{
	if (vfo_sel >= VFO_MAX || new_band_index >= MAX_BANDS)
	{
		return;		// 越界时不能让下面的数组下标访问越界
	}
	UiDriver_ApplyBandSelection(vfo_sel, new_band_index, vfo[vfo_sel].band[new_band_index].dial_value);
}

void UiDriver_SelectBandPreset(uint16_t vfo_sel, uint8_t new_band_index)
{
	if (new_band_index >= MAX_BANDS)
	{
		return;
	}

	uint32_t preset = RadioManagement_GetBandInfo(new_band_index)->tune + DEFAULT_FREQ_OFFSET;

	// 防御性钳位:正常波段表里预设值必然落在可调范围内,这里只是防止越界设频
	if (preset < RADIO_BAND_SELECT_MIN_FREQ)
	{
		preset = RADIO_BAND_SELECT_MIN_FREQ;
	}
	else if (preset > RADIO_BAND_SELECT_WRAP_FREQ)
	{
		preset = RADIO_BAND_SELECT_WRAP_FREQ;
	}

	UiDriver_ApplyBandSelection(vfo_sel, new_band_index, preset);
}

static uint8_t UiDriver_NextBandByPreset(uint32_t current_tune, bool is_up)
{
	uint8_t  best = 0;
	uint32_t best_tune = 0;
	bool     found = false;

	// 第一趟:严格高于/低于当前预设值中最近的一个
	for (int idx = 0; idx < MAX_BANDS; idx++)
	{
		if (band_enabled[idx] == false)
		{
			continue;
		}

		const uint32_t tune = RadioManagement_GetBandInfo((uint8_t)idx)->tune;

		bool candidate;
		if (is_up)
		{
			candidate = (tune > current_tune) && (found == false || tune < best_tune);
		}
		else
		{
			candidate = (tune < current_tune) && (found == false || tune > best_tune);
		}

		if (candidate)
		{
			best = (uint8_t)idx;
			best_tune = tune;
			found = true;
		}
	}

	if (found)
	{
		return best;
	}

	// 第二趟:已到端点,回绕到另一端
	for (int idx = 0; idx < MAX_BANDS; idx++)
	{
		if (band_enabled[idx] == false)
		{
			continue;
		}

		const uint32_t tune = RadioManagement_GetBandInfo((uint8_t)idx)->tune;

		if ((found == false)
				|| (is_up ? (tune < best_tune) : (tune > best_tune)))
		{
			best = (uint8_t)idx;
			best_tune = tune;
			found = true;
		}
	}

	return best;
}

static void UiDriver_ChangeBand(bool is_up)
{

	// 发射期间不允许切换频段
	if(ts.txrx_mode != TRX_MODE_TX)
	{

		vfo_name_t vfo_sel = get_active_vfo();

		uint8_t curr_band_index = ts.band->band_mode; // 当前所选频段在频段表中的索引


		// 保存旧频段值
		// 注意:这段保存只服务于 VFO A/B 的逐波段回忆,波段键本身已不再读它
		// (UiDriver_SelectBandPreset 一律用硬编码预设值)。
		if(curr_band_index < (MAX_BANDS) && ts.cat_band_index == 255)
		{
			// 保存拨盘值,但仅在不处于"CAT 模式"时
			vfo[vfo_sel].band[curr_band_index].dial_value = df.tune_old;
			vfo[vfo_sel].band[curr_band_index].decod_mode = ts.dmod_mode;
			vfo[vfo_sel].band[curr_band_index].digital_mode = ts.digital_mode;
		}
		else
		{
			ts.cat_band_index = 255;
		}

		// 按预设值顺序找上/下一个已启用波段,越界回绕
		const uint8_t new_band_index = UiDriver_NextBandByPreset(ts.band->tune, is_up);

		UiDriver_SelectBandPreset(vfo_sel, new_band_index);
	}
}
