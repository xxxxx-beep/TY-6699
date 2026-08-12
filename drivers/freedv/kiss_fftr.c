/*
版权所有 (c) 2003-2004, Mark Borgerding

保留所有权利。

在满足以下条件的前提下，允许以源代码和二进制形式重新分发和使用本软件（无论是否经过修改）：

    * 源代码的重新分发必须保留上述版权声明、本条件列表以及以下免责声明。
    * 二进制形式的重新分发必须在随分发提供的文档和/或其他材料中再现上述版权声明、本条件列表以及以下免责声明。
    * 未经事先书面许可，不得使用作者或任何贡献者的姓名来背书或推广基于本软件派生的产品。

本软件由版权持有人和贡献者"按原样"提供，不提供任何明示或暗示的担保，包括但不限于对适销性和特定用途适用性的暗示担保。在任何情况下，版权所有者或贡献者均不对任何直接、间接、附带、特殊、惩戒性或后果性损害（包括但不限于替代商品或服务的采购、使用损失、数据损失或利润损失或业务中断）承担责任，无论该等损害是否基于任何责任理论，无论是合同责任、严格责任还是侵权责任（包括过失或其他），即使已被告知此类损害的可能性。
*/

#include "kiss_fftr.h"
#include "_kiss_fft_guts.h"
#include "assert.h"

struct kiss_fftr_state{
    kiss_fft_cfg substate;
    kiss_fft_cpx * tmpbuf;
    kiss_fft_cpx * super_twiddles;
#ifdef USE_SIMD
    void * pad;
#endif
};

/**
 *  @brief 分配并初始化实数 FFT（或 IFFT）的配置/状态。
 *
 *  与复数 FFT 相比，实数优化版本可节省约 45% 的 CPU 时间。
 *  nfft 必须为偶数。如果不关心内存分配方式，可以使用 mem = lenmem = NULL。
 *
 *  @param nfft        FFT 长度，必须为偶数
 *  @param inverse_fft 非零表示 IFFT（逆变换），0 表示 FFT（正向变换）
 *  @param mem         用户提供的缓冲区指针，可为 NULL
 *  @param lenmem      指向缓冲区大小的指针，可为 NULL
 *  @return 成功时返回配置句柄 kiss_fftr_cfg，失败时返回 NULL
 */
kiss_fftr_cfg kiss_fftr_alloc(int nfft,int inverse_fft,void * mem,size_t * lenmem)
{
    int i;
    kiss_fftr_cfg st = NULL;
    size_t subsize, memneeded;

    if (nfft & 1) {
        fprintf(stderr,"Real FFT optimization must be even.\n");
        return NULL;
    }
    nfft >>= 1;

    kiss_fft_alloc (nfft, inverse_fft, NULL, &subsize);
    memneeded = sizeof(struct kiss_fftr_state) + subsize + sizeof(kiss_fft_cpx) * ( nfft * 3 / 2);

    if (lenmem == NULL) {
        st = (kiss_fftr_cfg) KISS_FFT_MALLOC (memneeded);
    } else {
        if (*lenmem >= memneeded)
            st = (kiss_fftr_cfg) mem;
        *lenmem = memneeded;
    }
    if (!st)
        return NULL;

    st->substate = (kiss_fft_cfg) (st + 1); /* 紧跟在 kiss_fftr_state 结构体之后 */
    st->tmpbuf = (kiss_fft_cpx *) (((char *) st->substate) + subsize);
    st->super_twiddles = st->tmpbuf + nfft;
    kiss_fft_alloc(nfft, inverse_fft, st->substate, &subsize);

    for (i = 0; i < nfft/2; ++i) {
        float phase =
            -3.14159265358979323846264338327 * ((float) (i+1) / nfft + .5);
        if (inverse_fft)
            phase *= -1;
        kf_cexp (st->super_twiddles+i,phase);
    }
    return st;
}

/**
 *  @brief 对实数时域信号执行正向实数 FFT。
 *
 *  输入 timedata 包含 nfft 个标量点，
 *  输出 freqdata 包含 nfft/2+1 个复数点。
 *
 *  @param st        kiss_fftr_alloc 返回的配置句柄（必须为正向 FFT 配置）
 *  @param timedata  输入实数时域缓冲区，包含 nfft 个标量采样
 *  @param freqdata  输出复数频域缓冲区，包含 nfft/2+1 个复数采样
 *  @return void
 */
