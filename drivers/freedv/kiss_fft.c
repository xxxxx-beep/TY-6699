/*
版权所有 (c) 2003-2010, Mark Borgerding

保留所有权利。

在满足以下条件的前提下，允许以源代码和二进制形式重新分发和使用本软件（无论是否经过修改）：

    * 源代码的重新分发必须保留上述版权声明、本条件列表以及以下免责声明。
    * 二进制形式的重新分发必须在随分发提供的文档和/或其他材料中再现上述版权声明、本条件列表以及以下免责声明。
    * 未经事先书面许可，不得使用作者或任何贡献者的姓名来背书或推广基于本软件派生的产品。

本软件由版权持有人和贡献者"按原样"提供，不提供任何明示或暗示的担保，包括但不限于对适销性和特定用途适用性的暗示担保。在任何情况下，版权所有者或贡献者均不对任何直接、间接、附带、特殊、惩戒性或后果性损害（包括但不限于替代商品或服务的采购、使用损失、数据损失或利润损失或业务中断）承担责任，无论该等损害是否基于任何责任理论，无论是合同责任、严格责任还是侵权责任（包括过失或其他），即使已被告知此类损害的可能性。
*/


#include "_kiss_fft_guts.h"
/* guts 头文件包含为定点或浮点复数定义的所有乘法和加法宏。
 它还声明了 kf_ 开头的内部函数。
 */

/**
 *  @brief 执行基 2 蝶形运算。
 *
 *  @param Fout    输出缓冲区
 *  @param fstride 旋转因子的步长
 *  @param st      FFT 配置句柄
 *  @param m       蝶形运算的组数
 *  @return void
 */
static void kf_bfly2(
        kiss_fft_cpx * Fout,
        const size_t fstride,
        const kiss_fft_cfg st,
        int m
        )
{
    kiss_fft_cpx * Fout2;
    kiss_fft_cpx * tw1 = st->twiddles;
    kiss_fft_cpx t;
    Fout2 = Fout + m;
    do{
        C_FIXDIV(*Fout,2); C_FIXDIV(*Fout2,2);

        C_MUL (t,  *Fout2 , *tw1);
        tw1 += fstride;
        C_SUB( *Fout2 ,  *Fout , t );
        C_ADDTO( *Fout ,  t );
        ++Fout2;
        ++Fout;
    }while (--m);
}

/**
 *  @brief 执行基 4 蝶形运算。
 *
 *  @param Fout    输出缓冲区
 *  @param fstride 旋转因子的步长
 *  @param st      FFT 配置句柄
 *  @param m       蝶形运算的组数
 *  @return void
 */
static void kf_bfly4(
        kiss_fft_cpx * Fout,
        const size_t fstride,
        const kiss_fft_cfg st,
        const size_t m
        )
{
    kiss_fft_cpx *tw1,*tw2,*tw3;
    kiss_fft_cpx scratch[6];
    size_t k=m;
    const size_t m2=2*m;
    const size_t m3=3*m;


    tw3 = tw2 = tw1 = st->twiddles;

    do {
        C_FIXDIV(*Fout,4); C_FIXDIV(Fout[m],4); C_FIXDIV(Fout[m2],4); C_FIXDIV(Fout[m3],4);

        C_MUL(scratch[0],Fout[m] , *tw1 );
        C_MUL(scratch[1],Fout[m2] , *tw2 );
        C_MUL(scratch[2],Fout[m3] , *tw3 );

        C_SUB( scratch[5] , *Fout, scratch[1] );
        C_ADDTO(*Fout, scratch[1]);
        C_ADD( scratch[3] , scratch[0] , scratch[2] );
        C_SUB( scratch[4] , scratch[0] , scratch[2] );
        C_SUB( Fout[m2], *Fout, scratch[3] );
        tw1 += fstride;
        tw2 += fstride*2;
        tw3 += fstride*3;
        C_ADDTO( *Fout , scratch[3] );

        if(st->inverse) {
            Fout[m].r = scratch[5].r - scratch[4].i;
            Fout[m].i = scratch[5].i + scratch[4].r;
            Fout[m3].r = scratch[5].r + scratch[4].i;
            Fout[m3].i = scratch[5].i - scratch[4].r;
        }else{
            Fout[m].r = scratch[5].r + scratch[4].i;
            Fout[m].i = scratch[5].i - scratch[4].r;
            Fout[m3].r = scratch[5].r - scratch[4].i;
            Fout[m3].i = scratch[5].i + scratch[4].r;
        }
        ++Fout;
    }while(--k);
}

