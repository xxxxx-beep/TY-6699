/*---------------------------------------------------------------------------*\

  文件........: fsk.c
  作者........: Brady O'Brien
  创建日期....: 2016 年 2 月 11 日

  VHF FreeDV 模式 'A' 和 'B' 的组帧器与解帧器
  当前设计为——
  * 空中传输调制解调器帧长 40ms
  * Codec2 1300 帧长 40ms
  * 每帧 52 比特 Codec2 数据
  * 每帧 16 比特唯一字（UW）
  * 每帧 28 个"备用"比特
  *  - 帧首尾各 4 个备用比特（共 8 个）用作填充
  *  - 20 个"协议"比特，用于上层"协议"，或者
  *  - 18 个"协议"比特加 2 个 varicode 边带比特

\*---------------------------------------------------------------------------*/

/*
  版权所有 (C) 2016 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版条款重新分发和/或修改它。
  本程序的发布是希望它能有所用处，但不提供任何担保；
  甚至没有对适销性或特定用途适用性的默示担保。
  详情请参见 GNU 通用公共许可证。

  您应当已随本程序收到 GNU 宽通用公共许可证的副本；
  如果没有，请参见 <http://www.gnu.org/licenses/>。
*/


#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "freedv_vhf_framing.h"

/* VHF A 型帧的语音 UW（唯一字） */
static const uint8_t A_uw_v[] =    {0,1,1,0,0,1,1,1,
                                    1,0,1,0,1,1,0,1};

/* VHF A 型帧的数据 UW（唯一字） */
static const uint8_t A_uw_d[] =    {1,1,1,1,0,0,0,1,
                                    1,1,1,1,1,1,0,0};

/* VHF A 型空白帧模板 */
static const uint8_t A_blank[] =   {1,0,1,0,0,1,1,1, /* 填充[0:3] 协议[0:3] */
                                    1,0,1,0,0,1,1,1, /* 协议[4:11] */
                                    0,0,0,0,0,0,0,0, /* 语音[0:7] */
                                    0,0,0,0,0,0,0,0, /* 语音[8:15] */
                                    0,0,0,0,0,0,0,0, /* 语音[16:23] */
                                    0,1,1,0,0,1,1,1, /* UW[0:7] */
                                    1,0,1,0,1,1,0,1, /* UW[8:15] */
                                    0,0,0,0,0,0,0,0, /* 语音[24:31] */
                                    0,0,0,0,0,0,0,0, /* 语音[32:39] */
                                    0,0,0,0,0,0,0,0, /* 语音[40:47] */
                                    0,0,0,0,0,0,1,0, /* 语音[48:51] 协议[12:15] */
                                    0,1,1,1,0,0,1,0};/* 协议[16:19] 填充[4:7] */
                    
/* VHF AT 型（TDMA 用 A 型；不发送填充比特）空白帧模板 */
static const uint8_t AT_blank[] =  {        0,1,1,1, /* 协议[0:3] */
                                    1,0,1,0,0,1,1,1, /* 协议[4:11] */
                                    0,0,0,0,0,0,0,0, /* 语音[0:7] */
                                    0,0,0,0,0,0,0,0, /* 语音[8:15] */
                                    0,0,0,0,0,0,0,0, /* 语音[16:23] */
                                    0,1,1,0,0,1,1,1, /* UW[0:7] */
                                    1,0,1,0,1,1,0,1, /* UW[8:15] */
                                    0,0,0,0,0,0,0,0, /* 语音[24:31] */
                                    0,0,0,0,0,0,0,0, /* 语音[32:39] */
                                    0,0,0,0,0,0,0,0, /* 语音[40:47] */
                                    0,0,0,0,0,0,1,0, /* 语音[48:51] 协议[12:15] */
                                    0,1,1,1        };/* 协议[16:19] */

/* HF B 型语音 UW（唯一字） */
static const uint8_t B_uw_v[] =    {0,1,1,0,0,1,1,1};

/* HF B 型数据 UW（唯一字） */
static const uint8_t B_uw_d[] =    {1,1,1,1,0,0,1,0};
                                    
/* HF B 型空白帧模板 */
static const uint8_t B_blank[] =   {0,1,1,0,0,1,1,1, /* UW[0:7] */
									0,0,0,0,0,0,0,0, /* 语音1[0:7] */
									0,0,0,0,0,0,0,0, /* 语音1[8:15] */
									0,0,0,0,0,0,0,0, /* 语音1[16:23] */
									0,0,0,0,0,0,0,0, /* 语音1[24:28] 语音2[0:3] */
									0,0,0,0,0,0,0,0, /* 语音2[4:11] */
									0,0,0,0,0,0,0,0, /* 语音2[12:19] */
									0,0,0,0,0,0,0,0};/* 语音2[20:28] */

