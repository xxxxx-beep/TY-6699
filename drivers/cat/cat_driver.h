/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               mcHF QRP 收发器                                    **
**                             K Atanassov - M0NKA 2014                            **
**                                                                                 **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  文件名:                                                                        **
**  描述:                                                                          **
**  最后修改:                                                                      **
**  许可协议:		GNU GPLv3                                                      **
************************************************************************************/

#ifndef __CAT_DRIVER_H
#define __CAT_DRIVER_H

#include "uhsdr_types.h"

typedef enum
{
    CAT_DISCONNECTED = 0,
    CAT_CONNECTED
} CatInterfaceState;

typedef enum
{
    UNKNOWN = 0,
    FT817 = 1
} CatInterfaceProtocol;


// 导出接口

/**
 * @brief 获取CAT接口的连接状态
 * @return CAT接口状态(CAT_CONNECTED已连接/CAT_DISCONNECTED未连接)
 */
CatInterfaceState CatDriver_GetInterfaceState(void);

/**
 * @brief 向CAT接口接收缓冲区中添加一个字节数据
 * @param c 要添加的数据字节
 * @return 成功添加返回1,缓冲区已满返回0
 */
int CatDriver_InterfaceBufferAddData(uint8_t c);

/**
 * @brief 处理CAT协议(解析接收到的命令并执行相应操作)
 */
void CatDriver_HandleProtocol(void);

/**
 * @brief 启动克隆输出(将本机配置数据发送到另一台设备)
 * @return 启动成功返回true,否则返回false
 */
bool CatDriver_CloneOutStart(void);
/**
 * @brief 启动克隆输入(从另一台设备接收配置数据)
 * @return 启动成功返回true,否则返回false
 */
bool CatDriver_CloneInStart(void);

/**
 * @brief 查询CW键是否被按下(通过USB CDC DTR控制线检测)
 * @return CW键按下返回true,否则返回false
 */
bool CatDriver_CWKeyPressed(void);
/**
 * @brief 查询当前发射状态是否由CAT PTT命令触发
 * @return 由CAT PTT触发的发射返回true,否则返回false
 */
bool CatDriver_CatPttActive(void);

#endif