/**
 *  @brief 执行基 3 蝶形运算。
 *
 *  @param Fout    输出缓冲区
 *  @param fstride 旋转因子的步长
 *  @param st      FFT 配置句柄
 *  @param m       蝶形运算的组数
 *  @return void
 */
static void kf_bfly3(
         kiss_fft_cpx * Fout,
         const size_t fstride,
         const kiss_fft_cfg st,
         size_t m
         )
{
     size_t k=m;
     const size_t m2 = 2*m;
     kiss_fft_cpx *tw1,*tw2;
     kiss_fft_cpx scratch[5];
     kiss_fft_cpx epi3;
     epi3 = st->twiddles[fstride*m];

     tw1=tw2=st->twiddles;

     do{
         C_FIXDIV(*Fout,3); C_FIXDIV(Fout[m],3); C_FIXDIV(Fout[m2],3);

         C_MUL(scratch[1],Fout[m] , *tw1);
         C_MUL(scratch[2],Fout[m2] , *tw2);

         C_ADD(scratch[3],scratch[1],scratch[2]);
         C_SUB(scratch[0],scratch[1],scratch[2]);
         tw1 += fstride;
         tw2 += fstride*2;

         Fout[m].r = Fout->r - HALF_OF(scratch[3].r);
         Fout[m].i = Fout->i - HALF_OF(scratch[3].i);

         C_MULBYSCALAR( scratch[0] , epi3.i );

         C_ADDTO(*Fout,scratch[3]);

         Fout[m2].r = Fout[m].r + scratch[0].i;
         Fout[m2].i = Fout[m].i - scratch[0].r;

         Fout[m].r -= scratch[0].i;
         Fout[m].i += scratch[0].r;

         ++Fout;
     }while(--k);
}

/**
 *  @brief 执行基 5 蝶形运算。
 *
 *  @param Fout    输出缓冲区
 *  @param fstride 旋转因子的步长
 *  @param st      FFT 配置句柄
 *  @param m       蝶形运算的组数
 *  @return void
 */
