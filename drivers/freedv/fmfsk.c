/*---------------------------------------------------------------------------*\

  FILE........: fmfsk.c
  AUTHOR......: Brady O'Brien
  DATE CREATED: 6 February 2016

  用于FreeDV B模式及其他应用的FM+ME+FSK调制解调器C语言实现
  （更好的APRS，有人用吗？）

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2016 David Rowe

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

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stdio.h>


#include "fmfsk.h"
#include "modem_probe.h"
#include "comp_prim.h"

#define STD_PROC_BITS 96

/**
 * @brief 创建并初始化一个新的FMFSK调制解调器实例
 *
 * @param Fs 
 * @param Rb 
 * @return 
 */
struct FMFSK * fmfsk_create(int Fs,int Rb){
    assert( Fs % (Rb*2) == 0 );  /* 采样频率必须能被符号率整除*/
    
    int nbits = STD_PROC_BITS;
    
    /* 分配结构体*/
    struct FMFSK *fmfsk = malloc(sizeof(struct FMFSK));
    if(fmfsk==NULL) return NULL;
    
    /* 设置静态参数*/
    fmfsk->Rb = Rb;
    fmfsk->Rs = Rb*2;
    fmfsk->Fs = Fs;
    fmfsk->Ts = Fs/fmfsk->Rs;
    fmfsk->N = nbits*2*fmfsk->Ts;
    fmfsk->nmem = fmfsk->N+(fmfsk->Ts*4);
    fmfsk->nsym = nbits*2;
    fmfsk->nbit = nbits;
    
    /* 设置解调器状态*/
    fmfsk->lodd = 0;
    fmfsk->nin = fmfsk->N;
    fmfsk->snr_mean = 0;
    
    float *oldsamps = malloc(sizeof(float)*fmfsk->nmem);
    if(oldsamps == NULL){
        free(fmfsk);
        return NULL;
    }
    
    fmfsk->oldsamps = oldsamps;

    fmfsk->stats = (struct MODEM_STATS*)malloc(sizeof(struct MODEM_STATS));
    if (fmfsk->stats == NULL) {
        free(oldsamps);
        free(fmfsk);
        return NULL;
    }
    
    return fmfsk;
}

/**
 * @brief 销毁FMFSK调制解调器实例并释放内存
 *
 * @param fmfsk 
 */
void fmfsk_destroy(struct FMFSK *fmfsk){
    free(fmfsk->oldsamps);
    free(fmfsk);
}

/**
 * @brief 返回下一个解调周期所需的输入采样数
 *
 * @param fmfsk 
 * @return 
 */
uint32_t fmfsk_nin(struct FMFSK *fmfsk){
    return (uint32_t)fmfsk->nin;
}

/**
 * @brief 获取FMFSK解调器的统计信息
 *
 * @param fmfsk 
 * @param stats 
 */
void fmfsk_get_demod_stats(struct FMFSK *fmfsk,struct MODEM_STATS *stats){
    /* 从内部统计信息复制，注意我们不能完全覆盖stats
       因为调用者还需要其他状态，同时我们希望在各种调制解调器类型之间
       为freedv_api提供一致的接口。
    */

    stats->clock_offset = fmfsk->stats->clock_offset;
    stats->snr_est = fmfsk->stats->snr_est;           // TODO: 改为SNR而非Eb/No
    stats->rx_timing = fmfsk->stats->rx_timing;
    stats->foff = fmfsk->stats->foff;

    stats->neyesamp = fmfsk->stats->neyesamp;
    stats->neyetr = fmfsk->stats->neyetr;
    memcpy(stats->rx_eye, fmfsk->stats->rx_eye, sizeof(stats->rx_eye));

    /* 这些字段在FSK中不使用，因此设置为合理值*/

    stats->sync = 0;
    stats->nr = fmfsk->stats->nr;
    stats->Nc = fmfsk->stats->Nc;
}

/**
 * @brief 对输入比特进行曼彻斯特编码并生成FMFSK调制采样
 *
 * @param fmfsk 
 * @param fmfsk_out 
 * @param bits_in 
 */
void fmfsk_mod(struct FMFSK *fmfsk, float fmfsk_out[],uint8_t bits_in[]){
    int i,j;
    int nbit = fmfsk->nbit;
    int Ts = fmfsk->Ts;
    
    for(i=0; i<nbit; i++){
        /* 保存曼彻斯特编码的0*/
        if(bits_in[i] == 0){
            for(j=0; j<Ts; j++)
                fmfsk_out[   j+i*Ts*2] = -1;
            for(j=0; j<Ts; j++)
                fmfsk_out[Ts+j+i*Ts*2] =  1;
        } else {
        /* 保存曼彻斯特编码的1*/
            for(j=0; j<Ts; j++)
                fmfsk_out[   j+i*Ts*2] =  1;
            for(j=0; j<Ts; j++)
                fmfsk_out[Ts+j+i*Ts*2] = -1;
        }
    }
}

