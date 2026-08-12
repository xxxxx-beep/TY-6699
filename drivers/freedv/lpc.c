/**------------------------------------------------------------------------*\

  FILE........: lpc.c
  AUTHOR......: David Rowe
  DATE CREATED: 30 Sep 1990 (!)

  用 C 语言编写的线性预测（Linear Prediction）函数。

\*------------------------------------------------------------------------*/

/*
  版权所有 (C) 2009-2012 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的 GNU 宽通用公共
  许可证 2.1 版的条款重新分发和/或修改它。本程序的发布是希望它对
  您有用，但不附带任何担保；甚至不附带适销性或特定用途适用性的
  默示担保。详情请参阅 GNU 通用公共许可证。

  您应当随本程序收到一份 GNU 宽通用公共许可证的副本；如果没有，
  请参见 <http://www.gnu.org/licenses/>。
*/

#define LPC_MAX_N 512		/* 帧内最大样点数 */
#define PI 3.141592654		/* 数学常数 */

#define ALPHA 1.0
#define BETA  0.94

#include <assert.h>
#include <math.h>
#include "defines.h"
#include "lpc.h"

/**------------------------------------------------------------------------*\

  pre_emp()

  对一帧语音样点进行预加重（零点靠近 0 Hz 的高通滤波）。有助于
  减小 LPC 频谱的动态范围，使低能量共振峰获得更大权重，从而得到
  更好的匹配效果。

  该操作应与输出语音的去加重相平衡。

\*------------------------------------------------------------------------*/

/**
 * @brief 对一帧语音样点进行预加重处理
 * @param Sn_pre 输出语音样点帧
 * @param Sn 输入语音样点帧
 * @param mem Sn[-1] 单样点存储器
 * @param Nsam 使用的语音样点数
 * @return void
 */

void pre_emp(
  float  Sn_pre[], /* 输出语音样点帧 */
  float  Sn[],	   /* 输入语音样点帧 */
  float *mem,      /* Sn[-1] 单样点存储器 */
  int   Nsam	   /* 使用的语音样点数 */
)
{
    int   i;

    for(i=0; i<Nsam; i++) {
	Sn_pre[i] = Sn[i] - ALPHA * mem[0];
	mem[0] = Sn[i];
    }

}


/**------------------------------------------------------------------------*\

  de_emp()

  去加重滤波器（极点靠近 0 Hz 的低通滤波器）。

\*------------------------------------------------------------------------*/

/**
 * @brief 对一帧语音样点进行去加重处理
 * @param Sn_de 输出语音样点帧
 * @param Sn 输入语音样点帧
 * @param mem Sn[-1] 单样点存储器
 * @param Nsam 使用的语音样点数
 * @return void
 */

void de_emp(
  float  Sn_de[],  /* 输出语音样点帧 */
  float  Sn[],	   /* 输入语音样点帧 */
  float *mem,      /* Sn[-1] 单样点存储器 */
  int    Nsam	   /* 使用的语音样点数 */
)
{
    int   i;

    for(i=0; i<Nsam; i++) {
	Sn_de[i] = Sn[i] + BETA * mem[0];
	mem[0] = Sn_de[i];
    }

}


/**------------------------------------------------------------------------*\

  hanning_window()

  对一帧语音样点施加汉宁窗（Hanning window）。

\*------------------------------------------------------------------------*/

/**
 * @brief 对一帧语音样点施加汉宁窗
 * @param Sn 输入语音样点帧
 * @param Wn 输出加窗样点帧
 * @param Nsam 样点数
 * @return void
 */

void hanning_window(
  float Sn[],	/* 输入语音样点帧 */
  float Wn[],	/* 输出加窗样点帧 */
  int Nsam	/* 样点数 */
)
{
  int i;	/* 循环变量 */

  for(i=0; i<Nsam; i++)
    Wn[i] = Sn[i]*(0.5 - 0.5*cosf(2*PI*(float)i/(Nsam-1)));
}

