/*---------------------------------------------------------------------------*\

  FILE........: linreg.c
  AUTHOR......: David Rowe
  DATE CREATED: April 2015

  基于以下内容的线性回归 C 模块：

    http://stackoverflow.com/questions/5083465/fast-efficient-least-squares-fit-algorithm-in-c

  用法：

    $ gcc linreg.c -o linreg -D__UNITTEST__ -Wall
    $ ./linreg

    然后将 yfit 结果与 octave/tlinreg.m 进行比较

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

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "linreg.h"
#include "comp_prim.h"


/** @brief 对复数 y 值关于实数 x 值进行最小二乘线性回归
 *
 * @param m 输出：拟合直线的斜率（复数）
 * @param b 输出：拟合直线的截距（复数）
 * @param x 自变量采样数组
 * @param y 因变量采样数组（复数）
 * @param n 采样点数
 */
void linreg(COMP *m, COMP *b, float x[], COMP y[], int n)
{
    float  sumx  = 0.0;         /* x 的和            */
    float  sumx2 = 0.0;         /* x^2 的和          */
    COMP   sumxy = {0.0,0.0};   /* x * y 的和        */
    COMP   sumy  = {0.0,0.0};   /* y 的和            */
    COMP   sumy2 = {0.0,0.0};   /* y**2 的和         */
    float  denom;
    COMP   zero;
    int    i;

    for (i=0; i<n; i++) {
        sumx  += x[i];
        sumx2 += x[i]*x[i];
        sumxy = cadd(sumxy, fcmult(x[i], y[i]));
        sumy  = cadd(sumy, y[i]);
        sumy2 = cadd(sumy2, cmult(y[i],y[i]));
    }

  denom = (n * sumx2 - sumx*sumx);

  if (denom == 0) {
      /* 奇异矩阵，无法求解该问题 */
      zero.real = 0.0; zero.imag = 0.0;
      *m = zero;
      *b = zero;
  } else {
      *m = fcmult(1.0/denom, cadd(fcmult(n, sumxy), cneg(fcmult(sumx,sumy))));
      *b = fcmult(1.0/denom, cadd(fcmult(sumx2,sumy), cneg(fcmult(sumx, sumxy))));
  }
}


#ifdef __UNITTEST__


static float x[] = {1, 2, 7, 8};

static COMP  y[] = {
  {-0.70702,  0.70708},
  {-0.77314,  0.63442},
  {-0.98083,  0.19511},
  {-0.99508,  0.09799}
};


int main(void) {
    float  x1;
    COMP   m,b,yfit;

    linreg(&m, &b, x, y, sizeof(x)/sizeof(float));

    for (x1=1; x1<=8; x1++) {
        yfit = cadd(fcmult(x1, m),b);
        printf("%f %f\n", yfit.real, yfit.imag);
    }

    return 0;
}

#endif
