/*---------------------------------------------------------------------------*\

  FILE........: phase.c
  AUTHOR......: David Rowe
  DATE CREATED: 1/2/09

  用于相位建模与合成的函数。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2009 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的 GNU 宽通用
  公共许可证 2.1 版的条款重新分发和/或修改它。本程序的分发是希望
  它能有用，但没有任何担保；甚至没有对适销性或特定用途适用性的
  默示担保。有关更多详细信息，请参阅 GNU 通用公共许可证。

  您应该已经随本程序收到了一份 GNU 宽通用公共许可证的副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/
#include "defines.h"
#include "phase.h"
#include "kiss_fft.h"
#include "comp.h"
#include "comp_prim.h"
#include "sine.h"

#include <assert.h>
#include <ctype.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

/*---------------------------------------------------------------------------*\

  sample_phase()

  在 FFT_ENC 长度的 DFT 采样阵列上，对各谐波的中心处进行相位采样。

\*---------------------------------------------------------------------------*/
/**
 *  @brief 在 FFT_ENC 长度的 DFT 采样阵列上，对各谐波中心处进行相位采样。
 *
 *  @param model 正弦模型参数
 *  @param H     输出的各谐波相位采样（复数形式，合成滤波器响应）
 *  @param A     频域中的 LPC 分析滤波器响应
 *  @return void
 */
void sample_phase(MODEL *model, 
                  COMP H[], 
                  COMP A[]        /* 频域中的 LPC 分析滤波器 */
                  )                  
{
    int   m, b;
    float r;

    r = TWO_PI/(FFT_ENC);

    /* 在各谐波处采样相位 */

    for(m=1; m<=model->L; m++) {
        b = (int)(m*model->Wo/r + 0.5);
        H[m] = cconj(A[b]);      /* 合成滤波器 1/A 的相位与分析滤波器相反 */
    }
}


/*---------------------------------------------------------------------------*\

   phase_synth_zero_order()

   基于信噪比（SNR）和基于规则的方法合成相位。除 SNR 外不需要其他
   相位参数（SNR 可简化为每帧 1 bit 的浊音/清音判决）。

   每个谐波的相位被建模为由冲激激励的合成滤波器的相位。在许多
   Codec 2 模式中，合成滤波器是一个 LPC 滤波器。与一阶模型不同，
   冲激的位置不需要传输，因此我们使用基于规则的方法生成激励脉冲串。

   考虑一个从 n=0 时刻开始出现脉冲的脉冲串，脉冲以基频 Wo 的速率
   重复出现。时域中的脉冲串对应于频域中的谐波。我们可以用正弦波的
   叠加来构造激励脉冲串：

     for(m=1; m<=L; m++)
       ex[n] = cos(m*Wo*n)

   注意：如果您想尝试生成脉冲串，Octave 脚本 ../octave/phase.m
   是一个示例。

   每个激励谐波的相位为：

     arg(E[m]) = mWo

   其中 E[m] 是复数激励（频域）采样，arg(x) 仅返回复数采样 x 的相位。

   由于在该模型中不传输脉冲位置，我们需要合成它。激励脉冲以 Wo 的
   速率出现，这意味着基波的相位在 N_SAMP 个采样的合成帧中前进
   N_SAMP 个采样。例如，若 Wo 为 pi/20（200 Hz），则在 10ms 帧
   （N_SAMP=80 个采样）中，基波相位前进 (pi/20)*80 = 4*pi，
   即两个完整周期。

   我们生成基波（第一谐波）的激励相位：

     arg[E[1]] = Wo*N_SAMP;

   然后将第 m 次激励谐波的相位与基波相位关联：

     arg(E[m]) = m*arg(E[1])

   该 E[m] 随后通过 LPC 合成滤波器，以确定最终的谐波相位。

   与使用原始相位合成的语音相比：

   - 通过耳机收听，用该模型合成的语音效果不太好。
     通过扬声器收听时则与原始相位非常接近。

   - 如果存在浊音判决错误，语音可能出现咔哒声或噪声感。
     如果浊音（V）语音被误判为清音（UV），由于通过 LPC 合成滤波器
     的频移或色散通常很小，该模型往往会合成出冲激或咔哒声。

   - 与 LPC 幅度建模结合时，质量会进一步下降。我不确定原因，
     理论上认为是共振峰间能量被抬高，使得相位误差更加明显。

   注：

     1/ 该合成模型实际上与简单的 LPC-10 声码器相同，但听起来要好得多。
     为什么？传统观点（AMBE、MELP）认为高质量语音需要混合激励。

     2/ 我相当确信 Lincoln 实验室的正弦编码研究人员（以及同样来自 MIT
     的 xMBE）最先描述了这种零相位模型，我需要查找那篇论文。

     3/ 注意，由于没有尝试保证相位轨迹的连续性，这种方法可能导致相位
     在合成帧边界处出现不连续（激励相位是连续的，但经过 LPC 谱滤波后
     的最终相位不是）。从技术上讲这是一件坏事。然而这实际上可能是
     一件好事，它使相位轨迹略有扰动。需要更多研究，例如测试一种加入
     小的 delta-W 以使浊音谐波的相位轨迹对齐的合成模型。

\*---------------------------------------------------------------------------*/
/**
 *  @brief 零阶相位合成：基于信噪比与规则化方法合成各谐波相位。
 *
 *  @param n_samp   本合成帧的采样数
 *  @param model    正弦模型参数（输入幅度与基音频率，输出相位）
 *  @param ex_phase 基波激励相位（帧间连续，函数内部更新）
 *  @param H        L 个合成滤波器频域采样（复数形式）
 *  @return void
 */
