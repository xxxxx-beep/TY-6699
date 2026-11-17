/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file measure.c
 * @brief 测量计算模块实现。见 measure.h。
 *
 * 每个函数都由旧界面的同名函数搬来:保留全部状态赋值与硬件副作用(LED、削波标志、
 * 峰值复位、欠压关机),删除全部绘制调用。删除的绘制行在注释里保留了原函数名,便于对照。
 */

#include "measure.h"

#include <math.h>
#include <stdio.h>

#include "uhsdr_board.h"
#include "adc.h"
#include "audio_driver.h"
#include "radio_management.h"
#include "soft_tcxo.h"
#include "ui_startup.h"

/* ---------------------------------------------------------------- 状态 */

/* pwmt 的定义在 ui_state.c(拆分前住在 ui_driver.c),这里只用 extern 声明,
   声明来自 ui_startup.h → ui_driver_internal.h */

static uint8_t ui_tx_meter_val;         /* 底部电平条读数 0..32 */
static uint8_t ui_tx_meter_red = 13;    /* 红色阈值 */
static uint8_t ui_tx_power_val;         /* 正向功率 0..32 */

/* dBm 与 S 值的对应关系(原 legacy_meters.c) */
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

/* ---------------------------------------------------------------- 对外 */

void Measure_IqAndSmeter(void)
{
    if (ts.txrx_mode == TRX_MODE_RX)
    {
        RadioManagement_HandleRxIQSignalCodecGain();

        /* 双时间常数 IIR 平滑(attack / decay),见 Wheatley 2011 */
        const float32_t alpha_scale_inv = 0.01;
        float32_t attackAlpha = sm.config.alphaSplit.AttackAlpha * alpha_scale_inv;

        float32_t decayAlpha = sm.config.alphaSplit.DecayAlpha * alpha_scale_inv;
        sm.AttackAvedbm =   (1.0 - attackAlpha) * sm.AttackAvedbm   + attackAlpha * sm.dbm_cur;
        sm.DecayAvedbm =    (1.0 - decayAlpha)  * sm.DecayAvedbm    + decayAlpha  * sm.dbm_cur;
        sm.AttackAvedbmhz = (1.0 - attackAlpha) * sm.AttackAvedbmhz + attackAlpha * sm.dbmhz_cur;
        sm.DecayAvedbmhz =  (1.0 - decayAlpha)  * sm.DecayAvedbmhz  + decayAlpha  * sm.dbmhz_cur;

        if (sm.AttackAvedbm > sm.DecayAvedbm)
        {
            sm.dbm = sm.AttackAvedbm;
            sm.DecayAvedbm = sm.AttackAvedbm;
        }
        else
        {
            sm.dbm = sm.DecayAvedbm;
        }

        if (sm.AttackAvedbmhz > sm.DecayAvedbmhz)
        {
            sm.dbmhz = sm.AttackAvedbmhz;
            sm.DecayAvedbmhz = sm.AttackAvedbmhz;
        }
        else
        {
            sm.dbmhz = sm.DecayAvedbmhz;
        }
    }
}

void Measure_SMeterLevel(void)
{
    /* 旧 UiDriver_HandleSMeter():削波时的红色闪烁与底部 dBm 文字已删除(仅绘制) */
    if (ts.txrx_mode == TRX_MODE_RX)
    {
        uint32_t s_count = 0;
        const float* S_Meter_Cal_Ptr = S_Meter_Cal_dbm;

        /* 查找对应信号电平 */
        for (s_count = 1;
             (sm.dbm >= S_Meter_Cal_Ptr[s_count]) && (s_count < S_Meter_Cal_Size);
             s_count++)
        {
        }

        sm.s_count = s_count;   /* 供 CAT 与界面读取 */

        if (ads.adc_clip)       /* A/D 削波标志:读后清除(原行为保留) */
        {
            ads.adc_clip = false;
        }
    }
}