/* 状态机状态定义 */
#define ST_NOSYNC 0 /* 未同步 */
#define ST_SYNC 1   /* 已同步 */

/* 从 MSB 优先打包的字节数组中取出单个比特 */
#define UNPACK_BIT_MSBFIRST(bytes,bitidx) ((bytes)[(bitidx)>>3]>>(7-((bitidx)&0x7)))&0x1

enum frame_payload_type {
    FRAME_PAYLOAD_TYPE_VOICE,
    FRAME_PAYLOAD_TYPE_DATA,
};

/** @brief 将语音编码比特及其他比特装入一帧
 *  @param frame_type 帧类型（FREEDV_VHF_FRAME_A、FREEDV_VHF_FRAME_AT 或 FREEDV_HF_FRAME_B）
 *  @param bits_out 输出缓冲区，存放组装好的帧比特
 *  @param codec2_in 打包的 Codec2 语音编码比特
 *  @param proto_in 打包的协议比特，可为 NULL
 *  @param vc_in varicode 边带比特，可为 NULL
 */
void fvhff_frame_bits(  int frame_type,
                        uint8_t bits_out[],
                        uint8_t codec2_in[],
                        uint8_t proto_in[],
                        uint8_t vc_in[]){
    int i,ibit;
    if(frame_type == FREEDV_VHF_FRAME_A){
        /* 用空白帧模板填充整帧 */
        for(i=0; i<96; i++)
            bits_out[i] = A_blank[i];
        
        /* 若有协议比特则填入 */
        if(proto_in!=NULL){
            ibit = 0;
            /* 协议比特的前半部分 */
            /* 按 MSB 优先提取并放入帧中 */
            for(i=4 ; i<16; i++){
                bits_out[i] = UNPACK_BIT_MSBFIRST(proto_in,ibit);
                ibit++;
            }
            /* 协议比特的后半部分 */
            for(i=84; i<92; i++){
                bits_out[i] = UNPACK_BIT_MSBFIRST(proto_in,ibit);
                ibit++;
            }
        }
        
        /* 若有 varicode 比特则填入 */
        if(vc_in!=NULL){
            bits_out[90] = vc_in[0];
            bits_out[91] = vc_in[1];
        }
        
        /* 无论是否有效，都填入 codec2 比特 */
        ibit = 0;
        for(i=16; i<40; i++){   /* 前半部分 */
            bits_out[i] = UNPACK_BIT_MSBFIRST(codec2_in,ibit);
            ibit++;
        }
        for(i=56; i<84; i++){   /* 后半部分 */
            bits_out[i] = UNPACK_BIT_MSBFIRST(codec2_in,ibit);
            ibit++;
        }
    }else if(frame_type == FREEDV_HF_FRAME_B){
        /* 分别指向两个 c2 帧的指针，以便比特解包宏正常工作 */
        uint8_t * codec2_in1 = &codec2_in[0];
        uint8_t * codec2_in2 = &codec2_in[4];
        /* 用空白帧模板填充整帧 */
        for(i=0; i<64; i++)
            bits_out[i] = B_blank[i];
        
        /* 填入第一个 codec2 数据块 */
        ibit=0;
        for(i=8; i<36; i++){
            bits_out[i] = UNPACK_BIT_MSBFIRST(codec2_in1,ibit);
            ibit++;
        }
        /* 填入第二个 codec2 数据块 */
        ibit=0;
        for(i=36; i<64; i++){
            bits_out[i] = UNPACK_BIT_MSBFIRST(codec2_in2,ibit);
            ibit++;
        }
    }else if(frame_type == FREEDV_VHF_FRAME_AT){
        /* 用空白帧模板填充整帧 */
        for(i=0; i<88; i++)
            bits_out[i] = AT_blank[i];
        
        /* 若有协议比特则填入 */
        if(proto_in!=NULL){
            ibit = 0;
            /* 协议比特的前半部分 */
            /* 按 MSB 优先提取并放入帧中 */
            for(i=0 ; i<12; i++){
                bits_out[i] = UNPACK_BIT_MSBFIRST(proto_in,ibit);
                ibit++;
            }
            /* 协议比特的后半部分 */
            for(i=80; i<88; i++){
                bits_out[i] = UNPACK_BIT_MSBFIRST(proto_in,ibit);
                ibit++;
            }
        }
        
        /* 若有 varicode 比特则填入 */
        if(vc_in!=NULL){
            bits_out[86] = vc_in[0];
            bits_out[87] = vc_in[1];
        }
        
        /* 无论是否有效，都填入 codec2 比特 */
        ibit = 0;
        for(i=12; i<36; i++){   /* 前半部分 */
            bits_out[i] = UNPACK_BIT_MSBFIRST(codec2_in,ibit);
            ibit++;
        }
        for(i=52; i<80; i++){   /* 后半部分 */
            bits_out[i] = UNPACK_BIT_MSBFIRST(codec2_in,ibit);
            ibit++;
        }
    }
}

