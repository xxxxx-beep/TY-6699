#include "rb.h"

/**
 * @brief 清空环形缓冲区读指针侧的数据
 * @details 将读指针(tail)对齐到写指针(head);循环直到与写指针一致,以应对并发写入
 * @param buf 指向环形缓冲区数据结构的指针
 */
void RingBuffer_ClearGetTail(RingBuffer_data_t* buf)
{
    do
    {
        buf->buffer_tail = buf->buffer_head;

    } while (buf->buffer_tail != buf->buffer_head);
}

/**
 * @brief 清空环形缓冲区写指针侧的数据
 * @details 将写指针(head)回退到读指针(tail);循环直到与读指针一致,以应对并发读取
 * @param buf 指向环形缓冲区数据结构的指针
 */
void RingBuffer_ClearPutHead(RingBuffer_data_t* buf)
{
    do
    {
        buf->buffer_head = buf->buffer_tail;

    } while (buf->buffer_tail != buf->buffer_head);
}

/**
 * @brief 获取环形缓冲区剩余可写入空间
 * @param buf 指向环形缓冲区数据结构的指针
 * @return 当前可写入的采样数(缓冲区全空时返回缓冲区总容量)
 */
int32_t RingBuffer_GetRoom(RingBuffer_data_t* buf)
{
    int32_t retval = ((buf->buffer_tail + buf->conf.size) - buf->buffer_head) % buf->conf.size;
    return retval == 0 ? buf->conf.size : retval;
}

/**
 * @brief 获取环形缓冲区中已存数据量
 * @param buf 指向环形缓冲区数据结构的指针
 * @return 当前已存储、可供读取的采样数
 */
int32_t RingBuffer_GetData(RingBuffer_data_t* buf)
{
    int32_t retval = ((buf->buffer_head + buf->conf.size) - buf->buffer_tail) % buf->conf.size;
    return retval;
}

/**
 * @brief 向环形缓冲区写入采样
 * @details 必要时分两段拷贝以处理环绕;仅在剩余空间足够容纳 len 个采样时才写入
 * @param buf 指向环形缓冲区数据结构的指针
 * @param samples 指向待写入采样数据的指针
 * @param len 要写入的采样数
 * @return true 写入成功,false 剩余空间不足未能写入
 */
bool RingBuffer_PutSamples(RingBuffer_data_t* buf, void* samples, int32_t len)
{
    bool retval = false;
    if (len < RingBuffer_GetRoom(buf))
    {
        int32_t maxupper = buf->conf.size - buf->buffer_head;
        int32_t copylower = len - maxupper;
        int32_t copyupper = copylower > 0 ? maxupper : len;
        memcpy((char*)buf->conf.buffer + (buf->buffer_head * buf->conf.sizeofItem),(char*)samples,copyupper * buf->conf.sizeofItem);
        if (copylower > 0)
        {
            memcpy((char*)buf->conf.buffer,(char*)samples + (maxupper * buf->conf.sizeofItem),copylower * buf->conf.sizeofItem);
        }


        buf->buffer_head =  (buf->buffer_head + len) % buf->conf.size;
        retval = true;
    }
    return retval;
}

/**
 * @brief 从环形缓冲区读取采样
 * @details 必要时分两段拷贝以处理环绕;仅在已存数据足够提供 len 个采样时才读取
 * @param buf 指向环形缓冲区数据结构的指针
 * @param samples 指向接收采样数据的缓冲区的指针
 * @param len 要读取的采样数
 * @return true 读取成功,false 已存数据不足未能读取
 */
bool RingBuffer_GetSamples(RingBuffer_data_t* buf, void* samples, int32_t len)
{
    bool retval = false;
    if (len <= RingBuffer_GetData(buf))
    {
        int32_t maxupper = buf->conf.size - buf->buffer_tail;
        int32_t copylower = len - maxupper;
        int32_t copyupper = copylower > 0 ? maxupper : len;
        memcpy((char*)samples,(char*)buf->conf.buffer + (buf->buffer_tail * buf->conf.sizeofItem),copyupper * buf->conf.sizeofItem);
        if (copylower > 0)
        {
            memcpy(((char*)samples) + (maxupper * buf->conf.sizeofItem), (char*)buf->conf.buffer,copylower * buf->conf.sizeofItem);
        }

        buf->buffer_tail =  (buf->buffer_tail + len) % buf->conf.size;
        retval = true;
    }
    return retval;
}
