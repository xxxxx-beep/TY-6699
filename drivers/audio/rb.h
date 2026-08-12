#ifndef __RING_BUFFER_H__
#define __RING_BUFFER_H__


#include "uhsdr_types.h"

typedef struct {
    int32_t  size;
    int32_t  sizeofItem;
    void*  buffer; //接收端滤波后 PCM 数据的缓冲区。
} RingBuffer_conf_t;

typedef struct {
    volatile uint16_t buffer_tail;
    volatile uint16_t buffer_head;
    const RingBuffer_conf_t conf;
} RingBuffer_data_t;

#define RingBuffer_Declare(name, type) typedef type name##_item_t; extern RingBuffer_data_t name;

#define RingBuffer_Define(name, buf_size) name##_item_t name##_buffer[(buf_size)]; RingBuffer_data_t name = { .buffer_tail = 0, .buffer_head = 0, .conf = { .size = (buf_size), .sizeofItem = sizeof(name##_item_t) , .buffer = name##_buffer  } };
#define RingBuffer_DefineExtMem(name, buf_size, buf_addr) RingBuffer_data_t name = { .buffer_tail = 0, .buffer_head = 0, .conf = { .size = (buf_size), .sizeofItem = sizeof(name##_item_t) , .buffer = (buf_addr)  } };
/**
 * @brief 清空环形缓冲区读指针侧的数据(将读指针对齐到写指针)
 * @param buf 指向环形缓冲区数据结构的指针
 */
void RingBuffer_ClearGetTail(RingBuffer_data_t* buf);
/**
 * @brief 清空环形缓冲区写指针侧的数据(将写指针回退到读指针)
 * @param buf 指向环形缓冲区数据结构的指针
 */
void RingBuffer_ClearPutHead(RingBuffer_data_t* buf);
/**
 * @brief 获取环形缓冲区剩余可写入空间
 * @param buf 指向环形缓冲区数据结构的指针
 * @return 当前可写入的采样数
 */
int32_t RingBuffer_GetRoom(RingBuffer_data_t* buf);
/**
 * @brief 获取环形缓冲区中已存数据量
 * @param buf 指向环形缓冲区数据结构的指针
 * @return 当前已存储、可供读取的采样数
 */
int32_t RingBuffer_GetData(RingBuffer_data_t* buf);
/**
 * @brief 向环形缓冲区写入采样
 * @param buf 指向环形缓冲区数据结构的指针
 * @param samples 指向待写入采样数据的指针
 * @param len 要写入的采样数
 * @return true 写入成功,false 剩余空间不足未能写入
 */
bool RingBuffer_PutSamples(RingBuffer_data_t* buf, void* samples, int32_t len);
/**
 * @brief 从环形缓冲区读取采样
 * @param buf 指向环形缓冲区数据结构的指针
 * @param samples 指向接收采样数据的缓冲区的指针
 * @param len 要读取的采样数
 * @return true 读取成功,false 已存数据不足未能读取
 */
bool RingBuffer_GetSamples(RingBuffer_data_t* buf, void* samples, int32_t len);



#endif
