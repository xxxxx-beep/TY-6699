#ifndef KISS_FFT_H
#define KISS_FFT_H

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 注意！
 如果您需要以下功能：
 -- 能够处理 FFT 对象缓存的工具
 -- 纯实数（无虚部时间分量）FFT
 -- 多维 FFT
 -- 执行 FFT 的命令行工具
 -- 执行快速卷积滤波的命令行工具

 请参见 tools/ 目录下的 kfc.h kiss_fftr.h kiss_fftnd.h fftutil.c kiss_fastfir.c
*/

#ifdef USE_SIMD
# include <xmmintrin.h>
# define kiss_fft_scalar __m128
#define KISS_FFT_MALLOC(nbytes) _mm_malloc(nbytes,16)
#define KISS_FFT_FREE _mm_free
#else
#define KISS_FFT_MALLOC malloc
#define KISS_FFT_FREE free
#endif


#ifdef FIXED_POINT
#include <sys/types.h>
# if (FIXED_POINT == 32)
#  define kiss_fft_scalar int32_t
# else
#  define kiss_fft_scalar int16_t
# endif
#else
# ifndef kiss_fft_scalar
/*  默认为 float */
#   define kiss_fft_scalar float
# endif
#endif

typedef struct {
    kiss_fft_scalar r;
    kiss_fft_scalar i;
}kiss_fft_cpx;

typedef struct kiss_fft_state* kiss_fft_cfg;

/**
 *  @brief 分配并初始化 FFT（或 IFFT）算法所需的配置/状态缓冲区。
 *
 *  典型用法：kiss_fft_cfg mycfg=kiss_fft_alloc(1024,0,NULL,NULL);
 *
 *  kiss_fft_alloc 的返回值是 fft 例程内部使用的 cfg 缓冲区，
 *  或者在失败时返回 NULL。
 *
 *  如果 lenmem 为 NULL，则 kiss_fft_alloc 将使用 malloc 分配 cfg 缓冲区。
 *  使用完毕后应对返回的值调用 free()，以避免内存泄漏。
 *
 *  状态可以放置在用户提供的缓冲区 'mem' 中：
 *  如果 lenmem 不为 NULL 且 mem 不为 NULL 且 *lenmem 足够大，
 *      则函数将 cfg 放入 mem 中，将实际使用的大小写入 *lenmem，
 *      并返回 mem。
 *
 *  如果 lenmem 不为 NULL 且（mem 为 NULL 或 *lenmem 不够大），
 *      则函数返回 NULL，并将 cfg 缓冲区所需的最小尺寸写入 *lenmem。
 *
 *  @param nfft        FFT 的长度（点数）
 *  @param inverse_fft 非零表示初始化 IFFT（逆变换），0 表示 FFT（正向变换）
 *  @param mem         用户提供的缓冲区指针，可为 NULL（此时使用 malloc 分配）
 *  @param lenmem      指向缓冲区大小的指针，可为 NULL
 *  @return 成功时返回配置句柄 kiss_fft_cfg，失败时返回 NULL
 */
kiss_fft_cfg kiss_fft_alloc(int nfft,int inverse_fft,void * mem,size_t * lenmem);

/**
 *  @brief 对复数输入缓冲区执行 FFT。
 *
 *  对于正向 FFT，
 *  fin 应为 f[0] , f[1] , ... ,f[nfft-1]
 *  fout 将为 F[0] , F[1] , ... ,F[nfft-1]
 *  注意每个元素都是复数，可以像
 *  f[k].r 和 f[k].i 这样访问。
 *
 *  @param cfg  kiss_fft_alloc 返回的配置句柄
 *  @param fin  输入复数缓冲区，包含 nfft 个复数采样
 *  @param fout 输出复数缓冲区，包含 nfft 个复数采样
 *  @return void
 */
void kiss_fft(kiss_fft_cfg cfg,const kiss_fft_cpx *fin,kiss_fft_cpx *fout);

/**
 *  @brief 上述函数的更通用版本。它从每隔 N 个采样中读取输入。
 *
 *  @param cfg        kiss_fft_alloc 返回的配置句柄
 *  @param fin        输入复数缓冲区
 *  @param fout       输出复数缓冲区
 *  @param fin_stride 输入采样的步长（相邻被使用的输入之间的间隔）
 *  @return void
 */
void kiss_fft_stride(kiss_fft_cfg cfg,const kiss_fft_cpx *fin,kiss_fft_cpx *fout,int fin_stride);

/* 如果 kiss_fft_alloc 分配了一个缓冲区，它是一个连续的缓冲区，
   不再需要时可以直接用 free() 释放 */
#define kiss_fft_free free

/**
 *  @brief 清理一些内部管理的内存。并非必须调用，
 *         但在程序退出前调用它有助于使编译器输出更干净。
 *
 *  @return void
 */
void kiss_fft_cleanup(void);


/**
 *  @brief 返回满足 k>=n 且 k 只包含"快速"因子（2、3、5）的最小整数 k。
 *
 *  @param n 起始长度
 *  @return 大于等于 n 且可完全被 2、3、5 整除的最小长度
 */
int kiss_fft_next_fast_size(int n);

/* 对于实数 FFT，我们需要偶数长度 */
#define kiss_fftr_next_fast_size_real(n) \
        (kiss_fft_next_fast_size( ((n)+1)>>1)<<1)

#ifdef __cplusplus
}
#endif

#endif
