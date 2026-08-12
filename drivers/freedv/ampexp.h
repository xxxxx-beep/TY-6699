/*---------------------------------------------------------------------------*\

  FILE........: ampexp.h
  AUTHOR......: David Rowe
  DATE CREATED: & August 2012

  用于幅度量化实验的函数。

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

#ifndef __AMPEXP__
#define __AMPEXP__

#include "defines.h"

struct AEXP;

/**
 * @brief 创建幅度量化实验状态对象
 * @return 指向新创建的幅度实验状态结构的指针
 */
struct AEXP *amp_experiment_create(void);

/**
 * @brief 销毁幅度量化实验状态对象并释放资源
 * @param aexp 由 amp_experiment_create() 创建的状态指针
 */
void amp_experiment_destroy(struct AEXP *aexp);

/**
 * @brief 对谐波模型的幅度执行一次量化实验处理
 * @param aexp 幅度实验状态指针
 * @param model 当前帧的正弦谐波模型参数
 * @param arg 实验控制参数字符串
 */
void amp_experiment(struct AEXP *aexp, MODEL *model, char *arg);

#endif
