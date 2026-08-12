/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                               mcHF QRP Transceiver                              **
 **                             K Atanassov - M0NKA 2014                            **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  File name:                                                                     **
 **  Description:                                                                   **
 **  Last Modified:                                                                 **
 **  Licence:		GNU GPLv3                                                      **
 ************************************************************************************/

#ifndef __SOFTDDS_H
#define __SOFTDDS_H

#include "dds_table.h"

#define SOFTDDS_ACC_SHIFT       (32-DDS_TBL_BITS) // 使用 32 位累加器

// 软 DDS 公共结构体
typedef struct
{
    // DDS 累加器
	uint32_t   acc;

    // DDS 步进值（若作为结构体成员则无法正常工作）
	uint32_t   step;
} soft_dds_t;


/**
 * @brief 执行一次正弦生成步骤并返回样本索引
 * @param dds DDS 配置指针
 * @return 正弦表索引
 */
static inline uint32_t softdds_nextSampleIndex(soft_dds_t* dds)
{
    uint32_t retval = (dds->acc >> SOFTDDS_ACC_SHIFT)%DDS_TBL_SIZE;

	dds->acc += dds->step;

    // 降低精度，并确保索引正确回绕
	return retval;
}

/**
 * @brief 获取相对于 k 相移 -90 度的正弦表索引
 * @param k 当前正弦表索引
 * @return 对应余弦值的索引
 */
static inline uint32_t softdds_phase_shift90(uint32_t k)
{
    // 确保索引正确回绕
    return (k+(3*DDS_TBL_SIZE/4))%DDS_TBL_SIZE;
}


/**
 * @brief 执行一次正弦生成步骤并返回实际样本值
 * @param dds DDS 配置指针
 * @return 实际正弦样本值
 */
static inline int16_t softdds_nextSample(soft_dds_t* dds)
{
	return DDS_TABLE[softdds_nextSampleIndex(dds)];
}


void softdds_setFreqDDS(soft_dds_t* dds, float32_t freq, uint32_t samp_rate, uint8_t smooth);
void softdds_genIQSingleTone(soft_dds_t* dds, float32_t *i_buff,float32_t *q_buff,uint16_t size);
void softdds_genIQTwoTone(soft_dds_t* ddsA, soft_dds_t* ddsB, float *i_buff,float *q_buff,ushort size);

void softdds_addSingleTone(soft_dds_t* dds_ptr, float32_t* buffer, const size_t blockSize, float32_t scaling);
void softdds_addSingleToneToTwobuffers(soft_dds_t* dds_ptr, float32_t* buffer1, float32_t* buffer2, const size_t blockSize, float32_t scaling);

void softdds_runIQ(float32_t *i_buff, float32_t *q_buff, uint16_t size);
void softdds_configRunIQ(float32_t freq[2],uint32_t samp_rate,uint8_t smooth);


#endif