void kiss_fftr(kiss_fftr_cfg st,const kiss_fft_scalar *timedata,kiss_fft_cpx *freqdata)
{
    /* 输入缓冲区 timedata 按行存储 */
    int k,ncfft;
    kiss_fft_cpx fpnk,fpk,f1k,f2k,tw,tdc;

    assert(st->substate->inverse==0);

    ncfft = st->substate->nfft;

    /* 对打包在实部、虚部中的两个实信号执行并行 FFT */
    kiss_fft( st->substate , (const kiss_fft_cpx*)timedata, st->tmpbuf );
    /* st->tmpbuf 中频谱 DC 分量的实部
     * 包含输入时间序列中偶数下标元素之和，
     * 虚部则是奇数下标元素之和。
     *
     * tdc.r 与 tdc.i 之和即为输入时间序列之和，
     *      从而得到输入时间序列的 DC 分量；
     * tdc.r - tdc.i 之差即为输入与 [1,-1,1,-1...] 的内积之和，
     *      从而得到输入时间序列的奈奎斯特频点。
     */

    tdc.r = st->tmpbuf[0].r;
    tdc.i = st->tmpbuf[0].i;
    C_FIXDIV(tdc,2);
    CHECK_OVERFLOW_OP(tdc.r ,+, tdc.i);
    CHECK_OVERFLOW_OP(tdc.r ,-, tdc.i);
    freqdata[0].r = tdc.r + tdc.i;
    freqdata[ncfft].r = tdc.r - tdc.i;
#ifdef USE_SIMD    
    freqdata[ncfft].i = freqdata[0].i = _mm_set1_ps(0);
#else
    freqdata[ncfft].i = freqdata[0].i = 0;
#endif

    for ( k=1;k <= ncfft/2 ; ++k ) {
        fpk    = st->tmpbuf[k]; 
        fpnk.r =   st->tmpbuf[ncfft-k].r;
        fpnk.i = - st->tmpbuf[ncfft-k].i;
        C_FIXDIV(fpk,2);
        C_FIXDIV(fpnk,2);

        C_ADD( f1k, fpk , fpnk );
        C_SUB( f2k, fpk , fpnk );
        C_MUL( tw , f2k , st->super_twiddles[k-1]);

        freqdata[k].r = HALF_OF(f1k.r + tw.r);
        freqdata[k].i = HALF_OF(f1k.i + tw.i);
        freqdata[ncfft-k].r = HALF_OF(f1k.r - tw.r);
        freqdata[ncfft-k].i = HALF_OF(tw.i - f1k.i);
    }
}

/**
 *  @brief 执行实数 FFT 的逆变换（频域到时域）。
 *
 *  输入 freqdata 包含 nfft/2+1 个复数点，
 *  输出 timedata 包含 nfft 个标量点。
 *
 *  @param st        kiss_fftr_alloc 返回的配置句柄（必须为逆变换配置）
 *  @param freqdata  输入复数频域缓冲区，包含 nfft/2+1 个复数采样
 *  @param timedata  输出实数时域缓冲区，包含 nfft 个标量采样
 *  @return void
 */
void kiss_fftri(kiss_fftr_cfg st,const kiss_fft_cpx *freqdata,kiss_fft_scalar *timedata)
{
    /* 输入缓冲区 timedata 按行存储 */
    int k, ncfft;

    assert(st->substate->inverse == 1);

    ncfft = st->substate->nfft;

    st->tmpbuf[0].r = freqdata[0].r + freqdata[ncfft].r;
    st->tmpbuf[0].i = freqdata[0].r - freqdata[ncfft].r;
    C_FIXDIV(st->tmpbuf[0],2);

    for (k = 1; k <= ncfft / 2; ++k) {
        kiss_fft_cpx fk, fnkc, fek, fok, tmp;
        fk = freqdata[k];
        fnkc.r = freqdata[ncfft - k].r;
        fnkc.i = -freqdata[ncfft - k].i;
        C_FIXDIV( fk , 2 );
        C_FIXDIV( fnkc , 2 );

        C_ADD (fek, fk, fnkc);
        C_SUB (tmp, fk, fnkc);
        C_MUL (fok, tmp, st->super_twiddles[k-1]);
        C_ADD (st->tmpbuf[k],     fek, fok);
        C_SUB (st->tmpbuf[ncfft - k], fek, fok);
#ifdef USE_SIMD        
        st->tmpbuf[ncfft - k].i *= _mm_set1_ps(-1.0);
#else
        st->tmpbuf[ncfft - k].i *= -1;
#endif
    }
    kiss_fft (st->substate, st->tmpbuf, (kiss_fft_cpx *) timedata);
}
