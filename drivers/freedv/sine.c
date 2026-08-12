/*---------------------------------------------------------------------------*\

  FILE........: sine.c
  AUTHOR......: David Rowe
  DATE CREATED: 19/8/2010

  正弦模型分析与合成函数。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 1990-2010 David Rowe

  版权所有。

  本程序为自由软件；您可以在自由软件基金会发布的 GNU 宽
  通用公共许可证（LGPL）2.1 版的条款下重新分发和/或修改
  本程序。本程序的发布旨在有所帮助，但无任何担保；甚至不
  包含对适销性或特定用途适用性的隐含担保。详情请参阅 GNU
  通用公共许可证。

  您应当随本程序收到一份 GNU 宽通用公共许可证的副本；
  如果没有，请参见 <http://www.gnu.org/licenses/>。
*/

/*---------------------------------------------------------------------------*\

				头文件包含

\*---------------------------------------------------------------------------*/

#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#include "defines.h"
#include "sine.h"
#include "kiss_fft.h"

#define HPF_BETA 0.125

/*---------------------------------------------------------------------------*\

				函数声明

\*---------------------------------------------------------------------------*/

void hs_pitch_refinement(MODEL *model, COMP Sw[], float pmin, float pmax,
			 float pstep);

/*---------------------------------------------------------------------------*\

				函数实现

\*---------------------------------------------------------------------------*/

/**
 * @brief 根据采样率和帧长创建 Codec 2 各项常量（C2CONST）集合。
 * @param Fs              采样率（8000 或 16000 Hz）
 * @param framelength_s   帧长（秒）
 * @return 生成的 Codec 2 常量结构体
 */
C2CONST c2const_create(int Fs, float framelength_s) {
    C2CONST c2const;

    assert((Fs == 8000) || (Fs = 16000));
    c2const.Fs = Fs;
    c2const.n_samp = round(Fs*framelength_s);
    c2const.max_amp = floor(Fs*P_MIN_S/2);
    c2const.p_min = floor(Fs*P_MIN_S);
    c2const.p_max = floor(Fs*P_MAX_S);
    c2const.m_pitch = floor(Fs*M_PITCH_S);
    c2const.Wo_min = TWO_PI/c2const.p_max;
    c2const.Wo_max = TWO_PI/c2const.p_min;

    if (Fs == 8000) {
        c2const.nw = 279;
    } else {
        c2const.nw = 511;  /* 实际时间上略短，但可保持 FFT 尺寸不变 */
    }

    c2const.tw = Fs*TW_S;

    /*
    fprintf(stderr, "max_amp: %d m_pitch: %d\n", c2const.n_samp, c2const.m_pitch);
    fprintf(stderr, "p_min: %d p_max: %d\n", c2const.p_min, c2const.p_max);
    fprintf(stderr, "Wo_min: %f Wo_max: %f\n", c2const.Wo_min, c2const.Wo_max);
    fprintf(stderr, "nw: %d tw: %d\n", c2const.nw, c2const.tw);
    */

    return c2const;
}

/**
 * @brief 生成时域分析窗及其 DFT（分析窗初始化函数）。
 * @param c2const     Codec 2 常量集合
 * @param fft_fwd_cfg FFT 前向变换配置
 * @param w           输出时域分析窗，长度为 m_pitch
 * @param W           输出分析窗的 DFT，长度为 FFT_ENC
 */
