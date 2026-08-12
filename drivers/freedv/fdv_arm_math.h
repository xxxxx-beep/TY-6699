/*---------------------------------------------------------------------------*\

  FILE........: fdv_arm_math.h
  AUTHOR......: David Rowe
  DATE CREATED: Feb 13 2019

  集中提供对 ARM CORTEX M 专用数学函数的访问，
  通过定义 FDV_ARM_MATH 宏启用

\*---------------------------------------------------------------------------*/

/*
  版权所有 (C) 2012 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  分发本程序是希望它有用，但没有任何担保；甚至没有对
  适销性或特定用途适用性的默示担保。有关更多详细信息，
  请参阅 GNU 通用公共许可证。

  您应该已随本程序收到一份 GNU 宽通用公共许可证副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#ifndef __FDV_ARM_MATH__
#define __FDV_ARM_MATH__

#ifdef FDV_ARM_MATH
    #include "arm_const_structs.h"
    #define SINF(a) arm_sin_f32(a)
    #define COSF(a) arm_cos_f32(a)
#else
    #define SINF(a) sinf(a)
    #define COSF(a) cosf(a)
#endif

#endif
