/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               mcHF QRP 收发信机                              **
**                             K Atanassov - M0NKA 2014                            **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  文件名：                                                                     **
**  描述：                                                                       **
**  最后修改：                                                                   **
**  许可证：		GNU GPLv3                                                      **
************************************************************************************/

// 致谢：SDR cube！

// 公共头文件
#include "uhsdr_board.h"
#include "dds_table.h"
#include "softdds.h"


// 双音 DDS
soft_dds_t dbldds[2];

/**
 * @brief 将频率和采样率转换为 DDS 相位步进值。
 * @param freq 目标频率。
 * @param samp_rate 采样率。
 * @return DDS 相位步进值。
 */
uint32_t softdds_stepForSampleRate(float32_t freq, uint32_t samp_rate)
{
    uint64_t freq64_shifted = freq * DDS_TBL_SIZE;
    freq64_shifted <<= SOFTDDS_ACC_SHIFT;
    uint64_t step = freq64_shifted / samp_rate;
    return step;
}

/**
 * @brief 按指定频率和采样率初始化 DDS 振荡器。
 * @param softdds_p 要初始化的 DDS 配置。
 * @param freq 目标频率。
 * @param samp_rate 采样率。
 * @param smooth 是否平滑切换频率。
 */
void softdds_setFreqDDS(soft_dds_t* softdds_p, float32_t freq, uint32_t samp_rate,uint8_t smooth)
{
    // 若不需要平滑音调切换，则复位累加器；否则保持累加器（例如 WSPR）
    if(smooth == false)
    {
        softdds_p->acc = 0;
    }
    // 计算新的步进值
    softdds_p->step = softdds_stepForSampleRate(freq,samp_rate);
}


/**
 * @brief 配置用于生成 IQ 双音信号的两个振荡器。
 * @param freq 两个振荡器的频率数组。
 * @param samp_rate 采样率。
 * @param smooth 是否平滑切换频率。
 */
void softdds_configRunIQ(float freq[2],uint32_t samp_rate,uint8_t smooth)
{
    softdds_setFreqDDS(&dbldds[0],freq[0],samp_rate,smooth);
    softdds_setFreqDDS(&dbldds[1],freq[1],samp_rate,smooth);
  }

/**
 * @brief 为一个已配置的振荡器生成 IQ 采样。
 * @param dds 振荡器配置。
 * @param i_buff I 路输出缓冲区。
 * @param q_buff Q 路输出缓冲区。
 * @param size 采样数量。
 */
void softdds_genIQSingleTone(soft_dds_t* dds, float32_t *i_buff,float32_t *q_buff,uint16_t size)
{
	for(uint16_t i = 0; i < size; i++)
	{
        // 计算下一个采样值
        uint32_t k    = softdds_nextSampleIndex(dds);

        // 加载 I 值（正弦）
        *i_buff = DDS_TABLE[k];

        // 相移 -90 度（余弦），加载 Q 值
        *q_buff = DDS_TABLE[softdds_phase_shift90(k)];

        // 下一个指针位置
		i_buff++;
		q_buff++;
	}
}

/**
 * @brief 将两个已配置的正弦振荡器相加后生成 IQ 采样。
 * @param ddsA 第一个振荡器配置。
 * @param ddsB 第二个振荡器配置。
 * @param i_buff I 路输出缓冲区。
 * @param q_buff Q 路输出缓冲区。
 * @param size 采样数量。
 */
/* 输出范围约为 +/-2^15-1；请先配置频率。 */
void softdds_genIQTwoTone(soft_dds_t* ddsA, soft_dds_t* ddsB, float *i_buff,float *q_buff,ushort size)
{
    for(int i = 0; i < size; i++)
    {
        uint32_t k[2];
        // 计算下一个采样值
        k[0]    = softdds_nextSampleIndex(ddsA);
        k[1]    = softdds_nextSampleIndex(ddsB);

        // 加载 I 值 0.5*(sin(a)+sin(b))
        *i_buff = ((int32_t)DDS_TABLE[k[0]] + (int32_t)DDS_TABLE[k[1]])/2;

        *q_buff = ((int32_t)DDS_TABLE[softdds_phase_shift90(k[0])] + (int32_t)DDS_TABLE[softdds_phase_shift90(k[1])])/2;

        // 下一个指针位置
        i_buff++;
        q_buff++;
    }
}

/**
 * @brief 将音频流与提示音信号叠加。
 * @param dds_ptr 已初始化的 DDS 配置。
 * @param buffer blockSize 个单声道样本组成的音频缓冲区。
 * @param blockSize 音频块大小。
 * @param scaling 用于缩放正弦波的系数。
 */

void softdds_addSingleTone(soft_dds_t* dds_ptr, float32_t* buffer, const size_t blockSize, float32_t scaling)
{
    for(int i=0; i < blockSize; i++)                            // 传输到 DMA 缓冲区并转换为整数
    {
        buffer[i] += (float32_t)softdds_nextSample(dds_ptr) * scaling; // 加载索引正弦波，将其缩放后叠加到音频中并输出到扬声器（仅此）
    }
}

/**
 * @brief 将音频流与提示音信号叠加到两个缓冲区。
 * @param dds_ptr 已初始化的 DDS 配置。
 * @param buffer1 第一个音频缓冲区，包含 blockSize 个单声道样本。
 * @param buffer2 第二个音频缓冲区，包含 blockSize 个单声道样本。
 * @param blockSize 音频块大小。
 * @param scaling 用于缩放正弦波的系数。
 */

void softdds_addSingleToneToTwobuffers(soft_dds_t* dds_ptr, float32_t* buffer1, float32_t* buffer2, const size_t blockSize, float32_t scaling)
{
    float32_t Tone;
    for(int i=0; i < blockSize; i++)                            // 传输到 DMA 缓冲区并转换为整数
    {
        Tone=(float32_t) softdds_nextSample(dds_ptr) * scaling; // 加载索引正弦波，将其缩放后叠加到音频中并输出到扬声器（仅此）
        buffer1[i] += Tone;
        buffer2[i] += Tone;
    }
}

/**
 * @brief 使用已配置的双音振荡器生成 IQ 采样。
 * @param i_buff I 路输出缓冲区。
 * @param q_buff Q 路输出缓冲区。
 * @param size 采样数量。
 */
void softdds_runIQ(float32_t *i_buff,float32_t *q_buff,uint16_t size)
{
    if (dbldds[1].step>0.0)
    {
        softdds_genIQTwoTone(&dbldds[0], &dbldds[1], i_buff, q_buff,size);
    }
    else
    {
    	softdds_genIQSingleTone(&dbldds[0],i_buff,q_buff,size);
    }
}

