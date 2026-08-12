/*---------------------------------------------------------------------------*\

  文件名称: machdep.h
  作    者: David Rowe
  创建日期: 2013 年 5 月 2 日

  与机器架构相关的函数，例如需要访问时钟计数寄存器的性能剖析功能。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2013 David Rowe

  All rights reserved.

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU Lesser General Public License version 2.1, as
  published by the Free Software Foundation.  This program is
  distributed in the hope that it will be useful, but WITHOUT ANY
  WARRANTY; without even the implied warranty of MERCHANTABILITY or
  FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public
  License for more details.

  You should have received a copy of the GNU Lesser General Public License
  along with this program; if not, see <http://www.gnu.org/licenses/>.
*/

#ifndef __MACHDEP__
#define __MACHDEP__

/* 使用 PROFILE 宏时才启用性能剖析相关宏定义 */
#ifdef PROFILE
#define PROFILE_VAR(...) unsigned int __VA_ARGS__
#define PROFILE_SAMPLE(timestamp) timestamp = machdep_profile_sample()
#define PROFILE_SAMPLE_AND_LOG(timestamp, prev_timestamp, label) \
    timestamp = machdep_profile_sample_and_log(prev_timestamp, label)
#define PROFILE_SAMPLE_AND_LOG2(prev_timestamp, label) \
    machdep_profile_sample_and_log(prev_timestamp, label)
#else
#define PROFILE_VAR(...)
#define PROFILE_SAMPLE(timestamp)
#define PROFILE_SAMPLE_AND_LOG(timestamp, prev_timestamp, label)
#define PROFILE_SAMPLE_AND_LOG2(prev_timestamp, label)
#endif

/**
 * @brief 初始化机器相关的性能剖析模块（时钟计数器等）。
 */
void         machdep_profile_init(void);
/**
 * @brief 重置性能剖析模块，清空已记录的采样数据。
 */
void         machdep_profile_reset(void);
/**
 * @brief 读取当前性能剖析时间戳（时钟计数器值）。
 * @return 当前时钟计数器的采样值
 */
unsigned int machdep_profile_sample(void);
/**
 * @brief 读取当前时间戳并记录与上一时刻之间的耗时。
 * @param start  起始时间戳
 * @param s      该段耗时的文字标签（用于日志输出）
 * @return       当前时间戳（可作为下一段的起始）
 */
unsigned int machdep_profile_sample_and_log(unsigned int start, char s[]);
/**
 * @brief 打印所有已记录的性能剖析采样结果。
 */
void         machdep_profile_print_logged_samples(void);

#endif