/** @brief 将数据通道比特及其他比特装入一帧
 *  @param def 解帧器实例指针（含数据通道）
 *  @param frame_type 帧类型（FREEDV_VHF_FRAME_A 或 FREEDV_HF_FRAME_B）
 *  @param bits_out 输出缓冲区，存放组装好的帧比特
 */
void fvhff_frame_data_bits(struct freedv_vhf_deframer * def, int frame_type,
                        uint8_t bits_out[]){
    int i,ibit;
    if(frame_type == FREEDV_VHF_FRAME_A){
        uint8_t data[8];
        int end_bits;
        int from_bit;
        int bcast_bit;
        int crc_bit;

        /* 用空白帧模板填充整帧 */
        for(i=0; i<4; i++)
            bits_out[i] = A_blank[i];
        for(i=92; i<96; i++)
            bits_out[i] = A_blank[i];
            
        /* 数据 UW */
        for (i=0; i < 16; i++)
            bits_out[40 + i] = A_uw_d[i];
        
        if (def->fdc)
                freedv_data_channel_tx_frame(def->fdc, data, 8, &from_bit, &bcast_bit, &crc_bit, &end_bits);
        else
            return;

        bits_out[4] = from_bit;
        bits_out[5] = bcast_bit;
        bits_out[6] = 0; /* 未使用 */
        bits_out[7] = 0; /* 未使用 */

        /* 填入数据比特 */
        ibit = 0;
        for(i=8; i<40; i++){   /* 前半部分 */
            bits_out[i] = UNPACK_BIT_MSBFIRST(data,ibit);
            ibit++;
        }
        for(i=56; i<88; i++){  /* 后半部分 */
            bits_out[i] = UNPACK_BIT_MSBFIRST(data,ibit);
            ibit++;
        }

        for (i = 0; i < 4; i++)
            bits_out[88 + i] = (end_bits >> (3-i)) & 0x1;
    } else if (frame_type == FREEDV_HF_FRAME_B){
        uint8_t data[6];
        int end_bits;
        int from_bit;
        int bcast_bit;
        int crc_bit;

        /* 用空白帧模板填充整帧 */
        for(i=0; i<64; i++)
            bits_out[i] = B_blank[i];

        /* 数据 UW */
        for (i=0; i < 8; i++)
            bits_out[0 + i] = B_uw_d[i];
        
        if (def->fdc)
            freedv_data_channel_tx_frame(def->fdc, data, 6, &from_bit, &bcast_bit, &crc_bit, &end_bits);
        else
            return;

        bits_out[56] = from_bit;
        bits_out[57] = bcast_bit;
        bits_out[58] = crc_bit;
        bits_out[59] = 0; /* 未使用 */

        /* 填入数据比特 */
        ibit = 0;
        for(i=8; i<56; i++){   /* 前半部分 */
            bits_out[i] = UNPACK_BIT_MSBFIRST(data,ibit);
            ibit++;
        }
        for (i = 0; i < 4; i++)
            bits_out[60 + i] = (end_bits >> (3-i)) & 0x1;
    }
}

/** @brief 初始化并分配 FreeDV VHF 组帧器/解帧器的内存
 *  @param frame_type 帧类型（FREEDV_VHF_FRAME_A 或 FREEDV_HF_FRAME_B）
 *  @param enable_bit_flip 非零表示启用反相比特流检测
 *  @return 成功时返回解帧器实例指针，失败时返回 NULL
 */
struct freedv_vhf_deframer * fvhff_create_deframer(uint8_t frame_type, int enable_bit_flip){
    struct freedv_vhf_deframer * deframer;
    uint8_t *bits,*invbits;
    int frame_size;
    int uw_size;
    
    assert( (frame_type == FREEDV_VHF_FRAME_A) || (frame_type == FREEDV_HF_FRAME_B) );
    
    /* 这是 A 型帧 */
    if(frame_type == FREEDV_VHF_FRAME_A){
        frame_size = 96;
        uw_size = 16;
    }else if(frame_type == FREEDV_HF_FRAME_B){
        frame_size = 64;
        uw_size = 8;
    }else{
        return NULL;
    }
    
    /* 为解帧器分配内存 */
    deframer = malloc(sizeof(struct freedv_vhf_deframer));
    if(deframer == NULL)
        return NULL;
        
