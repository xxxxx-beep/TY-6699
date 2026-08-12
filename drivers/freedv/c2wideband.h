/* 
 * 文件：c2wideband.h
 * 作者：phil
 *
 * 创建于 2017 年 7 月 2 日 20:42
 */

#ifndef C2WIDEBAND_H 
#define	C2WIDEBAND_H 

#include "defines.h"
#include "phase.h"
#include "quantise.h"
#include "newamp1.h"
#include "codec2_internal.h"

#define C2WB_K           30  /**< 速率 K 向量长度 */
#define C2WB_FS       16000 

#define C2WB_NT           8  /**< 时间块数 = 160ms 块 */
#define C2WB_TF           0.02  /**< 20ms 帧 */
#define C2WB_DEC          2  /**< 抽取因子 */
#define C2WB_SPERF       30  /**< 每帧采样数 */
//TODO: 确定该值
#define C2WB_BPERF      256  /**< 每帧比特数 */


/** 宽带映射表结构，存储速率 K 表面的行列映射关系 */
typedef struct {
    int rmap[C2WB_K * C2WB_NT];
    int cmap[C2WB_K * C2WB_NT];
} WIDEBAND_MAP;



/**
 * @brief 宽带解码
 * @param c2 CODEC2 实例指针
 * @param speech 输出语音采样缓冲区
 * @param bits 输入编码比特流
 */
void codec2_decode_wb(struct CODEC2 *c2, short speech[], const unsigned char * bits);

/**
 * @brief 计算各谐波振幅对应的频率（kHz）
 * @param Wo 基频（弧度/采样）
 * @param L 谐波数量
 * @param p_Am_freqs_kHz 输出振幅频率数组（kHz）
 */
void calculate_Am_freqs_kHz(float Wo, int L, float p_Am_freqs_kHz[]);
/**
 * @brief 在 Mel 刻度下将声道模型重采样为恒定速率 f
 * @param c2const Codec2 常量结构指针
 * @param model 声道模型指针
 * @param K 速率 K 向量长度
 * @param rate_K_surface 输出速率 K 表面数组
 * @param rate_K_sample_freqs_kHz 输出速率 K 采样频率数组（kHz）
 */
void resample_const_rate_f_mel(C2CONST *c2const, MODEL * model, float K, float* rate_K_surface, float* rate_K_sample_freqs_kHz);
/**
 * @brief 校正速率 K 向量，将其映射回原始振幅频率位置
 * @param model 声道模型指针
 * @param rate_K_vec 输入速率 K 向量
 * @param rate_K_sample_freqs_kHz 速率 K 采样频率数组（kHz）
 * @param Am_freqs_kHz 振幅频率数组（kHz）
 * @param orig_AmdB 原始振幅（dB）
 * @param K 速率 K 向量长度
 * @param Wo 基频（弧度/采样）
 * @param L 谐波数量
 * @param Fs 采样率
 * @param rate_K_vec_corrected 输出校正后的速率 K 向量
 */
void correct_rate_K_vec(MODEL *model, float rate_K_vec[], float rate_K_sample_freqs_kHz[], float Am_freqs_kHz[], float orig_AmdB[],  int K, float Wo, int L, int Fs, float rate_K_vec_corrected[]);
/**
 * @brief 批量处理速率 K 表面的二维离散余弦变换（DCT2）
 * @param c2const Codec2 常量结构指针
 * @param model_frames 输入模型帧数组
 * @param frames 帧数
 * @param vq_en 矢量量化使能标志
 * @param plots 绘图使能标志
 * @param voicing 输出清浊音判定数组
 * @param mean_ 输出均值
 */
void batch_rate_K_dct2(C2CONST *c2const, MODEL model_frames[], int frames, int vq_en, int plots, int* voicing, float *mean_);
/**
 * @brief 对速率 K 表面的二维离散余弦变换
 * @param c2const Codec2 常量结构指针
 * @param n_block_frames 块内帧数
 * @param model_block 模型块数组
 * @param wb_map 宽带映射表指针
 */
void rate_K_dct2(C2CONST *c2const, int n_block_frames, MODEL model_block[n_block_frames], WIDEBAND_MAP * wb_map);
/**
 * @brief 宽带编解码，对模型块进行 DCT2 编码与解码
 * @param c2const Codec2 常量结构指针
 * @param n_block_frames 块内帧数
 * @param model_block 输入模型块数组
 * @param wb_map 宽带映射表指针
 * @param model_block_ 输出解码后的模型块数组
 * @param p_dct2_sd 输出 DCT2 软判决值
 * @param p_qn 输出量化索引
 * @param rate_K_surface_block 输入速率 K 表面块
 * @param rate_K_surface_block_ 输出解码后的速率 K 表面块
 */
void wideband_enc_dec(C2CONST *c2const, int n_block_frames, MODEL model_block[], WIDEBAND_MAP * wb_map,
        MODEL model_block_[], float * p_dct2_sd,  int * p_qn , float rate_K_surface_block[][C2WB_K], float rate_K_surface_block_[][C2WB_K]);
/**
 * @brief 宽带解码（重复声明）
 * @param c2 CODEC2 实例指针
 * @param speech 输出语音采样缓冲区
 * @param bits 输入编码比特流
 */
void codec2_decode_wb(struct CODEC2 *c2, short speech[], const unsigned char * bits);
/**
 * @brief 宽带编码
 * @param c2 CODEC2 实例指针
 * @param bits 输出编码比特流
 * @param speech 输入语音采样缓冲区
 */
void codec2_encode_wb(struct CODEC2 *c2, unsigned char * bits, short speech[]);
/**
 * @brief 速率 K 表面二维 DCT 实验性验证函数
 * @param c2const Codec2 常量结构指针
 * @param model_frames 输入模型帧数组
 * @param frames 帧数
 */
void experiment_rate_K_dct2(C2CONST *c2const, MODEL model_frames[], int frames);

#ifdef	__cplusplus
extern "C" {
#endif
#ifdef	__cplusplus
}
#endif

#endif	/* C2WIDEBAND_H */

