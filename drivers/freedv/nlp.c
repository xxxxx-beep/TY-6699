/*---------------------------------------------------------------------------*\

  文件........: nlp.c
  作者........: David Rowe
  创建日期....: 23/3/93

  非线性基音（NLP）估计函数。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2009 David Rowe

  All rights reserved.

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU Lesser General Public License version 2.1, as
  published by the Free Software Foundation.  This program is
  distributed in the hope that it will be useful, but WITHOUT ANY
  WARRANTY; without even the implied warranty of MERCHANTABILITY or
  FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public
  License for more details.

  You should have received a copy of the GNU Lesser General Public License
  along with this program; if not, see <http://www.gnu.org/licenses/>.
*/

#include "defines.h"
#include "nlp.h"
#include "dump.h"
#include "codec2_fft.h"
#undef PROFILE
#include "machdep.h"
#include "os.h"

#include <assert.h>
#include <math.h>
#include <stdlib.h>

/*---------------------------------------------------------------------------*\

				宏定义

\*---------------------------------------------------------------------------*/

#define PMAX_M      320		/* NLP 分析窗口的最大长度                 */
#define COEFF       0.95	/* 陷波滤波器参数                         */
#define PE_FFT_SIZE 512		/* 基音估计所用 DFT 的点数                */
#define DEC         5		/* 抽取因子                               */
#define SAMPLE_RATE 8000
#define PI          3.141592654	/* 数学常数 pi                            */
#define T           0.1         /* 局部极小候选值的阈值                   */
#define F0_MAX      500
#define CNLP        0.3	        /* 后处理常数                             */
#define NLP_NTAP 48	        /* 抽取低通滤波器的阶数                   */
#undef  POST_PROCESS_MBE        /* 选择后处理器                           */

/* 8 kHz 与 16 kHz 采样率转换 */

#define FDMDV_OS                 2                            /* 过采样率                             */
#define FDMDV_OS_TAPS_16K       48                            /* 16kHz 下过采样滤波器的抽头数        */
#define FDMDV_OS_TAPS_8K        (FDMDV_OS_TAPS_16K/FDMDV_OS)  /* 8kHz 下过采样滤波器的抽头数         */

/*---------------------------------------------------------------------------*\

				全局变量

\*---------------------------------------------------------------------------*/

/* 48 抽头、600Hz 低通 FIR 滤波器系数 */

const float nlp_fir[] = {
  -1.0818124e-03,
  -1.1008344e-03,
  -9.2768838e-04,
  -4.2289438e-04,
   5.5034190e-04,
   2.0029849e-03,
   3.7058509e-03,
   5.1449415e-03,
   5.5924666e-03,
   4.3036754e-03,
   8.0284511e-04,
  -4.8204610e-03,
  -1.1705810e-02,
  -1.8199275e-02,
  -2.2065282e-02,
  -2.0920610e-02,
  -1.2808831e-02,
   3.2204775e-03,
   2.6683811e-02,
   5.5520624e-02,
   8.6305944e-02,
   1.1480192e-01,
   1.3674206e-01,
   1.4867556e-01,
   1.4867556e-01,
   1.3674206e-01,
   1.1480192e-01,
   8.6305944e-02,
   5.5520624e-02,
   2.6683811e-02,
   3.2204775e-03,
  -1.2808831e-02,
  -2.0920610e-02,
  -2.2065282e-02,
  -1.8199275e-02,
  -1.1705810e-02,
  -4.8204610e-03,
   8.0284511e-04,
   4.3036754e-03,
   5.5924666e-03,
   5.1449415e-03,
   3.7058509e-03,
   2.0029849e-03,
   5.5034190e-04,
  -4.2289438e-04,
  -9.2768838e-04,
  -1.1008344e-03,
  -1.0818124e-03
};

typedef struct {
    int           Fs;                /* 采样率，单位 Hz              */
    int           m;
    float         w[PMAX_M/DEC];     /* DFT 窗函数                   */
    float         sq[PMAX_M];	     /* 语音采样平方值               */
    float         mem_x,mem_y;       /* 陷波滤波器的存储器           */
    float         mem_fir[NLP_NTAP]; /* 抽取 FIR 滤波器的存储器      */
    codec2_fft_cfg  fft_cfg;         /* kiss FFT 配置句柄            */
    float        *Sn16k;	     /* Fs=16kHz 时的输入语音向量    */
    FILE         *f;
} NLP;

