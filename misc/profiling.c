/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                               mcHF QRP 收发信机                                 **
 **                             K Atanassov - M0NKA 2014                            **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  文件名:                                                                        **
 **  描述:                                                                          **
 **  最后修改:                                                                      **
 **  许可:          GNU GPLv3                                                       **
 ************************************************************************************/

// 公共头文件
#include "uhsdr_board.h"
#include "profiling.h"

/*
 * 要读取这里的计数器,请使用实时调试器连接,
 * 暂停执行并读取这些值。
 */
EventProfile_t eventProfile;

#if 0
// 以下代码便于使用调试器进行分析。
// 将鼠标悬停在变量上即可查看其值。
/**
 * @brief 调试辅助函数,便于在调试器中查看分析变量
 */
void dummy() {

    eventProfile.event[0].duration;
    eventProfile.event[0].count;
    eventProfile.event[1].duration;
    eventProfile.event[1].count;
    eventProfile.event[2].duration;
    eventProfile.event[2].count;
    eventProfile.event[3].duration;
    eventProfile.event[3].count;
    eventProfile.event[4].duration;
    eventProfile.event[4].count;
    eventProfile.event[5].duration;
    eventProfile.event[5].count;
    eventProfile.event[6].duration;
    eventProfile.event[6].count;
    eventProfile.event[7].duration;
    eventProfile.event[7].count;

    eventProfile.event[8].duration;
    eventProfile.event[8].count;


}
#endif


/**
 * @brief 打印所有已记录事件的统计信息(每个事件的平均耗时)
 */
void profileEventsTracePrint()
{
#ifdef XPROFILE_EVENTS

            for (int i = 0;i < 10;i++)
            {
                ProfilingTimedEvent* ev_ptr = profileTimedEventGet(i);
                if (ev_ptr->count != 0)
                {
                    trace_printf("%d: %d uS per run\n",i, (ev_ptr->duration/(ev_ptr->count*168)));
                }
            }
#endif
}