    /* 分配反相比特缓冲区 */
    if(enable_bit_flip){
        invbits = malloc(sizeof(uint8_t)*frame_size);
        if(invbits == NULL) {
            free(deframer);
            return NULL;
        }
    }else{
        invbits = NULL;
    }
    
    /* 分配比特缓冲区 */
    bits = malloc(sizeof(uint8_t)*frame_size);
    if(bits == NULL) {
        free(deframer);
        return NULL;
    }
    
    deframer->bits = bits;
    deframer->invbits = invbits;
    deframer->ftype = frame_type;
    deframer->state = ST_NOSYNC;
    deframer->bitptr = 0;
    deframer->last_uw = 0;
    deframer->miss_cnt = 0;
    deframer->frame_size = frame_size;
    deframer->uw_size = uw_size;
    deframer->on_inv_bits = 0;
    deframer->sym_size = 1;
    
    deframer->ber_est = 0;
    deframer->total_uw_bits = 0;
    deframer->total_uw_err = 0;
    
    deframer->fdc = NULL;

    return deframer;
}

/** @brief 获取帧大小
 *  @param def 解帧器实例指针
 *  @return 帧大小（单位：比特）
 */
int fvhff_get_frame_size(struct freedv_vhf_deframer * def){
    return def->frame_size;
}

/** @brief 获取 Codec2 数据大小
 *  @param def 解帧器实例指针
 *  @return Codec2 数据大小（单位：字节）
 */
int fvhff_get_codec2_size(struct freedv_vhf_deframer * def){
    if(def->ftype == FREEDV_VHF_FRAME_A){
        return 7;
    } else if(def->ftype == FREEDV_HF_FRAME_B){
        return 8;
    } else{
        return 0;
    }
}

/** @brief 获取协议比特数
 *  @param def 解帧器实例指针
 *  @return 每帧协议比特数
 */
int fvhff_get_proto_size(struct freedv_vhf_deframer * def){
    if(def->ftype == FREEDV_VHF_FRAME_A){
        return 20;
    } else if(def->ftype == FREEDV_HF_FRAME_B){
        return 0;
    } else{
        return 0;
    }
}

/** @brief 获取 varicode 比特数
 *  @param def 解帧器实例指针
 *  @return 每帧 varicode 比特数
 */
int fvhff_get_varicode_size(struct freedv_vhf_deframer * def){
    if(def->ftype == FREEDV_VHF_FRAME_A){
        return 2;
    } else if(def->ftype == FREEDV_HF_FRAME_B){
        return 0;
    } else{
        return 0;
    }
}

/** @brief 销毁解帧器并释放其占用的资源
 *  @param def 要销毁的解帧器实例指针
 */
void fvhff_destroy_deframer(struct freedv_vhf_deframer * def){
    freedv_data_channel_destroy(def->fdc);
    free(def->bits);
    free(def);
}

/** @brief 查询解帧器是否已同步
 *  @param def 解帧器实例指针
 *  @return 非零表示已同步
 */
int fvhff_synchronized(struct freedv_vhf_deframer * def){
    return (def->state) == ST_SYNC;
}

/** @brief 在比特缓冲区中搜索完整的 UW（唯一字）
 *  @param bits 待搜索的比特缓冲区
 *  @param nbits 缓冲区中的比特数
 *  @param uw UW（唯一字）比特序列
 *  @param uw_len UW 比特长度
 *  @param delta_out 输出最小误码数，可为 NULL
 *  @param bits_per_sym 每个符号的比特数
 *  @return 最佳匹配位置的比特偏移
 */
size_t fvhff_search_uw(const uint8_t bits[],size_t nbits,
                     const uint8_t uw[],    size_t uw_len,
                     size_t * delta_out,    size_t bits_per_sym){

    size_t ibits,iuw;
    size_t delta_min = uw_len;
    size_t delta;
    size_t offset_min = 0;
    /* 遍历缓冲区中的比特 */
    for(ibits = 0; ibits < nbits-uw_len; ibits+=bits_per_sym){
        delta = 0;
        for(iuw = 0; iuw < uw_len; iuw++){
            if(bits[ibits+iuw] != uw[iuw]) delta++;
        }
        if( delta < delta_min ){
            delta_min = delta;
            offset_min = ibits;
        }
    }
    if(delta_out != NULL) *delta_out = delta_min;
    return offset_min;
}

/** @brief 检查比特缓冲区中的 UW 是否在预期位置附近（容差范围内）
 *  @param def 解帧器实例指针
 *  @param bits 帧比特缓冲区
 *  @param tol 允许的 UW 误码容限
 *  @param rdiff 输出实际 UW 误码数
 *  @param pt 输出帧负载类型（语音或数据）
 *  @return 1 表示 UW 匹配成功，0 表示失败
 */