/**
 * @brief 解调FMFSK采样，输出接收比特并更新统计信息
 *
 * @param fmfsk 
 * @param rx_bits 
 * @param fmfsk_in 
 */
void fmfsk_demod(struct FMFSK *fmfsk, uint8_t rx_bits[],float fmfsk_in[]){
    int i,j,k;
    int Ts          = fmfsk->Ts;
    int Fs          = fmfsk->Fs;
    int Rs          = fmfsk->Rs;
    int nin         = fmfsk->nin;
    int N           = fmfsk->N;
    int nsym        = fmfsk->nsym;
    int nbit        = fmfsk->nbit;
    int nmem        = fmfsk->nmem;
    float *oldsamps = fmfsk->oldsamps;
    int nold        =  nmem-nin;
    COMP phi_ft,dphi_ft;    /* 用于精细定时估计器的相位和增量相位*/
    float t;
    COMP x;                 /* 神奇的精细定时角度*/
    float norm_rx_timing,old_norm_rx_timing,d_norm_rx_timing,appm;
    int rx_timing,sample_offset;
    int next_nin;
    float apeven,apodd;     /* 偶数或奇数流正确的近似概率*/
    float currv,mdiff,lastv;
    int neyesamp;
    int neyeoffset;
    float eye_max;
    uint8_t mbit;
    float var_signal = 0, var_noise = 0, lastFabsV;
    
    /* 移入nin个采样*/
    memmove(&oldsamps[0]   , &oldsamps[nmem-nold], sizeof(float)*nold);
    memcpy (&oldsamps[nold], &fmfsk_in[0]        , sizeof(float)*nin );
    
    /* 为滤波分配内存*/
    float *rx_filt = alloca(sizeof(float)*(nsym+1)*Ts);
    
    /* 在每个偏移处对Ts个输入符号进行积分*/
    for(i=0; i<(nsym+1)*Ts; i++){
        t=0;
        /* 对若干采样进行积分*/
        for(j=i;j<i+Ts;j++){
            t += oldsamps[j];
        }
        rx_filt[i] = t;
    }
    
    /*
     *  精细定时估计
     *
     * 利用曼彻斯特编码在Rs/2处提供的谱线估计精细定时
     * 我们需要用它来同步到曼彻斯特码字。
     */
    
    /* 初始化精细定时提取器*/
    phi_ft.real = 1;
    phi_ft.imag = 0;
    
    /* 设置增量相位*/ 
    dphi_ft.real = cosf(2*M_PI*((float)Rs)/((float)Fs));
    dphi_ft.imag = sinf(2*M_PI*((float)Rs)/((float)Fs));
    
    x.real = 0;
    x.imag = 0;
    
    for(i=0; i<(nsym+1)*Ts; i++){
        /* 应用非线性*/
        t = rx_filt[i]*rx_filt[i];
        
        /* 将Rs/2下变频到DC并累加*/
        x = cadd(x,fcmult(t,phi_ft));
        
        /* 旋转下变频振荡器*/
        phi_ft = cmult(dphi_ft,phi_ft);
        modem_probe_samp_c("t_phi_ft",&phi_ft,1);
    }
    
    /* 计算归一化RX定时，使用David的魔数*/
    norm_rx_timing =  atan2f(x.imag,x.real)/(2*M_PI) - .42;
    rx_timing = (int)lroundf(norm_rx_timing*(float)Ts);
    
    old_norm_rx_timing = fmfsk->norm_rx_timing;
    fmfsk->norm_rx_timing = norm_rx_timing;
    
    /* 估计采样时钟偏移*/
    d_norm_rx_timing = norm_rx_timing - old_norm_rx_timing;
    
    /* 滤除因nin变化引起的大跳变*/
    if(fabsf(d_norm_rx_timing) < .2){
        appm = 1e6*d_norm_rx_timing/(float)nsym;
        fmfsk->ppm = .9*fmfsk->ppm + .1*appm;
    }
    
    /* 计算采样点的偏移量*/
    sample_offset = (Ts/2)+Ts+rx_timing-1;
    
    /* 如果精细定时偏差较大，请求下次发送更多或更少的采样
     * 足够远。这也使得容忍时钟偏移成为可能 */
    next_nin = N;
    if(norm_rx_timing > -.2)
        next_nin += Ts/2;
    if(norm_rx_timing < -.65)
        next_nin -= Ts/2;
    fmfsk->nin = next_nin;
    
    /* 将本轮的第一个差值设为上一轮的最后一个采样，
     * 用于奇数流 */
    lastv = fmfsk->lodd;
    lastFabsV = fabs(lastv);
    apeven = 0;
    apodd = 0;
    for(i=0; i<nsym; i++){
        /* 采样一个滤波后的值*/
        currv = rx_filt[sample_offset+(i*Ts)];
        modem_probe_samp_f("t_symsamp",&currv,1);
        mdiff = lastv - currv;
        mbit = mdiff>0 ? 1 : 0;
        lastv = currv;

        // 计算信号方差。注意均值为零
        var_signal += currv * currv;

        /* 计算采样（符号）之间噪声的方差。一种快速方差估计方法
         * 无需计算均值，可以通过微分（去除均值）然后
         * 除以2。对采样取绝对值，因为我们在观察采样之间的接近程度
         * 就好像它们都是相同的极性/符号一样。  */
        currv = fabs(currv);
        var_noise += (currv - lastFabsV) * (currv - lastFabsV);
        lastFabsV = currv;
        
        mdiff = mdiff>0 ? mdiff : 0-mdiff;
        
        /* 将比特放入对应的流中*/
        if((i%2)==1){
            apeven += mdiff;
            /* 偶数流放在最低有效位*/
            rx_bits[i>>1] |= mbit ? 0x1 : 0x0;
        }else{
            apodd += mdiff;
            /* 奇数流放在次最低有效位*/
            rx_bits[i>>1]  = mbit ? 0x2 : 0x0;
        }
    }

    /* 通过微分计算时除以2以校正方差。*/
    var_noise *= 0.5;

    if(apeven>apodd){
        /* 清零输出比特流中的奇数比特*/
        for(i=0;i<nbit;i++)
            rx_bits[i] &= 0x1;
    }else{
        /* 将奇数位移到最低有效位，偶数位被移出*/
        for(i=0;i<nbit;i++)
            rx_bits[i] = (rx_bits[i]&0x2)>>1;
    }
    
    /* 保存积分流的最后一个采样用于下一轮解调*/
    fmfsk->lodd = lastv;
    
    /* 保存解调统计信息*/
    fmfsk->stats->Nc = 0;
    fmfsk->stats->nr = 0;
        
    /* 时钟偏移和RX定时是我们在此仅知道的信息*/
    fmfsk->stats->clock_offset = fmfsk->ppm;
    fmfsk->stats->rx_timing = (float)rx_timing;
        
    /* 将其他所有项清零*/
    fmfsk->stats->foff = 0;

    /* 使用移动平均平滑SNR显示*/
    if(fmfsk->snr_mean < 0.1)
        fmfsk->snr_mean = (10.0 * log10f(var_signal / var_noise));
    else
        fmfsk->snr_mean = 0.9 * fmfsk->snr_mean + 0.1 * (10.0 * log10f(var_signal / var_noise));
    fmfsk->stats->snr_est = fmfsk->snr_mean;
        
    /* 收集眼图*/
    /* 为眼图采样*/
    neyesamp = fmfsk->stats->neyesamp = Ts*4;
    neyeoffset = sample_offset+(Ts*2*28);
        
    fmfsk->stats->neyetr = 8;
    for(k=0; k<fmfsk->stats->neyetr; k++)
        for(j=0; j<neyesamp; j++)                                 
            fmfsk->stats->rx_eye[k][j] = rx_filt[k*neyesamp+neyeoffset+j];
    //fmfsk->stats->rx_eye[k][j] = fmfsk_in[k*neyesamp+neyeoffset+j];
    eye_max = 0;
        
    /* 将眼图归一化到+/-1范围*/
    for(i=0; i<fmfsk->stats->neyetr; i++)
        for(j=0; j<neyesamp; j++)
            if(fabsf(fmfsk->stats->rx_eye[i][j])>eye_max)
                eye_max = fabsf(fmfsk->stats->rx_eye[i][j]);
        
    for(i=0; i<fmfsk->stats->neyetr; i++)
        for(j=0; j<neyesamp; j++)
            fmfsk->stats->rx_eye[i][j] = (fmfsk->stats->rx_eye[i][j]/(2*eye_max))+.5;
    
    modem_probe_samp_f("t_norm_rx_timing",&norm_rx_timing,1);
    modem_probe_samp_f("t_rx_filt",rx_filt,(nsym+1)*Ts);
}