#ifdef POST_PROCESS_MBE
float test_candidate_mbe(COMP Sw[], COMP W[], float f0);
float post_process_mbe(COMP Fw[], int pmin, int pmax, float gmax, COMP Sw[], COMP W[], float *prev_Wo);
#endif
float post_process_sub_multiples(COMP Fw[],
				 int pmin, int pmax, float gmax, int gmax_bin,
				 float *prev_f0);
static void fdmdv_16_to_8(float out8k[], float in16k[], int n);

/*---------------------------------------------------------------------------*\

  nlp_create()

  NLP 基音估计器的初始化函数。

\*---------------------------------------------------------------------------*/

/**
 * @brief 创建并初始化 NLP 基音估计器实例。
 *
 * 分配并初始化 NLP 状态结构，根据采样率配置内部缓冲区与 FFT 句柄。
 *
 * @param c2const 指向 codec2 常量配置结构的指针，包含 m_pitch、Fs、n_samp 等参数。
 * @return 成功时返回指向 NLP 状态的不透明指针；失败（内存分配失败）时返回 NULL。
 */
void *nlp_create(C2CONST *c2const)
{
    NLP *nlp;
    int  i;
    int  m = c2const->m_pitch;
    int  Fs = c2const->Fs;

    nlp = (NLP*)malloc(sizeof(NLP));
    if (nlp == NULL)
	return NULL;

    assert((Fs == 8000) || (Fs == 16000));
    nlp->Fs = Fs;

    nlp->m = m;

    /* 若工作在 16kHz 模式，则为抽取滤波器存储器分配空间 */
    if (Fs == 16000) {
        nlp->Sn16k = (float*)malloc(sizeof(float)*(FDMDV_OS_TAPS_16K + c2const->n_samp));
        for(i=0; i<FDMDV_OS_TAPS_16K; i++) {
           nlp->Sn16k[i] = 0.0;
        }
        if (nlp->Sn16k == NULL) {
            free(nlp);
            return NULL;
        }

        /* 大多数处理在 8kHz 采样率下进行，因此将 m 减半 */

        m /= 2;
    }

    assert(m <= PMAX_M);
    
    for(i=0; i<m/DEC; i++) {
	nlp->w[i] = 0.5 - 0.5*cosf(2*PI*i/(m/DEC-1));
    }

    for(i=0; i<PMAX_M; i++)
	nlp->sq[i] = 0.0;
    nlp->mem_x = 0.0;
    nlp->mem_y = 0.0;
    for(i=0; i<NLP_NTAP; i++)
	nlp->mem_fir[i] = 0.0;

    nlp->fft_cfg = codec2_fft_alloc (PE_FFT_SIZE, 0, NULL, NULL);
    assert(nlp->fft_cfg != NULL);

    return (void*)nlp;
}

/*---------------------------------------------------------------------------*\

  nlp_destroy()

  NLP 基音估计器的销毁函数。

\*---------------------------------------------------------------------------*/

/**
 * @brief 销毁 NLP 基音估计器实例并释放相关资源。
 *
 * 释放 FFT 配置句柄、16kHz 输入缓冲区（若分配）以及状态结构本身。
 *
 * @param nlp_state 指向 NLP 状态的不透明指针，必须非空。
 */
void nlp_destroy(void *nlp_state)
{
    NLP   *nlp;
    assert(nlp_state != NULL);
    nlp = (NLP*)nlp_state;

    codec2_fft_free(nlp->fft_cfg);
    if (nlp->Fs == 16000) {
        free(nlp->Sn16k);
    }
    free(nlp_state);
}

