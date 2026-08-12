/*---------------------------------------------------------------------------*\

  FILE........: interp.c
  AUTHOR......: David Rowe
  DATE CREATED: 9/10/09

  将 20ms 帧内插为 10ms 帧。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2009 David Rowe

  版权所有。

  本程序是自由软件；您可以按照自由软件基金会发布的 GNU 宽通用
  公共许可证 2.1 版的条款重新分发和/或修改它。本程序的分发是希望
  它能有用，但没有任何担保；甚至没有对适销性或特定用途适用性的
  默示担保。有关更多详细信息，请参阅 GNU 通用公共许可证。

  您应该已经随本程序收到了一份 GNU 宽通用公共许可证的副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#include <assert.h>
#include <math.h>
#include <string.h>
#include <stdio.h>

#include "defines.h"
#include "interp.h"
#include "lsp.h"
#include "quantise.h"

float sample_log_amp(MODEL *model, float w);

#if 0
/*---------------------------------------------------------------------------*\

  FUNCTION....: interp()
  AUTHOR......: David Rowe
  DATE CREATED: 22/8/10

  给定两个由模型参数描述的、相隔 20ms 的帧，确定它们之间 10ms
  帧的模型参数。假设中间（被插值的）帧的清浊音已知。输出为
  被插值帧的幅度和 Wo。

  该版本可以在两个具有不同 Wo 和 L 的帧之间对幅度进行内插。

  该版本采用对数线性内插，但听音测试表明它会在背景噪声中产生
  问题，例如 hts2a 和 mmt1。使用该函数时（--dec 模式），背景噪声
  似乎受到幅度调制，并且变得更响。下面的 interp_lsp() 函数
  似乎做得更好。

\*---------------------------------------------------------------------------*/

/** @brief 在两个相隔 20ms 的帧之间对 10ms 中间帧的模型参数进行内插
 *
 * @param interp 输出：内插得到的模型参数
 * @param prev 前一帧的模型参数
 * @param next 后一帧的模型参数
 * @param Wo_min 最小基频
 */
void interpolate(
  MODEL *interp,    /* 内插得到的模型参数                          */
  MODEL *prev,      /* 前一帧的模型参数                              */
  MODEL *next,      /* 后一帧的模型参数                              */
  float Wo_min 
)
{
    int   l;
    float w,log_amp;

    /* Wo 取决于本帧及相邻帧的清浊音 */

    if (interp->voiced) {
	if (prev->voiced && next->voiced)
	    interp->Wo = (prev->Wo + next->Wo)/2.0;
	if (!prev->voiced && next->voiced)
	    interp->Wo = next->Wo;
	if (prev->voiced && !next->voiced)
	    interp->Wo = prev->Wo;
    }
    else {
	interp->Wo = Wo_min;
    }
    interp->L = PI/interp->Wo;

    /* 使用对数域中的线性内插对内插幅度 */

    for(l=1; l<=interp->L; l++) {
	w = l*interp->Wo;
	log_amp = (sample_log_amp(prev, w) + sample_log_amp(next, w))/2.0;
	interp->A[l] = powf(10.0, log_amp);
    }
}
#endif

/*---------------------------------------------------------------------------*\

  FUNCTION....: sample_log_amp()
  AUTHOR......: David Rowe
  DATE CREATED: 22/8/10

  在任意频率 w 处对幅度包络进行采样。使用对数域中的线性内插
  在各谐波幅度之间进行采样。

\*---------------------------------------------------------------------------*/

/** @brief 在任意频率处对幅度包络进行采样（对数域线性内插）
 *
 * @param model 模型参数
 * @param w 频率（弧度）
 * @return 该频率处的对数幅度
 */
float sample_log_amp(MODEL *model, float w)
{
    int   m;
    float f, log_amp;

    assert(w > 0.0); assert (w <= PI);

    m = floorf(w/model->Wo + 0.5);
    f = (w - m*model->Wo)/w;
    assert(f <= 1.0);

    if (m < 1) {
	log_amp = f*log10f(model->A[1] + 1E-6);
    }
    else if ((m+1) > model->L) {
	log_amp = (1.0-f)*log10f(model->A[model->L] + 1E-6);
    }
    else {
	log_amp = (1.0-f)*log10f(model->A[m] + 1E-6) +
                  f*log10f(model->A[m+1] + 1E-6);
    }

    return log_amp;
}