static void kf_bfly5(
        kiss_fft_cpx * Fout,
        const size_t fstride,
        const kiss_fft_cfg st,
        int m
        )
{
    kiss_fft_cpx *Fout0,*Fout1,*Fout2,*Fout3,*Fout4;
    int u;
    kiss_fft_cpx scratch[13];
    kiss_fft_cpx * twiddles = st->twiddles;
    kiss_fft_cpx *tw;
    kiss_fft_cpx ya,yb;
    ya = twiddles[fstride*m];
    yb = twiddles[fstride*2*m];

    Fout0=Fout;
    Fout1=Fout0+m;
    Fout2=Fout0+2*m;
    Fout3=Fout0+3*m;
    Fout4=Fout0+4*m;

    tw=st->twiddles;
    for ( u=0; u<m; ++u ) {
        C_FIXDIV( *Fout0,5); C_FIXDIV( *Fout1,5); C_FIXDIV( *Fout2,5); C_FIXDIV( *Fout3,5); C_FIXDIV( *Fout4,5);
        scratch[0] = *Fout0;

        C_MUL(scratch[1] ,*Fout1, tw[u*fstride]);
        C_MUL(scratch[2] ,*Fout2, tw[2*u*fstride]);
        C_MUL(scratch[3] ,*Fout3, tw[3*u*fstride]);
        C_MUL(scratch[4] ,*Fout4, tw[4*u*fstride]);

        C_ADD( scratch[7],scratch[1],scratch[4]);
        C_SUB( scratch[10],scratch[1],scratch[4]);
        C_ADD( scratch[8],scratch[2],scratch[3]);
        C_SUB( scratch[9],scratch[2],scratch[3]);

        Fout0->r += scratch[7].r + scratch[8].r;
        Fout0->i += scratch[7].i + scratch[8].i;

        scratch[5].r = scratch[0].r + S_MUL(scratch[7].r,ya.r) + S_MUL(scratch[8].r,yb.r);
        scratch[5].i = scratch[0].i + S_MUL(scratch[7].i,ya.r) + S_MUL(scratch[8].i,yb.r);

        scratch[6].r =  S_MUL(scratch[10].i,ya.i) + S_MUL(scratch[9].i,yb.i);
        scratch[6].i = -S_MUL(scratch[10].r,ya.i) - S_MUL(scratch[9].r,yb.i);

        C_SUB(*Fout1,scratch[5],scratch[6]);
        C_ADD(*Fout4,scratch[5],scratch[6]);

        scratch[11].r = scratch[0].r + S_MUL(scratch[7].r,yb.r) + S_MUL(scratch[8].r,ya.r);
        scratch[11].i = scratch[0].i + S_MUL(scratch[7].i,yb.r) + S_MUL(scratch[8].i,ya.r);
        scratch[12].r = - S_MUL(scratch[10].i,yb.i) + S_MUL(scratch[9].i,ya.i);
        scratch[12].i = S_MUL(scratch[10].r,yb.i) - S_MUL(scratch[9].r,ya.i);

        C_ADD(*Fout2,scratch[11],scratch[12]);
        C_SUB(*Fout3,scratch[11],scratch[12]);

        ++Fout0;++Fout1;++Fout2;++Fout3;++Fout4;
    }
}

/**
 *  @brief 对混合基 FFT 的某一级执行蝶形运算。
 *
 *  @param Fout    输出缓冲区
 *  @param fstride 旋转因子的步长
 *  @param st      FFT 配置句柄
 *  @param m       蝶形运算的组数
 *  @param p       本级的基数（分解因子）
 *  @return void
 */
static void kf_bfly_generic(
        kiss_fft_cpx * Fout,
        const size_t fstride,
        const kiss_fft_cfg st,
        int m,
        int p
        )
{
    int u,k,q1,q;
    kiss_fft_cpx * twiddles = st->twiddles;
    kiss_fft_cpx t;
    int Norig = st->nfft;

    kiss_fft_cpx * scratch = (kiss_fft_cpx*)KISS_FFT_TMP_ALLOC(sizeof(kiss_fft_cpx)*p);

    for ( u=0; u<m; ++u ) {
        k=u;
        for ( q1=0 ; q1<p ; ++q1 ) {
            scratch[q1] = Fout[ k  ];
            C_FIXDIV(scratch[q1],p);
            k += m;
        }

        k=u;
        for ( q1=0 ; q1<p ; ++q1 ) {
            int twidx=0;
            Fout[ k ] = scratch[0];
            for (q=1;q<p;++q ) {
                twidx += fstride * k;
                if (twidx>=Norig) twidx-=Norig;
                C_MUL(t,scratch[q] , twiddles[twidx] );
                C_ADDTO( Fout[ k ] ,t);
            }
            k += m;
        }
    }
    KISS_FFT_TMP_FREE(scratch);
}

/**
 *  @brief FFT 递归工作函数：按分解因子递归计算子 DFT 并合并。
 *
 *  @param Fout       输出缓冲区
 *  @param f          输入缓冲区
 *  @param fstride    旋转因子的步长
 *  @param in_stride  输入采样的步长
 *  @param factors    分解因子表（基数 p 与子长度 m 交替存放）
 *  @param st         FFT 配置句柄
 *  @return void
 */