/*---------------------------------------------------------------------------*\

  nlp()

  使用非线性基音（NLP）算法[1]计算以采样点为单位的基音周期。返回基频（单位 Hz）。
  注意：实际的基音估计值对应于 M 点 Sn[] 向量的中心，而非当前 N 点输入向量的
  末端。在 N=80 点的情况下，（我认为）相当于约 2.5 帧的延迟。后续使用该基音
  估计进行分析时，应对齐到 Sn[] 的中心位置。

  目前已尝试过两种后处理器：MBE 版本（如文献[1]所述），以及一种检查次谐波
  （子倍数）的后处理器。两者都偶尔会出现较大的基音估计误差（即都不完美）。
  在存在背景噪声的情况下，次谐波算法倾向于给出较低的 F0，因此合成的背景噪声
  听起来比 MBE 后处理器的结果更好。

  测试和开发 NLP 基音估计器的好方法是使用 tnlp（codec2/unittest）以及
  codec2/octave/plnlp.m Octave 脚本。

  若能增加一个在时间上向前/向后搜索若干帧的基音跟踪器将会很有用。

  参考文献：

    [1] http://rowetel.com/downloads/1997_rowe_phd_thesis.pdf 第 4 章

\*---------------------------------------------------------------------------*/

/**
 * @brief 使用非线性基音（NLP）算法估计语音的基频。
 *
 * 对输入语音进行平方、直流陷波、低通滤波、抽取与 DFT 等处理，结合后处理
 * 算法得到基频估计，并输出以采样点为单位的基音周期。
 *
 * @param nlp_state  指向 NLP 状态结构的不透明指针。
 * @param Sn[]       输入语音向量。
 * @param n          帧移，即 Sn[] 中新采样点的数量。
 * @param pitch      输出：当前采样率下估计得到的基音周期（采样点数）。
 * @param Sw[]       Sn[] 的频域版本（供 MBE 后处理器使用）。
 * @param W[]        频域窗函数（供 MBE 后处理器使用）。
 * @param prev_f0    输入/输出：上一帧基频（单位 Hz），用于基音跟踪的记忆。
 * @return 估计得到的基频（单位 Hz）。
 */
