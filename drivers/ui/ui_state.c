/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file ui_state.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "ui_state.h"

const ulong tune_steps[T_STEP_MAX_STEPS] =
{
		T_STEP_1HZ,
		T_STEP_10HZ,
		T_STEP_100HZ,
		T_STEP_1KHZ,
		T_STEP_10KHZ,
		T_STEP_100KHZ,
		T_STEP_1MHZ,
		T_STEP_10MHZ
};

BandRegs vfo[VFO_MAX];

PowerMeter					pwmt;

bool filter_path_change = false;

ufd_cache_t ufd_cache[UFD_CACHE_SLOTS];

bool     ui_memlabel_valid = false;

UiE4ControlState ui_e4_state = UI_E4_NAV;

uint8_t ui_e4_cursor = 0;

bool ui_e4_bw_mode = false;

#define UI_SP_SPAN_DEF_PM   500

bool     ui_e4_zoom_mode = false;

uint16_t ui_sp_span_pm = UI_SP_SPAN_DEF_PM;
