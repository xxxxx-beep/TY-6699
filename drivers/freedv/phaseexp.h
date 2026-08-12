/*---------------------------------------------------------------------------*\

  FILE........: phaseexp.h
  AUTHOR......: David Rowe
  DATE CREATED: June 2012

  用于相位量化、建模与合成的实验性函数。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2012 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的 GNU 宽通用
  公共许可证 2.1 版的条款重新分发和/或修改本程序。本程序的发布
  是希望它会有用，但不作任何担保；甚至不隐含对适销性或特定用途
  适用性的担保。详情请参阅 GNU 通用公共许可证。

  您应当随本程序收到一份 GNU 宽通用公共许可证的副本；
  如果没有，请见 <http://www.gnu.org/licenses/>。
*/

#ifndef __PHASEEXP__
#define __PHASEEXP__

#include "kiss_fft.h"

struct PEXP;

/**
 *  @brief 创建相位实验模块的状态对象。
 *
 *  @return 成功时返回指向 struct PEXP 的指针
 */
struct PEXP * phase_experiment_create(void);

/**
 *  @brief 销毁相位实验模块的状态对象。
 *
 *  @param pexp  phase_experiment_create 返回的状态对象
 *  @return void
 */
void phase_experiment_destroy(struct PEXP *pexp);

/**
 *  @brief 执行相位量化、建模与合成的实验性处理。
 *
 *  @param pexp  相位实验模块的状态对象
 *  @param model 正弦模型参数
 *  @param arg   指定实验模式的参数字符串
 *  @return void
 */
void phase_experiment(struct PEXP *pexp, MODEL *model, char *arg);

#endif