float nlp(
  void *nlp_state,
  float  Sn[],			/* 输入语音向量                               */
  int    n,			/* 帧移（Sn[] 中新采样点的数量）             */
  float *pitch,			/* 当前采样率下估计的基音周期（采样点数）    */
  COMP   Sw[],                  /* Sn[] 的频域表示                           */
  COMP   W[],                   /* 频域窗函数                                */
  float *prev_f0                /* 上一帧基频，单位 Hz，用于基音跟踪记忆     */
)
{
    NLP   *nlp;
    float  notch;		    /* 当前陷波滤波器的输出               */
    COMP   Fw[PE_FFT_SIZE];	    /* 平方后信号的 DFT（输入/输出）      */
    float  gmax;
    int    gmax_bin;
    int   m, i, j;
    float  best_f0;
    PROFILE_VAR(start, tnotch, filter, peakpick, window, fft, magsq, shiftmem);

    assert(nlp_state != NULL);
    nlp = (NLP*)nlp_state;
    m = nlp->m;

    /* 平方、直流陷波滤波以及低通滤波 */

    /* 若工作在 16kHz，则抽取到 8kHz，因为 NLP 是针对 Fs=8kHz 设计的。
       抽取滤波器会引入约 3ms 的延迟，不过由于基音变化缓慢，
       这不会成为问题。 */

    if (nlp->Fs == 8000) {
        /* 对最新输入采样点取平方 */

        for(i=m-n; i<m; i++) {
	  nlp->sq[i] = Sn[i]*Sn[i];
        }
    }
    else {
        assert(nlp->Fs == 16000);

        /* 重采样到 8 kHz */

        for(i=0; i<n; i++) {
            nlp->Sn16k[FDMDV_OS_TAPS_16K+i] = Sn[m-n+i];
        }

        m /= 2; n /= 2;

        float Sn8k[n];
        fdmdv_16_to_8(Sn8k, &nlp->Sn16k[FDMDV_OS_TAPS_16K], n);

        /* 对最新输入采样点取平方 */

        for(i=m-n, j=0; i<m; i++, j++) {
	    nlp->sq[i] = Sn8k[j]*Sn8k[j];
        }
        assert(j <= n);
    }
    //fprintf(stderr, "n: %d m: %d\n", n, m);

    PROFILE_SAMPLE(start);

    for(i=m-n; i<m; i++) {	/* 直流陷波滤波器 */
	notch = nlp->sq[i] - nlp->mem_x;
	notch += COEFF*nlp->mem_y;
	nlp->mem_x = nlp->sq[i];
	nlp->mem_y = notch;
	nlp->sq[i] = notch + 1.0;  /* 当 codec 输入向量全为 0 时，
				      在实时运行模式下 kiss_fft() 会
				      消耗很长时间。问题已定位到本函数
				      内的 kiss_fft 调用。添加这个小常数
				      可以解决该问题。具体原因尚不完全
				      清楚。 */
    }

    PROFILE_SAMPLE_AND_LOG(tnotch, start, "      square and notch");

    for(i=m-n; i<m; i++) {	/* FIR 滤波 */

	for(j=0; j<NLP_NTAP-1; j++)
	    nlp->mem_fir[j] = nlp->mem_fir[j+1];
	nlp->mem_fir[NLP_NTAP-1] = nlp->sq[i];

	nlp->sq[i] = 0.0;
	for(j=0; j<NLP_NTAP; j++)
	    nlp->sq[i] += nlp->mem_fir[j]*nlp_fir[j];
    }

    PROFILE_SAMPLE_AND_LOG(filter, tnotch, "      filter");

    /* 抽取并做 DFT */

    for(i=0; i<PE_FFT_SIZE; i++) {
	Fw[i].real = 0.0;
	Fw[i].imag = 0.0;
    }
    for(i=0; i<m/DEC; i++) {
	Fw[i].real = nlp->sq[i*DEC]*nlp->w[i];
    }
    PROFILE_SAMPLE_AND_LOG(window, filter, "      window");
    #ifdef DUMP
    dump_dec(Fw);
    #endif

    // FIXME: 检查是否可以转换为实数 FFT
    // 因为所有虚部输入均为 0
    codec2_fft_inplace(nlp->fft_cfg, Fw);
    PROFILE_SAMPLE_AND_LOG(fft, window, "      fft");

    for(i=0; i<PE_FFT_SIZE; i++)
	Fw[i].real = Fw[i].real*Fw[i].real + Fw[i].imag*Fw[i].imag;

    PROFILE_SAMPLE_AND_LOG(magsq, fft, "      mag sq");
    #ifdef DUMP
    dump_sq(m, nlp->sq);
    dump_Fw(Fw);
    #endif

    /* todo：全部用 f0 表示，因为以采样点为单位的基音周期依赖于 Fs */

    int pmin = floor(SAMPLE_RATE*P_MIN_S);
    int pmax = floor(SAMPLE_RATE*P_MAX_S);

    /* 寻找全局峰值 */

    gmax = 0.0;
    gmax_bin = PE_FFT_SIZE*DEC/pmax;
    for(i=PE_FFT_SIZE*DEC/pmax; i<=PE_FFT_SIZE*DEC/pmin; i++) {
	if (Fw[i].real > gmax) {
	    gmax = Fw[i].real;
	    gmax_bin = i;
	}
    }

    PROFILE_SAMPLE_AND_LOG(peakpick, magsq, "      peak pick");

    #ifdef POST_PROCESS_MBE
    best_f0 = post_process_mbe(Fw, pmin, pmax, gmax, Sw, W, prev_f0);
    #else
    best_f0 = post_process_sub_multiples(Fw, pmin, pmax, gmax, gmax_bin, prev_f0);
    #endif

    PROFILE_SAMPLE_AND_LOG(shiftmem, peakpick,  "      post process");

    /* 移动缓冲区中的采样点，为新采样腾出空间 */

    for(i=0; i<m-n; i++)
	nlp->sq[i] = nlp->sq[i+n];

    /* 返回以采样点为单位的基音周期以及基频估计值 */

    *pitch = (float)nlp->Fs/best_f0;

    PROFILE_SAMPLE_AND_LOG2(shiftmem,  "      shift mem");

    PROFILE_SAMPLE_AND_LOG2(start,  "      nlp int");

    *prev_f0 = best_f0;

    return(best_f0);
}

/*---------------------------------------------------------------------------*\

  post_process_sub_multiples()

  给定 Fw[] 的全局最大值，我们在整数次谐波（子倍数）处搜索局部极大值。
  若存在局部极大值且高于根据实验得出的阈值（好吧，就是我拍脑袋想出来的
  一个魔法数字），则选择该子倍数处的峰值作为 F0 估计值。

  其原理是：Fw[] 最低频率的峰值应当对应 F0，因为 Fw[] 可以看作 Sw[]
  （语音频谱）自相关函数的结果。然而有时由于相位效应，最低频率的极大值
  未必是全局最大值。

  该方法在实际中表现尚可，并且在存在背景噪声的情况下倾向于给出较低的 F0
  值，这意味着正弦编码器合成的背景噪声听起来还不错。而较高的 F0 往往使
  背景噪声听起来更具周期性，从而引入令人厌烦的伪影。

\*---------------------------------------------------------------------------*/

