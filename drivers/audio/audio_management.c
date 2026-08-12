/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */

#include "uhsdr_board.h"

#include "audio_management.h"
#include "math.h"
#include "audio_driver.h"
#include "softdds.h"
#include "fm_subaudible_tone_table.h"
#include "radio_management.h"

/**
 * 计算发射语音压缩器的 ALC 释放时间
 */
void AudioManagement_CalcALCDecay()
{
    // 计算 ALC 释放（衰减）时间常数；此逻辑应移入独立函数（以及 ui_menu.c 中对应的函数）
    ads.alc_decay = pow10f(-((((float32_t)ts.alc_decay_var)+35.0)/10.0));
}

// 确保以下频率顺序与 iq_freq_enum_t 一致！

#define AUDIO_M_IQ_ADJUST_INIT(freqVal)         { .freq = freqVal , .adj = { .rx = { IQ_BALANCE_OFF, IQ_BALANCE_OFF },  .tx = { { IQ_BALANCE_OFF, IQ_BALANCE_OFF }, { IQ_BALANCE_OFF,IQ_BALANCE_OFF } } } },

freq_adjust_point_t iq_adjust[IQ_FREQ_NUM+1] =
{
        AUDIO_M_IQ_ADJUST_INIT( 3600000)
        AUDIO_M_IQ_ADJUST_INIT(14100000)
        AUDIO_M_IQ_ADJUST_INIT(21100000)
        AUDIO_M_IQ_ADJUST_INIT(28100000)
        AUDIO_M_IQ_ADJUST_INIT(29650000)
        // 此项必须是最后一项
        AUDIO_M_IQ_ADJUST_INIT(0)
};


/** 从校准结构中读取指定 IQ 平衡参数。 */
static int32_t AudioManagement_GetBalanceValFromStruct(freq_adjust_point_t* point, iq_adjust_params_t what)
{
    int32_t retval = IQ_BALANCE_OFF;
    switch(what)
    {
    case IQ_RX_GAIN:
        retval = point->adj.rx.gain;
        break;
    case IQ_RX_PHASE:
         retval = point->adj.rx.phase;
         break;
    case IQ_TX_TRANS_ON_GAIN:
        retval = point->adj.tx[IQ_TRANS_ON].gain;
        break;
    case IQ_TX_TRANS_OFF_GAIN:
        retval = point->adj.tx[IQ_TRANS_OFF].gain;
        break;
    case IQ_TX_TRANS_ON_PHASE:
        retval = point->adj.tx[IQ_TRANS_ON].phase;
        break;
    case IQ_TX_TRANS_OFF_PHASE:
        retval = point->adj.tx[IQ_TRANS_OFF].phase;
        break;
    }
    return retval;
}

/**
 * @brief 查找指定参数的下一个有效校准点。
 * @param points 校准点数组。
 * @param idx 起始索引。
 * @param what 要读取的 IQ 参数。
 * @return 有效校准点索引，或结束项索引。
 */
static uint32_t AudioManagement_GetNextValid(freq_adjust_point_t* points, uint32_t idx,  iq_adjust_params_t what)
{
    // uint32_t idx = 0;
    while (points[idx].freq != 0)
      {
          int32_t val = AudioManagement_GetBalanceValFromStruct(&points[idx], what);
          if (val != IQ_BALANCE_OFF)
          {
              break;
          }
          idx++;
      }
    return idx;
}

