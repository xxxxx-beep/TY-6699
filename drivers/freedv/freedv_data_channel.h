/*---------------------------------------------------------------------------*\

  FILE........: freedv_data_channel.h
  AUTHOR......: Jeroen Vreeken
  DATE CREATED: 03 March 2016

  用于在 freedv VHF 帧中传输类以太网分组的数据信道。
  目前的设计为：
  * 每帧 2 个控制比特
  * 每帧 4 字节的计数器比特
  * 每帧 64 比特的数据
\*---------------------------------------------------------------------------*/

/*
  版权所有 (C) 2016 Jeroen Vreeken

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  分发本程序是希望它有用，但没有任何担保；甚至没有对
  适销性或特定用途适用性的默示担保。有关更多详细信息，
  请参阅 GNU 通用公共许可证。

  您应该已随本程序收到一份 GNU 宽通用公共许可证副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#ifndef _FREEDV_DATA_CHANNEL_H
#define _FREEDV_DATA_CHANNEL_H

#include <stdlib.h>

#define FREEDV_DATA_CHANNEL_PACKET_MAX 2048

typedef void (*freedv_data_callback_rx)(void *, unsigned char *packet, size_t size);
typedef void (*freedv_data_callback_tx)(void *, unsigned char *packet, size_t *size);

/** freedv 数据信道状态结构 */
struct freedv_data_channel {
    freedv_data_callback_rx cb_rx;
    void *cb_rx_state;
     freedv_data_callback_tx cb_tx;
    void *cb_tx_state;
   
    unsigned char rx_header[8];
    unsigned char packet_rx[FREEDV_DATA_CHANNEL_PACKET_MAX + 2];
    int packet_rx_cnt;
    
    unsigned char tx_header[8];
    unsigned char packet_tx[FREEDV_DATA_CHANNEL_PACKET_MAX + 2];
    int packet_tx_cnt;
    size_t packet_tx_size;
};


/**
 * @brief 创建 freedv 数据信道状态对象
 * @return 指向新创建的数据信道结构的指针
 */
struct freedv_data_channel *freedv_data_channel_create(void);
/**
 * @brief 销毁 freedv 数据信道并释放资源
 * @param fdc 数据信道指针
 */
void freedv_data_channel_destroy(struct freedv_data_channel *fdc);

/**
 * @brief 设置接收数据回调函数
 * @param fdc 数据信道指针
 * @param cb 接收回调函数
 * @param state 传递给回调的用户状态指针
 */
void freedv_data_set_cb_rx(struct freedv_data_channel *fdc, freedv_data_callback_rx cb, void *state);
/**
 * @brief 设置发送数据回调函数
 * @param fdc 数据信道指针
 * @param cb 发送回调函数
 * @param state 传递给回调的用户状态指针
 */
void freedv_data_set_cb_tx(struct freedv_data_channel *fdc, freedv_data_callback_tx cb, void *state);

/**
 * @brief 处理接收到的一个数据帧
 * @param fdc 数据信道指针
 * @param data 接收数据
 * @param size 接收数据字节数
 * @param from_bit 源地址标志比特
 * @param bcast_bit 广播标志比特
 * @param crc_bit CRC 校验比特
 * @param end_bits 帧结束比特数
 */
void freedv_data_channel_rx_frame(struct freedv_data_channel *fdc, unsigned char *data, size_t size, int from_bit, int bcast_bit, int crc_bit, int end_bits);
/**
 * @brief 生成一个待发送的数据帧
 * @param fdc 数据信道指针
 * @param data 输出的帧数据
 * @param size 帧数据字节数
 * @param from_bit 输出的源地址标志比特
 * @param bcast_bit 输出的广播标志比特
 * @param crc_bit 输出的 CRC 校验比特
 * @param end_bits 输出的帧结束比特数
 */
void freedv_data_channel_tx_frame(struct freedv_data_channel *fdc, unsigned char *data, size_t size, int *from_bit, int *bcast_bit, int *crc_bit, int *end_bits);

/**
 * @brief 设置发送数据帧头部（MAC 地址等）
 * @param fdc 数据信道指针
 * @param header 6 字节头部数据
 */
void freedv_data_set_header(struct freedv_data_channel *fdc, unsigned char *header);
/**
 * @brief 计算待发送分组所需的帧数
 * @param fdc 数据信道指针
 * @param size 分组字节数
 * @return 需要的帧数
 */
int freedv_data_get_n_tx_frames(struct freedv_data_channel *fdc, size_t size);

#endif /* _FREEDV_DATA_CHANNEL_H */