#ifdef NOT_NEEDED

/*---------------------------------------------------------------------------*\

  FUNCTION....: interp_lsp()
  AUTHOR......: David Rowe
  DATE CREATED: 10 Nov 2010

  给定两个由模型参数描述的、相隔 20ms 的帧，确定它们之间 10ms
  帧的模型参数。假设中间（被插值的）帧的清浊音已知。输出为
  被插值帧的幅度和 Wo。

  该版本使用 LSP 内插，在背景噪声方面似乎做得更好。

\*---------------------------------------------------------------------------*/

/** @brief 使用 LSP 内插确定两个相隔 20ms 的帧之间 10ms 中间帧的模型参数
 *
 * @param fft_fwd_cfg FFT 前向变换配置
 * @param interp 输出：内插得到的模型参数
 * @param prev 前一帧的模型参数
 * @param next 后一帧的模型参数
 * @param prev_lsps 前一帧的 LSP
 * @param prev_e 前一帧的 LPC 能量
 * @param next_lsps 后一帧的 LSP
 * @param next_e 后一帧的 LPC 能量
 * @param ak_interp 输出：本帧内插得到的 LPC 系数
 * @param lsps_interp 输出：本帧内插得到的 LSP
 * @param Wo_min 最小基频
 */
void interpolate_lsp(
  codec2_fft_cfg  fft_fwd_cfg,
  MODEL *interp,      /* 内插得到的模型参数                          */
  MODEL *prev,        /* 前一帧的模型参数                              */
  MODEL *next,        /* 后一帧的模型参数                              */
  float *prev_lsps,   /* 前一帧的 LSP                                  */
  float  prev_e,      /* 前一帧的 LPC 能量                             */
  float *next_lsps,   /* 后一帧的 LSP                                  */
  float  next_e,      /* 后一帧的 LPC 能量                             */
  float *ak_interp,   /* 本帧内插得到的 ak                             */
  float *lsps_interp, /* 本帧内插得到的 lsps                           */
  float  Wo_min
)
{
    int   i;
    float e;
    float snr;

    /* 捕捉清音估计可能出错的特殊情况 */

    if (interp->voiced && !prev->voiced && !next->voiced) {
	interp->voiced = 0;
    }

    /* Wo 取决于本帧及相邻帧的清浊音 */

    if (interp->voiced) {
	if (prev->voiced && next->voiced)
	    interp->Wo = (prev->Wo + next->Wo)/2.0;
	if (!prev->voiced && next->voiced)
	    interp->Wo = next->Wo;
	if (prev->voiced && !next->voiced)
	    interp->Wo = prev->Wo;
    }
    else {
	interp->Wo = Wo_min;
    }
    interp->L = PI/interp->Wo;

    //printf("  interp: prev_v: %d next_v: %d prev_Wo: %f next_Wo: %f\n",
    //	   prev->voiced, next->voiced, prev->Wo, next->Wo);
    //printf("  interp: Wo: %1.5f  L: %d\n", interp->Wo, interp->L);

    /* 内插 LSP */

    for(i=0; i<LPC_ORD; i++) {
	lsps_interp[i] = (prev_lsps[i] + next_lsps[i])/2.0;
    }

    /* 在对数域中内插 LPC 能量 */

    e = powf(10.0, (log10f(prev_e) + log10f(next_e))/2.0);
    //printf("  interp: e: %f\n", e);

    /* 转换回幅度 */

    lsp_to_lpc(lsps_interp, ak_interp, LPC_ORD);
    aks_to_M2(fft_fwd_cfg, ak_interp, LPC_ORD, interp, e, &snr, 0, 0, 1, 1, LPCPF_BETA, LPCPF_GAMMA);
    //printf("  interp: ak[1]: %f A[1] %f\n", ak_interp[1], interp->A[1]);
}
#endif

/*---------------------------------------------------------------------------*\

  FUNCTION....: interp_Wo()
  AUTHOR......: David Rowe
  DATE CREATED: 22 May 2012

  给定两个相隔 20ms 的采样，对 Wo 和 L 采样的中间 10ms 采样进行
  内插。假设中心（被插值的）帧的清浊音已知。

\*---------------------------------------------------------------------------*/

