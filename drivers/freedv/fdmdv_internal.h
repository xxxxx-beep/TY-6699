/*---------------------------------------------------------------------------*\

  FILE........: fdmdv_internal.h
  AUTHOR......: David Rowe
  DATE CREATED: April 16 2012

  FDMDV 内部函数的头文件，通过本头文件暴露内部函数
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

#ifndef __FDMDV_INTERNAL__
#define __FDMDV_INTERNAL__

#include "comp.h"
#include "codec2_fdmdv.h"
#include "codec2_fft.h"

/*---------------------------------------------------------------------------*\

                               宏定义

\*---------------------------------------------------------------------------*/

#ifndef PI
#define PI             3.141592654
#endif
#define FS                    8000  /* 采样率（Hz）                                                        */
#define T                 (1.0/FS)  /* 采样周期（秒）                                                      */
#define RS                      50  /* 符号率（Hz）                                                        */
#define NC                      20  /* 数据载波的最大数量（外加中心的一个导频载波）                        */
#define NB                       2  /* QPSK 调制每符号的比特数                                             */
#define RB              (NC*RS*NB)  /* 比特率                                                              */
#define M_FAC                  (FS/RS)  /* 过采样因子                                                      */
#define NSYM                     6  /* 滤波所跨越的符号数                                                  */
#define NFILTER            (NSYM*M_FAC) /* 采样率为 M 时发射/接收滤波器的尺寸                              */

#define FSEP                    75  /* 载波之间的默认间隔（Hz）                                            */

#define NT                       5  /* 用于估计定时的符号数                                                */
#define P                        4  /* 初始接收符号滤波输出所用的过采样因子                                */
#define Q                     (M_FAC/4) /* 初始接收符号滤波输入所用的过采样因子                            */
#define NRXDEC                  31  /* 接收抽取滤波器的抽头数                                              */

#define NPILOT_LUT                 (4*M_FAC)    /* 导频查找表的样本数                                      */
#define NPILOTCOEFF                   30    /* 低通滤波器中的 FIR 滤波器系数个数                           */
#define NPILOTBASEBAND (NPILOTCOEFF+M_FAC+M_FAC/P)  /* 导频低通滤波所需的导频基带样本数                    */
#define NPILOTLPF                  (4*M_FAC)    /* 对导频做 DFT 所用的样本数，即导频估计窗长度             */
#define MPILOTFFT                    256

#define NSYNC_MEM                6

#define NRX_FDM_MEM (NFILTER+M_FAC+M_FAC/P)           /* 接收滤波器内存的尺寸          */
#define NRXDECMEM   (NRXDEC+M_FAC+M_FAC/P)            /* 接收抽取滤波器内存的尺寸      */

/* 平均滤波器系数 */

#define TRACK_COEFF              0.5
#define SNR_COEFF                0.9       /* SNR 估计平均滤波器系数 */

/*---------------------------------------------------------------------------*\

                               状态结构体

\*---------------------------------------------------------------------------*/

struct FDMDV {

    int   Nc;
    float fsep;

    /* 测试数据（测试帧）状态 */

    int  ntest_bits;
    int  current_test_bit;
    int *rx_test_bits_mem;

    /* 调制器 */

    int   old_qpsk_mapping;
    int   tx_pilot_bit;
    COMP  prev_tx_symbols[NC+1];
    COMP  tx_filter_memory[NC+1][NSYM];
    COMP  phase_tx[NC+1];
    COMP  freq[NC+1];
    float freq_pol[NC+1];

    /* 解调器侧的导频生成 */

    COMP pilot_lut[NPILOT_LUT];
    int  pilot_lut_index;
    int  prev_pilot_lut_index;

    /* 频偏估计状态 */

    codec2_fft_cfg fft_pilot_cfg;
    COMP pilot_baseband1[NPILOTBASEBAND];
    COMP pilot_baseband2[NPILOTBASEBAND];
    COMP pilot_lpf1[NPILOTLPF];
    COMP pilot_lpf2[NPILOTLPF];
    COMP S1[MPILOTFFT];
    COMP S2[MPILOTFFT];