/**------------------------------------------------------------------------*\

  autocorrelate()

  求窗化语音样点数组 Sn[] 的前 P 个自相关值。

\*------------------------------------------------------------------------*/

/**
 * @brief 计算窗化语音样点的前 order+1 个自相关系数
 * @param Sn 一帧 Nsam 个窗化语音样点
 * @param Rn P+1 个自相关系数数组
 * @param Nsam 使用的窗化样点数
 * @param order LPC 分析阶数
 * @return void
 */

void autocorrelate(
  float Sn[],	/* 一帧 Nsam 个窗化语音样点 */
  float Rn[],	/* P+1 个自相关系数数组 */
  int Nsam,	/* 使用的窗化样点数 */
  int order	/* LPC 分析阶数 */
)
{
  int i,j;	/* 循环变量 */

  for(j=0; j<order+1; j++) {
    Rn[j] = 0.0;
    for(i=0; i<Nsam-j; i++)
      Rn[j] += Sn[i]*Sn[i+j];
  }
}

/**------------------------------------------------------------------------*\

  levinson_durbin()

  给定 order+1 个自相关系数，求 order 个线性预测系数（LPC），
  其中 order 为 LPC 全极点模型的阶数。采用 Levinson-Durbin 算法，
  该算法描述于：

    J. Makhoul
    "Linear prediction, a tutorial review"
    Proceedings of the IEEE
    Vol-63, No. 4, April 1975

\*------------------------------------------------------------------------*/

/**
 * @brief 使用 Levinson-Durbin 算法由自相关系数求解 LPC 系数
 * @param R order+1 个自相关系数
 * @param lpcs order+1 个 LPC 系数
 * @param order LPC 分析阶数
 * @return void
 */

void levinson_durbin(
  float R[],		/* order+1 个自相关系数 */
  float lpcs[],		/* order+1 个 LPC 系数 */
  int order		/* LPC 分析阶数 */
)
{
  float a[order+1][order+1];
  float sum, e, k;
  int i,j;				/* 循环变量 */

  e = R[0];				/* Makhoul 文献中的公式 38a */

  for(i=1; i<=order; i++) {
    sum = 0.0;
    for(j=1; j<=i-1; j++)
      sum += a[i-1][j]*R[i-j];
    k = -1.0*(R[i] + sum)/e;		/* Makhoul 文献中的公式 38b */
    if (fabsf(k) > 1.0)
      k = 0.0;

    a[i][i] = k;

    for(j=1; j<=i-1; j++)
      a[i][j] = a[i-1][j] + k*a[i-1][i-j];	/* Makhoul 文献中的公式 38c */

    e *= (1-k*k);				/* Makhoul 文献中的公式 38d */
  }

  for(i=1; i<=order; i++)
    lpcs[i] = a[order][i];
  lpcs[0] = 1.0;
}

/**------------------------------------------------------------------------*\

  inverse_filter()

  逆滤波器 A(z)。由输入样点数组和线性预测系数产生残差样点数组。

  滤波器存储器保存在输入数组的前 order 个样点中。

\*------------------------------------------------------------------------*/

/**
 * @brief 逆滤波，由输入样点和 LPC 系数生成残差信号
 * @param Sn Nsam 个输入样点
 * @param a 本帧样点的 LPC 系数
 * @param Nsam 样点数
 * @param res Nsam 个残差样点
 * @param order LPC 阶数
 * @return void
 */

void inverse_filter(
  float Sn[],	/* Nsam 个输入样点 */
  float a[],	/* 本帧样点的 LPC 系数 */
  int Nsam,	/* 样点数 */
  float res[],	/* Nsam 个残差样点 */
  int order	/* LPC 阶数 */
)
{
  int i,j;	/* 循环变量 */

  for(i=0; i<Nsam; i++) {
    res[i] = 0.0;
    for(j=0; j<=order; j++)
      res[i] += Sn[i-j]*a[j];
  }
}

