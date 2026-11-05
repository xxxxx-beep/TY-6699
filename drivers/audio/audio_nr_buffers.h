/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file audio_nr_buffers.h
 * @brief 降噪与主音频路径之间交换数据的共享缓冲。
 *
 * 这些缓冲原先与 FreeDV 共用 `mmb` 联合体(在 freedv_uhsdr.h 里定义)。
 * FreeDV 移出工程后,降噪需要的这部分独立出来,放在 CCM 里,
 * 保持与原先一样的访问特性(CPU 独占、零等待、DMA 不可达)。
 */

#ifndef __AUDIO_NR_BUFFERS_H
#define __AUDIO_NR_BUFFERS_H

#include "arm_math.h"
#include "uhsdr_board_config.h"

#define NR_BUFFER_NUM   4
#define NR_BUFFER_SIZE  256
#define NR_BUFFER_FIFO_SIZE (NR_BUFFER_NUM + 1)

typedef struct
{
    float32_t real;
    float32_t imag;
} NR_Sample_t;

typedef struct
{
    NR_Sample_t samples[NR_BUFFER_SIZE];
} NR_Buffer;

/** 降噪的输入/输出环形缓冲(定义在 audio_nr.c,放在 .ccm 段)。 */
extern NR_Buffer __MCHF_SPECIALMEM nr_audio_buffers[NR_BUFFER_NUM];

#endif /* __AUDIO_NR_BUFFERS_H */