void make_analysis_window(C2CONST *c2const, codec2_fft_cfg fft_fwd_cfg, float w[], COMP W[])
{
  float m;
  COMP  wshift[FFT_ENC];
  COMP  temp;
  int   i,j;
  int   m_pitch = c2const->m_pitch;
  int   nw      = c2const->nw;

  /*
     生成以 M 样本基音分析窗为中心的 Hamming 窗

  0            M/2           M-1
  |-------------|-------------|
        |-------|-------|
            nw 个样本

     我们所有的分析/合成都以第 M/2 个样本为中心。
  */

  m = 0.0;
  for(i=0; i<m_pitch/2-nw/2; i++)
    w[i] = 0.0;
  for(i=m_pitch/2-nw/2,j=0; i<m_pitch/2+nw/2; i++,j++) {
    w[i] = 0.5 - 0.5*cosf(TWO_PI*j/(nw-1));
    m += w[i]*w[i];
  }
  for(i=m_pitch/2+nw/2; i<m_pitch; i++)
    w[i] = 0.0;

  /* 归一化 —— 使频域幅度估计变得简单直接 */

  m = 1.0/sqrtf(m*FFT_ENC);
  for(i=0; i<m_pitch; i++) {
    w[i] *= m;
  }

  /*
     生成分析窗的 DFT，供后续处理使用。注意我们对时域窗
     w[] 做了模 FFT_ENC 的循环移位，当 nw 为奇数时，移位后
     的 w[] 关于 n=0 时间轴为偶对称，这使得 DFT W[] 的虚部
     为零。W[] 的 DFT 虚部为零使计算更加简便。

     0                      FFT_ENC-1
     |-------------------------|

      ----\               /----
           \             /
            \           /          <- 窗 w[n] 的移位版本
             \         /
              \       /
               -------

     |---------|     |---------|
       nw/2              nw/2
  */

  for(i=0; i<FFT_ENC; i++) {
    wshift[i].real = 0.0;
    wshift[i].imag = 0.0;
  }
  for(i=0; i<nw/2; i++)
    wshift[i].real = w[i+m_pitch/2];
  for(i=FFT_ENC-nw/2,j=m_pitch/2-nw/2; i<FFT_ENC; i++,j++)
   wshift[i].real = w[j];

  codec2_fft(fft_fwd_cfg, wshift, W);

  /*
      重排 W[]，使其关于 FFT_ENC/2 对称，便于后续分析。

   重排前：


     0                 FFT_ENC-1
     |----------|---------|
     __                   _
       \                 /
        \_______________/

   重排后：

     0                 FFT_ENC-1
     |----------|---------|
               ___
              /   \
     ________/     \_______

  */


  for(i=0; i<FFT_ENC/2; i++) {
    temp.real = W[i].real;
    temp.imag = W[i].imag;
    W[i].real = W[i+FFT_ENC/2].real;
    W[i].imag = W[i+FFT_ENC/2].imag;
    W[i+FFT_ENC/2].real = temp.real;
    W[i+FFT_ENC/2].imag = temp.imag;
  }

}

/**
 * @brief 约 -3dB 截止点为 160Hz 的高通滤波器。
 *
 *    y(n) = -HPF_BETA*y(n-1) + x(n) - x(n-1)
 *
 * @param x      当前输入样本
 * @param states 滤波器状态数组（states[0] 为输出记忆，states[1] 为上次输入）
 * @return 滤波后的输出样本
 */
float hpf(float x, float states[])
{
    states[0] = -HPF_BETA*states[0] + x - states[1];
    states[1] = x;

    return states[0];
}

// 待办：我们既可以使用 fftr 并增加一些栈用量来获得更快的 FFT，
// 也可以改用 fft_inplace 将 STM32 上的栈用量降到几乎为零
#if 1
/**
 * @brief 计算当前加窗时域语音帧的 DFT。
 * @param c2const     Codec 2 常量集合
 * @param fft_fwd_cfg FFT 前向变换配置
 * @param Sw          输出语音频谱，长度为 FFT_ENC
 * @param Sn          输入时域语音帧，长度为 m_pitch
 * @param w           时域分析窗，长度为 m_pitch
 */
