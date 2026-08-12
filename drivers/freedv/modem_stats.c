/*---------------------------------------------------------------------------*\

  文件........: modem_stats.c
  作者........: David Rowe
  创建日期....: 2015年6月

  用于从fdmdv和cohpsk调制解调器返回解调统计信息的通用函数。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2015 David Rowe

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
#include <math.h>
#include "modem_stats.h"
#include "codec2_fdmdv.h"

/**
 * @brief 初始化调制解调器统计结构
 * @param f 指向MODEM_STATS结构的指针
 */
void modem_stats_open(struct MODEM_STATS *f)
{
    int i;

    /* 将所有统计数据清零 */

    memset(f, 0, sizeof(struct MODEM_STATS));

    /* 初始化FFT */
    
    for(i=0; i<2*MODEM_STATS_NSPEC; i++)
	f->fft_buf[i] = 0.0;
    f->fft_cfg = kiss_fft_alloc (2*MODEM_STATS_NSPEC, 0, NULL, NULL);
    assert(f->fft_cfg != NULL);

}

/**
 * @brief 关闭调制解调器统计结构并释放资源
 * @param f 指向MODEM_STATS结构的指针
 */
void modem_stats_close(struct MODEM_STATS *f)
{
    KISS_FFT_FREE(f->fft_cfg);
}

/*---------------------------------------------------------------------------*\

  函数....: modem_stats_get_rx_spectrum()
  作者....: David Rowe
  创建日期: 2012年6月9日

  以dB为单位返回接收信号的MODEM_STATS_NSPEC点幅度谱。
  频谱样本经过缩放，使0dB为峰值，适合绘图的范围为0到-40dB。

  注意：目前仅使用复输入信号的实部。输入采用复变量是为了
  与其他接收信号处理兼容。

  通过将接收到的电平映射为颜色，连续调用可用于构建瀑布图或
  频谱图。

  频谱的时间-频率分辨率可通过调整MODEM_STATS_NSPEC来改变。
  注意：需要2*MODEM_STATS_NSPEC大小的FFT才能获得MODEM_STATS_NSPEC
  个输出点。MODEM_STATS_NSPEC必须是2的幂。

  请参阅octave/tget_spec.m了解使用Octave的实时频谱显示演示。
  该演示对输出进行时间平均以获得更平滑的显示：

     av = 0.9*av + 0.1*mag_dB

\*---------------------------------------------------------------------------*/

/**
 * @brief 计算接收信号的幅度谱（dB）
 * @param f 指向MODEM_STATS结构的指针
 * @param mag_spec_dB 输出的幅度谱（dB）数组
 * @param rx_fdm 输入的复接收信号数组
 * @param nin 输入样本的数量
 */
void modem_stats_get_rx_spectrum(struct MODEM_STATS *f, float mag_spec_dB[], COMP rx_fdm[], int nin)
{
    int   i,j;
    COMP  fft_in[2*MODEM_STATS_NSPEC];
    COMP  fft_out[2*MODEM_STATS_NSPEC];
    float full_scale_dB;

    /* 更新输入样本缓冲区 */

    for(i=0; i<2*MODEM_STATS_NSPEC-nin; i++)
	f->fft_buf[i] = f->fft_buf[i+nin];
    for(j=0; j<nin; j++,i++)
	f->fft_buf[i] = rx_fdm[j].real;
    assert(i == 2*MODEM_STATS_NSPEC);

    /* 加窗并执行FFT */

    for(i=0; i<2*MODEM_STATS_NSPEC; i++) {
	fft_in[i].real = f->fft_buf[i] * (0.5 - 0.5*cosf((float)i*2.0*M_PI/(2*MODEM_STATS_NSPEC)));
	fft_in[i].imag = 0.0;
    }

    kiss_fft(f->fft_cfg, (kiss_fft_cpx *)fft_in, (kiss_fft_cpx *)fft_out);

    /* FFT将电平为1的信号缩放至FDMDV_NSPEC */

    full_scale_dB = 20*log10(MODEM_STATS_NSPEC*FDMDV_SCALE);

    /* 缩放并转换为dB */

    for(i=0; i<MODEM_STATS_NSPEC; i++) {
	mag_spec_dB[i]  = 10.0*log10f(fft_out[i].real*fft_out[i].real + fft_out[i].imag*fft_out[i].imag + 1E-12);
	mag_spec_dB[i] -= full_scale_dB;
    }
}
