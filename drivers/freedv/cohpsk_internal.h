/*---------------------------------------------------------------------------*\

  FILE........: cohpsk_internal.h
  AUTHOR......: David Rowe
  DATE CREATED: March 2015

  实现相干 PSK 频分复用（FDM）调制解调器的函数。

\*---------------------------------------------------------------------------*/

/*
  版权所有 (C) 2015 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  分发本程序是希望它有用，但没有任何担保；甚至没有对
  适销性或特定用途适用性的默示担保。有关更多详细信息，
  请参阅 GNU 通用公共许可证。

  您应该已随本程序收到一份 GNU 宽通用公共许可证副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#ifndef __COHPSK_INTERNAL__
#define __COHPSK_INTERNAL__

#define NCT_SYMB_BUF      (2*NSYMROWPILOT+2)
#define ND                2                           /* 分集因子，ND 为 1 表示无分集，ND 为 2 表示原始信号加
                                                         一份副本 */
#define NSW               4                           /* 同步搜索窗的帧数 */
#define COHPSK_ND         2                           /* 分集因子         */
#define COHPSK_M          100                         /* 过采样率 */
#define COHPSK_NSYM       6
#define COHPSK_NFILTER    (COHPSK_NSYM*COHPSK_M)
#define COHPSK_EXCESS_BW  0.5                         /* 根奈奎斯特滤波器的多余带宽因子 */
#define COHPSK_NT         5                           /* 用于估计定时的符号数 */

#include "fdmdv_internal.h"
#include "kiss_fft.h"

/** COHPSK 调制解调器内部状态结构 */
struct COHPSK {
    COMP         ch_fdm_frame_buf[NSW*NSYMROWPILOT*COHPSK_M];  /* 来自信道的若干帧符号缓冲区              */
    float        pilot2[2*NPILOTSFRAME][COHPSK_NC];
    float        phi_[NSYMROWPILOT][COHPSK_NC*ND];      /* 本帧接收数据符号的相位估计                */
    float        amp_[NSYMROW][COHPSK_NC*ND];           /* 本帧接收数据符号的幅度估计                */
    COMP         rx_symb[NSYMROWPILOT][COHPSK_NC*ND];   /* 解调后的符号                              */
    float        f_est;
    COMP         rx_filter_memory[COHPSK_NC*ND][COHPSK_NFILTER];
    COMP         ct_symb_buf[NCT_SYMB_BUF][COHPSK_NC*ND];
    int          ct;                                    /* 粗定时偏移（以符号为单位）                */
    float        rx_timing;                             /* 帧内最后一个符号的精细定时                */
    int          nin;                                   /* 下一个符号需要输入的样本数                */
    float        f_fine_est;
    COMP         ff_rect;
    COMP         ff_phase;
    COMP         ct_symb_ff_buf[NSYMROWPILOT+2][COHPSK_NC*ND];
    int          sync;
    int          sync_timer;

    int          frame;
    float        ratio;

    float        sig_rms;
    float        noise_rms;

    struct FDMDV *fdmdv;

    int           verbose;

    int          *ptest_bits_coh_tx;
    int          *ptest_bits_coh_rx[2];
    int          *ptest_bits_coh_end;

    /* 使用导频统计误码 */

    int           npilotbits;
    int           npilotbiterrors;

    /* 用于测试 Octave 到 C 移植的可选日志变量 */

    COMP          *rx_baseband_log;
    int            rx_baseband_log_col_index;
    int            rx_baseband_log_col_sz;

    COMP          *rx_filt_log;
    int            rx_filt_log_col_index;
    int            rx_filt_log_col_sz;

    COMP          *ch_symb_log;
    int            ch_symb_log_r;
    int            ch_symb_log_col_sz;

    float         *rx_timing_log;
    int            rx_timing_log_index;

    /* 分集合并前的解调比特，用于测试/仪表测量目的 */

    float          rx_bits_lower[COHPSK_BITS_PER_FRAME];
    float          rx_bits_upper[COHPSK_BITS_PER_FRAME];

    /* 用于测试/仪表测量的每个载波的发射幅度加权 */

    float          carrier_ampl[COHPSK_NC*ND];

    /* 启用简单频偏估计模式的标志 */
    int            freq_est_mode_reduced;
};

void bits_to_qpsk_symbols(COMP tx_symb[][COHPSK_NC*COHPSK_ND], int tx_bits[], int nbits);
void qpsk_symbols_to_bits(struct COHPSK *coh, float rx_bits[], COMP ct_symb_buf[][COHPSK_NC*COHPSK_ND]);
void tx_filter_and_upconvert_coh(COMP tx_fdm[], int Nc, const COMP tx_symbols[],
                                 COMP tx_filter_memory[COHPSK_NC][COHPSK_NSYM],
                                 COMP phase_tx[], COMP freq[],
                                 COMP *fbb_phase, COMP fbb_rect);
void fdm_downconvert_coh(COMP rx_baseband[COHPSK_NC][COHPSK_M+COHPSK_M/P], int Nc, COMP rx_fdm[], COMP phase_rx[], COMP freq[], int nin);
void rx_filter_coh(COMP rx_filt[COHPSK_NC+1][P+1], int Nc, COMP rx_baseband[COHPSK_NC+1][COHPSK_M+COHPSK_M/P], COMP rx_filter_memory[COHPSK_NC+1][COHPSK_NFILTER], int nin);
void frame_sync_fine_freq_est(struct COHPSK *coh, COMP ch_symb[][COHPSK_NC*COHPSK_ND], int sync, int *next_sync);
void fine_freq_correct(struct COHPSK *coh, int sync, int next_sync);
int sync_state_machine(struct COHPSK *coh, int sync, int next_sync);
int cohpsk_fs_offset(COMP out[], COMP in[], int n, float sample_rate_ppm);

#endif
