/*---------------------------------------------------------------------------*\

  FILE........: dct2.h
  AUTHOR......: Phil Ayres
  DATE CREATED: July 2017

 * 基于 Codec 2 现有 FFT 实现的 DCT（离散余弦变换）函数
 * 
\*---------------------------------------------------------------------------*/

/*
  Copyright David Rowe 2017

  版权所有。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  本程序的分发是希望它对您有用，但没有任何担保；
  甚至没有对适销性或特定用途适用性的默示担保。
  有关更多详细信息，请参阅 GNU 通用公共许可证。

  您应当已随本程序收到一份 GNU 宽通用公共许可证的副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。

 */

#ifndef DCT2_H
#define	DCT2_H

#include "codec2_fft.h"
#include "comp.h"
#include "comp_prim.h"

typedef codec2_fftr_cfg codec2_dct_cfg;

/**
 * @brief 一维 DCT（离散余弦变换），仅处理并返回结果的实数分量
 * @param cfg DCT 配置（由 dct_config() 创建）
 * @param N 输入/输出序列的长度
 * @param y 输入数据数组
 * @param res 输出结果数组（存放 DCT 系数）
 */
void dct(codec2_dct_cfg cfg, const int N, float y[], float res[]);
/**
 * @brief 二维 DCT，仅使用并返回实数分量
 * @param cfg_m 行方向（长度 M）的 DCT 配置（由 dct_config() 创建）
 * @param cfg_n 列方向（长度 N）的 DCT 配置（由 dct_config() 创建）
 * @param M 矩阵的行数
 * @param N 矩阵的列数
 * @param y 输入二维数据矩阵
 * @param res 输出二维结果矩阵（存放 DCT 系数）
 */
void dct2(codec2_dct_cfg cfg_m, codec2_dct_cfg cfg_n, const int M, const int N, float y[M][N], float res[M][N]);
/**
 * @brief 一维 IDCT（离散余弦逆变换）
 * @param cfg IDCT 配置（由 idct_config() 创建）
 * @param N 输入/输出序列的长度
 * @param a 输入数据数组（DCT 系数）
 * @param res 输出结果数组
 */
void idct(codec2_dct_cfg cfg, const int N, float a[N], float res[N]);
/**
 * @brief 二维 IDCT（离散余弦逆变换）
 * @param cfg_m 行方向（长度 M）的 IDCT 配置（由 idct_config() 创建）
 * @param cfg_n 列方向（长度 N）的 IDCT 配置（由 idct_config() 创建）
 * @param M 矩阵的行数
 * @param N 矩阵的列数
 * @param y 输入二维数据矩阵（DCT 系数）
 * @param res 输出二维结果矩阵
 */
void idct2(codec2_dct_cfg cfg_m, codec2_dct_cfg cfg_n, int M, int N, float y[M][N], float res[M][N]);
/**
 * @brief 创建正向 DCT 配置
 * @param P 后续 DCT/DCT2 调用所需的参数个数
 * @return DCT 配置句柄，须作为后续调用的第一个参数传入
 */
codec2_dct_cfg dct_config(int P);
/**
 * @brief 创建逆向 DCT（IDCT）配置
 * @param P 后续 IDCT/IDCT2 调用所需的参数个数
 * @return IDCT 配置句柄，须作为后续调用的第一个参数传入
 */
codec2_dct_cfg idct_config(int P);
/**
 * @brief 释放此前由 dct_config() 或 idct_config() 分配的配置内存
 * @param cfg 待释放的 DCT 配置句柄
 */
void dct_cfg_free(codec2_dct_cfg cfg);

#endif	/* DCT2_H */