static int fvhff_match_uw(struct freedv_vhf_deframer * def,uint8_t bits[],int tol,int *rdiff, enum frame_payload_type *pt){
    int frame_type  = def->ftype;
    int bitptr      = def->bitptr;
    int frame_size  = def->frame_size;
    int uw_len      = def->uw_size;
    int iuw,ibit;
    const uint8_t * uw[2];
    int uw_offset;
    int diff[2] = { 0, 0 };
    int i;
    int match[2];
    int r;

    /* 设置默认值，避免 -O3 下编译器警告 */

    *pt = FRAME_PAYLOAD_TYPE_VOICE; 
    *rdiff = 0;

    /* 按标准帧类型设置参数 */
    if(frame_type == FREEDV_VHF_FRAME_A){
        uw[0] = A_uw_v;
        uw[1] = A_uw_d;
        uw_len = 16;
        uw_offset = 40;
    } else if(frame_type == FREEDV_HF_FRAME_B){
        uw[0] = B_uw_v;
        uw[1] = B_uw_d;
        uw_len = 8;
        uw_offset = 0;
    } else {
        return 0;
    }
    
    /* 同时检查语音和数据两种 UW */
    for (i = 0; i < 2; i++) {
        /* 从 UW 应在的位置开始比特指针 */
        ibit = bitptr + uw_offset;
        if(ibit >= frame_size) ibit -= frame_size;
        /* 逐位比较帧内比特与 UW 比特 */
        for(iuw=0; iuw<uw_len; iuw++){
            if(bits[ibit] != uw[i][iuw]) diff[i]++;
            ibit++;
            if(ibit >= frame_size) ibit = 0;
        }
        match[i] = diff[i] <= tol;
    }
    /* 选择匹配最好的 UW */

    if (diff[0] < diff[1]) {
        r = match[0];
        *rdiff = diff[0];
        *pt = FRAME_PAYLOAD_TYPE_VOICE;
    } else {
        r = match[1];
        *rdiff = diff[1];
        *pt = FRAME_PAYLOAD_TYPE_DATA;
    }
    
    return r;
}

/** @brief 从已同步的语音帧中提取语音编码、协议及 varicode 比特
 *  @param def 解帧器实例指针
 *  @param bits 帧比特缓冲区
 *  @param codec2_out 输出打包的 Codec2 语音编码比特
 *  @param proto_out 输出打包的协议比特，可为 NULL
 *  @param vc_out 输出 varicode 比特，可为 NULL
 */
