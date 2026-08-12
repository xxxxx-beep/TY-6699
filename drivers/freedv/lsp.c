/**------------------------------------------------------------------------*\

  FILE........: lsp.c
  AUTHOR......: David Rowe
  DATE CREATED: 24/2/93


  本文件包含 LPC 到 LSP 转换以及 LSP 到 LPC 转换的函数。注意 LSP
  系数并非以弧度形式表示，而是位于单位圆的 x 域上。

\*------------------------------------------------------------------------*/

/*
  版权所有 (C) 2009 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的 GNU 宽通用公共
  许可证 2.1 版的条款重新分发和/或修改它。本程序的发布是希望它对
  您有用，但不附带任何担保；甚至不附带适销性或特定用途适用性的
  默示担保。详情请参阅 GNU 通用公共许可证。

  您应当随本程序收到一份 GNU 宽通用公共许可证的副本；如果没有，
  请参见 <http://www.gnu.org/licenses/>。
*/

#include "defines.h"
#include "lsp.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/**------------------------------------------------------------------------*\

  线谱对（Line Spectrum Pairs, LSP）简介
  ------------------------------------------

  LSP 用于对 LPC 滤波器系数 {ak} 进行编码以便通过信道传输。LSP 具有
  若干优点（例如对量化噪声的敏感度较低），使其优于对 {ak} 直接进行
  量化。

  A(z) 是以 {ak} 为系数的 lpcrdr 阶多项式。

  A(z) 经过（代入运算和一些代数变换）转换为 P(z) 和 Q(z)，得到如下
  形式：

    A(z) = 0.5[P(z)(z+z^-1) + Q(z)(z-z^-1)]  (1)

  不难想象，A(z) 的复零点分布在 z 平面的各处。而 P(z) 和 Q(z) 具有
  非常漂亮的性质：它们的零点只位于单位圆上。因此，为找到这些零点，
  取测试点 z=exp(jw)，在 0 到 pi 之间的样点网格上对 P(exp(jw)) 和
  Q(exp(jw)) 求值。

  P(z) 的零点（根）恰好交替出现，这正是我们在找到根后交换多项式的
  原因。因此，求解 LSP 频率的过程本质上就是求解 5 阶多项式的根。

  P(z) 和 Q(z) 的根在 +/-w 处成对称的成对出现，故而得名线谱对
  （Line Spectrum Pairs，LSP）。

  要由 LSP 反变换回 ak，只需计算式 (1)：将一个冲激"时钟驱动"通过
  该式 lpcrdr 次，即可得到 A(z) 的冲激响应，即 {ak}。

\*------------------------------------------------------------------------*/

/**------------------------------------------------------------------------*\

  FUNCTION....: cheb_poly_eva()
  AUTHOR......: David Rowe
  DATE CREATED: 24/2/93

  本函数求切比雪夫（Chebyshev）多项式级数的值

  FIXME: 在运行时进行内存分配效率极低，应改用 MAX_P 大小的栈上
  变量替代。

\*------------------------------------------------------------------------*/


static float
cheb_poly_eva(float *coef,float x,int order)
/*  float coef[]  	待求值多项式的系数 	*/
/*  float x   		多项式求值点 	*/
/*  int order 		多项式阶数 			*/
{
    int i;
    float *t,*u,*v,sum;
    float T[(order / 2) + 1];

    /* 初始化指针 */

    t = T;                          	/* T[i-2] 			*/
    *t++ = 1.0;
    u = t--;                        	/* T[i-1] 			*/
    *u++ = x;
    v = u--;                        	/* T[i] 			*/

    /* 采用迭代方式求切比雪夫级数形式 	*/

    for(i=2;i<=order/2;i++)
	*v++ = (2*x)*(*u++) - *t++;  	/* T[i] = 2*x*T[i-1] - T[i-2]	*/

    sum=0.0;                        	/* 将累加和初始化为零 	*/
    t = T;                          	/* 复位指针 		*/

    /* 对多项式求值并返回结果 */

    for(i=0;i<=order/2;i++)
	sum+=coef[(order/2)-i]**t++;

    return sum;
}


/**------------------------------------------------------------------------*\

  FUNCTION....: lpc_to_lsp()
  AUTHOR......: David Rowe
  DATE CREATED: 24/2/93

  本函数将 LPC 系数转换为 LSP 系数。

\*------------------------------------------------------------------------*/

/**
 * @brief 将 LPC 系数转换为 LSP 频率
 * @param a LPC 系数
 * @param order LPC 系数阶数（10）
 * @param freq 以弧度为单位的 LSP 频率
 * @param nb 子区间数（4）
 * @param delta 网格间隔（0.02）
 * @return 找到的根的个数
 */

