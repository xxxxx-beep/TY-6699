/*---------------------------------------------------------------------------*\

  文件名称：modem_probe.h
  作者......: Brady O'Brien
  创建日期：2016年1月9日

  用于在开发过程中方便地从调制解调器提取调试轨迹的库

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2016 David Rowe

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

#ifndef __MODEMPROBE_H
#define __MODEMPROBE_H
#include <stdint.h>
#include <stdlib.h>
#include <complex.h>
#include "comp.h"

#ifdef MODEMPROBE_ENABLE

/* 内部函数 */

/** @brief 初始化调制解调器探测库（内部实现）
 * @param modname 被测调制解调器的名称
 * @param runname 数据输出文件的名称/路径
 */
void modem_probe_init_int(char *modname, char *runname);

/** @brief 关闭调制解调器探测库并清理资源（内部实现）
 */
void modem_probe_close_int(void);

/** @brief 保存整数样本到命名轨迹（内部实现）
 * @param tracename 目标轨迹名称
 * @param samp 整数样本数组
 * @param cnt 要保存的样本数量
 */
void modem_probe_samp_i_int(char * tracename,int samp[],size_t cnt);

/** @brief 保存浮点样本到命名轨迹（内部实现）
 * @param tracename 目标轨迹名称
 * @param samp 浮点样本数组
 * @param cnt 要保存的样本数量
 */
void modem_probe_samp_f_int(char * tracename,float samp[],size_t cnt);

/** @brief 保存复样本到命名轨迹（内部实现）
 * @param tracename 目标轨迹名称
 * @param samp 复样本数组
 * @param cnt 要保存的样本数量
 */
void modem_probe_samp_c_int(char * tracename,COMP samp[],size_t cnt);


/** @brief 初始化探测库
 * @param modname 被测调制解调器的名称
 * @param runname 数据输出文件的名称/路径
 */
static inline void modem_probe_init(char *modname,char *runname){
        modem_probe_init_int(modname,runname);
}


/** @brief 将轨迹数据写入文件并清理资源
 */
static inline void modem_probe_close(){
        modem_probe_close_int(void);
}


/** @brief 保存若干整数样本到命名轨迹
 * @param tracename 目标轨迹名称
 * @param samp 整数样本数组
 * @param cnt 要保存的样本数量
 */
static inline void modem_probe_samp_i(char *tracename,int samp[],size_t cnt){
        modem_probe_samp_i_int(tracename,samp,cnt);
}


/** @brief 保存若干浮点样本到命名轨迹
 * @param tracename 目标轨迹名称
 * @param samp 浮点样本数组
 * @param cnt 要保存的样本数量
 */
static inline void modem_probe_samp_f(char *tracename,float samp[],size_t cnt){
        modem_probe_samp_f_int(tracename,samp,cnt);
}       


/** @brief 保存若干复样本到命名轨迹
 * @param tracename 目标轨迹名称
 * @param samp 复样本数组
 * @param cnt 要保存的样本数量
 */
static inline void modem_probe_samp_c(char *tracename,COMP samp[],size_t cnt){
        modem_probe_samp_c_int(tracename,samp,cnt);
}


/** @brief 保存若干复数浮点样本到命名轨迹
 * @param tracename 目标轨迹名称
 * @param samp 复数浮点样本数组
 * @param cnt 要保存的样本数量
 */
static inline void modem_probe_samp_cft(char *tracename,complex float samp[],size_t cnt){
        modem_probe_samp_c_int(tracename,(COMP*)samp,cnt);
}

#else

/** @brief 初始化探测库（禁用模式下为空操作）
 * @param modname 被测调制解调器的名称（未使用）
 * @param runname 数据输出文件的名称/路径（未使用）
 */
static inline void modem_probe_init(char *modname,char *runname){
        return;
}

/** @brief 关闭探测库（禁用模式下为空操作）
 */
static inline void modem_probe_close(){
        return;
}

/** @brief 保存整数样本到命名轨迹（禁用模式下为空操作）
 * @param name 目标轨迹名称（未使用）
 * @param samp 整数样本数组（未使用）
 * @param sampcnt 要保存的样本数量（未使用）
 */
static inline void modem_probe_samp_i(char *name,int samp[],size_t sampcnt){
        return;
}

/** @brief 保存浮点样本到命名轨迹（禁用模式下为空操作）
 * @param name 目标轨迹名称（未使用）
 * @param samp 浮点样本数组（未使用）
 * @param cnt 要保存的样本数量（未使用）
 */
static inline void modem_probe_samp_f(char *name,float samp[],size_t cnt){
        return;
}

/** @brief 保存复样本到命名轨迹（禁用模式下为空操作）
 * @param name 目标轨迹名称（未使用）
 * @param samp 复样本数组（未使用）
 * @param cnt 要保存的样本数量（未使用）
 */
static inline void modem_probe_samp_c(char *name,COMP samp[],size_t cnt){
        return;
}

/** @brief 保存复数浮点样本到命名轨迹（禁用模式下为空操作）
 * @param name 目标轨迹名称（未使用）
 * @param samp 复数浮点样本数组（未使用）
 * @param cnt 要保存的样本数量（未使用）
 */
static inline void modem_probe_samp_cft(char *name,complex float samp[],size_t cnt){
        return;
}

#endif

#endif