static
void kf_work(
        kiss_fft_cpx * Fout,
        const kiss_fft_cpx * f,
        const size_t fstride,
        int in_stride,
        int * factors,
        const kiss_fft_cfg st
        )
{
    kiss_fft_cpx * Fout_beg=Fout;
    const int p=*factors++; /* 基数 */
    const int m=*factors++; /* 本级的 FFT 长度/p */
    const kiss_fft_cpx * Fout_end = Fout + p*m;

#ifdef _OPENMP
    // 在顶层（而非递归层）使用 openmp 扩展
    if (fstride==1 && p<=5)
    {
        int k;

        // 在不同的线程中执行 p 个不同的工作单元
#       pragma omp parallel for
        for (k=0;k<p;++k)
            kf_work( Fout +k*m, f+ fstride*in_stride*k,fstride*p,in_stride,factors,st);
        // 执行到这里时所有线程均已汇合

        switch (p) {
            case 2: kf_bfly2(Fout,fstride,st,m); break;
            case 3: kf_bfly3(Fout,fstride,st,m); break;
            case 4: kf_bfly4(Fout,fstride,st,m); break;
            case 5: kf_bfly5(Fout,fstride,st,m); break;
            default: kf_bfly_generic(Fout,fstride,st,m,p); break;
        }
        return;
    }
#endif

    if (m==1) {
        do{
            *Fout = *f;
            f += fstride*in_stride;
        }while(++Fout != Fout_end );
    }else{
        do{
            // 递归调用：
            // 通过执行 p 个长度为 m 的较小 DFT
            // 来完成长度为 m*p 的 DFT，
            // 每个小 DFT 处理输入的一个抽取版本
            kf_work( Fout , f, fstride*p, in_stride, factors,st);
            f += fstride*in_stride;
        }while( (Fout += m) != Fout_end );
    }

    Fout=Fout_beg;

    // 合并 p 个较小的 DFT
    switch (p) {
        case 2: kf_bfly2(Fout,fstride,st,m); break;
        case 3: kf_bfly3(Fout,fstride,st,m); break;
        case 4: kf_bfly4(Fout,fstride,st,m); break;
        case 5: kf_bfly5(Fout,fstride,st,m); break;
        default: kf_bfly_generic(Fout,fstride,st,m,p); break;
    }
}

/**
 *  @brief 将 FFT 长度分解为基数序列并填入因子缓冲区。
 *
 *  facbuf 按 p1,m1,p2,m2, ... 的顺序填充，
 *  其中 p[i] * m[i] = m[i-1]，m0 = n。
 *
 *  @param n      FFT 长度
 *  @param facbuf 因子缓冲区，按基数 p 与子长度 m 交替存放
 *  @return void
 */
static
void kf_factor(int n,int * facbuf)
{
    int p=4;
    double floor_sqrt;
    floor_sqrt = floorf( sqrtf((double)n) );

    /* 先分解出 4 的幂次，再分解出 2 的幂次，然后分解剩余的其他质因子 */
    do {
        while (n % p) {
            switch (p) {
                case 4: p = 2; break;
                case 2: p = 3; break;
                default: p += 2; break;
            }
            if (p > floor_sqrt)
                p = n;          /* 没有更多因子了，跳到末尾 */
        }
        n /= p;
        *facbuf++ = p;
        *facbuf++ = n;
    } while (n > 1);
}

/**
 *  @brief 供用户调用的函数，用于分配 FFT 所需的全部存储空间。
 *
 *  返回值是一块用 malloc 分配的连续内存。因此，
 *  可以用 free() 释放，而不必使用 kiss_fft 专用的释放函数。
 *
 *  @param nfft        FFT 的长度（点数）
 *  @param inverse_fft 非零表示初始化 IFFT（逆变换），0 表示 FFT（正向变换）
 *  @param mem         用户提供的缓冲区指针，可为 NULL（此时使用 malloc 分配）
 *  @param lenmem      指向缓冲区大小的指针，可为 NULL
 *  @return 成功时返回配置句柄 kiss_fft_cfg，失败时返回 NULL
 */
