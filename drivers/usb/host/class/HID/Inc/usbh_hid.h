/**
  ******************************************************************************
  * @file    usbh_hid.h
  * @author  MCD Application Team
  * @version V3.2.2
  * @date    07-July-2015
  * @brief   本文件包含 usbh_hid.c 的所有函数原型
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; COPYRIGHT 2015 STMicroelectronics</center></h2>
  *
  * 根据 MCD-ST Liberty 软件许可协议 V2("许可")授权使用;
  * 除非遵守本许可,否则您不得使用本文件。
  * 您可以在以下地址获取本许可副本:
  *
  *        http://www.st.com/software_license_agreement_liberty_v2
  *
  * 除非适用法律要求或经书面同意,根据本许可分发的软件
  * 按"原样"分发,不附带任何明示或暗示的担保或条件。
  * 有关本许可下的具体权限与限制,
  * 请参见本许可。
  *
  ******************************************************************************
  */ 

/* 防止递归包含的定义 ----------------------------------------------*/
#ifndef __USBH_HID_H
#define __USBH_HID_H

#ifdef __cplusplus
 extern "C" {
#endif

/* 头文件包含 ------------------------------------------------------------------*/
#include "usbh_core.h"
#include "usbh_hid_mouse.h"
#include "usbh_hid_keybd.h"
 
/** @addtogroup USBH_LIB
  * @{
  */

/** @addtogroup USBH_CLASS
  * @{
  */

/** @addtogroup USBH_HID_CLASS
  * @{
  */
  
/** @defgroup USBH_HID_CORE
  * @brief 本文件是 usbh_hid.c 的头文件
  * @{
  */ 


/** @defgroup USBH_HID_CORE_Exported_Types
  * @{
  */ 

#define HID_MIN_POLL                                10
#define HID_REPORT_SIZE                             16    
#define HID_MAX_USAGE                               10
#define HID_MAX_NBR_REPORT_FMT                      10 
#define HID_QUEUE_SIZE                              10    
    
#define  HID_ITEM_LONG                              0xFE
                                                                       
#define  HID_ITEM_TYPE_MAIN                         0x00
#define  HID_ITEM_TYPE_GLOBAL                       0x01
#define  HID_ITEM_TYPE_LOCAL                        0x02
#define  HID_ITEM_TYPE_RESERVED                     0x03

                                                                         
#define  HID_MAIN_ITEM_TAG_INPUT                    0x08
#define  HID_MAIN_ITEM_TAG_OUTPUT                   0x09
#define  HID_MAIN_ITEM_TAG_COLLECTION               0x0A
#define  HID_MAIN_ITEM_TAG_FEATURE                  0x0B
#define  HID_MAIN_ITEM_TAG_ENDCOLLECTION            0x0C

                                                                         
#define  HID_GLOBAL_ITEM_TAG_USAGE_PAGE             0x00
#define  HID_GLOBAL_ITEM_TAG_LOG_MIN                0x01
#define  HID_GLOBAL_ITEM_TAG_LOG_MAX                0x02
#define  HID_GLOBAL_ITEM_TAG_PHY_MIN                0x03
#define  HID_GLOBAL_ITEM_TAG_PHY_MAX                0x04
#define  HID_GLOBAL_ITEM_TAG_UNIT_EXPONENT          0x05
#define  HID_GLOBAL_ITEM_TAG_UNIT                   0x06
#define  HID_GLOBAL_ITEM_TAG_REPORT_SIZE            0x07
#define  HID_GLOBAL_ITEM_TAG_REPORT_ID              0x08
#define  HID_GLOBAL_ITEM_TAG_REPORT_COUNT           0x09
#define  HID_GLOBAL_ITEM_TAG_PUSH                   0x0A
#define  HID_GLOBAL_ITEM_TAG_POP                    0x0B

                                                                         
#define  HID_LOCAL_ITEM_TAG_USAGE                   0x00
#define  HID_LOCAL_ITEM_TAG_USAGE_MIN               0x01
#define  HID_LOCAL_ITEM_TAG_USAGE_MAX               0x02
#define  HID_LOCAL_ITEM_TAG_DESIGNATOR_INDEX        0x03
#define  HID_LOCAL_ITEM_TAG_DESIGNATOR_MIN          0x04
#define  HID_LOCAL_ITEM_TAG_DESIGNATOR_MAX          0x05
#define  HID_LOCAL_ITEM_TAG_STRING_INDEX            0x07
#define  HID_LOCAL_ITEM_TAG_STRING_MIN              0x08
#define  HID_LOCAL_ITEM_TAG_STRING_MAX              0x09
#define  HID_LOCAL_ITEM_TAG_DELIMITER               0x0A
    

/* HID 状态机的各个状态 */
typedef enum
{
  HID_INIT= 0,  
  HID_IDLE,
  HID_SEND_DATA,
  HID_BUSY,
  HID_GET_DATA,   
  HID_SYNC,     
  HID_POLL,
  HID_ERROR,
}
HID_StateTypeDef;

typedef enum
{
  HID_REQ_INIT = 0,
  HID_REQ_IDLE, 
  HID_REQ_GET_REPORT_DESC,
  HID_REQ_GET_HID_DESC,
  HID_REQ_SET_IDLE,
  HID_REQ_SET_PROTOCOL,
  HID_REQ_SET_REPORT,

}
HID_CtlStateTypeDef;

typedef enum
{
  HID_MOUSE    = 0x01,
  HID_KEYBOARD = 0x02,
  HID_UNKNOWN = 0xFF,
}
HID_TypeTypeDef;


typedef  struct  _HID_ReportData 
{
    uint8_t   ReportID;    
    uint8_t   ReportType;  
    uint16_t  UsagePage;   
    uint32_t  Usage[HID_MAX_USAGE]; 
    uint32_t  NbrUsage;                      
    uint32_t  UsageMin;                      
    uint32_t  UsageMax;                      
    int32_t   LogMin;                        
    int32_t   LogMax;                        
    int32_t   PhyMin;                        
    int32_t   PhyMax;                        
    int32_t   UnitExp;                       
    uint32_t  Unit;                          
    uint32_t  ReportSize;                    
    uint32_t  ReportCnt;                     
    uint32_t  Flag;                          
    uint32_t  PhyUsage;                      
    uint32_t  AppUsage;                      
    uint32_t  LogUsage;   
} 
HID_ReportDataTypeDef;

typedef  struct  _HID_ReportIDTypeDef {
    uint8_t  Size;         /* 设备 ID 返回的报告大小            */
    uint8_t  ReportID;     /* 报告 ID                                      */
    uint8_t  Type;         /* 报告类型(INPUT/OUTPUT/FEATURE)             */
} HID_ReportIDTypeDef;

typedef struct  _HID_CollectionTypeDef 
{
    uint32_t                       Usage;                                               
    uint8_t                        Type;                                                
    struct _HID_CollectionTypeDef  *NextPtr;
} HID_CollectionTypeDef;

                                                                               
typedef  struct  _HID_AppCollectionTypeDef {
    uint32_t               Usage;                                                
    uint8_t                Type;                                                 
    uint8_t                NbrReportFmt;                                         
    HID_ReportDataTypeDef  ReportData[HID_MAX_NBR_REPORT_FMT];               
} HID_AppCollectionTypeDef;


typedef struct _HIDDescriptor
{
  uint8_t   bLength;
  uint8_t   bDescriptorType;
  uint16_t  bcdHID;               /* HID 规范版本号 */
  uint8_t   bCountryCode;        /* 硬件本地化的国家代码 */
  uint8_t   bNumDescriptors;     /* 类描述符的个数 */
  uint8_t   bReportDescriptorType;    /* 报告描述符的类型 */
  uint16_t  wItemLength;          /* 报告描述符的总长度 */
}
HID_DescTypeDef;


typedef struct 
{
     uint8_t  *buf;
     uint16_t  head;
     uint16_t tail;
     uint16_t size;
     uint8_t  lock;
} FIFO_TypeDef;


/* HID 处理过程结构体 */
typedef struct _HID_Process
{
  uint8_t              OutPipe; 
  uint8_t              InPipe; 
  HID_StateTypeDef     state; 
  uint8_t              OutEp;
  uint8_t              InEp;
  HID_CtlStateTypeDef  ctl_state;
  FIFO_TypeDef         fifo; 
  uint8_t              *pData;   
  uint16_t             length;
  uint8_t              ep_addr;
  uint16_t             poll; 
  uint32_t             timer;
  uint8_t              DataReady;
  HID_DescTypeDef      HID_Desc;  
  USBH_StatusTypeDef  ( * Init)(USBH_HandleTypeDef *phost);
}
HID_HandleTypeDef;

/**
  * @}
  */ 

/** @defgroup USBH_HID_CORE_Exported_Defines
  * @{
  */ 

#define USB_HID_GET_REPORT           0x01
#define USB_HID_GET_IDLE             0x02
#define USB_HID_GET_PROTOCOL         0x03
#define USB_HID_SET_REPORT           0x09
#define USB_HID_SET_IDLE             0x0A
#define USB_HID_SET_PROTOCOL         0x0B    




/* HID 类代码 */
#define USB_HID_CLASS                                   0x03

/* HID 引导协议接口描述符的字段取值 */
#define HID_BOOT_CODE                                  0x01    
#define HID_KEYBRD_BOOT_CODE                           0x01
#define HID_MOUSE_BOOT_CODE                            0x02


/**
  * @}
  */ 

/** @defgroup USBH_HID_CORE_Exported_Macros
  * @{
  */ 
/**
  * @}
  */ 

/** @defgroup USBH_HID_CORE_Exported_Variables
  * @{
  */ 
/**
 * @brief  HID 类驱动类描述符(定义 HID 类的回调接口)
 */
extern USBH_ClassTypeDef  HID_Class;
#define USBH_HID_CLASS    &HID_Class
/**
  * @}
  */ 

/** @defgroup USBH_HID_CORE_Exported_FunctionsPrototype
  * @{
  */ 

/**
 * @brief  USBH_HID_SetReport
 *         向设备发出设置报告请求。
 * @param  phost: 主机句柄
 * @param  reportType: 要发送的报告类型
 * @param  reportId: 设置报告请求的目标报告 ID
 * @param  reportBuff: 报告数据缓冲区
 * @param  reportLen: 要发送的报告数据长度
 * @return USBH 状态
 */
USBH_StatusTypeDef USBH_HID_SetReport (USBH_HandleTypeDef *phost,
                                  uint8_t reportType,
                                  uint8_t reportId,
                                  uint8_t* reportBuff,
                                  uint8_t reportLen);

/**
 * @brief  USBH_HID_GetReport
 *         从设备获取报告。
 * @param  phost: 主机句柄
 * @param  reportType: 要获取的报告类型
 * @param  reportId: 获取报告请求的目标报告 ID
 * @param  reportBuff: 报告数据缓冲区
 * @param  reportLen: 要获取的报告数据长度
 * @return USBH 状态
 */
USBH_StatusTypeDef USBH_HID_GetReport (USBH_HandleTypeDef *phost,
                                  uint8_t reportType,
                                  uint8_t reportId,
                                  uint8_t* reportBuff,
                                  uint8_t reportLen);  

/**
 * @brief  USBH_HID_GetHIDReportDescriptor
 *         向设备发出获取 HID 报告描述符的命令。
 * @param  phost: 主机句柄
 * @param  length: 报告描述符长度
 * @return USBH 状态
 */
USBH_StatusTypeDef USBH_HID_GetHIDReportDescriptor (USBH_HandleTypeDef *phost,  
                                            uint16_t length);

/**
 * @brief  USBH_HID_GetHIDDescriptor
 *         向设备发出获取 HID 描述符的命令。
 * @param  phost: 主机句柄
 * @param  length: HID 描述符长度
 * @return USBH 状态
 */
USBH_StatusTypeDef USBH_HID_GetHIDDescriptor (USBH_HandleTypeDef *phost,  
                                            uint16_t length);

/**
 * @brief  USBH_HID_SetIdle
 *         设置 HID 设备的空闲状态。
 * @param  phost: 主机句柄
 * @param  duration: HID 空闲请求的持续时间
 * @param  reportId: 设置空闲请求的目标报告 ID
 * @return USBH 状态
 */
USBH_StatusTypeDef USBH_HID_SetIdle (USBH_HandleTypeDef *phost,
                                  uint8_t duration,
                                  uint8_t reportId);

/**
 * @brief  USBH_HID_SetProtocol
 *         设置 HID 设备的协议状态(引导协议/报告协议)。
 * @param  phost: 主机句柄
 * @param  protocol: 要设置的协议
 * @return USBH 状态
 */
USBH_StatusTypeDef USBH_HID_SetProtocol (USBH_HandleTypeDef *phost,
                                      uint8_t protocol);

/**
 * @brief  USBH_HID_EventCallback
 *         HID 数据事件回调函数(弱定义,由用户重写)。
 * @param  phost: 主机句柄
 * @return 无
 */
void USBH_HID_EventCallback(USBH_HandleTypeDef *phost);

/**
 * @brief  USBH_HID_GetDeviceType
 *         返回 HID 设备的功能类型。
 * @param  phost: 主机句柄
 * @return HID 功能类型:HID_MOUSE / HID_KEYBOARD / HID_UNKNOWN
 */
HID_TypeTypeDef USBH_HID_GetDeviceType(USBH_HandleTypeDef *phost);

/**
 * @brief  USBH_HID_GetPollInterval
 *         返回 HID 设备的轮询时间。
 * @param  phost: 主机句柄
 * @return 轮询时间(ms)
 */
uint8_t USBH_HID_GetPollInterval(USBH_HandleTypeDef *phost);

/**
 * @brief  hid_fifo_init
 *         初始化 HID FIFO 缓冲区。
 * @param  f: FIFO 结构体指针
 * @param  buf: FIFO 数据缓冲区
 * @param  size: FIFO 缓冲区大小
 * @return 无
 */
void hid_fifo_init(FIFO_TypeDef * f, uint8_t * buf, uint16_t size);

/**
 * @brief  hid_fifo_read
 *         从 FIFO 中读取数据。
 * @param  f: FIFO 结构体指针
 * @param  buf: 读取数据存放缓冲区
 * @param  nbytes: 要读取的字节数
 * @return 实际读取的字节数
 */
uint16_t  hid_fifo_read(FIFO_TypeDef * f, void * buf, uint16_t  nbytes);

/**
 * @brief  hid_fifo_write
 *         向 FIFO 中写入数据。
 * @param  f: FIFO 结构体指针
 * @param  buf: 要写入的数据缓冲区
 * @param  nbytes: 要写入的字节数
 * @return 实际写入的字节数
 */
uint16_t  hid_fifo_write(FIFO_TypeDef * f, const void * buf, uint16_t  nbytes);

/**
  * @}
  */ 

#ifdef __cplusplus
}
#endif

#endif /* __USBH_HID_H */

/**
  * @}
  */ 

/**
  * @}
  */ 

/**
  * @}
  */ 

/**
  * @}
  */ 
/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/

