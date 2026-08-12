/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               mcHF QRP 收发信机                                  **
**                             K Atanassov - M0NKA 2014                            **
**                                                                                 **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  文件名:                                                                        **
**  描述:                                                                          **
**  最后修改时间:                                                                  **
**  许可证:		GNU GPLv3                                                      **
************************************************************************************/

#ifndef __DDS_TABLE_H
#define __DDS_TABLE_H


#define DDS_TBL_BITS        10
#define DDS_TBL_SIZE        (1 << DDS_TBL_BITS) // 10 = 1024

extern const int16_t DDS_TABLE[DDS_TBL_SIZE];

#endif