kiss_fft_cfg kiss_fft_alloc(int nfft,int inverse_fft,void * mem,size_t * lenmem )
{
    kiss_fft_cfg st=NULL;
    size_t memneeded = sizeof(struct kiss_fft_state)
        + sizeof(kiss_fft_cpx)*(nfft-1); /* 旋转因子 */

    if ( lenmem==NULL ) {
        st = ( kiss_fft_cfg)KISS_FFT_MALLOC( memneeded );
    }else{
        if (mem != NULL && *lenmem >= memneeded)
            st = (kiss_fft_cfg)mem;
        *lenmem = memneeded;
    }
    if (st) {
        int i;
        st->nfft=nfft;
        st->inverse = inverse_fft;

        for (i=0;i<nfft;++i) {
            const double pi=3.141592653589793238462643383279502884197169399375105820974944;
            double phase = -2*pi*i / nfft;
            if (st->inverse)
                phase *= -1;
            kf_cexp(st->twiddles+i, phase );
        }

        kf_factor(nfft,st->factors);
    }
    return st;
}


/**
 *  @brief 对复数输入缓冲区执行带步长的 FFT。
 *
 *  @param st        FFT 配置句柄
 *  @param fin       输入复数缓冲区
 *  @param fout      输出复数缓冲区
 *  @param in_stride 输入采样的步长
 *  @return void
 */
void kiss_fft_stride(kiss_fft_cfg st,const kiss_fft_cpx *fin,kiss_fft_cpx *fout,int in_stride)
{
    if (fin == fout) {
        // 注意：这并非真正的原位 FFT 算法，
        // 它只是先向临时缓冲区执行一次异位 FFT，再复制回去
        kiss_fft_cpx * tmpbuf = (kiss_fft_cpx*)KISS_FFT_TMP_ALLOC( sizeof(kiss_fft_cpx)*st->nfft);
        kf_work(tmpbuf,fin,1,in_stride, st->factors,st);
        memcpy(fout,tmpbuf,sizeof(kiss_fft_cpx)*st->nfft);
        KISS_FFT_TMP_FREE(tmpbuf);
    }else{
        kf_work( fout, fin, 1,in_stride, st->factors,st );
    }
}

/**
 *  @brief 对复数输入缓冲区执行 FFT。
 *
 *  @param cfg  kiss_fft_alloc 返回的配置句柄
 *  @param fin  输入复数缓冲区，包含 nfft 个复数采样
 *  @param fout 输出复数缓冲区，包含 nfft 个复数采样
 *  @return void
 */
void kiss_fft(kiss_fft_cfg cfg,const kiss_fft_cpx *fin,kiss_fft_cpx *fout)
{
    kiss_fft_stride(cfg,fin,fout,1);
}


/**
 *  @brief 清理内部管理的内存（当前无需任何操作）。
 *
 *  @return void
 */
void kiss_fft_cleanup(void)
{
    // 现在已经不需要做任何事情了
}

/**
 *  @brief 返回满足 k>=n 且 k 只包含"快速"因子（2、3、5）的最小整数 k。
 *
 *  @param n 起始长度
 *  @return 大于等于 n 且可完全被 2、3、5 整除的最小长度
 */
int kiss_fft_next_fast_size(int n)
{
    while(1) {
        int m=n;
        while ( (m%2) == 0 ) m/=2;
        while ( (m%3) == 0 ) m/=3;
        while ( (m%5) == 0 ) m/=5;
        if (m<=1)
            break; /* n 可以完全被 2、3、5 分解 */
        n++;
    }
    return n;
}