/** 在给定频率周围查找两个有效校准点。 */
static void AudioManagement_FindFreqRange(freq_adjust_point_t* points, uint32_t freq,  iq_adjust_params_t what, float32_t* adj_low_ptr, float32_t* adj_high_ptr, float32_t* freq_low_ptr, float32_t* freq_high_ptr )
{
    // AudioManagement_GetBalanceValFromStruct(&points[idx], what);
    uint32_t idx = AudioManagement_GetNextValid(points, 0, what);
    uint32_t previous_idx = idx;
    uint32_t before_previous_idx = idx;
    uint32_t valid_points = 0;
    bool found_match = false;

    // 搜索频率之上第一个有效的校准点
    while (points[idx].freq != 0)
    {
        valid_points++;
        if (freq < points[idx].freq)
        {
            // 找到一个较高频率的有效校准点。
            // 现在尽可能查找第二个点。
            // 如果 idx 不等于 previous_idx，说明存在较低频率的有效校准点，
            // 否则尝试再查找一个更高频率的点
            if (previous_idx == idx)
            {
                // 当前低于最低条目，检查是否还有另一个有效校准点
                idx = AudioManagement_GetNextValid(points, idx+1, what);
                if (points[idx].freq == 0) // 停止条目
                {
                    // 没有更多有效点，只能让两个点保持相同
                    idx = previous_idx; // 两个点保持一致
                }
            }
            found_match = true;
            break;
        }
        before_previous_idx = previous_idx;
        previous_idx = idx;
        idx = AudioManagement_GetNextValid(points, idx+1, what);
    }

    if (found_match == false)
    {
        if (valid_points > 1)
        {
            // 有两个或更多有效点，但它们都低于或等于当前频率；使用最后两个有效点。
            // idx 是结束项而不是有效点。
            idx = previous_idx;
            previous_idx = before_previous_idx;
        }
        else
        {
            // 没有任何有效校准点；按下一种情况处理。
            // 只有一个有效点时，它位于 previous_idx，可用于所有频率。
            idx = previous_idx;
        }
    }

    *adj_high_ptr = AudioManagement_GetBalanceValFromStruct(&points[idx], what);
    *adj_low_ptr = AudioManagement_GetBalanceValFromStruct(&points[previous_idx], what);
    *freq_high_ptr = points[idx].freq;
    *freq_low_ptr = points[previous_idx].freq;

}

static float AudioManagement_CalcAdjustInFreqRangeHelperNew(freq_adjust_point_t* points, iq_adjust_params_t what, float32_t freq, float32_t scaling)
{
    float32_t adj_low, adj_high;
    float32_t freq_low, freq_high;

    AudioManagement_FindFreqRange(points, freq, what, &adj_low, &adj_high, &freq_low, &freq_high);

    if (adj_high == IQ_BALANCE_OFF)
    {
        if (adj_low == IQ_BALANCE_OFF)
        {
            // 没有可用数据，将两个值都设为零
            adj_high = adj_low = 0.0;
        }
        else
        {
            // 两个频率都使用低端值
            adj_high = adj_low;
        }
    } else if (adj_low == IQ_BALANCE_OFF)
    {
        // 两个频率都使用高端值
        adj_low = adj_high;
    }
    float32_t adj_delta =  (freq_high != freq_low)? (adj_high - adj_low) / (freq_high - freq_low) * (freq - freq_low) : 0;


    return (adj_delta + adj_low)/scaling;
    // 获取当前增益调整设置（USB 及其他模式）
}

/** 根据调整量计算 I/Q 增益变量。 */
static void AudioManagement_CalcIqGainAdjustVarHelper(volatile iq_float_t* var, float32_t adj)
{
        var->i = 1 + adj;
        var->q = 1 - adj;
}

/**
 * @brief 计算指定频率的 IQ 相位和增益调整。
 * @param freq 工作频率。
 */
void AudioManagement_CalcIqPhaseGainAdjust(float freq)
{
    // 相位调整通过将少量 I 混入 Q，或将少量 Q 混入 I 来实现。
    // 这是合理的，因为两个等频信号之间的相移可通过调整信号幅度来控制。

    ads.iq_phase_balance_rx = AudioManagement_CalcAdjustInFreqRangeHelperNew(
            iq_adjust,
            IQ_RX_PHASE,
            freq,
            SCALING_FACTOR_IQ_PHASE_ADJUST);


    // RX 增益调整为负值；TX 调整（在 AudioManagement_CalcTxIqGainAdj 中）为正值。
    float32_t adj_i_rx = -AudioManagement_CalcAdjustInFreqRangeHelperNew(
            iq_adjust,
            IQ_RX_GAIN,
            freq,
            SCALING_FACTOR_IQ_AMPLITUDE_ADJUST);

    AudioManagement_CalcIqGainAdjustVarHelper(&ts.rx_adj_gain_var,adj_i_rx);


    ads.iq_phase_balance_tx[IQ_TRANS_ON] = AudioManagement_CalcAdjustInFreqRangeHelperNew(
            iq_adjust,
            IQ_TX_TRANS_ON_PHASE,
            freq,
            SCALING_FACTOR_IQ_PHASE_ADJUST);
    ads.iq_phase_balance_tx[IQ_TRANS_OFF] = AudioManagement_CalcAdjustInFreqRangeHelperNew(
            iq_adjust,
            IQ_TX_TRANS_OFF_PHASE,
            freq,
            SCALING_FACTOR_IQ_PHASE_ADJUST);

    AudioManagement_CalcIqGainAdjustVarHelper(&ts.tx_adj_gain_var[IQ_TRANS_ON],AudioManagement_CalcAdjustInFreqRangeHelperNew(
            iq_adjust,
            IQ_TX_TRANS_ON_GAIN,
            freq,
            SCALING_FACTOR_IQ_AMPLITUDE_ADJUST));

    AudioManagement_CalcIqGainAdjustVarHelper(
            &ts.tx_adj_gain_var[IQ_TRANS_OFF],
            AudioManagement_CalcAdjustInFreqRangeHelperNew(
                    iq_adjust,
                    IQ_TX_TRANS_OFF_GAIN,
                    freq,
                    SCALING_FACTOR_IQ_AMPLITUDE_ADJUST));


}

