/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file ui_util.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_util.h"

int32_t change_and_limit_int(volatile int32_t val, int32_t change, int32_t min, int32_t max);
uint32_t change_and_limit_uint(volatile uint32_t val, int32_t change, uint32_t min, uint32_t max);
uint32_t change_and_wrap_uint(volatile uint32_t val, int32_t change, uint32_t min, uint32_t max);
void incr_wrap_uint8(volatile uint8_t* ptr, uint8_t min, uint8_t max );
void incr_wrap_uint16(volatile uint16_t* ptr, uint16_t min, uint16_t max );
void decr_wrap_uint8(volatile uint8_t* ptr, uint8_t min, uint8_t max );
void decr_wrap_uint16(volatile uint16_t* ptr, uint16_t min, uint16_t max );
bool is_vfo_b();
vfo_name_t get_active_vfo();
bool is_dsp_nb();
bool is_dsp_nb_active();
bool is_dsp_nr();
bool is_dsp_nr_postagc();
bool is_dsp_notch();
bool is_dsp_mnotch();
bool is_dsp_mpeak();

int32_t change_and_limit_int(volatile int32_t val, int32_t change, int32_t min, int32_t max)
{
	val +=change;
	if (val< min)
	{
		val = min;
	}
	else if (val>  max)
	{
		val = max;
	}
	return val;
}

uint32_t change_and_limit_uint(volatile uint32_t val, int32_t change, uint32_t min, uint32_t max)
{
	if (change < 0 && ( -change  > (val - min)))
	{
		val = min;
	}
	else if (change > 0 && change >  max - val)
	{
		val = max;
	}
	else
	{
		val +=change;
	}
	return val;
}

uint32_t change_and_wrap_uint(volatile uint32_t val, int32_t change, uint32_t min, uint32_t max)
{
	if (change  > ((int32_t)max - (int32_t)val))
	{
		val = min;
	}
	else if ((change + (int32_t)val) <  (int32_t)min)
	{
		val = max;
	}
	else
	{
		val +=change;
	}
	return val;
}

void incr_wrap_uint8(volatile uint8_t* ptr, uint8_t min, uint8_t max )
{
	*ptr = (change_and_wrap_uint(*ptr,+1,min,max))&0xff;
}

void incr_wrap_uint16(volatile uint16_t* ptr, uint16_t min, uint16_t max )
{
	*ptr = (change_and_wrap_uint(*ptr,+1,min,max))&0xff;
}

void decr_wrap_uint8(volatile uint8_t* ptr, uint8_t min, uint8_t max )
{
	*ptr = (change_and_wrap_uint(*ptr,-1,min,max))&0xff;
}

void decr_wrap_uint16(volatile uint16_t* ptr, uint16_t min, uint16_t max )
{
	*ptr = (change_and_wrap_uint(*ptr,-1,min,max))&0xff;
}

bool is_vfo_b()
{
	return (ts.vfo_mem_mode & VFO_MEM_MODE_VFO_B) != 0;
}

vfo_name_t get_active_vfo()
{
    return is_vfo_b()?VFO_B:VFO_A;
}

bool is_dsp_nb()
{
	return (ts.dsp.active & DSP_NB_ENABLE) != 0;
//	return (ts.nb_setting > 0); // 噪声消隐开启
}

bool is_dsp_nb_active()
{
    return is_dsp_nb() && (ts.dsp.nb_setting > 0);
}

bool is_dsp_nr()
{
	return (ts.dsp.active & DSP_NR_ENABLE) != 0;
}

bool is_dsp_nr_postagc()
{
	return (ts.dsp.active & DSP_NR_POSTAGC_ENABLE) != 0;
}

bool is_dsp_notch()
{
	return (ts.dsp.active & DSP_NOTCH_ENABLE) != 0;
}

bool is_dsp_mnotch()
{
	return (ts.dsp.active & DSP_MNOTCH_ENABLE) != 0;
}

bool is_dsp_mpeak()
{
	return (ts.dsp.active & DSP_MPEAK_ENABLE) != 0;
}