static void fvhff_extract_frame_voice(struct freedv_vhf_deframer * def,uint8_t bits[],
    uint8_t codec2_out[],uint8_t proto_out[],uint8_t vc_out[]){
    int frame_type  = def->ftype;
    int bitptr      = def->bitptr;
    int frame_size  = def->frame_size;
    int iframe,ibit;
    
    if(frame_type == FREEDV_VHF_FRAME_A){
        /* 提取 codec2 比特 */
        memset(codec2_out,0,7);
        ibit = 0;
        /* 提取前半部分并按 MSB 优先打包 */
        iframe = bitptr+16;
        if(iframe >= frame_size) iframe-=frame_size;
        for(;ibit<24;ibit++){
            codec2_out[ibit>>3] |= (bits[iframe]&0x1)<<(7-(ibit&0x7));
            iframe++;
            if(iframe >= frame_size) iframe=0;
        }
        
        /* 提取后半部分并按 MSB 优先打包 */
        iframe = bitptr+56;
        if(iframe >= frame_size) iframe-=frame_size;
        for(;ibit<52;ibit++){
            codec2_out[ibit>>3] |= (bits[iframe]&0x1)<<(7-(ibit&0x7));
            iframe++;
            if(iframe >= frame_size) iframe=0;
        }
        /* 若需要则提取 varicode 比特 */
        if(vc_out!=NULL){
            iframe = bitptr+90;
            if(iframe >= frame_size) iframe-=frame_size;
            vc_out[0] = bits[iframe];
            iframe++;
            vc_out[1] = bits[iframe];
        }
        /* 若传入了协议输出缓冲区则提取协议比特 */
        if(proto_out!=NULL){
            /* 清零协议比特数组 */
            memset(proto_out,0,3);
            ibit = 0;
            /* 提取前半部分并按 MSB 优先打包 */
            iframe = bitptr+4;
            if(iframe >= frame_size) iframe-=frame_size;
            for(;ibit<12;ibit++){
                proto_out[ibit>>3] |= (bits[iframe]&0x1)<<(7-(ibit&0x7));
                iframe++;
                if(iframe >= frame_size) iframe=0;
            }
            
            /* 提取后半部分并按 MSB 优先打包 */
            iframe = bitptr+84;
            if(iframe >= frame_size) iframe-=frame_size;
            for(;ibit<20;ibit++){
                proto_out[ibit>>3] |= (bits[iframe]&0x1)<<(7-(ibit&0x7));
                iframe++;
                if(iframe >= frame_size) iframe=0;
            }
        }

    }else if(frame_type == FREEDV_HF_FRAME_B){
        /* 分别指向两个 c2 帧的指针 */
        uint8_t * codec2_out1 = &codec2_out[0];
        uint8_t * codec2_out2 = &codec2_out[4];
        
        /* 提取 codec2 比特 */
        memset(codec2_out,0,8);
        ibit = 0;
        
        /* 提取第一个 c2 帧并按 MSB 优先打包 */
        iframe = bitptr+8;
        if(iframe >= frame_size) iframe-=frame_size;
        for(;ibit<28;ibit++){
            codec2_out1[ibit>>3] |= (bits[iframe]&0x1)<<(7-(ibit&0x7));
            iframe++;
            if(iframe >= frame_size) iframe=0;
        }
        
        /* 提取第二个 c2 帧并按 MSB 优先打包 */
        iframe = bitptr+36;
        ibit = 0;
        if(iframe >= frame_size) iframe-=frame_size;
        for(;ibit<28;ibit++){
            codec2_out2[ibit>>3] |= (bits[iframe]&0x1)<<(7-(ibit&0x7));
            iframe++;
            if(iframe >= frame_size) iframe=0;
        }
    }else if(frame_type == FREEDV_VHF_FRAME_AT){
        /* 提取 codec2 比特 */
        memset(codec2_out,0,7);
        ibit = 0;
        /* 提取前半部分并按 MSB 优先打包 */
        iframe = bitptr+12;
        if(iframe >= frame_size) iframe-=frame_size;
        for(;ibit<24;ibit++){
            codec2_out[ibit>>3] |= (bits[iframe]&0x1)<<(7-(ibit&0x7));
            iframe++;
            if(iframe >= frame_size) iframe=0;
        }
        
        /* 提取后半部分并按 MSB 优先打包 */
        iframe = bitptr+52;
        if(iframe >= frame_size) iframe-=frame_size;
        for(;ibit<52;ibit++){
            codec2_out[ibit>>3] |= (bits[iframe]&0x1)<<(7-(ibit&0x7));
            iframe++;
            if(iframe >= frame_size) iframe=0;
        }
        /* 若需要则提取 varicode 比特 */
        if(vc_out!=NULL){
            iframe = bitptr+86;
            if(iframe >= frame_size) iframe-=frame_size;
            vc_out[0] = bits[iframe];
            iframe++;
            vc_out[1] = bits[iframe];
        }
        /* 若传入了协议输出缓冲区则提取协议比特 */
        if(proto_out!=NULL){
            /* 清零协议比特数组 */
            memset(proto_out,0,3);
            ibit = 0;
            /* 提取前半部分并按 MSB 优先打包 */
            iframe = bitptr+4;
            if(iframe >= frame_size) iframe-=frame_size;
            for(;ibit<12;ibit++){
                proto_out[ibit>>3] |= (bits[iframe]&0x1)<<(7-(ibit&0x7));
                iframe++;
                if(iframe >= frame_size) iframe=0;
            }
            
            /* 提取后半部分并按 MSB 优先打包 */
            iframe = bitptr+84;
            if(iframe >= frame_size) iframe-=frame_size;
            for(;ibit<20;ibit++){
                proto_out[ibit>>3] |= (bits[iframe]&0x1)<<(7-(ibit&0x7));
                iframe++;
                if(iframe >= frame_size) iframe=0;
            }
        }

    }
}

/** @brief 从已同步的数据帧中提取数据并送入数据通道
 *  @param def 解帧器实例指针
 *  @param bits 帧比特缓冲区
 */