//*----------------------------------------------------------------------------
typedef struct AlcParams_s
{
    uint32_t tx_postfilt_gain;
    uint32_t alc_decay;
} AlcParams;

static const AlcParams alc_params[] =
{
    { 1, 15},
    { 2, 12},
    { 4, 10},
    { 6, 9},
    { 7, 8},
    { 8, 7},
	{ 10, 6},
    { 12, 5},
    { 15, 4},
    { 17, 3},
    { 20, 2},
    { 25, 1},
    { 25, 0},
};

/**
 * @brief 根据用户设置计算发射音频压缩参数（增益和 ALC 衰减速率）。
 */
void AudioManagement_CalcTxCompLevel()
{
    int16_t tx_comp_level = ts.tx_comp_level;

    if (TX_AUDIO_COMPRESSION_MIN < tx_comp_level && tx_comp_level < TX_AUDIO_COMPRESSION_SV)
    {
        ts.alc_tx_postfilt_gain_var = alc_params[ts.tx_comp_level].tx_postfilt_gain;      // 恢复“原始”的 EEPROM 值
        ts.alc_decay_var = alc_params[ts.tx_comp_level].alc_decay;

    }
    else if (tx_comp_level == TX_AUDIO_COMPRESSION_SV)                    // 获取语音压缩器设置
    {
        // 从 EEPROM 读取保存的值
        ts.alc_tx_postfilt_gain_var = ts.alc_tx_postfilt_gain;      // 恢复“原始”的 EEPROM 值
        ts.alc_decay_var = ts.alc_decay;
    }
    else
    {
        ts.alc_tx_postfilt_gain_var = 4;
        ts.alc_decay_var = 10;
    }
    AudioManagement_CalcALCDecay();
}

#include "fm_subaudible_tone_table.h"
//
//*----------------------------------------------------------------------------
//* 函数名             : AudioManagement_CalcSubaudibleGenFreq
//* 功能               : 计算亚音频音调发生的频率字 [KA7OEI 2015 年 10 月]
//* 输入参数           :
//* 输出参数           :
//* 调用函数           :
//*----------------------------------------------------------------------------
/**
 * @brief 设置亚音频音调发生器的频率。
 * @param freq 音调频率（Hz）。
 */
void AudioManagement_CalcSubaudibleGenFreq(float32_t freq)
{
    ads.fm_conf.subaudible_tone_gen_freq = freq; // 查找音调频率（Hz）
    softdds_setFreqDDS(&ads.fm_conf.subaudible_tone_dds, ads.fm_conf.subaudible_tone_gen_freq,ts.samp_rate,false);
}


#define FM_GOERTZEL_HIGH    1.04        // 相对于中心频率的“高”检测频率比值
#define FM_GOERTZEL_LOW     0.95        // 相对于中心频率的“低”检测频率比值
/**
 * @brief 频率变化后计算亚音频检测音调的频率字。
 */