void dft_speech(C2CONST *c2const, codec2_fft_cfg fft_fwd_cfg, COMP Sw[], float Sn[], float w[])
{
    int  i;
    int  m_pitch = c2const->m_pitch;
    int   nw      = c2const->nw;

    for(i=0; i<FFT_ENC; i++) {
        Sw[i].real = 0.0;
        Sw[i].imag = 0.0;
    }

    /* 将分析窗置于时间轴中心，为了使 FFT 相位正确，必须
       按这种方式安排 FFT 输入 */

    /* 把后半段移到 FFT 输入向量的开头 */

    for(i=0; i<nw/2; i++)
        Sw[i].real = Sn[i+m_pitch/2]*w[i+m_pitch/2];

    /* 把前半段移到 FFT 输入向量的末尾 */

    for(i=0; i<nw/2; i++)
        Sw[FFT_ENC-nw/2+i].real = Sn[i+m_pitch/2-nw/2]*w[i+m_pitch/2-nw/2];

    codec2_fft_inplace(fft_fwd_cfg, Sw);
}
#else
void dft_speech(codec2_fftr_cfg fftr_fwd_cfg, COMP Sw[], float Sn[], float w[])
{
    int  i;
  float sw[FFT_ENC];

  for(i=0; i<FFT_ENC; i++) {
    sw[i] = 0.0;
  }

  /* 将分析窗置于时间轴中心，为了使 FFT 相位正确，必须
     按这种方式安排 FFT 输入 */

  /* 把后半段移到 FFT 输入向量的开头 */

  for(i=0; i<nw/2; i++)
    sw[i] = Sn[i+m_pitch/2]*w[i+m_pitch/2];

  /* 把前半段移到 FFT 输入向量的末尾 */

  for(i=0; i<nw/2; i++)
    sw[FFT_ENC-nw/2+i] = Sn[i+m_pitch/2-nw/2]*w[i+m_pitch/2-nw/2];

  codec2_fftr(fftr_fwd_cfg, sw, Sw);
}
#endif


/**
 * @brief 利用谐波求和基音估计法细化当前基频估计（两级细化）。
 * @param c2const Codec 2 常量集合
 * @param model   正弦模型参数（输入当前基频，输出细化后的基频）
 * @param Sw      语音频谱
 */
void two_stage_pitch_refinement(C2CONST *c2const, MODEL *model, COMP Sw[])
{
  float pmin,pmax,pstep;	/* 基音细化的最小值、最大值和步进 */

  /* 粗细化 */

  pmax = TWO_PI/model->Wo + 5;
  pmin = TWO_PI/model->Wo - 5;
  pstep = 1.0;
  hs_pitch_refinement(model,Sw,pmin,pmax,pstep);

  /* 细细化 */

  pmax = TWO_PI/model->Wo + 1;
  pmin = TWO_PI/model->Wo - 1;
  pstep = 0.25;
  hs_pitch_refinement(model,Sw,pmin,pmax,pstep);

  /* 限制范围 */

  if (model->Wo < TWO_PI/c2const->p_max)
    model->Wo = TWO_PI/c2const->p_max;
  if (model->Wo > TWO_PI/c2const->p_min)
    model->Wo = TWO_PI/c2const->p_min;

  model->L = floorf(PI/model->Wo);

  /* 处理 floorf() 偶发的舍入问题 */
  if (model->Wo*model->L >= 0.95*PI) {
      model->L--;
  }
  assert(model->Wo*model->L < PI);
}

/**
 * @brief 谐波求和基音细化函数：在给定基音搜索范围内寻找使
 *        谐波能量和最大的基频。
 * @param model 正弦模型参数，输入当前基音估计 model.Wo，
 *              输出细化后的基音估计 model.Wo
 * @param Sw    语音频谱
 * @param pmin  基音搜索范围最小值
 * @param pmax  基音搜索范围最大值
 * @param pstep 基音搜索步长
 */