static void fvhff_extract_frame_data(struct freedv_vhf_deframer * def,uint8_t bits[]){
    int frame_type  = def->ftype;
    int bitptr      = def->bitptr;
    int frame_size  = def->frame_size;
    int iframe,ibit;
    
    if(frame_type == FREEDV_VHF_FRAME_A){
        uint8_t data[8];
        int end_bits = 0;
        int from_bit;
        int bcast_bit;
    
        iframe = bitptr+4;
        if(iframe >= frame_size) iframe-=frame_size;
        from_bit = bits[iframe];
        iframe++;
        if(iframe >= frame_size) iframe-=frame_size;
        bcast_bit = bits[iframe];

        /* 提取数据比特 */
        memset(data,0,8);
        ibit = 0;
        /* 提取前半部分并按 MSB 优先打包 */
        iframe = bitptr+8;
        if(iframe >= frame_size) iframe-=frame_size;
        for(;ibit<32;ibit++){
            data[ibit>>3] |= (bits[iframe]&0x1)<<(7-(ibit&0x7));
            iframe++;
            if(iframe >= frame_size) iframe=0;
        }
        
        /* 提取后半部分并按 MSB 优先打包 */
        iframe = bitptr+56;
        if(iframe >= frame_size) iframe-=frame_size;
        for(;ibit<64;ibit++){
            data[ibit>>3] |= (bits[iframe]&0x1)<<(7-(ibit&0x7));
            iframe++;
            if(iframe >= frame_size) iframe=0;
        }

        /* 提取 endbits 值，MSB 优先 */
        iframe = bitptr+88;
        ibit = 0;
        if(iframe >= frame_size) iframe-=frame_size;
        for(;ibit<4;ibit++){
            end_bits |= (bits[iframe]&0x1)<<(3-(ibit));
            iframe++;
            if(iframe >= frame_size) iframe=0;
        }
    
        if (def->fdc) {
            freedv_data_channel_rx_frame(def->fdc, data, 8, from_bit, bcast_bit, 0, end_bits);
        }
    } else if(frame_type == FREEDV_HF_FRAME_B){
        uint8_t data[6];
        int end_bits = 0;
        int from_bit;
        int bcast_bit;
	int crc_bit;
        
        ibit = 0;
        memset(data,0,6);
        
        /* 提取第一个 c2 帧并按 MSB 优先打包 */
        iframe = bitptr+8;
        if(iframe >= frame_size) iframe-=frame_size;
        for(;ibit<48;ibit++){
            data[ibit>>3] |= (bits[iframe]&0x1)<<(7-(ibit&0x7));
            iframe++;
            if(iframe >= frame_size) iframe=0;
        }

        iframe = bitptr+56;
        if(iframe >= frame_size) iframe-=frame_size;
        from_bit = bits[iframe];
        iframe++;
        if(iframe >= frame_size) iframe-=frame_size;
        bcast_bit = bits[iframe];
        iframe++;
        if(iframe >= frame_size) iframe-=frame_size;
        crc_bit = bits[iframe];
        
        /* 提取 endbits 值，MSB 优先 */
        iframe = bitptr+60;
        ibit = 0;
        if(iframe >= frame_size) iframe-=frame_size;
        for(;ibit<4;ibit++){
            end_bits |= (bits[iframe]&0x1)<<(3-(ibit));
            iframe++;
            if(iframe >= frame_size) iframe=0;
        }

        if (def->fdc) {
            freedv_data_channel_rx_frame(def->fdc, data, 6, from_bit, bcast_bit, crc_bit, end_bits);
        }
    }
}

/** @brief 按负载类型从帧中提取相应比特
 *  @param def 解帧器实例指针
 *  @param bits 帧比特缓冲区
 *  @param codec2_out 输出打包的 Codec2 语音编码比特
 *  @param proto_out 输出打包的协议比特，可为 NULL
 *  @param vc_out 输出 varicode 比特，可为 NULL
 *  @param pt 帧负载类型（语音或数据）
 */
static void fvhff_extract_frame(struct freedv_vhf_deframer * def,uint8_t bits[],uint8_t codec2_out[],
    uint8_t proto_out[],uint8_t vc_out[],enum frame_payload_type pt){
    switch (pt) {
        case FRAME_PAYLOAD_TYPE_VOICE:
        fvhff_extract_frame_voice(def, bits, codec2_out, proto_out, vc_out);
        break;
    case FRAME_PAYLOAD_TYPE_DATA:
        fvhff_extract_frame_data(def, bits);
        break;
    }
}

/** @brief 尝试在 def->frame_size 个比特中寻找 UW 并提取语音编码/协议/varicode 比特
 *  @param def 解帧器实例指针
 *  @param codec2_out 输出打包的 Codec2 语音编码比特
 *  @param proto_out 输出打包的协议比特，可为 NULL
 *  @param vc_out 输出 varicode 比特，可为 NULL
 *  @param bits_in 输入比特流
 *  @return 1 表示解出一帧语音，数据帧返回 0（已由回调函数处理）
 */
