/*---------------------------------------------------------------------------*\

  FILE........: dct2.c
  AUTHOR......: Phil Ayres
  DATE CREATED: July 2017

 * 基于 Codec 2 现有 FFT 实现的 DCT（离散余弦变换）函数
 * 
\*---------------------------------------------------------------------------*/

/*
  Copyright David Rowe 2017

  版权所有。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  本程序的分发是希望它对您有用，但没有任何担保；
  甚至没有对适销性或特定用途适用性的默示担保。
  有关更多详细信息，请参阅 GNU 通用公共许可证。

  您应当已随本程序收到一份 GNU 宽通用公共许可证的副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。

 */

#include "dct2.h"


/**
 * @brief 创建正向 DCT 配置
 *
 * 以要提供给后续 DCT 或 DCT2 函数的参数个数作为输入，
 * 返回一个配置句柄，该句柄必须作为后续调用的第一个参数传入。
 *
 * @param P 后续 DCT/DCT2 调用所需的参数个数
 * @return DCT 配置句柄
 */
codec2_dct_cfg dct_config(int P)
{
    return codec2_fftr_alloc(P * 2, 0, NULL, NULL);
}

/**
 * @brief 创建逆向 DCT（IDCT）配置
 *
 * 以要提供给后续逆向 DCT 或逆向 DCT2 函数的参数个数作为输入，
 * 返回一个配置句柄，该句柄必须作为后续调用的第一个参数传入。
 *
 * @param P 后续 IDCT/IDCT2 调用所需的参数个数
 * @return IDCT 配置句柄
 */
codec2_dct_cfg idct_config(int P)
{
    return codec2_fftr_alloc(P * 2, 1, NULL, NULL);
}

/**
 * @brief 释放此前由 dct_config() 和 idct_config() 调用分配的内存
 * @param cfg 待释放的 DCT 配置句柄
 */
void dct_cfg_free(codec2_dct_cfg cfg)
{
   codec2_fft_free((codec2_fft_cfg)cfg);
}


/**
 * @brief 一维 DCT，仅接收并返回结果的实数分量
 *
 * 实现上依赖于 Codec 2 其他地方使用的实数 FFT，
 * 从而复用对复数代码所做的任何优化，而无需重新实现。
 *
 * @param cfg DCT 配置（由 dct_config() 创建）
 * @param N 输入/输出序列的长度
 * @param y 输入数据数组
 * @param res 输出结果数组（存放 DCT 系数）
 */
void dct(codec2_dct_cfg cfg, const int N, float y[N], float res[N])
{

    int i;
    float y2[2 * N]; // 作为 FFT 输入的数据长度将是输入数据长度的两倍
    COMP c[N + 1];
    COMP phi[N];

    for (i = 0; i < N; i++) {
        y2[i] = y[i];
        y2[N + i] = y[N - 1 - i];
    }

    codec2_fftr(cfg, y2, c);

    for (i = 0; i < N; i++) {
        float p;
        if (i == 0)
            p = 0;
        else
            p = -1 * PI * i / (2 * N);
        phi[i] = comp_exp_j(p);
        res[i] = cmult(phi[i], c[i]).real;
    }

}

/**
 * @brief 二维 DCT，仅使用并返回实数分量
 *
 * 基于一维 DCT 构建。
 *
 * @param cfg_m 行方向（长度 M）的 DCT 配置
 * @param cfg_n 列方向（长度 N）的 DCT 配置
 * @param M 矩阵的行数
 * @param N 矩阵的列数
 * @param y 输入二维数据矩阵
 * @param res 输出二维结果矩阵（存放 DCT 系数）
 */