/**
 * @brief 通过搜索子倍数（次谐波）对基音估计进行后处理。
 *
 * 从全局峰值出发，依次检查其二分之一、三分之一等子倍数处是否存在
 * 足够强的局部极大值，若存在则将其选为最终基频估计。结合上一帧的
 * F0 实现简单的基音跟踪。
 *
 * @param Fw[]      平方后信号的 DFT 幅度平方。
 * @param pmin      最小基音周期（采样点数）。
 * @param pmax      最大基音周期（采样点数）。
 * @param gmax      Fw[] 中的全局最大值。
 * @param gmax_bin  全局最大值对应的 DFT 频点索引。
 * @param prev_f0   输入/输出：上一帧基频（单位 Hz），用于基音跟踪。
 * @return 后处理后的基频估计值（单位 Hz）。
 */
float post_process_sub_multiples(COMP Fw[],
				 int pmin, int pmax, float gmax, int gmax_bin,
				 float *prev_f0)
{
    int   min_bin, cmax_bin;
    int   mult;
    float thresh, best_f0;
    int   b, bmin, bmax, lmax_bin;
    float lmax;
    int   prev_f0_bin;

    /* 通过搜索子倍数对估计结果进行后处理 */

    mult = 2;
    min_bin = PE_FFT_SIZE*DEC/pmax;
    cmax_bin = gmax_bin;
    prev_f0_bin = *prev_f0*(PE_FFT_SIZE*DEC)/SAMPLE_RATE;

    while(gmax_bin/mult >= min_bin) {

	b = gmax_bin/mult;			/* 确定搜索区间 */
	bmin = 0.8*b;
	bmax = 1.2*b;
	if (bmin < min_bin)
	    bmin = min_bin;

	/* 降低阈值以倾向于上一帧的基音估计，
	   这是一种基音跟踪的形式 */

	if ((prev_f0_bin > bmin) && (prev_f0_bin < bmax))
	    thresh = CNLP*0.5*gmax;
	else
	    thresh = CNLP*gmax;

	lmax = 0;
	lmax_bin = bmin;
	for (b=bmin; b<=bmax; b++) 	     /* 在区间内寻找最大值 */
	    if (Fw[b].real > lmax) {
		lmax = Fw[b].real;
		lmax_bin = b;
	    }

	if (lmax > thresh)
	    if ((lmax > Fw[lmax_bin-1].real) && (lmax > Fw[lmax_bin+1].real)) {
		cmax_bin = lmax_bin;
	    }

	mult++;
    }

    best_f0 = (float)cmax_bin*SAMPLE_RATE/(PE_FFT_SIZE*DEC);

    return best_f0;
}

#ifdef POST_PROCESS_MBE

/*---------------------------------------------------------------------------*\

  post_process_mbe()

  使用 MBE 基音估计算法对候选基音进行评估。该方法整体尚可，但在低 F0
  下的精度会受到 NW（即输入语音 Sw[] 做 DFT 时所使用分析窗的长度）的
  影响。此外，在背景噪声存在时该方法倾向于给出较高的 F0，从而在合成
  语音中引入周期性伪影。

\*---------------------------------------------------------------------------*/

/**
 * @brief 使用 MBE 算法对基音候选进行后处理。
 *
 * 遍历 Fw[] 中的所有局部极大值，对每个候选在其附近以 2.5Hz 步长采样
 * MBE 代价函数，选择使代价最小的 F0。最后再在上一帧估计附近搜索一次，
 * 以实现基音跟踪。
 *
 * @param Fw[]      平方后信号的 DFT 幅度平方。
 * @param pmin      最小基音周期（采样点数）。
 * @param pmax      最大基音周期（采样点数）。
 * @param gmax      Fw[] 中的全局最大值。
 * @param Sw[]      输入语音的频域表示。
 * @param W[]       频域窗函数。
 * @param prev_Wo   输入/输出：上一帧归一化角频率（弧度/采样点）。
 * @return 后处理后的基频估计值（单位 Hz）。
 */