/** @brief 对 Wo 和 L 的中间 10ms 采样进行内插
 *
 * @param interp 输出：内插得到的模型参数
 * @param prev 前一帧的模型参数
 * @param next 后一帧的模型参数
 * @param Wo_min 最小基频
 */
void interp_Wo(
  MODEL *interp,    /* 内插得到的模型参数                          */
  MODEL *prev,      /* 前一帧的模型参数                              */
  MODEL *next,      /* 后一帧的模型参数                              */
  float  Wo_min
	       )
{
    interp_Wo2(interp, prev, next, 0.5, Wo_min);
}

/*---------------------------------------------------------------------------*\

  FUNCTION....: interp_Wo2()
  AUTHOR......: David Rowe
  DATE CREATED: 22 May 2012

  对两个 Wo 采样进行加权内插。

\*---------------------------------------------------------------------------*/

/** @brief 对两个 Wo 采样进行加权内插
 *
 * @param interp 输出：内插得到的模型参数
 * @param prev 前一帧的模型参数
 * @param next 后一帧的模型参数
 * @param weight 加权系数（0 到 1）
 * @param Wo_min 最小基频
 */
void interp_Wo2(
  MODEL *interp,    /* 内插得到的模型参数                          */
  MODEL *prev,      /* 前一帧的模型参数                              */
  MODEL *next,      /* 后一帧的模型参数                              */
  float  weight,
  float  Wo_min
)
{
    /* 捕捉清浊音估计可能出错的特殊情况 */

    if (interp->voiced && !prev->voiced && !next->voiced) {
	interp->voiced = 0;
    }

    /* Wo 取决于本帧及相邻帧的清浊音 */

    if (interp->voiced) {
	if (prev->voiced && next->voiced)
	    interp->Wo = (1.0 - weight)*prev->Wo + weight*next->Wo;
	if (!prev->voiced && next->voiced)
	    interp->Wo = next->Wo;
	if (prev->voiced && !next->voiced)
	    interp->Wo = prev->Wo;
    }
    else {
	interp->Wo = Wo_min;
    }
    interp->L = PI/interp->Wo;
}


/*---------------------------------------------------------------------------*\

  FUNCTION....: interp_energy()
  AUTHOR......: David Rowe
  DATE CREATED: 22 May 2012

  给定两个相隔 20ms 的采样，对能量的中间 10ms 采样进行内插。

\*---------------------------------------------------------------------------*/

/** @brief 对能量的中间 10ms 采样进行内插
 *
 * @param prev_e 前一帧的能量
 * @param next_e 后一帧的能量
 * @return 内插得到的能量
 */
float interp_energy(float prev_e, float next_e)
{
    //return powf(10.0, (log10f(prev_e) + log10f(next_e))/2.0);
    return sqrtf(prev_e * next_e); //数学上等价且更快的写法
}


/*---------------------------------------------------------------------------*\

  FUNCTION....: interp_energy2()
  AUTHOR......: David Rowe
  DATE CREATED: 22 May 2012

  给定两个相隔 20ms 的采样，对能量的中间 10ms 采样进行内插。

\*---------------------------------------------------------------------------*/

/** @brief 对能量进行加权内插
 *
 * @param prev_e 前一帧的能量
 * @param next_e 后一帧的能量
 * @param weight 加权系数（0 到 1）
 * @return 内插得到的能量
 */
float interp_energy2(float prev_e, float next_e, float weight)
{
    return POW10F((1.0 - weight)*log10f(prev_e) + weight*log10f(next_e));

}


/*---------------------------------------------------------------------------*\

  FUNCTION....: interpolate_lsp_ver2()
  AUTHOR......: David Rowe
  DATE CREATED: 22 May 2012

  对 LSP 进行加权内插。

\*---------------------------------------------------------------------------*/

/** @brief 对 LSP 进行加权内插
 *
 * @param interp 输出：内插得到的 LSP
 * @param prev 前一帧的 LSP
 * @param next 后一帧的 LSP
 * @param weight 加权系数（0 到 1）
 * @param order LSP 阶数
 */
void interpolate_lsp_ver2(float interp[], float prev[],  float next[], float weight, int order)
{
    int i;

    for(i=0; i<order; i++)
	interp[i] = (1.0 - weight)*prev[i] + weight*next[i];
}

