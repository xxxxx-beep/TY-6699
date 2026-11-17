/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file ui_util.h  (自动生成:ui_driver 拆分后的 drivers/ui/ui_util.c 对外接口) */
#ifndef MODULE_UI_UTIL_H
#define MODULE_UI_UTIL_H
#include <stdbool.h>
#include <stdint.h>

#include "radio_management.h"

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

#endif /* MODULE_UI_UTIL_H */