float post_process_mbe(COMP Fw[], int pmin, int pmax, float gmax, COMP Sw[], COMP W[], float *prev_Wo)
{
  float candidate_f0;
  float f0,best_f0;		/* 基频 */
  float e,e_min;                /* MBE 代价函数 */
  int   i;
  #ifdef DUMP
  float e_hz[F0_MAX];
  #endif
  #if !defined(NDEBUG) || defined(DUMP)
  int   bin;
  #endif
  float f0_min, f0_max;
  float f0_start, f0_end;

  f0_min = (float)SAMPLE_RATE/pmax;
  f0_max = (float)SAMPLE_RATE/pmin;

  /* 现在寻找局部极大值。每个局部极大值都是一个候选，
     我们将使用 MBE 基音估计算法对其进行测试 */

  #ifdef DUMP
  for(i=0; i<F0_MAX; i++)
      e_hz[i] = -1;
  #endif
  e_min = 1E32;
  best_f0 = 50;
  for(i=PE_FFT_SIZE*DEC/pmax; i<=PE_FFT_SIZE*DEC/pmin; i++) {
    if ((Fw[i].real > Fw[i-1].real) && (Fw[i].real > Fw[i+1].real)) {

	/* 找到局部极大值，检查其幅度是否足够大 */

	if (Fw[i].real > T*gmax) {

	    /* 好的，在 ±10Hz 范围内以 2.5Hz 步长采样 MBE 代价函数 */

	    candidate_f0 = (float)i*SAMPLE_RATE/(PE_FFT_SIZE*DEC);
	    f0_start = candidate_f0-20;
	    f0_end = candidate_f0+20;
	    if (f0_start < f0_min) f0_start = f0_min;
	    if (f0_end > f0_max) f0_end = f0_max;

	    for(f0=f0_start; f0<=f0_end; f0+= 2.5) {
		e = test_candidate_mbe(Sw, W, f0);
		#if !defined(NDEBUG) || defined(DUMP)
		bin = floorf(f0); assert((bin > 0) && (bin < F0_MAX));
		#endif
		#ifdef DUMP
                e_hz[bin] = e;
                #endif
		if (e < e_min) {
		    e_min = e;
		    best_f0 = f0;
		}
	    }

	}
    }
  }

  /* 最后在上一帧基音估计附近采样 MBE 代价函数
     （基音跟踪的一种形式） */

  candidate_f0 = *prev_Wo * SAMPLE_RATE/TWO_PI;
  f0_start = candidate_f0-20;
  f0_end = candidate_f0+20;
  if (f0_start < f0_min) f0_start = f0_min;
  if (f0_end > f0_max) f0_end = f0_max;

  for(f0=f0_start; f0<=f0_end; f0+= 2.5) {
      e = test_candidate_mbe(Sw, W, f0);
      #if !defined(NDEBUG) || defined(DUMP)
      bin = floorf(f0); assert((bin > 0) && (bin < F0_MAX));
      #endif
      #ifdef DUMP
      e_hz[bin] = e;
      #endif
      if (e < e_min) {
	  e_min = e;
	  best_f0 = f0;
      }
  }

  #ifdef DUMP
  dump_e(e_hz);
  #endif

  return best_f0;
}

/*---------------------------------------------------------------------------*\

  test_candidate_mbe()

  返回输入 f0 所对应的 MBE 代价函数误差。

  注意：我认为下面的很多运算可以简化，因为 W[].imag 为 0 并且已经
  做了归一化，从而分母 den 恒等于 1。

\*---------------------------------------------------------------------------*/

/**
 * @brief 计算给定候选基频 f0 的 MBE 代价函数误差。
 *
 * 对前 1000 Hz（L/4 次谐波）范围内的各次谐波进行幅度估计，再根据
 * 估计的合成频谱与原始频谱之间的误差累积得到 MBE 代价。
 *
 * @param Sw[]  输入语音的频域表示。
 * @param W[]   频域窗函数。
 * @param f0    待测试的候选基频（单位 Hz）。
 * @return MBE 代价函数的累积误差值。
 */