void hs_pitch_refinement(MODEL *model, COMP Sw[], float pmin, float pmax, float pstep)
{
  int m;		/* 循环变量 */
  int b;		/* 当前谐波中心所在的频点 */
  float E;		/* 当前基音下的能量 */
  float Wo;		/* 当前"试探"的基频 */
  float Wom;		/* 使 E 最大的 Wo */
  float Em;		/* 最大能量 */
  float r, one_on_r;	/* 每频点对应的弧度数 */
  float p;		/* 当前基音周期 */

  /* 初始化 */

  model->L = PI/model->Wo;	/* 用初始基音估计计算 L */
  Wom = model->Wo;
  Em = 0.0;
  r = TWO_PI/FFT_ENC;
  one_on_r = 1.0/r;

  /* 在一系列 Wo 取值下计算谐波能量和 */

  for(p=pmin; p<=pmax; p+=pstep) {
    E = 0.0;
    Wo = TWO_PI/p;

    /* 累加各谐波幅度 */
    for(m=1; m<=model->L; m++) {
        b = (int)(m*Wo*one_on_r + 0.5);
        E += Sw[b].real*Sw[b].real + Sw[b].imag*Sw[b].imag;
    }
    /* 比较判断是否为最大值 */

    if (E > Em) {
      Em = E;
      Wom = Wo;
    }
  }

  model->Wo = Wom;
}

/**
 * @brief 利用语音频谱估计各次谐波的复幅度。
 * @param model     正弦模型参数（输出谐波幅度，可选相位）
 * @param Sw        语音频谱
 * @param W         分析窗的 DFT
 * @param est_phase 非零时同时估计谐波相位
 */
void estimate_amplitudes(MODEL *model, COMP Sw[], COMP W[], int est_phase)
{
  int   i,m;		/* 循环变量 */
  int   am,bm;		/* 当前谐波的边界 */
  int   b;		/* 当前谐波中心的 DFT 频点 */
  float den;		/* 幅度表达式的分母 */
  float r, one_on_r;	/* 每频点对应的弧度数 */
  int   offset;
  COMP  Am;

  r = TWO_PI/FFT_ENC;
  one_on_r = 1.0/r;

  for(m=1; m<=model->L; m++) {
    den = 0.0;
    am = (int)((m - 0.5)*model->Wo*one_on_r + 0.5);
    bm = (int)((m + 0.5)*model->Wo*one_on_r + 0.5);
    b = (int)(m*model->Wo/r + 0.5);

    /* 估计谐波幅度 */

    den = 0.0;
    Am.real = Am.imag = 0.0;
    offset = FFT_ENC/2 - (int)(m*model->Wo*one_on_r + 0.5);
    for(i=am; i<bm; i++) {
      den += Sw[i].real*Sw[i].real + Sw[i].imag*Sw[i].imag;
      Am.real += Sw[i].real*W[i + offset].real;
      Am.imag += Sw[i].imag*W[i + offset].real;
    }

    model->A[m] = sqrtf(den);

    if (est_phase) {

        /* 估计谐波相位，这在嵌入式设备上 CPU 开销较大，
           因此作为可选项 */

        model->phi[m] = atan2f(Sw[b].imag,Sw[b].real);
    }
  }
}

/**
 * @brief 使用 MBE 代价函数对给定基频作清浊音判决。
 *
 * 返回给定基频下 MBE 代价函数的误差。
 *
 * 注：由于 W[].imag = 0 且已归一化（den 恒等于 1），
 * 下面的许多运算应可进一步简化。
 *
 * @param c2const Codec 2 常量集合
 * @param model   正弦模型参数（输出 voiced 标志）
 * @param Sw      语音频谱
 * @param W       分析窗的 DFT
 * @return 当前基频下的合成信噪比（dB）
 */