int lpc_to_lsp (float *a, int order, float *freq, int nb, float delta)
/*  float *a 		     	LPC 系数			*/
/*  int order			LPC 系数阶数（10）		*/
/*  float *freq 	      	以弧度为单位的 LSP 频率	*/
/*  int nb			子区间数（4）		*/
/*  float delta			网格间隔（0.02）		*/
{
    float psuml,psumr,psumm,temp_xr,xl,xr,xm = 0;
    float temp_psumr;
    int i,j,m,flag,k;
    float *px;                	/* 分别指向 P'(z) 与 Q'(z) 的指针	*/
    float *qx;
    float *p;
    float *q;
    float *pt;                	/* 用于 cheb_poly_eval() 的指针，
				   指向 P' 或 Q' 			*/
    int roots=0;              	/* 已找到的根的个数 	        */
    float Q[order + 1];
    float P[order + 1];

    flag = 1;
    m = order/2;            	/* P'(z) 与 Q'(z) 多项式的阶数 	*/

    /* 为多项式分配存储空间 */

    /* 求 P'(z) 与 Q'(z) 的系数，其中
      P'(z) = P(z)/(1 + z^(-1))，Q'(z) = Q(z)/(1-z^(-1)) */

    px = P;                      /* 初始化指针 */
    qx = Q;
    p = px;
    q = qx;
    *px++ = 1.0;
    *qx++ = 1.0;
    for(i=1;i<=m;i++){
	*px++ = a[i]+a[order+1-i]-*p++;
	*qx++ = a[i]-a[order+1-i]+*q++;
    }
    px = P;
    qx = Q;
    for(i=0;i<m;i++){
	*px = 2**px;
	*qx = 2**qx;
	 px++;
	 qx++;
    }
    px = P;             	/* 重新初始化指针 			*/
    qx = Q;

    /* 先在 P'(z) 多项式中搜索零点，然后交替切换到 Q'(z)。
    每找到一个零点，就在两个多项式之间交替切换 	*/

    xr = 0;             	/* 将 xr 初始化为零 		*/
    xl = 1.0;               	/* 从 xl = 1 处开始 		*/


    for(j=0;j<order;j++){
	if(j%2)            	/* 决定对 P' 还是 Q' 求值 */
	    pt = qx;
	else
	    pt = px;

	psuml = cheb_poly_eva(pt,xl,order);	/* 在 xl 处对多项式求值 	*/
	flag = 1;
	while(flag && (xr >= -1.0)){
	    xr = xl - delta ;                  	/* 区间间隔 	*/
	    psumr = cheb_poly_eva(pt,xr,order);/* poly(xl-delta_x) 	*/
	    temp_psumr = psumr;
	    temp_xr = xr;

        /* 如果没有变号，则增大 xr 并重新计算
           poly(xr)，直到发生变号为止。一旦检测到变号，就对区间
           进行二分，然后再次检查变号情况，以确定零点落在哪个
           子区间内。如果 poly(xm) 与 poly(xl) 之间没有变号，
           则将区间设为 xm 到 xr，否则将区间设为 xl 到 xr，并
           重复执行，直到根被定位在指定精度范围内  */

	    if(((psumr*psuml)<0.0) || (psumr == 0.0)){
		roots++;

		psumm=psuml;
		for(k=0;k<=nb;k++){
		    xm = (xl+xr)/2;        	/* 对区间二分 	*/
		    psumm=cheb_poly_eva(pt,xm,order);
		    if(psumm*psuml>0.){
			psuml=psumm;
			xl=xm;
		    }
		    else{
			psumr=psumm;
			xr=xm;
		    }
		}

	       /* 一旦找到零点，将初始区间重置为 xr 	*/
	       freq[j] = (xm);
	       xl = xm;
	       flag = 0;       		/* 复位标志位以便下一次搜索 	*/
	    }
	    else{
		psuml=temp_psumr;
		xl=temp_xr;
	    }
	}
    }

    /* 从 x 域转换到弧度域 */

    for(i=0; i<order; i++) {
	freq[i] = acosf(freq[i]);
    }

    return(roots);
}

/**------------------------------------------------------------------------*\

  FUNCTION....: lsp_to_lpc()
  AUTHOR......: David Rowe
  DATE CREATED: 24/2/93

  本函数将 LSP 系数转换为 LPC 系数。在 Speex 代码中我们找到了一种
  大幅简化这一过程的方法。

\*------------------------------------------------------------------------*/

/**
 * @brief 将 LSP 系数转换为 LPC 系数
 * @param lsp 以弧度为单位的 LSP 频率数组
 * @param ak LPC 系数数组
 * @param order LPC 系数阶数
 * @return void
 */

void lsp_to_lpc(float *lsp, float *ak, int order)
/*  float *freq         以弧度为单位的 LSP 频率数组    	*/
/*  float *ak 		LPC 系数数组 			*/
/*  int order     	LPC 系数阶数 			*/


{
    int i,j;
    float xout1,xout2,xin1,xin2;
    float *pw,*n1,*n2,*n3,*n4 = 0;
    float freq[order];
    float Wp[(order * 4) + 2];

    /* 从弧度域转换到 x=cos(w) 域 */

    for(i=0; i<order; i++)
	freq[i] = cosf(lsp[i]);

    pw = Wp;

    /* 初始化数组内容 */

    for(i=0;i<=4*(order/2)+1;i++){       	/* 将缓冲区内容置 0 */
	*pw++ = 0.0;
    }

    /* 设置指针 */

    pw = Wp;
    xin1 = 1.0;
    xin2 = 1.0;

    /* 通过将形如 1 - 2xz(-1) + z(-2) 的二阶多项式级联来重建
      P(z) 和 Q(z)，其中 x 为 LSP 系数 */

    for(j=0;j<=order;j++){
	for(i=0;i<(order/2);i++){
	    n1 = pw+(i*4);
	    n2 = n1 + 1;
	    n3 = n2 + 1;
	    n4 = n3 + 1;
	    xout1 = xin1 - 2*(freq[2*i]) * *n1 + *n2;
	    xout2 = xin2 - 2*(freq[2*i+1]) * *n3 + *n4;
	    *n2 = *n1;
	    *n4 = *n3;
	    *n1 = xin1;
	    *n3 = xin2;
	    xin1 = xout1;
	    xin2 = xout2;
	}
	xout1 = xin1 + *(n4+1);
	xout2 = xin2 - *(n4+2);
	ak[j] = (xout1 + xout2)*0.5;
	*(n4+1) = xin1;
	*(n4+2) = xin2;

	xin1 = 0.0;
	xin2 = 0.0;
    }
}

