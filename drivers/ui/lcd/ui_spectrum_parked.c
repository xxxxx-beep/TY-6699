/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file ui_spectrum_parked.c
 * @brief 只保留全局 `sd`(旧频谱引擎的显示状态)。
 *
 * 菜单配置表、audio_driver、控制层仍会取它的字段地址,所以符号不能消失。
 * 旧引擎本体在 drivers/ui/legacy/ui_spectrum_legacy.c,不进构建;
 * 新界面的频谱数据来自 ui_spectrum_src.c,与 sd 无关。
 */

#include "ui_spectrum.h"


/** 旧频谱引擎的显示状态。新界面不读它,但一些菜单项和音频驱动仍持有它的字段地址。 */
SpectrumDisplay __MCHF_SPECIALMEM sd;
