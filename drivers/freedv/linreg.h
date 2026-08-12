/*---------------------------------------------------------------------------*\

  FILE........: linreg.h
  AUTHOR......: David Rowe
  DATE CREATED: April 2015

  线性回归 C 模块

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2015 David Rowe

  版权所有。

  本程序是自由软件；您可以按照自由软件基金会发布的 GNU 宽通用
  公共许可证 2.1 版的条款重新分发和/或修改它。本程序的分发是希望
  它能有用，但没有任何担保；甚至没有对适销性或特定用途适用性的
  默示担保。有关更多详细信息，请参阅 GNU 通用公共许可证。

  您应该已经随本程序收到了一份 GNU 宽通用公共许可证的副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#ifndef __LINREG__
#define __LINREG__

#include "comp.h"

/** @brief 对复数 y 值关于实数 x 值进行最小二乘线性回归
 *
 * @param m 输出：拟合直线的斜率（复数）
 * @param b 输出：拟合直线的截距（复数）
 * @param x 自变量采样数组
 * @param y 因变量采样数组（复数）
 * @param n 采样点数
 */
void linreg(COMP *m, COMP *b, float x[], COMP y[], int n);

#endif
