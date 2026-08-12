/**
  ******************************************************************************
  * @file    usbd_cdc.h
  * @author  MCD Application Team
  * @version V2.4.2
  * @date    11-December-2015
  * @brief   usbd_cdc.c 文件的头文件。
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; COPYRIGHT 2015 STMicroelectronics</center></h2>
  *
  * 依据 MCD-ST Liberty SW 许可协议 V2（以下简称"许可"）获得许可；
  * 除非遵守许可，否则不得使用本文件。
  * 可在以下地址获取许可副本：
  *
  *        http://www.st.com/software_license_agreement_liberty_v2
  *
  * 除非适用法律要求或经书面同意，本软件按"原样"分发，
  * 不附带任何明示或暗示的保证或条件，
  * 包括但不限于适销性及特定用途适用性的暗示保证。
  * 有关许可项下的具体权限及限制，请参阅许可。
  *
  ******************************************************************************
  */ 
 
/* 定义宏以防止头文件被重复包含 -------------------------------------*/
#ifndef __USB_CDC_H
#define __USB_CDC_H

#ifdef __cplusplus
 extern "C" {
#endif

/* 头文件包含 ------------------------------------------------------------------*/
#include  "usbd_ioreq.h"

/** @addtogroup STM32_USB_DEVICE_LIBRARY
  * @{
  */
  
/** @defgroup usbd_cdc
  * @brief 本文件是 usbd_cdc.c 的头文件
  * @{
  */ 


/** @defgroup usbd_cdc_Exported_Defines
  * @{
  */ 
#define CDC_IN_EP                                   0x81  /* 数据 IN 使用端点 1 */
#define CDC_OUT_EP                                  0x01  /* 数据 OUT 使用端点 1 */
#define CDC_CMD_EP                                  0x82  /* CDC 命令使用端点 2 */

/* CDC 端点参数：可根据所需的波特率和性能对这些值进行微调。 */
#define CDC_DATA_HS_MAX_PACKET_SIZE                 512  /* 端点 IN 与 OUT 的包大小 */
#define CDC_DATA_FS_MAX_PACKET_SIZE                 64  /* 端点 IN 与 OUT 的包大小 */
#define CDC_CMD_PACKET_SIZE                         8  /* 控制端点包大小 */ 

#define USB_CDC_CONFIG_DESC_SIZ                     67
#define CDC_DATA_HS_IN_PACKET_SIZE                  CDC_DATA_HS_MAX_PACKET_SIZE
#define CDC_DATA_HS_OUT_PACKET_SIZE                 CDC_DATA_HS_MAX_PACKET_SIZE

#define CDC_DATA_FS_IN_PACKET_SIZE                  CDC_DATA_FS_MAX_PACKET_SIZE
#define CDC_DATA_FS_OUT_PACKET_SIZE                 CDC_DATA_FS_MAX_PACKET_SIZE

/*---------------------------------------------------------------------*/
/*  CDC 定义                                                            */
/*---------------------------------------------------------------------*/
#define CDC_SEND_ENCAPSULATED_COMMAND               0x00
#define CDC_GET_ENCAPSULATED_RESPONSE               0x01
#define CDC_SET_COMM_FEATURE                        0x02
#define CDC_GET_COMM_FEATURE                        0x03
#define CDC_CLEAR_COMM_FEATURE                      0x04
#define CDC_SET_LINE_CODING                         0x20
#define CDC_GET_LINE_CODING                         0x21
#define CDC_SET_CONTROL_LINE_STATE                  0x22
#define CDC_SEND_BREAK                              0x23

/**
  * @}
  */ 


/** @defgroup USBD_CORE_Exported_TypesDefinitions
  * @{
  */

/**
  * @}
  */ 
typedef struct
{
  uint32_t bitrate;
  uint8_t  format;
  uint8_t  paritytype;
  uint8_t  datatype;
}USBD_CDC_LineCodingTypeDef;

typedef struct _USBD_CDC_Itf
{
  int8_t (* Init)          (void);
  int8_t (* DeInit)        (void);
  int8_t (* Control)       (uint8_t, uint8_t * , uint16_t);   
  int8_t (* Receive)       (uint8_t *, uint32_t *);  
  int8_t (* SOF) (USBD_HandleTypeDef *pdev);
  int8_t (* DataIn) (USBD_HandleTypeDef *pdev);
}USBD_CDC_ItfTypeDef;


typedef struct
{
  uint32_t data[CDC_DATA_HS_MAX_PACKET_SIZE/4];      /* 强制 32 位对齐 */
  uint8_t  CmdOpCode;
  uint8_t  CmdLength;    
  uint8_t  *RxBuffer;  
  uint8_t  *TxBuffer;   
  uint32_t RxLength;
  uint32_t TxLength;    
  
  __IO uint32_t TxState;     
  __IO uint32_t RxState;    
}
USBD_CDC_HandleTypeDef; 



/** @defgroup USBD_CORE_Exported_Macros
  * @{
  */ 
  
/**
  * @}
  */ 

/** @defgroup USBD_CORE_Exported_Variables
  * @{
  */ 

extern USBD_ClassTypeDef  USBD_CDC;
#define USBD_CDC_CLASS    &USBD_CDC
/**
  * @}
  */ 

/** @defgroup USB_CORE_Exported_Functions
  * @{
  */
/**
  * @brief  注册 CDC 接口回调函数
  * @param  pdev: 设备实例
  * @param  fops: CDC 接口回调函数
  * @return 状态
  */
uint8_t  USBD_CDC_RegisterInterface  (USBD_HandleTypeDef   *pdev, 
                                      USBD_CDC_ItfTypeDef *fops);

/**
  * @brief  设置发送缓冲区
  * @param  pdev: 设备实例
  * @param  pbuff: 发送缓冲区指针
  * @param  length: 数据长度
  * @return 状态
  */
uint8_t  USBD_CDC_SetTxBuffer        (USBD_HandleTypeDef   *pdev,
                                      uint8_t  *pbuff,
                                      uint16_t length);

/**
  * @brief  设置接收缓冲区
  * @param  pdev: 设备实例
  * @param  pbuff: 接收缓冲区指针
  * @return 状态
  */
uint8_t  USBD_CDC_SetRxBuffer        (USBD_HandleTypeDef   *pdev,
                                      uint8_t  *pbuff);
  
/**
  * @brief  准备 OUT 端点以接收数据
  * @param  pdev: 设备实例
  * @return 状态
  */
uint8_t  USBD_CDC_ReceivePacket      (USBD_HandleTypeDef *pdev);

/**
  * @brief  在 IN 端点上发送数据包
  * @param  pdev: 设备实例
  * @return 状态
  */
uint8_t  USBD_CDC_TransmitPacket     (USBD_HandleTypeDef *pdev);
/**
  * @}
  */ 

#ifdef __cplusplus
}
#endif

#endif  /* __USB_CDC_H */
/**
  * @}
  */ 

/**
  * @}
  */ 
  
/************************ (C) STMicroelectronics 版权所有 *****文件结束****/
