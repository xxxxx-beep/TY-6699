/*---------------------------------------------------------------------------*\

  FILE........: defines.h
  AUTHOR......: David Rowe
  DATE CREATED: 23/4/93

  整个编解码器中使用的宏定义和结构体。

\*---------------------------------------------------------------------------*/

/*
  版权所有 (C) 2009 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  分发本程序是希望它有用，但没有任何担保；甚至没有对
  适销性或特定用途适用性的默示担保。有关更多详细信息，
  请参阅 GNU 通用公共许可证。

  您应该已随本程序收到一份 GNU 宽通用公共许可证副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#ifndef __DEFINES__
#define __DEFINES__

/*---------------------------------------------------------------------------*\

				宏定义

\*---------------------------------------------------------------------------*/

/* 通用宏定义 */

#define N_S        0.01         /* 内部处理帧长度（秒）               */
#define TW_S       0.005        /* 梯形合成窗重叠量                   */
#define MAX_AMP    160		/* 最大谐波数量                         */
#ifndef PI
#define PI         3.141592654	/* 数学常数                           */
#endif
#define TWO_PI     6.283185307	/* 数学常数                           */
#define MAX_STR    2048         /* 最大字符串长度                     */

#define FFT_ENC    512		/* 编码器所用 FFT 的大小              */
#define FFT_DEC    512	    	/* 解码器所用 FFT 的大小              */
#define V_THRESH   6.0          /* 清/浊音判决门限（dB）              */
#define LPC_ORD    10		/* LPC 阶数                           */
#define LPC_ORD_LOW 6		/* 低速率模式下的 LPC 阶数            */

/* 基音估计相关宏定义 */

#define M_PITCH_S  0.0400       /* 基音分析窗长度（秒）               */
#define P_MIN_S    0.0025	/* 最小基音周期（秒）                 */
#define P_MAX_S    0.0200	/* 最大基音周期（秒）                 */

/*---------------------------------------------------------------------------*\

				类型定义

\*---------------------------------------------------------------------------*/

/* 保存运行时根据采样率计算得到的常数的结构体 */

typedef struct {
    int   Fs;            /* 本实例的采样率                         */
    int   n_samp;        /* 采样率 Fs 下每 10ms 帧的样本数         */
    int   max_amp;       /* 最大谐波数量                           */
    int   m_pitch;       /* 基音估计窗大小（样本数）               */
    int   p_min;         /* 最小基音周期（样本数）                 */
    int   p_max;         /* 最大基音周期（样本数）                 */
    float Wo_min;        
    float Wo_max;  
    int   nw;            /* 分析窗大小（样本数）                   */      
    int   tw;            /* 梯形合成窗重叠量                       */
} C2CONST;

/* 保存一帧模型参数的结构体 */

typedef struct {
    float Wo;		  /* 基频估计值（弧度）                       */
    int   L;		  /* 谐波数量                                 */
    float A[MAX_AMP+1];	  /* 每个谐波的幅度                         */
    float phi[MAX_AMP+1]; /* 每个谐波的相位                         */
    int   voiced;	  /* 本帧为浊音时非零                         */
} MODEL;

/* 描述每个码本 */

struct lsp_codebook {
    int			k;        /* 向量维度		*/
    int			log2m;    /* m 的比特数		*/
    int			m;        /* 码本元素个数	*/
    const float	*	cb;	  /* 码本元素		*/
};

extern const struct lsp_codebook lsp_cb[];
extern const struct lsp_codebook lsp_cbd[];
extern const struct lsp_codebook lsp_cbvq[];
extern const struct lsp_codebook lsp_cbjnd[];
extern const struct lsp_codebook lsp_cbdt[];
extern const struct lsp_codebook lsp_cbjvm[];
extern const struct lsp_codebook lsp_cbvqanssi[];
extern const struct lsp_codebook mel_cb[];
extern const struct lsp_codebook ge_cb[];
extern const struct lsp_codebook lspmelvq_cb[];
extern const struct lsp_codebook newamp1vq_cb[];
extern const struct lsp_codebook newamp1_energy_cb[];
extern const struct lsp_codebook newamp2vq_cb[];
extern const struct lsp_codebook newamp2_energy_cb[];

#ifdef _GNU_SOURCE
    #define POW10F(x) exp10f((x))
#else
    #define POW10F(x) expf(2.302585092994046f*(x))
#endif

#endif