void Measure_TxMeters(void)
{
    /* 仅在发射模式下 */
    if (ts.txrx_mode != TRX_MODE_TX)
    {
        swrm.vswr_dampened = 0;     /* 不在发射模式时重置平均读数 */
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
        static uint8_t old_power_level = 99;

        if (swrm.high_vswr_detected == true)
        {
            Board_RedLed(LED_STATE_TOGGLE);
        }

        /* 正向/反向功率平滑(用于功率表显示与校准) */
        if (swrm.pwr_meter_disp)
        {
            if ((swrm.fwd_pwr_avg < 0) || (ts.power_level != old_power_level))
            {
                swrm.fwd_pwr_avg = swrm.fwd_pwr;
            }
            else
            {
                swrm.fwd_pwr_avg = (swrm.fwd_pwr_avg * (1 - PWR_DAMPENING_FACTOR)) + swrm.fwd_pwr * PWR_DAMPENING_FACTOR;
            }

            if ((swrm.rev_pwr_avg < 0) || (ts.power_level != old_power_level))
            {
                swrm.rev_pwr_avg = swrm.rev_pwr;
            }
            else
            {
                swrm.rev_pwr_avg = (swrm.rev_pwr_avg * (1 - PWR_DAMPENING_FACTOR)) + swrm.rev_pwr * PWR_DAMPENING_FACTOR;
            }

            old_power_level = ts.power_level;
        }

        /* 数值功率表的文字(旧 PrintText 已删除),只保留"曾经显示过"的标志 */
        if (swrm.pwr_meter_disp)
        {
            swrm.pwr_meter_was_disp = 1;
        }
        else if (swrm.pwr_meter_was_disp)
        {
            swrm.pwr_meter_was_disp = 0;
        }

        /* 底部表值 */
        float   btm_mtr_val = 0.0;
        uint32_t btm_mtr_red_level = 13;

        if (ts.tx_meter_mode == METER_SWR)
        {
            if (swrm.fwd_pwr >= SWR_MIN_CALC_POWER)
            {
                if (swrm.vswr_dampened < 1)
                {
                    swrm.vswr_dampened = swrm.vswr;
                }
                else
                {
                    swrm.vswr_dampened = swrm.vswr_dampened * (1 - VSWR_DAMPENING_FACTOR) + swrm.vswr * VSWR_DAMPENING_FACTOR;
                }
                btm_mtr_val = swrm.vswr_dampened * 4;   /* 每个 VSWR 单位对应四个点 */
            }
        }
        else if (ts.tx_meter_mode == METER_ALC)
        {
            btm_mtr_val = ads.alc_val;
            btm_mtr_val *= btm_mtr_val;
            btm_mtr_val = log10f(btm_mtr_val);
            btm_mtr_val *= -10;
        }
        else if (ts.tx_meter_mode == METER_AUDIO)
        {
            btm_mtr_val = ads.peak_audio / 10000;
            ads.peak_audio = 0;     /* 重置峰值检测 */
            btm_mtr_val *= btm_mtr_val;
            btm_mtr_val = log10f(btm_mtr_val);
            btm_mtr_val *= 10;
            btm_mtr_val += 11;

            btm_mtr_red_level = 22;
        }

        /* 旧 UiDriver_UpdateTopMeterA() / UiDriver_UpdateBtmMeter() 已删除(仅绘制) */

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

void Measure_TxMeterGet(uint8_t* val, uint8_t* red, uint8_t* power)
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

bool Measure_Voltage(void)
{
    bool retval = false;

    /* 采样累加 */
    if (pwmt.p_curr < POWER_SAMPLES_CNT)
    {
        pwmt.pwr_aver = pwmt.pwr_aver + HAL_ADC_GetValue(&hadc1);
        pwmt.p_curr++;
    }
    else
    {
        /* 平均值,单位 0.01 V */
        uint32_t val_p = ((pwmt.pwr_aver / POWER_SAMPLES_CNT) * (ts.voltmeter_calibrate + 900)) / 2500;

        pwmt.p_curr   = 0;
        pwmt.pwr_aver = 0;

        retval = pwmt.voltage != val_p;

        pwmt.voltage = val_p;

        /*
         * 电压低于 5.00 V 视为没有有效读数(台架供电/分压器未接),不做欠压判断,
         * 否则 POWER_DOWN 会在没有真实电源时误触发关机。
         */
#define VOLTAGE_MEASUREMENT_FLOOR   500     /* 0.01 V 即 5.00 V */

        if (val_p < VOLTAGE_MEASUREMENT_FLOOR)
        {
            pwmt.undervoltage_detected = false;
            ts.low_power_shutdown_time = ts.sysclock + LOW_POWER_SHUTDOWN_DELAY_TIME;

            return retval;
        }

        uint32_t low_power_threshold = ((ts.low_power_config & LOW_POWER_THRESHOLD_MASK) + LOW_POWER_THRESHOLD_OFFSET) * 10;
        bool low_power_shutdown_enabled = (ts.low_power_config & LOW_POWER_ENABLE_MASK) == LOW_POWER_ENABLE;

        if (low_power_shutdown_enabled && (val_p < low_power_threshold))
        {
            pwmt.undervoltage_detected = true;
            retval = true;

            if (ts.txrx_mode == TRX_MODE_RX)
            {
                if (ts.sysclock > ts.low_power_shutdown_time)
                {
                    UiDriver_PowerDownCleanup(true);
                }
            }
            else
            {
                ts.low_power_shutdown_time = ts.sysclock + LOW_POWER_SHUTDOWN_DELAY_TIME;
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

void Measure_LoTemperature(void)
{
    /* 旧 UiDriver_DisplayTemperature() 已删除(仅绘制);漂移处理保留 */
    (void)SoftTcxo_HandleLoTemperatureDrift();
}