    /* 基带至低中频载波状态 */

    COMP  fbb_rect;
    float fbb_pol;
    COMP  fbb_phase_tx;
    COMP  fbb_phase_rx;

    /* 频偏校正状态 */

    float foff;
    COMP foff_phase_rect;
    float foff_filt;

    /* 解调器 */

    COMP  rxdec_lpf_mem[NRXDECMEM];
    COMP  rx_fdm_mem[NRX_FDM_MEM];
    COMP  phase_rx[NC+1];
    COMP  rx_filter_mem_timing[NC+1][NT*P];
    float rx_timing;
    COMP  phase_difference[NC+1];
    COMP  prev_rx_symbols[NC+1];

    /* 同步状态机 */

    int  sync_mem[NSYNC_MEM];
    int  fest_state;
    int  sync;
    int  timer;

    /* SNR 估计状态 */

    float sig_est[NC+1];
    float noise_est[NC+1];

    /* 信道仿真 */

    float sig_pwr_av;
};

/*---------------------------------------------------------------------------*\

                              函数原型

\*---------------------------------------------------------------------------*/

void bits_to_dqpsk_symbols(COMP tx_symbols[], int Nc, COMP prev_tx_symbols[], int tx_bits[], int *pilot_bit, int old_qpsk_mapping);
void tx_filter(COMP tx_baseband[NC+1][M_FAC], int Nc, COMP tx_symbols[], COMP tx_filter_memory[NC+1][NSYM]);
void fdm_upconvert(COMP tx_fdm[], int Nc, COMP tx_baseband[NC+1][M_FAC], COMP phase_tx[], COMP freq_tx[],
                   COMP *fbb_phase, COMP fbb_rect);
void tx_filter_and_upconvert(COMP tx_fdm[], int Nc, COMP tx_symbols[],
                             COMP tx_filter_memory[NC+1][NSYM],
                             COMP phase_tx[], COMP freq[], COMP *fbb_phase, COMP fbb_rect);
void generate_pilot_fdm(COMP *pilot_fdm, int *bit, float *symbol, float *filter_mem, COMP *phase, COMP *freq);
void generate_pilot_lut(COMP pilot_lut[], COMP *pilot_freq);
float rx_est_freq_offset(struct FDMDV *f, COMP rx_fdm[], int nin, int do_fft);
void lpf_peak_pick(float *foff, float *max, COMP pilot_baseband[], COMP pilot_lpf[], codec2_fft_cfg fft_pilot_cfg, COMP S[], int nin, int do_fft);
void fdm_downconvert(COMP rx_baseband[NC+1][M_FAC+M_FAC/P], int Nc, COMP rx_fdm[], COMP phase_rx[], COMP freq[], int nin);
void rxdec_filter(COMP rx_fdm_filter[], COMP rx_fdm[], COMP rxdec_lpf_mem[], int nin);
void rx_filter(COMP rx_filt[NC+1][P+1], int Nc, COMP rx_baseband[NC+1][M_FAC+M_FAC/P], COMP rx_filter_memory[NC+1][NFILTER], int nin);
void down_convert_and_rx_filter(COMP rx_filt[NC+1][P+1], int Nc, COMP rx_fdm[],
                                COMP rx_fdm_mem[], COMP phase_rx[], COMP freq[],
                                float freq_pol[], int nin, int dec_rate);
float rx_est_timing(COMP  rx_symbols[], int Nc,
		    COMP  rx_filt[NC+1][P+1],
		    COMP  rx_filter_mem_timing[NC+1][NT*P],
		    float env[],
		    int   nin,
                    int   m);
float qpsk_to_bits(int rx_bits[], int *sync_bit, int Nc, COMP phase_difference[], COMP prev_rx_symbols[], COMP rx_symbols[], int old_qpsk_mapping);
void snr_update(float sig_est[], float noise_est[], int Nc, COMP phase_difference[]);
int freq_state(int *reliable_sync_bit, int sync_bit, int *state, int *timer, int *sync_mem);
float calc_snr(int Nc, float sig_est[], float noise_est[]);

#endif