void dct2(codec2_dct_cfg cfg_m, codec2_dct_cfg cfg_n, const int M, const int N, float y[M][N], float res[M][N])
{
    float a[M][N];

    int i;
    int j;
    for (i = 0; i < M; i++) {
        dct(cfg_n, N, y[i], a[i]);
    }

    
    float a_tran[N][M];

    float b_tran[N][M];
//    for (j = 0; j < N; j++) {
//        for (i = 0; i < M; i++) {
//            a_col[i] = a[i][j];
//        }
//
//        dct(cfg, M, a_col, b_col);
//
//        for (i = 0; i < M; i++) {
//            res[i][j] = b_col[i];
//        }
//    }
    
//    for i in range(M):
  //      a[i,:] = dct(y[i,:])
    
    for(i=0; i<M; i++){        
        dct(cfg_n, N, y[i], a[i]);        
        
        for(j=0; j<N;j++){
            a_tran[j][i] = a[i][j];
        }
        
//        printf("y[i,:]= ");
//        for(j=0; j<N;j++){
//            printf("%f ", y[i][j]);
//        }
//        printf("\n");
//        
//        printf("a[i,:]= ");
//        for(j=0; j<N;j++){
//            printf("%f ", a[i][j]);
//        }
//        printf("\n");
        
    }
    
    
    
//    for j in range(N):
  //      b[:,j] = dct(a[:,j])
    

    for(j=0; j<N;j++){
        
        dct(cfg_m, M, a_tran[j], b_tran[j]);
        
        for(i=0; i<M; i++){
            res[i][j] = b_tran[j][i];
        }
        
//        printf("a[:,j]= ");
//        for(i=0; i<M;i++){
//            printf("%f ", a_tran[j][i]);
//        }
//        printf("\n");
//        
//        printf("b[:,j]= ");
//        for(i=0; i<M;i++){
//            printf("%f ", b_tran[j][i]);
//        }
//        printf("\n");
        
    }
    
    
}


/**
 * @brief 一维 IDCT（离散余弦逆变换）
 * @param cfg IDCT 配置（由 idct_config() 创建）
 * @param N 输入/输出序列的长度
 * @param a 输入数据数组（DCT 系数）
 * @param res 输出结果数组
 */

void idct(codec2_dct_cfg cfg, const int N, float a[N], float res[N])
{
    
    int nfft = N * 2;
    int i;
    COMP ac;
    COMP c[N + 1];
    COMP phi[N];
    float res_fft[nfft];

    assert(cfg);
    
    for (i = 0; i < N; i++) {
        float p;
        p = PI * i / (2 * N);
        phi[i] = comp_exp_j(p);
        //printf("phi: %f+%fj\n", phi[i].real, phi[i].imag);
        ac.real = a[i];
        ac.imag = 0;
        c[i] = cmult(phi[i], ac);
        //printf("c: %f+%fj\n", c[i].real, c[i].imag);
    }

    c[N].real = 0;
    c[N].imag = 0;
    
    codec2_fftri(cfg, c, res_fft);
    
    // 对结果进行缩放
    for(i=0;i<N; i++){
        res[i] = res_fft[i] / nfft;
        //printf("res: %f\n", res[i]);
    }


}

/**
 * @brief 二维 IDCT（离散余弦逆变换）
 * @param cfg_m 行方向（长度 M）的 IDCT 配置
 * @param cfg_n 列方向（长度 N）的 IDCT 配置
 * @param M 矩阵的行数
 * @param N 矩阵的列数
 * @param y 输入二维数据矩阵（DCT 系数）
 * @param res 输出二维结果矩阵
 */
void idct2(codec2_dct_cfg cfg_m, codec2_dct_cfg cfg_n, int M, int N, float y[M][N], float res[M][N])
{

    float a[M][N];

    int i;
    int j;
    for (i = 0; i < M; i++) {
        idct(cfg_n, N, y[i], a[i]);
    }

    float a_col[M];
    float b_col[M];

    for (j = 0; j < N; j++) {
        for (i = 0; i < M; i++) {
            a_col[i] = a[i][j];
        }

        idct(cfg_m, M, a_col, b_col);

        for (i = 0; i < M; i++) {
            res[i][j] = b_col[i];
        }
    }

}