void AudioManagement_CalcSubaudibleDetFreq(float32_t freq)
{
    const uint32_t size = AUDIO_BLOCK_SIZE;

    ads.fm_conf.subaudible_tone_det_freq = freq;       // 查找音调频率（Hz）

    if (freq > 0)
    {
        // 计算音调检测器的 Goertzel 项
        AudioFilter_CalcGoertzel(&ads.fm_conf.goertzel[FM_HIGH], ads.fm_conf.subaudible_tone_det_freq, FM_SUBAUDIBLE_GOERTZEL_WINDOW*size,FM_GOERTZEL_HIGH, IQ_SAMPLE_RATE);
        AudioFilter_CalcGoertzel(&ads.fm_conf.goertzel[FM_LOW], ads.fm_conf.subaudible_tone_det_freq, FM_SUBAUDIBLE_GOERTZEL_WINDOW*size,FM_GOERTZEL_LOW, IQ_SAMPLE_RATE);
        AudioFilter_CalcGoertzel(&ads.fm_conf.goertzel[FM_CTR], ads.fm_conf.subaudible_tone_det_freq, FM_SUBAUDIBLE_GOERTZEL_WINDOW*size,1.0, IQ_SAMPLE_RATE);
    }
}

uint32_t fm_tone_burst_freq[FM_TONE_BURST_MAX+1] = { 0, 1750, 2135 };

//
//
//*----------------------------------------------------------------------------
//* 函数名             : AudioManagement_LoadToneBurstMode
//* 功能               : 加载音调突发模式 [KA7OEI 2015 年 10 月]
//* 输入参数           :
//* 输出参数           :
//* 调用函数           :
//*----------------------------------------------------------------------------
/**
 * @brief 加载音调突发模式。
 */
void AudioManagement_LoadToneBurstMode()
{
    uint16_t frequency = 0;

    if (ts.fm_tone_burst_mode <= FM_TONE_BURST_MAX)
    {
        frequency = fm_tone_burst_freq[ts.fm_tone_burst_mode];
    }

    softdds_setFreqDDS(&ads.fm_conf.tone_burst_dds, frequency, ts.samp_rate, false);
}

/**
 * @brief 为指定蜂鸣频率生成声音。
 */
void AudioManagement_KeyBeepPrepare()
{
    softdds_setFreqDDS(&ads.beep, ts.beep_frequency,ts.samp_rate,false);

    float32_t calc = (float)(ts.beep_loudness-1);  // 范围 0-20
    calc /= 2;                          // 范围 0-10
    calc *= calc;                       // 范围 0-100
    calc += 3;                          // 范围 3-103
    ads.beep_loudness_factor = calc / 400;      // 范围 0.0075 至 0.2575，由 DDS 输出相乘
}

/**
 * @brief 通知音频驱动发出蜂鸣声。
 */
void AudioManagement_KeyBeep()
{
    if((ts.flags2 & FLAGS2_KEY_BEEP_ENABLE) && (ads.beep.step > 0))      // 蜂鸣已启用且频率非零？
    {
        ads.beep.acc = 0; // 重置累加器，从零开始以尽量减小启动时突变电压造成的“咔嗒”声
        ts.beep_timing = BEEP_DURATION * (IQ_INTERRUPT_FREQ / 100);       // 设置蜂鸣持续时间并激活蜂鸣
    }
}

/**
 * @brief 根据解调模式设置侧音。
 * @param dmod_mode 解调模式。
 * @param tune_mode 是否处于调谐模式。
 */
void AudioManagement_SetSidetoneForDemodMode(uint8_t dmod_mode, bool tune_mode)
{
    float tonefreq[2] = {0.0, 0.0};
    switch(dmod_mode)
    {
    case DEMOD_CW:
        tonefreq[0] = tune_mode?CW_SIDETONE_FREQ_DEFAULT:ts.cw_sidetone_freq;
        break;
    case DEMOD_DIGI:
    	if (ts.digital_mode == DigitalMode_RTTY || ts.digital_mode == DigitalMode_BPSK)
    	{
    		tonefreq[0] = tune_mode?CW_SIDETONE_FREQ_DEFAULT:ts.cw_sidetone_freq;
    	}
    	break;
    default:
        tonefreq[0] = tune_mode?SSB_TUNE_FREQ:0.0;

        if (tune_mode && ts.tune_tone_mode == TUNE_TONE_TWO)
        { // ARRL 标准频率为 700 Hz 和 1900 Hz
            // 因此暂时改为 SSB_TUNE_FREQ + 1200，DD4WH 2016_07_14
            // --> 双音为 750 Hz 和 1950 Hz
        	//            tonefreq[1] = tune_mode?(SSB_TUNE_FREQ+600):0.0;
            tonefreq[1] = SSB_TUNE_FREQ+1200;
        }
    }

    softdds_configRunIQ(tonefreq,ts.samp_rate,0);
}