float test_candidate_mbe(
    COMP  Sw[],
    COMP  W[],
    float f0
)
{
    COMP  Sw_[FFT_ENC];   /* 全部浊音合成信号的 DFT */
    int   l,al,bl,m;      /* 循环变量 */
    COMP  Am;             /* 该频带的幅度采样值 */
    int   offset;         /* 使 Hw[] 关于当前谐波居中的偏移 */
    float den;            /* Am 表达式的分母 */
    float error;          /* 原始信号与合成信号之间的累积误差 */
    float Wo;             /* 当前“测试”基频的角频率 */
    int   L;

    L = floorf((SAMPLE_RATE/2.0)/f0);
    Wo = f0*(2*PI/SAMPLE_RATE);

    error = 0.0;

    /* 仅在前 1000 Hz（L/4 次谐波）范围内测试 */

    for(l=1; l<L/4; l++) {
	Am.real = 0.0;
	Am.imag = 0.0;
	den = 0.0;
	al = ceilf((l - 0.5)*Wo*FFT_ENC/TWO_PI);
	bl = ceilf((l + 0.5)*Wo*FFT_ENC/TWO_PI);

	/* 假设谐波完全浊音，估计其幅度 */

	for(m=al; m<bl; m++) {
	    offset = FFT_ENC/2 + m - l*Wo*FFT_ENC/TWO_PI + 0.5;
	    Am.real += Sw[m].real*W[offset].real + Sw[m].imag*W[offset].imag;
	    Am.imag += Sw[m].imag*W[offset].real - Sw[m].real*W[offset].imag;
	    den += W[offset].real*W[offset].real + W[offset].imag*W[offset].imag;
        }

        Am.real = Am.real/den;
        Am.imag = Am.imag/den;

        /* 计算估计谐波与原始谐波之间的误差 */

        for(m=al; m<bl; m++) {
	    offset = FFT_ENC/2 + m - l*Wo*FFT_ENC/TWO_PI + 0.5;
	    Sw_[m].real = Am.real*W[offset].real - Am.imag*W[offset].imag;
	    Sw_[m].imag = Am.real*W[offset].imag + Am.imag*W[offset].real;
	    error += (Sw[m].real - Sw_[m].real)*(Sw[m].real - Sw_[m].real);
	    error += (Sw[m].imag - Sw_[m].imag)*(Sw[m].imag - Sw_[m].imag);
	}
    }

    return error;
}
#endif

/*---------------------------------------------------------------------------*\

  函数........: fdmdv_16_to_8()
  作者........: David Rowe
  创建日期....: 2012 年 5 月 9 日

  将信号的采样率从 16 kHz 转换为 8 kHz。

  n 为 8 kHz 采样率下的采样点数量，在 48 kHz 采样率下对应有
  FDMDV_OS*n 个采样点。不过如上所述，in16k[] 需要预留
  FDMDV_OS_TAPS 个采样点的存储器（示例参见 t16_8.c 单元测试）。

  首先使用与上采样器相同的滤波器将 16 kHz 信号在 4 kHz 处低通滤波，
  然后每 FDMDV_OS 个滤波后的采样点输出一个。

  注意：该函数复制自 fdmdv.c，为方便起见直接包含在 nlp.c 中，
  以避免链接另一个源文件。

\*---------------------------------------------------------------------------*/

/**
 * @brief 将 16 kHz 采样率信号降采样至 8 kHz。
 *
 * 使用过采样低通滤波器对 16 kHz 输入信号进行滤波，然后每隔
 * FDMDV_OS 个采样点抽取一个，得到 8 kHz 输出。最后更新输入
 * 缓冲区中的历史采样（滤波器存储器）。
 *
 * @param out8k[] 输出：8 kHz 采样率的信号，长度为 n。
 * @param in16k[] 输入：16 kHz 采样率的信号，需在负索引方向保留
 *                FDMDV_OS_TAPS_16K 个采样点的历史存储器。
 * @param n       8 kHz 输出的采样点数。
 */
static void fdmdv_16_to_8(float out8k[], float in16k[], int n)
{
    float acc;
    int   i,j,k;

    for(i=0, k=0; k<n; i+=FDMDV_OS, k++) {
	acc = 0.0;
	for(j=0; j<FDMDV_OS_TAPS_16K; j++)
	    acc += fdmdv_os_filter[j]*in16k[i-j];
        out8k[k] = acc;
    }

    /* 更新滤波器存储器 */

    for(i=-FDMDV_OS_TAPS_16K; i<0; i++)
	in16k[i] = in16k[i + n*FDMDV_OS];
}
