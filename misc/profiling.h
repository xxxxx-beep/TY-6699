/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               mcHF QRP 收发信机                                 **
**                             K Atanassov - M0NKA 2014                            **
**                                                                                 **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  文件名:                                                                        **
**  描述: 简易时序分析器                                                           **
**  最后修改:                                                                      **
**  许可:          GNU GPLv3                                                       **
************************************************************************************/

#ifndef __PROFILING_H
#define __PROFILING_H

typedef enum {
    ProfileAudioInterrupt = 0,
    ProfileTP1,
    ProfileTP2,
    ProfileTP3,
    ProfileTP4,
    ProfileTP5,
    ProfileTP6,
    ProfileTP7,
    ProfileTP8,
    ProfileTP9,
    ProfileFreeDV,
    FreeDVTXUnderrun,
    EventProfileMax
} ProfiledEventNames;

typedef struct {
    uint32_t count;
    uint32_t start;
    uint32_t stop;
    uint64_t duration; // 要获得平均值,将 duration 除以 count
} ProfilingTimedEvent;

typedef struct {
    ProfilingTimedEvent event[EventProfileMax];
} EventProfile_t;

extern EventProfile_t eventProfile;

#define PROFILE_EVENTS
/**
 * @brief 递增指定事件的计数
 * @param pe 要计数的事件名称
 */
static inline void profileEvent(const ProfiledEventNames pe) {
#ifdef PROFILE_EVENTS
    if (pe<EventProfileMax) {
        eventProfile.event[pe].count++;
    }
#endif
}


/**
 * 使用方法:
 * 首先使用 profileTimeEventInit() 启动周期计时器,
 * 该函数会复位计时器并使其开始运行。
 *
 * 在任意时刻调用 profileTimedEventStart(EventName)
 * 来记录事件的起始时刻;
 * 在事件结束时调用 profileTimedEventStop(EventName)。
 * 单个事件的持续时间不应超过 2^32 / 时钟频率,
 * 即在 168 MHz 下单个事件约为 25 秒。
 * 记录的总持续时间不应超过 2^64 个周期,
 * 这是相当大的数值,即对宇宙中的普通人来说,
 * 在这方面没有任何限制。
 *
 * 由于采用了这种方式,多个事件可以被正确记录,但
 * 外层事件包含了持续时间计算所产生的开销,
 * 只有最内层事件才相对精确,除非你对分析函数本身计时
 * 并在之后扣除该开销。
 */

/**
 * @brief 打印所有已记录事件的统计信息
 */
void profileEventsTracePrint();


// 内联实现

#define DWT_CYCCNT    ((volatile uint32_t *)0xE0001004)
#define DWT_CONTROL   ((volatile uint32_t *)0xE0001000)
#define SCB_DEMCR     ((volatile uint32_t *)0xE000EDFC)
#define DWT_LAR       ((volatile uint32_t *)0xE0001FB0)

/**
 * @brief 复位 DWT 周期计数器
 */
static inline void profileCycleCount_reset(){
    *SCB_DEMCR   |= 0x01000000;
#ifdef STM32F7
    *DWT_LAR = 0xC5ACCE55;                // <-- 添加了解锁 DWT(ITM 等)寄存器的访问
#endif
    *DWT_CYCCNT  = 0; // 复位计数器
    *DWT_CONTROL = 0;
}

/**
 * @brief 启动 DWT 周期计数器
 */
static inline void profileCycleCount_start()
{
    *DWT_CONTROL = *DWT_CONTROL | 1;
}

/**
 * @brief 停止 DWT 周期计数器
 */
static inline void profileCycleCount_stop()
{
    *DWT_CONTROL = *DWT_CONTROL  & ~1; //
}

/**
 * @brief 获取当前 DWT 周期计数值
 * @return 当前周期计数值
 */
static inline uint32_t profileCycleCount_get()
{
    return *DWT_CYCCNT;
}

/**
 * @brief 初始化计时事件(复位并启动周期计数器)
 */
static inline void profileTimedEventInit()
{
    profileCycleCount_reset();
    profileCycleCount_start();
}

/**
 * @brief 记录指定事件的起始时刻
 * @param pe 要开始计时的事件名称
 */
static inline void profileTimedEventStart(const ProfiledEventNames pe)
{
#ifdef PROFILE_EVENTS
    if (pe<EventProfileMax) {
        eventProfile.event[pe].start = profileCycleCount_get();
    }
#endif

}
/**
 * @brief 记录指定事件的结束时刻,并累加计数与持续时间
 * @param pe 要停止计时的事件名称
 */
static inline void profileTimedEventStop(const ProfiledEventNames pe)
{

#ifdef PROFILE_EVENTS
    uint32_t stop = profileCycleCount_get();
    if (pe<EventProfileMax) {
        eventProfile.event[pe].stop = stop;
        eventProfile.event[pe].count++;
        eventProfile.event[pe].duration += (eventProfile.event[pe].stop-eventProfile.event[pe].start);
    }
#endif

}
/**
 * @brief 复位指定事件的统计信息
 * @param pe 要复位的事件名称
 */
static inline void profileTimedEventReset(const ProfiledEventNames pe)
{
#ifdef PROFILE_EVENTS
    if (pe<EventProfileMax) {
        eventProfile.event[pe].start = 0;
        eventProfile.event[pe].stop = 0;
        eventProfile.event[pe].count = 0;
        eventProfile.event[pe].duration = 0;
    }
#endif
}

/**
 * @brief 获取指定事件的统计信息结构体指针
 * @param pe 要查询的事件名称
 * @return 指向事件统计信息的指针,无效事件名称返回 NULL
 */
static inline  ProfilingTimedEvent* profileTimedEventGet(const ProfiledEventNames pe)
{
    ProfilingTimedEvent* pe_ptr = NULL;
#ifdef PROFILE_EVENTS
    if (pe<EventProfileMax) {
        pe_ptr = &eventProfile.event[pe];
    }
#endif
    return pe_ptr;
}



#endif