int fvhff_deframe_bits(struct freedv_vhf_deframer * def,uint8_t codec2_out[],uint8_t proto_out[],
    uint8_t vc_out[],uint8_t bits_in[]){
    uint8_t * strbits  = def->bits;
    uint8_t * invbits  = def->invbits;
    uint8_t * bits;
    int on_inv_bits = def->on_inv_bits;
    int frame_type  = def->ftype;
    int state       = def->state;
    int bitptr      = def->bitptr;
    int last_uw     = def->last_uw;
    int miss_cnt    = def->miss_cnt;
    int frame_size  = def->frame_size;
    int uw_size     = def->uw_size;
    int uw_diff;
    int i;
    int uw_first_tol;   
    int uw_sync_tol;
    int miss_tol;
    int extracted_frame = 0;
    enum frame_payload_type pt = FRAME_PAYLOAD_TYPE_VOICE;
    
    /* 在此按帧类型设置相应参数 */
    if(frame_type == FREEDV_VHF_FRAME_A){
        uw_first_tol = 1;   /* 首帧 UW 误码容限 */
        uw_sync_tol = 3;    /* 同步后各帧的 UW 误码容限 */
        miss_tol = 4;       /* 进入失步状态前允许连续丢失的 UW 个数 */
    }else if(frame_type == FREEDV_HF_FRAME_B){
        uw_first_tol = 0;   /* 首帧 UW 误码容限 */
        uw_sync_tol = 1;    /* 同步后各帧的 UW 误码容限 */
        miss_tol = 3;       /* 进入失步状态前允许连续丢失的 UW 个数 */
    }else{
        return 0;
    }
    /* 对多比特符号调制解调器，跳过 N 个比特 */
    for(i=0; i<frame_size; i++){
        /* 将一个比特写入缓冲区 */
        strbits[bitptr] = bits_in[i];
        /* 若正在检查反相比特流，则同步写入一个比特 */
        if(invbits!=NULL)
            invbits[bitptr] = bits_in[i]?0:1;
        
        bitptr++;
        if(bitptr >= frame_size) bitptr -= frame_size;
        def->bitptr = bitptr;
        /* 进入状态机处理 */
        if(state==ST_SYNC){
            /* 已同步，等待 UW 回到预期位置 */
            last_uw++;
            if(invbits!=NULL){
                if(on_inv_bits)
                    bits = invbits;
                else
                    bits = strbits;
            }else{
                bits=strbits;
            }
            /* UW 应在此处。帧已对齐，直接解帧 */
            if(last_uw == frame_size){
                last_uw = 0;
                
                if(!fvhff_match_uw(def,bits,uw_sync_tol,&uw_diff, &pt))
                    miss_cnt++;
                else
                    miss_cnt=0;
                
                /* 若超过丢失容限，则进入失步状态 */
                if(miss_cnt>miss_tol){
                    state = ST_NOSYNC;
                }
                /* 提取帧内比特 */
                extracted_frame = 1;
                fvhff_extract_frame(def,bits,codec2_out,proto_out,vc_out,pt);
                
                /* 更新误码率估计值 */
                def->ber_est = (.995*def->ber_est) + (.005*((float)uw_diff)/((float)uw_size));
                def->total_uw_bits += uw_size;
                def->total_uw_err += uw_diff;
            }
        /* 尚未同步 */
        }else{
            /* 捕获到同步！ */
            if(invbits!=NULL){
                if(fvhff_match_uw(def,invbits,uw_first_tol, &uw_diff, &pt)){
                    state = ST_SYNC;
                    last_uw = 0;
                    miss_cnt = 0;
                    extracted_frame = 1;
                    on_inv_bits = 1;
                    fvhff_extract_frame(def,invbits,codec2_out,proto_out,vc_out,pt);
                    /* 更新误码率估计值 */
                    def->ber_est = (.995*def->ber_est) + (.005*((float)uw_diff)/((float)uw_size));
                    def->total_uw_bits += uw_size;
                    def->total_uw_err += uw_diff;
                }
            }
            if(fvhff_match_uw(def,strbits,uw_first_tol, &uw_diff, &pt)){
                state = ST_SYNC;
                last_uw = 0;
                miss_cnt = 0;
                extracted_frame = 1;
                on_inv_bits = 0;
                fvhff_extract_frame(def,strbits,codec2_out,proto_out,vc_out,pt);
                /* 更新误码率估计值 */
                def->ber_est = (.995*def->ber_est) + (.005*((float)uw_diff)/((float)uw_size));
                def->total_uw_bits += uw_size;
                def->total_uw_err += uw_diff;
            }
        }
    }
    def->state = state;
    def->last_uw = last_uw;
    def->miss_cnt = miss_cnt;
    def->on_inv_bits = on_inv_bits;
    /* 数据帧返回 0，因为数据帧已由回调函数处理 */
    return extracted_frame && pt == FRAME_PAYLOAD_TYPE_VOICE;
}