float est_voicing_mbe(
                      C2CONST *c2const,
                      MODEL *model,
                      COMP   Sw[],
                      COMP   W[]
                      )
{
    int   l,al,bl,m;    /* 循环变量 */
    COMP  Am;             /* 本频带的幅度采样值 */
    int   offset;         /* 使 Hw[] 以当前谐波为中心 */
    float den;            /* Am 表达式的分母 */
    float error;          /* 原始与合成信号之间的累积误差 */
    float Wo;

    float sig, snr;
    float elow, ehigh, eratio;
    float sixty;
    COMP   Ew;
    Ew.real = 0;
    Ew.imag = 0;

    sig = 1E-4;
    for(l=1; l<=model->L/4; l++) {
	sig += model->A[l]*model->A[l];
    }

    Wo = model->Wo;
    error = 1E-4;

    /* 仅在前 1000 Hz 内的谐波上做检验 */

    int l_1000hz = model->L*1000.0/(c2const->Fs/2);
    for(l=1; l<=l_1000hz; l++) {
	Am.real = 0.0;
	Am.imag = 0.0;
	den = 0.0;
	al = ceilf((l - 0.5)*Wo*FFT_ENC/TWO_PI);
	bl = ceilf((l + 0.5)*Wo*FFT_ENC/TWO_PI);

	/* 假设谐波完全为浊音，估计该谐波幅度 */

        offset = FFT_ENC/2 - l*Wo*FFT_ENC/TWO_PI + 0.5;
	for(m=al; m<bl; m++) {
	    Am.real += Sw[m].real*W[offset+m].real;
	    Am.imag += Sw[m].imag*W[offset+m].real;
	    den += W[offset+m].real*W[offset+m].real;
        }

        Am.real = Am.real/den;
        Am.imag = Am.imag/den;

        /* 计算估计谐波与原始信号之间的误差 */

// 冗余！        offset = FFT_ENC/2 - l*Wo*FFT_ENC/TWO_PI + 0.5;
        for(m=al; m<bl; m++) {
	    Ew.real = Sw[m].real - Am.real*W[offset+m].real;
	    Ew.imag = Sw[m].imag - Am.imag*W[offset+m].real;
	    error += Ew.real*Ew.real;
	    error += Ew.imag*Ew.imag;
	}
    }

    snr = 10.0*log10f(sig/error);
    if (snr > V_THRESH)
	model->voiced = 1;
    else
	model->voiced = 0;

    /* 后处理，用于清除一些清浊音判决错误 ------------------*/

    /*
       计算低频能量与高频能量之比：浊音语音通常以低频能量
       为主，清音则以高频能量为主。该度量可用于判断我们
       是否犯了严重的判决错误。
    */

    int l_2000hz = model->L*2000.0/(c2const->Fs/2);
    int l_4000hz = model->L*4000.0/(c2const->Fs/2);
    elow = ehigh = 1E-4;
    for(l=1; l<=l_2000hz; l++) {
	elow += model->A[l]*model->A[l];
    }
    for(l=l_2000hz; l<=l_4000hz; l++) {
	ehigh += model->A[l]*model->A[l];
    }
    eratio = 10.0*log10f(elow/ehigh);

    /* 查找第一类错误：强浊音语音被误判为清音 */

    if (model->voiced == 0)
	if (eratio > 10.0)
	    model->voiced = 1;

    /* 查找第二类错误：强清音语音被误判为浊音 */

    if (model->voiced == 1) {
	if (eratio < -10.0)
	    model->voiced = 0;

	/* 第二类错误的常见来源是基音估计器对清音语音给出
	   很低的（50Hz）估计值，由于谐波间隔很密，与噪声
	   也能很好地匹配。这类错误远比真正 50Hz 基音的人
	   常见，因此我们只使用较小的 eratio 门限。 */

	sixty = 60.0*TWO_PI/c2const->Fs;
	if ((eratio < -4.0) && (model->Wo <= sixty))
	    model->voiced = 0;
    }
    //printf(" v: %d snr: %f eratio: %3.2f %f\n",model->voiced,snr,eratio,dF0);

    return snr;
}

/**
 * @brief 生成梯形（Parzen）合成窗（初始化函数）。
 * @param c2const Codec 2 常量集合
 * @param Pn      输出时域 Parzen 窗，长度为 2*n_samp
 */
