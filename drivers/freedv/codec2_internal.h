/*---------------------------------------------------------------------------*\

  FILE........: codec2_internal.h
  AUTHOR......: David Rowe
  DATE CREATED: April 16 2012

  Codec2 内部状态的头文件，通过本头文件暴露内部状态
  以便于测试。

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

#ifndef __CODEC2_INTERNAL__
#define __CODEC2_INTERNAL__

#include "codec2_fft.h"
#include "newamp1.h"
#include "newamp2.h"

/** Codec2 编解码器内部状态结构 */
struct CODEC2 {
    int           mode;
    C2CONST       c2const;
    int           Fs;
    int           n_samp;
    int           m_pitch;
    codec2_fft_cfg  fft_fwd_cfg;           /* 正向 FFT 配置                             */
    codec2_fftr_cfg fftr_fwd_cfg;          /* 正向实数 FFT 配置                         */
    float        *w;	                   /* [m_pitch] 时域汉明窗                      */
    COMP          W[FFT_ENC];	           /* w[] 的 DFT                                */
    float        *Pn;	                   /* [2*n_samp] 梯形合成窗                     */
    float        *bpf_buf;                 /* 带通滤波器缓冲区                          */
    float        *Sn;                      /* [m_pitch] 输入语音                        */
    float         hpf_states[2];           /* 高通滤波器状态                            */
    void         *nlp;                     /* 基音预测器状态                            */
    int           gray;                    /* 非零表示使用格雷编码                      */

    codec2_fftr_cfg  fftr_inv_cfg;         /* 逆向 FFT 配置                             */
    float        *Sn_;	                   /* [2*n_samp] 合成输出语音                   */
    float         ex_phase;                /* 激励模型的相位轨迹                        */
    float         bg_est;                  /* 后置滤波器的背景噪声估计                  */
    float         prev_f0_enc;             /* 前一帧的 f0 估计值                        */
    MODEL         prev_model_dec;          /* 前一帧的模型参数                          */
    float         prev_lsps_dec[LPC_ORD];  /* 前一帧的 LSP                              */
    float         prev_e_dec;              /* 前一帧的 LPC 能量                         */

    int           lpc_pf;                  /* LPC 后置滤波器开启                        */
    int           bass_boost;              /* LPC 后置滤波器低音增强                    */
    float         beta;                    /* LPC 后置滤波器参数                        */
    float         gamma;

    float         xq_enc[2];               /* 基音与能量联合 VQ 状态                    */
    float         xq_dec[2];

    int           smoothing;               /* 为有误差的信道启用平滑                    */
    float        *softdec;                 /* 可选的来自解调器的软判决比特              */

    /* newamp1 状态 */

    float          rate_K_sample_freqs_kHz[NEWAMP1_K];
    float          prev_rate_K_vec_[NEWAMP1_K];
    float          Wo_left;
    int            voicing_left;
    codec2_fft_cfg phase_fft_fwd_cfg;
    codec2_fft_cfg phase_fft_inv_cfg;
    
    /*newamp2 状态（同时使用 newamp1 的状态）*/
    float 			energy_prev ;
    float          n2_rate_K_sample_freqs_kHz[NEWAMP2_K];
    float          n2_prev_rate_K_vec_[NEWAMP2_K];
    float          n2_pwb_rate_K_sample_freqs_kHz[NEWAMP2_16K_K];
    float          n2_pwb_prev_rate_K_vec_[NEWAMP2_16K_K];

    /* 用于为深度学习实验导出特征 */
    FILE *flspEWov;

    /* 所选模式的编码/解码函数指针 */
    void (*encode)(struct CODEC2 *c2, unsigned char * bits, short speech[]);
    void (*decode)(struct CODEC2 *c2, short speech[], const unsigned char * bits);
    void (*decode_ber)(struct CODEC2 *c2, short speech[], const unsigned char * bits, float ber_est);
};

// 测试与调试
/**
 * @brief 分析一帧语音，提取正弦模型参数
 * @param c2 Codec2 状态指针
 * @param model 输出的正弦模型参数
 * @param speech 输入语音帧
 */
void analyse_one_frame(struct CODEC2 *c2, MODEL *model, short speech[]);
/**
 * @brief 根据模型参数合成一帧语音
 * @param c2 Codec2 状态指针
 * @param speech 输出合成语音帧
 * @param model 输入正弦模型参数
 * @param Aw 合成滤波器的频率响应
 * @param gain 增益因子
 */
void synthesise_one_frame(struct CODEC2 *c2, short speech[], MODEL *model,
			  COMP Aw[], float gain);
#endif