/**------------------------------------------------------------------------*\

 synthesis_filter()

 语音合成滤波器 1/A(z) 的 C 语言版本。给定残差或激励样点数组以及
 线性预测滤波系数，本函数将产生语音样点数组。此滤波器结构为 IIR。

 合成滤波器同样具有存储器，其处理方式与逆滤波器相同（见上文
 inverse_filter() 的注释）。区别在于：合成滤波器的存储器保存于
 输出数组中，而逆滤波器的存储器保存于输入数组中。

 注意：调用函数必须负责更新滤波器存储器。

\*------------------------------------------------------------------------*/

/**
 * @brief 语音合成滤波器，由激励信号和 LPC 系数重建语音
 * @param res Nsam 个输入残差（激励）样点
 * @param a 本帧语音样点的 LPC 系数
 * @param Nsam 语音样点数
 * @param order LPC 阶数
 * @param Sn_ Nsam 个输出的合成语音样点
 * @return void
 */

void synthesis_filter(
  float res[],	/* Nsam 个输入残差（激励）样点 */
  float a[],	/* 本帧语音样点的 LPC 系数 */
  int Nsam,	/* 语音样点数 */
  int order,	/* LPC 阶数 */
  float Sn_[]	/* Nsam 个输出的合成语音样点 */
)
{
  int i,j;	/* 循环变量 */

  /* 滤波 Nsam 个样点 */

  for(i=0; i<Nsam; i++) {
    Sn_[i] = res[i]*a[0];
    for(j=1; j<=order; j++)
      Sn_[i] -= Sn_[i-j]*a[j];
  }
}

/**------------------------------------------------------------------------*\

  find_aks()

  本函数取一帧样点，并求出该帧样点的线性预测系数。

\*------------------------------------------------------------------------*/

/**
 * @brief 对一帧语音样点进行完整的 LPC 分析（加窗、自相关、
 *        Levinson-Durbin），求出线性预测系数
 * @param Sn Nsam 个样点，其前 order 个样点为滤波器存储器
 * @param a order+1 个 LPC 系数，首个系数为 1.0
 * @param Nsam 输入语音样点数
 * @param order LPC 分析阶数
 * @param E 残差能量
 * @return void
 */

void find_aks(
  float Sn[],	/* Nsam 个样点，其前 order 个样点为存储器 */
  float a[],	/* order+1 个 LPC 系数，首系数为 1.0 */
  int Nsam,	/* 输入语音样点数 */
  int order,	/* LPC 分析阶数 */
  float *E	/* 残差能量 */
)
{
  float Wn[LPC_MAX_N];	/* Nsam 个语音样点的加窗帧 */
  float R[order+1];	/* Sn[] 的 order+1 个自相关值 */
  int i;

  assert(Nsam < LPC_MAX_N);

  hanning_window(Sn,Wn,Nsam);
  autocorrelate(Wn,R,Nsam,order);
  levinson_durbin(R,a,order);

  *E = 0.0;
  for(i=0; i<=order; i++)
    *E += a[i]*R[i];
  if (*E < 0.0)
    *E = 1E-12;
}

/**------------------------------------------------------------------------*\

  weight()

  对 LPC 系数向量进行加权处理。

\*------------------------------------------------------------------------*/

/**
 * @brief 对 LPC 系数向量进行带宽扩展加权
 * @param ak order+1 个 LPC 系数向量
 * @param gamma 加权因子
 * @param order LPC 系数个数（不含首位的 1.0）
 * @param akw 加权后的 order+1 个 LPC 系数向量
 * @return void
 */

void weight(
  float ak[],	/* order+1 个 LPC 系数向量 */
  float gamma,	/* 加权因子 */
  int order,	/* LPC 个数（不含首位的 1.0） */
  float akw[]	/* 加权后的 order+1 个 LPC 系数向量 */
)
{
  int i;

  for(i=1; i<=order; i++)
    akw[i] = ak[i]*powf(gamma,(float)i);
}