void make_synthesis_window(C2CONST *c2const, float Pn[])
{
  int   i;
  float win;
  int   n_samp = c2const->n_samp;
  int   tw     = c2const->tw;

  /* 在时域生成 Parzen 窗 */

  win = 0.0;
  for(i=0; i<n_samp/2-tw; i++)
    Pn[i] = 0.0;
  win = 0.0;
  for(i=n_samp/2-tw; i<n_samp/2+tw; win+=1.0/(2*tw), i++ )
    Pn[i] = win;
  for(i=n_samp/2+tw; i<3*n_samp/2-tw; i++)
    Pn[i] = 1.0;
  win = 1.0;
  for(i=3*n_samp/2-tw; i<3*n_samp/2+tw; win-=1.0/(2*tw), i++)
    Pn[i] = win;
  for(i=3*n_samp/2+tw; i<2*n_samp; i++)
    Pn[i] = 0.0;
}

/**
 * @brief 根据正弦模型参数在频域合成语音信号。使用梯形窗的
 *        重叠相加法在帧间平滑插值。
 * @param n_samp       每帧样本数
 * @param fftr_inv_cfg FFT 逆变换配置
 * @param Sn_          时域合成信号缓冲区（长度为 2*n_samp）
 * @param model        本帧的正弦模型参数
 * @param Pn           时域 Parzen 窗
 * @param shift        非零时处理过渡帧（更新记忆而不是叠加）
 */
void synthesise(
  int    n_samp,
  codec2_fftr_cfg fftr_inv_cfg,
  float  Sn_[],		/* 时域合成信号                    */
  MODEL *model,		/* 本帧模型参数的指针              */
  float  Pn[],		/* 时域 Parzen 窗                  */
  int    shift          /* 用于处理过渡帧的标志            */
)
{
    int   i,l,j,b;	        /* 循环变量 */
    COMP  Sw_[FFT_DEC/2+1];	/* 合成信号的 DFT */
    float sw_[FFT_DEC];	        /* 合成信号 */

    if (shift) {
	/* 更新记忆 */
	for(i=0; i<n_samp-1; i++) {
	    Sn_[i] = Sn_[i+n_samp];
	}
	Sn_[n_samp-1] = 0.0;
    }

    for(i=0; i<FFT_DEC/2+1; i++) {
	Sw_[i].real = 0.0;
	Sw_[i].imag = 0.0;
    }

    /* 现在建立频域合成语音 */

    for(l=1; l<=model->L; l++) {
        b = (int)(l*model->Wo*FFT_DEC/TWO_PI + 0.5);
        if (b > ((FFT_DEC/2)-1)) {
            b = (FFT_DEC/2)-1;
        }
        Sw_[b].real = model->A[l]*cosf(model->phi[l]);
        Sw_[b].imag = model->A[l]*sinf(model->phi[l]);
    }

    /* 执行 DFT 逆变换 */

    codec2_fftri(fftr_inv_cfg, Sw_,sw_);

    /* 与先前的样本重叠相加 */

    #ifdef USE_KISS_FFT
    #define    FFTI_FACTOR ((float)1.0)
    #else
    #define    FFTI_FACTOR ((float32_t)FFT_DEC)
    #endif

    for(i=0; i<n_samp-1; i++) {
        Sn_[i] += sw_[FFT_DEC-n_samp+1+i]*Pn[i] * FFTI_FACTOR;
    }

    if (shift)
        for(i=n_samp-1,j=0; i<2*n_samp; i++,j++)
            Sn_[i] = sw_[j]*Pn[i] * FFTI_FACTOR;
    else
        for(i=n_samp-1,j=0; i<2*n_samp; i++,j++)
            Sn_[i] += sw_[j]*Pn[i] * FFTI_FACTOR;
}


/* 待办：这个变量也许应该放进某个状态结构里，而不是静态变量 */
static unsigned long next = 1;

/**
 * @brief Codec 2 内部使用的伪随机数发生器（线性同余法），
 *        输出范围为 0..32767。
 * @return 伪随机数
 */
int codec2_rand(void) {
    next = next * 1103515245 + 12345;
    return((unsigned)(next/65536) % 32768);
}
