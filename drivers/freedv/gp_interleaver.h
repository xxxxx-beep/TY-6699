/*---------------------------------------------------------------------------*\

  文件........: gp_interleaver.h
  作者........: David Rowe
  创建日期....: 2018 年 4 月

  Gold 素数交织器。这是我对 Xie 等人在《良好代数交织器的分析与设计》中公式（5）的解读与实现。

  另请参见 octave/gp_interleaver.m

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2018 David Rowe

  保留所有权利。
  
  本程序是自由软件：您可以依据自由软件基金会发布的 GNU Lesser General Public
  License 版本 2.1 或（由您选择）更高版本的条款重新发布和/或修改本程序。
  本程序发布的目的是希望它有用，但不提供任何保证；甚至不保证其适销性或适用于
  特定用途。详情请参阅 GNU Lesser General Public License。

  您应已随本程序收到 GNU Lesser General Public License 的副本；如果没有，请参见
  <http://www.gnu.org/licenses/>。
*/

#ifndef __GP_INTERLEAVER__
#define __GP_INTERLEAVER__

#include "comp.h"

/**
 * @brief 对复数帧执行 Gold 素数交织。
 * @param interleaved_frame 用于存放交织后帧的数组。
 * @param frame 待交织的输入帧数组。
 * @param Nbits 帧中的比特数。
 */
void gp_interleave_comp(COMP interleaved_frame[], COMP frame[], int Nbits);
/**
 * @brief 对复数帧执行 Gold 素数去交织。
 * @param frame 用于存放去交织后帧的数组。
 * @param interleaved_frame 待去交织的输入帧数组。
 * @param Nbits 帧中的比特数。
 */
void gp_deinterleave_comp(COMP frame[], COMP interleaved_frame[], int Nbits);
/**
 * @brief 对浮点帧执行 Gold 素数交织。
 * @param frame 待交织的输入帧数组。
 * @param interleaved_frame 用于存放交织后帧的数组。
 * @param Nbits 帧中的比特数。
 */
void gp_interleave_float(float frame[], float interleaved_frame[], int Nbits);
/**
 * @brief 对浮点帧执行 Gold 素数去交织。
 * @param interleaved_frame 待去交织的输入帧数组。
 * @param frame 用于存放去交织后帧的数组。
 * @param Nbits 帧中的比特数。
 */
void gp_deinterleave_float(float interleaved_frame[], float frame[], int Nbits);

#endif