void phase_synth_zero_order(
    int    n_samp,
    MODEL *model,
    float *ex_phase,            /* 基波激励相位 */
    COMP   H[]                  /* L 个合成滤波器频域采样 */

)
{
    int   m;
    float new_phi;
    COMP  Ex[MAX_AMP+1];	  /* 激励采样 */
    COMP  A_[MAX_AMP+1];	  /* 合成的谐波采样 */

    /*
       更新激励基波相位跟踪，这决定了浊音语音中每个基音脉冲的位置。
       经过大量实验，我发现与如下方式对两帧的 Wo 进行内插相比，
       仅使用本帧的 Wo 能够提高清音（UV）的声音质量：

       ex_phase[0] += (*prev_Wo+model->Wo)*N_SAMP/2;
    */

    ex_phase[0] += (model->Wo)*n_samp;
    ex_phase[0] -= TWO_PI*floorf(ex_phase[0]/TWO_PI + 0.5);

    for(m=1; m<=model->L; m++) {

        /* 生成激励 */

        if (model->voiced) {

            Ex[m].real = cosf(ex_phase[0]*m);
            Ex[m].imag = sinf(ex_phase[0]*m);
        }
        else {

            /* 在测试几个样本后，我发现在清音情况下不需要
               LPC 滤波器相位，不过保留它也无妨。
            */
            float phi = TWO_PI*(float)codec2_rand()/CODEC2_RAND_MAX;
            Ex[m].real = cosf(phi);
            Ex[m].imag = sinf(phi);
        }

        /* 使用 LPC 滤波器进行滤波 */

        A_[m].real = H[m].real*Ex[m].real - H[m].imag*Ex[m].imag;
        A_[m].imag = H[m].imag*Ex[m].real + H[m].real*Ex[m].imag;

        /* 修改正弦波相位 */

        new_phi = atan2f(A_[m].imag, A_[m].real+1E-12);
        model->phi[m] = new_phi;
    }

}

/*---------------------------------------------------------------------------*\

  FUNCTION....: mag_to_phase
  AUTHOR......: David Rowe
  DATE CREATED: Jan 2017

  将 http://www.dsprelated.com/showcode/20.php 中的算法移植为 C 语言。
  另见 Octave 函数 mag_to_phase.m

  给定以 dB 为单位的幅度谱，返回最小相位谱。

\*---------------------------------------------------------------------------*/
/**
 *  @brief 由以 dB 为单位的幅度谱计算最小相位谱。
 *
 *  @param phase        输出的 Nfft/2+1 个相位采样，单位为弧度
 *  @param Gdbfk        输入的 Nfft/2+1 个正频率幅度采样，单位为 dB
 *  @param Nfft         FFT 长度
 *  @param fft_fwd_cfg  正向 FFT 配置句柄
 *  @param fft_inv_cfg  逆向 FFT 配置句柄
 *  @return void
 */
void mag_to_phase(float phase[],             /* Nfft/2+1 个输出相位采样，单位为弧度 */
                  float Gdbfk[],             /* Nfft/2+1 个正频率幅度采样，单位为 dB */
                  int Nfft, 
                  codec2_fft_cfg fft_fwd_cfg,
                  codec2_fft_cfg fft_inv_cfg
                  )
{
    COMP Sdb[Nfft], c[Nfft], cf[Nfft], Cf[Nfft];
    int  Ns = Nfft/2+1;
    int  i;

    /* 填充负频率分量，1/Nfft 用于补偿
       kiss fft 的 ifft 不做缩放的问题 */

    Sdb[0].real = Gdbfk[0];
    Sdb[0].imag = 0.0;
    for(i=1; i<Ns; i++) {
        Sdb[i].real = Sdb[Nfft-i].real = Gdbfk[i];
        Sdb[i].imag = Sdb[Nfft-i].imag = 0.0;
    }

    /* 由对数幅度谱计算实倒谱 */

    codec2_fft(fft_inv_cfg, Sdb, c);
    for(i=0; i<Nfft; i++) {
        c[i].real /= (float)Nfft;
        c[i].imag /= (float)Nfft;
    }

    /* 折叠倒谱，将单位圆外的非最小相位零点映射到圆内 */

    cf[0] = c[0];
    for(i=1; i<Ns-1; i++) {
        cf[i] = cadd(c[i],c[Nfft-i]);
    }
    cf[Ns-1] = c[Ns-1];
    for(i=Ns; i<Nfft; i++) {
        cf[i].real = 0.0;
        cf[i].imag = 0.0;
    }

    /* Cf = dB 幅度 + j * 最小相位 */

    codec2_fft(fft_fwd_cfg, cf, Cf);

    /*  数学上我们应该使用 log(x)，而不是 20*log10(x)，
        因此需要对相位进行缩放来补偿这一差异：
        log(x) = 20*log10(x)/scale */
                          
    float scale = (20.0/logf(10.0));
    
    for(i=0; i<Ns; i++) {
        phase[i] = Cf[i].imag/scale;
    }

    
}
