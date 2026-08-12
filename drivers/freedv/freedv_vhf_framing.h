/*---------------------------------------------------------------------------*\

  FILE........: freedv_vhf_framing.h
  AUTHOR......: Brady O'Brien
  DATE CREATED: 11 February 2016

  VHF FreeDV 'A' 和 'B' 模式的成帧器与解帧器
  目前的设计为：
  * 40ms 的空口调制解调器帧
  * 40ms 的 Codec2 1300 帧
  * 每帧 52 比特的 Codec2 数据
  * 每帧 16 比特的唯一字（UW）
  * 每帧 28 个"备用"比特
  *  - 帧首和帧尾各有 4 个备用比特（共 8 个）用作填充
  *  - 20 个"协议"比特，供高层"协议"使用，或者
  *  - 18 个"协议"比特加 2 个 varicode 副信道比特
\*---------------------------------------------------------------------------*/

/*
  版权所有 (C) 2016 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  分发本程序是希望它有用，但没有任何担保；甚至没有对
  适销性或特定用途适用性的默示担保。有关更多详细信息，
  请参阅 GNU 通用公共许可证。

  您应该已随本程序收到一份 GNU 宽通用公共许可证副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#ifndef _FREEDV_VHF_FRAMING_H
#define _FREEDV_VHF_FRAMING_H

#include "freedv_data_channel.h"

/* 标准帧类型 */
#define FREEDV_VHF_FRAME_A 1    /* 2400A/B 帧 */
#define FREEDV_HF_FRAME_B 2     /* 800XA 帧 */
#define FREEDV_VHF_FRAME_AT 3   /* 4800T 帧 */

/** freedv VHF 解帧器状态结构 */
struct freedv_vhf_deframer {
    int ftype;          /* 要查找的帧类型 */
    int state;          /* 解帧器状态 */
    uint8_t * bits;     /* 当前正在提取的比特 */
    uint8_t * invbits;  /* 当前正在提取的比特的反相值，用于 FMFSK */
    
    int bitptr;         /* 循环比特缓冲区中的指针 */
    int miss_cnt;       /* 已连续丢失多少个 UW */
    int last_uw;        /* 距上一个 UW 有多少比特？ */
    int frame_size;     /* 一帧有多大？ */
    int uw_size;        /* UW 有多大 */
    int on_inv_bits;    /* 是否正在使用反相比特？ */
    int sym_size;       /* 一个调制解调器符号包含多少比特 */ 

    float ber_est;      /* 误码率估计 */
    int total_uw_bits;  /* 接收的 UW 总比特数 */
    int total_uw_err;   /* UW 比特的总错误数 */

    struct freedv_data_channel *fdc;
};

/**
 * @brief 初始化并为 freedv-vhf 成帧器/解帧器分配内存
 * @param frame_type 帧类型（FREEDV_VHF_FRAME_A / FREEDV_HF_FRAME_B / FREEDV_VHF_FRAME_AT）
 * @param enable_bit_flip 非零表示启用比特翻转检测（用于 FMFSK）
 * @return 指向新创建的解帧器结构的指针
 */
struct freedv_vhf_deframer * fvhff_create_deframer(uint8_t frame_type,int enable_bit_flip);

/* 获取各种帧参数的大小 */
/**
 * @brief 获取帧大小
 * @param def 解帧器指针
 * @return 帧大小（比特数）
 */
int fvhff_get_frame_size(struct freedv_vhf_deframer * def);
/**
 * @brief 获取 Codec2 数据大小
 * @param def 解帧器指针
 * @return Codec2 数据大小（字节数）
 */
int fvhff_get_codec2_size(struct freedv_vhf_deframer * def);
/**
 * @brief 获取协议比特数
 * @param def 解帧器指针
 * @return 协议比特数
 */
int fvhff_get_proto_size(struct freedv_vhf_deframer * def);
/**
 * @brief 获取 varicode 比特数
 * @param def 解帧器指针
 * @return varicode 比特数
 */
int fvhff_get_varicode_size(struct freedv_vhf_deframer * def);

/**
 * @brief 释放 freedv-vhf 成帧器/解帧器使用的内存
 * @param def 解帧器指针
 */
void fvhff_destroy_deframer(struct freedv_vhf_deframer * def);

/**
 * @brief 将编码比特及其他比特打包成帧
 * @param frame_type 帧类型
 * @param bits_out 输出的帧比特数组
 * @param codec2_in 输入的 Codec2 比特
 * @param proto_in 输入的协议比特
 * @param vc_in 输入的 varicode 比特
 */
void fvhff_frame_bits(int frame_type,uint8_t bits_out[],uint8_t codec2_in[],uint8_t proto_in[],uint8_t vc_in[]);
/**
 * @brief 生成数据信道的帧
 * @param def 解帧器指针
 * @param frame_type 帧类型
 * @param bits_out 输出的帧比特数组
 */
void fvhff_frame_data_bits(struct freedv_vhf_deframer * def, int frame_type,uint8_t bits_out[]);

/**
 * @brief 从比特流中查找并提取帧
 * @param def 解帧器指针
 * @param codec2_out 输出的 Codec2 比特
 * @param proto_out 输出的协议比特
 * @param vc_out 输出的 varicode 比特
 * @param bits_in 输入的比特数组
 * @return 找到有效帧返回非零值，否则返回 0
 */
int fvhff_deframe_bits(struct freedv_vhf_deframer * def,uint8_t codec2_out[],uint8_t proto_out[],uint8_t vc_out[],uint8_t bits_in[]);

/**
 * @brief 查询解帧器是否已同步
 * @param def 解帧器指针
 * @return 已同步返回非零值，否则返回 0
 */
int fvhff_synchronized(struct freedv_vhf_deframer * def);

/**
 * @brief 在比特缓冲区中搜索完整的唯一字（UW）
 * @param bits 输入的比特数组
 * @param nbits 比特数
 * @param uw 要搜索的唯一字
 * @param uw_len 唯一字长度（比特数）
 * @param delta_out 输出的 UW 起始位置偏移
 * @param bits_per_sym 每个符号的比特数
 * @return 找到 UW 返回非零值，否则返回 0
 */
size_t fvhff_search_uw(const uint8_t bits[],size_t nbits,
  const uint8_t uw[],    size_t uw_len,
  size_t * delta_out,    size_t bits_per_sym);

#endif //_FREEDV_VHF_FRAMING_H
