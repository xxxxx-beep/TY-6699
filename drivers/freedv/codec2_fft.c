/*
 * codec2_fft.c
 *
 *  创建时间: 24.09.2016
 *      作者: danilo
 */

#include "codec2_fft.h"

#include "debug_alloc.h"

#ifdef USE_KISS_FFT
#include "_kiss_fft_guts.h"

#else
#if 0
// 将常量缓存在 RAM 中似乎对性能没有影响
// TODO: 决定如何处理这段代码
#define FFT_INIT_CACHE_SIZE 4
const arm_cfft_instance_f32* fft_init_cache[FFT_INIT_CACHE_SIZE];

/**
 * @brief 将 ROM 中的 FFT 实例（含位反转表与旋转因子表）复制一份到 RAM
 * @param in ROM 中的 ARM 复数 FFT 实例
 * @return RAM 中复制出的 FFT 实例指针；内存分配失败时返回 NULL
 */
static const arm_cfft_instance_f32* arm_fft_instance2ram(const arm_cfft_instance_f32* in)
{

    arm_cfft_instance_f32* out = malloc(sizeof(arm_cfft_instance_f32));

    if (out) {
        memcpy(out,in,sizeof(arm_cfft_instance_f32));
        out->pBitRevTable = malloc(out->bitRevLength * sizeof(uint16_t));
        out->pTwiddle = malloc(out->fftLen * sizeof(float32_t));
        memcpy((void*)out->pBitRevTable,in->pBitRevTable,out->bitRevLength * sizeof(uint16_t));
        memcpy((void*)out->pTwiddle,in->pTwiddle,out->fftLen * sizeof(float32_t));
    }
    return out;
}


/**
 * @brief 从 FFT 实例缓存中查找与给定 ROM FFT 实例长度相同的 RAM 副本；
 *        未找到且缓存未满时创建新副本并加入缓存，否则直接返回 ROM 实例
 * @param romfft ROM 中的 ARM 复数 FFT 实例
 * @return 可使用的 FFT 实例指针（RAM 副本或 ROM 实例）
 */
static const arm_cfft_instance_f32* arm_fft_cache_get(const arm_cfft_instance_f32* romfft)
{
    const arm_cfft_instance_f32* retval = NULL;
    static int used = 0;
    for (int i = 0; fft_init_cache[i] != NULL && i < used; i++)
    {
        if (romfft->fftLen == fft_init_cache[i]->fftLen)
        {
            retval = fft_init_cache[i];
            break;
        }
    }
    if (retval == NULL && used < FFT_INIT_CACHE_SIZE)
    {
         retval = arm_fft_instance2ram(romfft);
         fft_init_cache[used++] = retval;
    }
    if (retval == NULL)
    {
        retval = romfft;
    }
    return retval;
}
#endif
#endif

/**
 * @brief 释放由 codec2_fft_alloc() 分配的复数 FFT 配置
 * @param cfg 待释放的 FFT 配置句柄
 */
void codec2_fft_free(codec2_fft_cfg cfg)
{
#ifdef USE_KISS_FFT
    KISS_FFT_FREE(cfg);
#else
    FREE(cfg);
#endif
}

/**
 * @brief 分配/初始化复数 FFT 配置
 * @param nfft FFT 点数（ARM 实现支持 128/256/512）
 * @param inverse_fft 非零表示配置为逆 FFT，0 表示正向 FFT
 * @param mem 用户提供的内存（仅 KISS FFT 使用，可为 NULL）
 * @param lenmem 用户内存长度（仅 KISS FFT 使用，可为 NULL）
 * @return FFT 配置句柄
 */
codec2_fft_cfg codec2_fft_alloc(int nfft, int inverse_fft, void* mem, size_t* lenmem)
{
    codec2_fft_cfg retval;
#ifdef USE_KISS_FFT
    retval = kiss_fft_alloc(nfft, inverse_fft, mem, lenmem);
#else
    retval = MALLOC(sizeof(codec2_fft_struct));
    retval->inverse  = inverse_fft;
    switch(nfft)
    {
    case 128:
        retval->instance = &arm_cfft_sR_f32_len128;
        break;
    case 256:
        retval->instance = &arm_cfft_sR_f32_len256;
        break;
    case 512:
        retval->instance = &arm_cfft_sR_f32_len512;
        break;
//    case 1024:
//        retval->instance = &arm_cfft_sR_f32_len1024;
//        break;
    default:
        abort();
    }
    // retval->instance = arm_fft_cache_get(retval->instance);
#endif
    return retval;
}

/**
 * @brief 分配/初始化实数 FFT 配置
 * @param nfft 实数 FFT 点数
 * @param inverse_fft 非零表示配置为逆 FFT，0 表示正向 FFT
 * @param mem 用户提供的内存（仅 KISS FFT 使用，可为 NULL）
 * @param lenmem 用户内存长度（仅 KISS FFT 使用，可为 NULL）
 * @return 实数 FFT 配置句柄
 */
codec2_fftr_cfg codec2_fftr_alloc(int nfft, int inverse_fft, void* mem, size_t* lenmem)
{
    codec2_fftr_cfg retval;
#ifdef USE_KISS_FFT
    retval = kiss_fftr_alloc(nfft, inverse_fft, mem, lenmem);
#else
    retval = MALLOC(sizeof(codec2_fftr_struct));
    retval->inverse  = inverse_fft;
    retval->instance = MALLOC(sizeof(arm_rfft_fast_instance_f32));
    arm_rfft_fast_init_f32(retval->instance,nfft);
    // memcpy(&retval->instance->Sint,arm_fft_cache_get(&retval->instance->Sint),sizeof(arm_cfft_instance_f32));
#endif
    return retval;
}
/**
 * @brief 释放由 codec2_fftr_alloc() 分配的实数 FFT 配置
 * @param cfg 待释放的实数 FFT 配置句柄
 */
void codec2_fftr_free(codec2_fftr_cfg cfg)
{
#ifdef USE_KISS_FFT
    KISS_FFT_FREE(cfg);
#else
    FREE(cfg->instance);
    FREE(cfg);
#endif
}

// 原地（in-place）方式的 kiss_fft 会带来少量额外开销，但在
// 树莓派乃至基于 x86 PC 这类性能较强的平台上
// 并不明显
// 在 STM32 平台上可减少 RAM 占用并提升性能，
// 这些额外开销是值得的。
/**
 * @brief 原地执行复数 FFT/IFFT，结果直接写回输入缓冲区
 * @param cfg FFT 配置句柄
 * @param inout 输入/输出复数样本缓冲区（原地变换）
 */
void codec2_fft_inplace(codec2_fft_cfg cfg, codec2_fft_cpx* inout)
{

#ifdef USE_KISS_FFT
    kiss_fft_cpx in[512];
    // 决定输入使用本地基于栈的缓冲区，
    // 还是允许 kiss_fft 自行分配 RAM
    // 后半部分的分支只是为了保险起见，因为前一种方式
    // 更快且占用更少的 RAM
    if (cfg->nfft <= 512)
    {
        memcpy(in,inout,cfg->nfft*sizeof(kiss_fft_cpx));
        kiss_fft(cfg, in, (kiss_fft_cpx*)inout);
    }
    else
    {
        kiss_fft(cfg, (kiss_fft_cpx*)inout, (kiss_fft_cpx*)inout);
    }
#else
    arm_cfft_f32(cfg->instance,(float*)inout,cfg->inverse,1);
    if (cfg->inverse)
    {
        arm_scale_f32((float*)inout,cfg->instance->fftLen,(float*)inout,cfg->instance->fftLen*2);
    }

#endif
}
