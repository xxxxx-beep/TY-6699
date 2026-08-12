/**
  ******************************************************************************
  * @file    usbd_cdc.c
  * @author  MCD Application Team
  * @version V2.4.2
  * @date    11-December-2015
  * @brief   本文件提供 USB CDC 类的高层固件功能函数，用于管理以下功能：
  *           - 高层与低层的初始化和配置
  *           - 作为 CDC 设备进行枚举（并为每个实现的接口进行枚举）
  *           - OUT/IN 数据传输
  *           - 命令 IN 传输（类请求管理）
  *           - 错误管理
  *
  *  @verbatim
  *
  *          ===================================================================
  *                                CDC 类驱动说明
  *          ===================================================================
  *           本驱动遵循 "Universal Serial Bus Class Definitions for Communications Devices
  *           Revision 1.2 November 16, 2007" 以及子协议规范
  *           "Universal Serial Bus Communications Class Subclass Specification for PSTN Devices
  *           Revision 1.2 February 9, 2007"。
  *           本驱动实现了规范的以下方面：
  *             - 设备描述符管理
  *             - 配置描述符管理
  *             - 作为 CDC 设备枚举，带 2 个数据端点（IN 和 OUT）和 1 个命令端点（IN）
  *             - 请求管理（如规范 6.2 节所述）
  *             - 符合抽象控制模型（ACM）
  *             - 联合功能集合（使用 1 个 IN 端点进行控制）
  *             - 数据接口类
  *
  *           这些方面可以针对特定用户应用进行扩展或修改。
  *
  *           本驱动未实现规范的以下方面
  *           （但通过对本驱动进行一些修改可以实现这些功能）：
  *             - 与通信类相关的任何类特定方面应由用户应用管理。
  *             - 除 PSTN 以外的所有通信类均不予管理
  *
  *  @endverbatim
  *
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

/* 头文件包含 ------------------------------------------------------------------*/
#include "usbd_desc.h"
#include "usbd_cdc.h"
#include "usbd_cdc_if.h"
#include "usbd_ctlreq.h"


/** @addtogroup STM32_USB_DEVICE_LIBRARY
  * @{
  */


/** @defgroup USBD_CDC 
 * @brief USB 设备核心模块
  * @{
  */ 

/** @defgroup USBD_CDC_Private_TypesDefinitions
  * @{
  */ 
/**
  * @}
  */ 


/** @defgroup USBD_CDC_Private_Defines
  * @{
  */ 
/**
  * @}
  */ 


/** @defgroup USBD_CDC_Private_Macros
  * @{
  */ 

/**
  * @}
  */ 


/** @defgroup USBD_CDC_Private_FunctionPrototypes
  * @{
  */



/**
  * @brief  初始化 CDC 接口
  * @param  pdev: 设备实例
  * @param  cfgidx: 配置索引
  * @return 状态
  */
static uint8_t  USBD_CDC_Init (USBD_HandleTypeDef *pdev, 
                               uint8_t cfgidx);

/**
  * @brief  反初始化 CDC 层
  * @param  pdev: 设备实例
  * @param  cfgidx: 配置索引
  * @return 状态
  */
static uint8_t  USBD_CDC_DeInit (USBD_HandleTypeDef *pdev, 
                                 uint8_t cfgidx);

/**
  * @brief  处理 CDC 特定请求
  * @param  pdev: 设备实例
  * @param  req: USB 请求
  * @return 状态
  */
static uint8_t  USBD_CDC_Setup (USBD_HandleTypeDef *pdev, 
                                USBD_SetupReqTypedef *req);

/**
  * @brief  处理非控制 IN 端点的数据发送
  * @param  pdev: 设备实例
  * @param  epnum: 端点号
  * @return 状态
  */
static uint8_t  USBD_CDC_DataIn (USBD_HandleTypeDef *pdev, 
                                 uint8_t epnum);

/**
  * @brief  处理非控制 OUT 端点的数据接收
  * @param  pdev: 设备实例
  * @param  epnum: 端点号
  * @return 状态
  */
static uint8_t  USBD_CDC_DataOut (USBD_HandleTypeDef *pdev, 
                                 uint8_t epnum);

/**
  * @brief  处理 EP0 接收就绪事件
  * @param  pdev: 设备实例
  * @return 状态
  */
static uint8_t  USBD_CDC_EP0_RxReady (USBD_HandleTypeDef *pdev);

/**
  * @brief  返回全速配置描述符
  * @param  length: 数据长度指针
  * @return 指向描述符缓冲区的指针
  */
static uint8_t  *USBD_CDC_GetFSCfgDesc (uint16_t *length);

/**
  * @brief  返回高速配置描述符
  * @param  length: 数据长度指针
  * @return 指向描述符缓冲区的指针
  */
static uint8_t  *USBD_CDC_GetHSCfgDesc (uint16_t *length);

/**
  * @brief  返回其他速度配置描述符
  * @param  length: 数据长度指针
  * @return 指向描述符缓冲区的指针
  */
static uint8_t  *USBD_CDC_GetOtherSpeedCfgDesc (uint16_t *length);

/**
  * @brief  返回其他速度配置描述符
  * @param  length: 数据长度指针
  * @return 指向描述符缓冲区的指针
  */
static uint8_t  *USBD_CDC_GetOtherSpeedCfgDesc (uint16_t *length);

/**
  * @brief  返回设备限定描述符
  * @param  length: 数据长度指针
  * @return 指向描述符缓冲区的指针
  */
uint8_t  *USBD_CDC_GetDeviceQualifierDescriptor (uint16_t *length);

/**
  * @brief  处理 SOF（帧起始）事件
  * @param  pdev: 设备实例
  * @return 状态
  */
static uint8_t  USBD_CDC_SOF (USBD_HandleTypeDef *pdev);

/* USB 标准设备描述符 */
__ALIGN_BEGIN static uint8_t USBD_CDC_DeviceQualifierDesc[USB_LEN_DEV_QUALIFIER_DESC] __ALIGN_END =
{
  USB_LEN_DEV_QUALIFIER_DESC,
  USB_DESC_TYPE_DEVICE_QUALIFIER,
  0x00,
  0x02,
  0x00,
  0x00,
  0x00,
  0x40,
  0x01,
  0x00,
};

/**
  * @}
  */ 

/** @defgroup USBD_CDC_Private_Variables
  * @{
  */ 


/* CDC 接口类回调结构体 */
USBD_ClassTypeDef  USBD_CDC = 
{
  USBD_CDC_Init,
  USBD_CDC_DeInit,
  USBD_CDC_Setup,
  NULL,                 /* EP0_TxSent（EP0 发送完成）, */
  USBD_CDC_EP0_RxReady,
  USBD_CDC_DataIn,
  USBD_CDC_DataOut,
  USBD_CDC_SOF,
  NULL,
  NULL,     
  USBD_CDC_GetHSCfgDesc,  
  USBD_CDC_GetFSCfgDesc,    
  USBD_CDC_GetOtherSpeedCfgDesc, 
  USBD_CDC_GetDeviceQualifierDescriptor,
};

/* USB CDC 设备配置描述符 */
__ALIGN_BEGIN uint8_t USBD_CDC_CfgHSDesc[USB_CDC_CONFIG_DESC_SIZ] __ALIGN_END =
{
  /* 配置描述符 */
  0x09,   /* bLength: 配置描述符长度 */
  USB_DESC_TYPE_CONFIGURATION,      /* bDescriptorType: 配置描述符 */
  USB_CDC_CONFIG_DESC_SIZ,                /* wTotalLength: 返回字节数 */
  0x00,
  0x02,   /* bNumInterfaces: 2 个接口 */
  0x01,   /* bConfigurationValue: 配置值 */
  0x00,   /* iConfiguration: 描述该配置的字符串描述符索引 */
  0xC0,   /* bmAttributes: 自供电 */
  0x32,   /* MaxPower: 最大功耗 0 mA */
  
  /*---------------------------------------------------------------------------*/
  
  /* 接口描述符 */
  0x09,   /* bLength: 接口描述符长度 */
  USB_DESC_TYPE_INTERFACE,  /* bDescriptorType: 接口描述符 */
  /* 接口描述符类型 */
  0x00,   /* bInterfaceNumber: 接口编号 */
  0x00,   /* bAlternateSetting: 备用设置 */
  0x01,   /* bNumEndpoints: 使用一个端点 */
  0x02,   /* bInterfaceClass: 通信接口类 */
  0x02,   /* bInterfaceSubClass: 抽象控制模型 */
  0x01,   /* bInterfaceProtocol: 通用 AT 命令 */
  0x00,   /* iInterface: 接口字符串索引 */
  
  /* 头功能描述符 */
  0x05,   /* bLength: 端点描述符长度 */
  0x24,   /* bDescriptorType: 接口类特定描述符 */
  0x00,   /* bDescriptorSubtype: 头功能描述符 */
  0x10,   /* bcdCDC: 规范版本号 */
  0x01,
  
  /* 呼叫管理功能描述符 */
  0x05,   /* bFunctionLength: 功能描述符长度 */
  0x24,   /* bDescriptorType: 接口类特定描述符 */
  0x01,   /* bDescriptorSubtype: 呼叫管理功能描述符 */
  0x00,   /* bmCapabilities: 能力位 D0+D1 */
  0x01,   /* bDataInterface: 数据接口编号 1 */
  
  /* ACM 功能描述符 */
  0x04,   /* bFunctionLength: 功能描述符长度 */
  0x24,   /* bDescriptorType: 接口类特定描述符 */
  0x02,   /* bDescriptorSubtype: 抽象控制管理描述符 */
  0x02,   /* bmCapabilities: 能力位 */
  
  /* 联合功能描述符 */
  0x05,   /* bFunctionLength: 功能描述符长度 */
  0x24,   /* bDescriptorType: 接口类特定描述符 */
  0x06,   /* bDescriptorSubtype: 联合功能描述符 */
  0x00,   /* bMasterInterface: 通信类接口 */
  0x01,   /* bSlaveInterface0: 数据类接口 */
  
  /* 端点 2 描述符 */
  0x07,                           /* bLength: 端点描述符长度 */
  USB_DESC_TYPE_ENDPOINT,   /* bDescriptorType: 端点描述符 */
  CDC_CMD_EP,                     /* bEndpointAddress: 端点地址 */
  0x03,                           /* bmAttributes: 中断传输 */
  LOBYTE(CDC_CMD_PACKET_SIZE),     /* wMaxPacketSize: 最大包大小 */
  HIBYTE(CDC_CMD_PACKET_SIZE),
  0x10,                           /* bInterval: 轮询间隔 */ 
  /*---------------------------------------------------------------------------*/
  
  /* 数据类接口描述符 */
  0x09,   /* bLength: 端点描述符长度 */
  USB_DESC_TYPE_INTERFACE,  /* bDescriptorType: 接口描述符 */
  0x01,   /* bInterfaceNumber: 接口编号 */
  0x00,   /* bAlternateSetting: 备用设置 */
  0x02,   /* bNumEndpoints: 使用两个端点 */
  0x0A,   /* bInterfaceClass: CDC 数据类 */
  0x00,   /* bInterfaceSubClass: 无子类 */
  0x00,   /* bInterfaceProtocol: 无协议 */
  0x00,   /* iInterface: 接口字符串索引 */
  
  /* 端点 OUT 描述符 */
  0x07,   /* bLength: 端点描述符长度 */
  USB_DESC_TYPE_ENDPOINT,      /* bDescriptorType: 端点描述符 */
  CDC_OUT_EP,                        /* bEndpointAddress: 端点地址 */
  0x02,                              /* bmAttributes: 批量传输 */
  LOBYTE(CDC_DATA_HS_MAX_PACKET_SIZE),  /* wMaxPacketSize: 最大包大小 */
  HIBYTE(CDC_DATA_HS_MAX_PACKET_SIZE),
  0x00,                              /* bInterval: 批量传输忽略 */
  
  /* 端点 IN 描述符 */
  0x07,   /* bLength: 端点描述符长度 */
  USB_DESC_TYPE_ENDPOINT,      /* bDescriptorType: 端点描述符 */
  CDC_IN_EP,                         /* bEndpointAddress: 端点地址 */
  0x02,                              /* bmAttributes: 批量传输 */
  LOBYTE(CDC_DATA_HS_MAX_PACKET_SIZE),  /* wMaxPacketSize: 最大包大小 */
  HIBYTE(CDC_DATA_HS_MAX_PACKET_SIZE),
  0x00                               /* bInterval: 批量传输忽略 */
} ;


/* USB CDC 设备配置描述符 */
__ALIGN_BEGIN uint8_t USBD_CDC_CfgFSDesc[USB_CDC_CONFIG_DESC_SIZ] __ALIGN_END =
{
  /* 配置描述符 */
  0x09,   /* bLength: 配置描述符长度 */
  USB_DESC_TYPE_CONFIGURATION,      /* bDescriptorType: 配置描述符 */
  USB_CDC_CONFIG_DESC_SIZ,                /* wTotalLength: 返回字节数 */
  0x00,
  0x02,   /* bNumInterfaces: 2 个接口 */
  0x01,   /* bConfigurationValue: 配置值 */
  0x00,   /* iConfiguration: 描述该配置的字符串描述符索引 */
  0xC0,   /* bmAttributes: 自供电 */
  0x32,   /* MaxPower: 最大功耗 0 mA */
  
  /*---------------------------------------------------------------------------*/
  
  /* 接口描述符 */
  0x09,   /* bLength: 接口描述符长度 */
  USB_DESC_TYPE_INTERFACE,  /* bDescriptorType: 接口描述符 */
  /* 接口描述符类型 */
  0x00,   /* bInterfaceNumber: 接口编号 */
  0x00,   /* bAlternateSetting: 备用设置 */
  0x01,   /* bNumEndpoints: 使用一个端点 */
  0x02,   /* bInterfaceClass: 通信接口类 */
  0x02,   /* bInterfaceSubClass: 抽象控制模型 */
  0x01,   /* bInterfaceProtocol: 通用 AT 命令 */
  0x00,   /* iInterface: 接口字符串索引 */
  
  /* 头功能描述符 */
  0x05,   /* bLength: 端点描述符长度 */
  0x24,   /* bDescriptorType: 接口类特定描述符 */
  0x00,   /* bDescriptorSubtype: 头功能描述符 */
  0x10,   /* bcdCDC: 规范版本号 */
  0x01,
  
  /* 呼叫管理功能描述符 */
  0x05,   /* bFunctionLength: 功能描述符长度 */
  0x24,   /* bDescriptorType: 接口类特定描述符 */
  0x01,   /* bDescriptorSubtype: 呼叫管理功能描述符 */
  0x00,   /* bmCapabilities: 能力位 D0+D1 */
  0x01,   /* bDataInterface: 数据接口编号 1 */
  
  /* ACM 功能描述符 */
  0x04,   /* bFunctionLength: 功能描述符长度 */
  0x24,   /* bDescriptorType: 接口类特定描述符 */
  0x02,   /* bDescriptorSubtype: 抽象控制管理描述符 */
  0x02,   /* bmCapabilities: 能力位 */
  
  /* 联合功能描述符 */
  0x05,   /* bFunctionLength: 功能描述符长度 */
  0x24,   /* bDescriptorType: 接口类特定描述符 */
  0x06,   /* bDescriptorSubtype: 联合功能描述符 */
  0x00,   /* bMasterInterface: 通信类接口 */
  0x01,   /* bSlaveInterface0: 数据类接口 */
  
  /* 端点 2 描述符 */
  0x07,                           /* bLength: 端点描述符长度 */
  USB_DESC_TYPE_ENDPOINT,   /* bDescriptorType: 端点描述符 */
  CDC_CMD_EP,                     /* bEndpointAddress: 端点地址 */
  0x03,                           /* bmAttributes: 中断传输 */
  LOBYTE(CDC_CMD_PACKET_SIZE),     /* wMaxPacketSize: 最大包大小 */
  HIBYTE(CDC_CMD_PACKET_SIZE),
  0x10,                           /* bInterval: 轮询间隔 */ 
  /*---------------------------------------------------------------------------*/
  
  /* 数据类接口描述符 */
  0x09,   /* bLength: 端点描述符长度 */
  USB_DESC_TYPE_INTERFACE,  /* bDescriptorType: 接口描述符 */
  0x01,   /* bInterfaceNumber: 接口编号 */
  0x00,   /* bAlternateSetting: 备用设置 */
  0x02,   /* bNumEndpoints: 使用两个端点 */
  0x0A,   /* bInterfaceClass: CDC 数据类 */
  0x00,   /* bInterfaceSubClass: 无子类 */
  0x00,   /* bInterfaceProtocol: 无协议 */
  0x00,   /* iInterface: 接口字符串索引 */
  
  /* 端点 OUT 描述符 */
  0x07,   /* bLength: 端点描述符长度 */
  USB_DESC_TYPE_ENDPOINT,      /* bDescriptorType: 端点描述符 */
  CDC_OUT_EP,                        /* bEndpointAddress: 端点地址 */
  0x02,                              /* bmAttributes: 批量传输 */
  LOBYTE(CDC_DATA_FS_MAX_PACKET_SIZE),  /* wMaxPacketSize: 最大包大小 */
  HIBYTE(CDC_DATA_FS_MAX_PACKET_SIZE),
  0x00,                              /* bInterval: 批量传输忽略 */
  
  /* 端点 IN 描述符 */
  0x07,   /* bLength: 端点描述符长度 */
  USB_DESC_TYPE_ENDPOINT,      /* bDescriptorType: 端点描述符 */
  CDC_IN_EP,                         /* bEndpointAddress: 端点地址 */
  0x02,                              /* bmAttributes: 批量传输 */
  LOBYTE(CDC_DATA_FS_MAX_PACKET_SIZE),  /* wMaxPacketSize: 最大包大小 */
  HIBYTE(CDC_DATA_FS_MAX_PACKET_SIZE),
  0x00                               /* bInterval: 批量传输忽略 */
} ;

__ALIGN_BEGIN uint8_t USBD_CDC_OtherSpeedCfgDesc[USB_CDC_CONFIG_DESC_SIZ] __ALIGN_END =
{ 
  0x09,   /* bLength: 配置描述符长度 */
  USB_DESC_TYPE_OTHER_SPEED_CONFIGURATION,   
  USB_CDC_CONFIG_DESC_SIZ,
  0x00,
  0x02,   /* bNumInterfaces: 2 个接口 */
  0x01,   /* bConfigurationValue: 配置值 */
  0x04,   /* iConfiguration: 配置字符串索引 */
  0xC0,   /* bmAttributes: 自供电 */
  0x32,   /* MaxPower: 最大功耗 100 mA */  
  
  /* 接口描述符 */
  0x09,   /* bLength: 接口描述符长度 */
  USB_DESC_TYPE_INTERFACE,  /* bDescriptorType: 接口描述符 */
  /* 接口描述符类型 */
  0x00,   /* bInterfaceNumber: 接口编号 */
  0x00,   /* bAlternateSetting: 备用设置 */
  0x01,   /* bNumEndpoints: 使用一个端点 */
  0x02,   /* bInterfaceClass: 通信接口类 */
  0x02,   /* bInterfaceSubClass: 抽象控制模型 */
  0x01,   /* bInterfaceProtocol: 通用 AT 命令 */
  0x00,   /* iInterface: 接口字符串索引 */
  
  /* 头功能描述符 */
  0x05,   /* bLength: 端点描述符长度 */
  0x24,   /* bDescriptorType: 接口类特定描述符 */
  0x00,   /* bDescriptorSubtype: 头功能描述符 */
  0x10,   /* bcdCDC: 规范版本号 */
  0x01,
  
  /* 呼叫管理功能描述符 */
  0x05,   /* bFunctionLength: 功能描述符长度 */
  0x24,   /* bDescriptorType: 接口类特定描述符 */
  0x01,   /* bDescriptorSubtype: 呼叫管理功能描述符 */
  0x00,   /* bmCapabilities: 能力位 D0+D1 */
  0x01,   /* bDataInterface: 数据接口编号 1 */
  
  /* ACM 功能描述符 */
  0x04,   /* bFunctionLength: 功能描述符长度 */
  0x24,   /* bDescriptorType: 接口类特定描述符 */
  0x02,   /* bDescriptorSubtype: 抽象控制管理描述符 */
  0x02,   /* bmCapabilities: 能力位 */
  
  /* 联合功能描述符 */
  0x05,   /* bFunctionLength: 功能描述符长度 */
  0x24,   /* bDescriptorType: 接口类特定描述符 */
  0x06,   /* bDescriptorSubtype: 联合功能描述符 */
  0x00,   /* bMasterInterface: 通信类接口 */
  0x01,   /* bSlaveInterface0: 数据类接口 */
  
  /* 端点 2 描述符 */
  0x07,                           /* bLength: 端点描述符长度 */
  USB_DESC_TYPE_ENDPOINT      ,   /* bDescriptorType: 端点描述符 */
  CDC_CMD_EP,                     /* bEndpointAddress: 端点地址 */
  0x03,                           /* bmAttributes: 中断传输 */
  LOBYTE(CDC_CMD_PACKET_SIZE),     /* wMaxPacketSize: 最大包大小 */
  HIBYTE(CDC_CMD_PACKET_SIZE),
  0xFF,                           /* bInterval: 轮询间隔 */
  
  /*---------------------------------------------------------------------------*/
  
  /* 数据类接口描述符 */
  0x09,   /* bLength: 端点描述符长度 */
  USB_DESC_TYPE_INTERFACE,  /* bDescriptorType: 接口描述符 */
  0x01,   /* bInterfaceNumber: 接口编号 */
  0x00,   /* bAlternateSetting: 备用设置 */
  0x02,   /* bNumEndpoints: 使用两个端点 */
  0x0A,   /* bInterfaceClass: CDC 数据类 */
  0x00,   /* bInterfaceSubClass: 无子类 */
  0x00,   /* bInterfaceProtocol: 无协议 */
  0x00,   /* iInterface: 接口字符串索引 */
  
  /* 端点 OUT 描述符 */
  0x07,   /* bLength: 端点描述符长度 */
  USB_DESC_TYPE_ENDPOINT,      /* bDescriptorType: 端点描述符 */
  CDC_OUT_EP,                        /* bEndpointAddress: 端点地址 */
  0x02,                              /* bmAttributes: 批量传输 */
  0x40,                              /* wMaxPacketSize: 最大包大小 */
  0x00,
  0x00,                              /* bInterval: 批量传输忽略 */
  
  /* 端点 IN 描述符 */
  0x07,   /* bLength: 端点描述符长度 */
  USB_DESC_TYPE_ENDPOINT,     /* bDescriptorType: 端点描述符 */
  CDC_IN_EP,                        /* bEndpointAddress: 端点地址 */
  0x02,                             /* bmAttributes: 批量传输 */
  0x40,                             /* wMaxPacketSize: 最大包大小 */
  0x00,
  0x00                              /* bInterval: 轮询间隔 */
};

/**
  * @}
  */ 

/** @defgroup USBD_CDC_Private_Functions
  * @{
  */ 

/**
  * @brief  USBD_CDC_Init
  *         初始化 CDC 接口
  * @param  pdev: 设备实例
  * @param  cfgidx: 配置索引
  * @return 状态
  * @details 根据 USB 配置建立 CDC 端点、接口状态和接收缓冲区。
  */
static uint8_t  USBD_CDC_Init (USBD_HandleTypeDef *pdev, 
                               uint8_t cfgidx)
{
  uint8_t ret = 0;
  USBD_CDC_HandleTypeDef   *hcdc;
  
  if(pdev->dev_speed == USBD_SPEED_HIGH  ) 
  {  
    /* 打开 IN 端点 */
    USBD_LL_OpenEP(pdev,
                   CDC_IN_EP,
                   USBD_EP_TYPE_BULK,
                   CDC_DATA_HS_IN_PACKET_SIZE);
    
    /* 打开 OUT 端点 */
    USBD_LL_OpenEP(pdev,
                   CDC_OUT_EP,
                   USBD_EP_TYPE_BULK,
                   CDC_DATA_HS_OUT_PACKET_SIZE);
    
  }
  else
  {
    /* 打开 IN 端点 */
    USBD_LL_OpenEP(pdev,
                   CDC_IN_EP,
                   USBD_EP_TYPE_BULK,
                   CDC_DATA_FS_IN_PACKET_SIZE);
    
    /* 打开 OUT 端点 */
    USBD_LL_OpenEP(pdev,
                   CDC_OUT_EP,
                   USBD_EP_TYPE_BULK,
                   CDC_DATA_FS_OUT_PACKET_SIZE);
  }
  /* 打开命令 IN 端点 */
  USBD_LL_OpenEP(pdev,
                 CDC_CMD_EP,
                 USBD_EP_TYPE_INTR,
                 CDC_CMD_PACKET_SIZE);
  
    
  pdev->pClassData = USBD_malloc(sizeof (USBD_CDC_HandleTypeDef));
  
  if(pdev->pClassData == NULL)
  {
    ret = 1; 
  }
  else
  {
    hcdc = (USBD_CDC_HandleTypeDef*) pdev->pClassData;
    
    /* 初始化物理接口组件 */
    ((USBD_CDC_ItfTypeDef *)pdev->pUserData)->Init();
    
    /* 初始化传输状态 */
    hcdc->TxState =0;
    hcdc->RxState =0;
       
    if(pdev->dev_speed == USBD_SPEED_HIGH  ) 
    {      
      /* 准备 OUT 端点以接收下一个数据包 */
      USBD_LL_PrepareReceive(pdev,
                             CDC_OUT_EP,
                             hcdc->RxBuffer,
                             CDC_DATA_HS_OUT_PACKET_SIZE);
    }
    else
    {
      /* 准备 OUT 端点以接收下一个数据包 */
      USBD_LL_PrepareReceive(pdev,
                             CDC_OUT_EP,
                             hcdc->RxBuffer,
                             CDC_DATA_FS_OUT_PACKET_SIZE);
    }
    
    
  }
  return ret;
}

/**
  * @brief  USBD_CDC_DeInit
  *         反初始化 CDC 层
  * @param  pdev: 设备实例
  * @param  cfgidx: 配置索引
  * @return 状态
  * @details 关闭 CDC 使用的端点并释放接口私有资源。
  */
static uint8_t  USBD_CDC_DeInit (USBD_HandleTypeDef *pdev, 
                                 uint8_t cfgidx)
{
  uint8_t ret = 0;
  
  /* 打开 IN 端点 */
  USBD_LL_CloseEP(pdev,
              CDC_IN_EP);
  
  /* 打开 OUT 端点 */
  USBD_LL_CloseEP(pdev,
              CDC_OUT_EP);
  
  /* 打开命令 IN 端点 */
  USBD_LL_CloseEP(pdev,
              CDC_CMD_EP);
  
  
  /* 反初始化物理接口组件 */
  if(pdev->pClassData != NULL)
  {
    ((USBD_CDC_ItfTypeDef *)pdev->pUserData)->DeInit();
    USBD_free(pdev->pClassData);
    pdev->pClassData = NULL;
  }
  
  return ret;
}

/**
  * @brief  USBD_CDC_Setup
  *         处理 CDC 特定请求
  * @param  pdev: 设备实例
  * @param  req: USB 请求
  * @return 状态
  * @details 分派标准请求和 CDC 类请求，并协调控制传输的数据阶段。
  */
static uint8_t  USBD_CDC_Setup (USBD_HandleTypeDef *pdev, 
                                USBD_SetupReqTypedef *req)
{
  USBD_CDC_HandleTypeDef   *hcdc = (USBD_CDC_HandleTypeDef*) pdev->pClassData;
  static uint8_t ifalt = 0;
    
  switch (req->bmRequest & USB_REQ_TYPE_MASK)
  {
  case USB_REQ_TYPE_CLASS :
    if (req->wLength)
    {
      if (req->bmRequest & 0x80)
      {
        ((USBD_CDC_ItfTypeDef *)pdev->pUserData)->Control(req->bRequest,
                                                          (uint8_t *)hcdc->data,
                                                          req->wLength);
          USBD_CtlSendData (pdev, 
                            (uint8_t *)hcdc->data,
                            req->wLength);
      }
      else
      {
        hcdc->CmdOpCode = req->bRequest;
        hcdc->CmdLength = req->wLength;
        
        USBD_CtlPrepareRx (pdev, 
                           (uint8_t *)hcdc->data,
                           req->wLength);
      }
      
    }
    else
    {
      ((USBD_CDC_ItfTypeDef *)pdev->pUserData)->Control(req->bRequest,
                                                        (uint8_t*)&req->wValue,
                                                        0);
    }
    break;

  case USB_REQ_TYPE_STANDARD:
    switch (req->bRequest)
    {      
    case USB_REQ_GET_INTERFACE :
      USBD_CtlSendData (pdev,
                        &ifalt,
                        1);
      break;
      
    case USB_REQ_SET_INTERFACE :
      break;
    }
    break;

  default: 
    break;
  }
  return USBD_OK;
}

/**
  * @brief  USBD_CDC_DataIn
  *         处理非控制 IN 端点的数据发送
  * @param  pdev: 设备实例
  * @param  epnum: 端点号
  * @return 状态
  * @details 在数据 IN 端点传输完成后更新发送状态。
  */
static uint8_t  USBD_CDC_DataIn (USBD_HandleTypeDef *pdev, uint8_t epnum)
{
  USBD_CDC_HandleTypeDef   *hcdc = (USBD_CDC_HandleTypeDef*) pdev->pClassData;
  
  if(pdev->pClassData != NULL)
  {

    hcdc->TxState = ((USBD_CDC_ItfTypeDef *)&USBD_Interface_fops_FS)->DataIn(pdev);

    return USBD_OK;
  }
  else
  {
    return USBD_FAIL;
  }
}


/**
  * @brief  USBD_CDC_SOF
  *         处理 SOF（帧起始）事件
  * @param  pdev: 设备实例
  * @return 状态
  * @details 在帧起始事件中通知 CDC 接口层。
  */
static uint8_t  USBD_CDC_SOF (USBD_HandleTypeDef *pdev)
{
  // USBD_CDC_HandleTypeDef   *hcdc = (USBD_CDC_HandleTypeDef*) pdev->pClassData;  /* 已注释：此处未使用 */

  if(pdev->pClassData != NULL)
  {
    ((USBD_CDC_ItfTypeDef *)&USBD_Interface_fops_FS)->SOF(pdev);
    return USBD_OK;
  }
  else
  {
    return USBD_FAIL;
  }
}

/**
  * @brief  USBD_CDC_DataOut
  *         处理非控制 OUT 端点的数据接收
  * @param  pdev: 设备实例
  * @param  epnum: 端点号
  * @return 状态
  * @details 读取 OUT 端点收到的数据并交给接口层处理。
  */

static uint8_t  USBD_CDC_DataOut (USBD_HandleTypeDef *pdev, uint8_t epnum)
{      
  USBD_CDC_HandleTypeDef   *hcdc = (USBD_CDC_HandleTypeDef*) pdev->pClassData;
  
  /* 获取接收到的数据长度 */
  hcdc->RxLength = USBD_LL_GetRxDataSize (pdev, epnum);
  
  /* USB 数据将被立即处理，这使得在应用层传输结束之前，
  后续的 USB 流量以 NAK 应答 */
  if(pdev->pClassData != NULL)
  {
    //((USBD_CDC_ItfTypeDef *)pdev->pUserData)->Receive(hcdc->RxBuffer, &hcdc->RxLength);
      ((USBD_CDC_ItfTypeDef *)&USBD_Interface_fops_FS)->Receive(hcdc->RxBuffer, &hcdc->RxLength);

    return USBD_OK;
  }
  else
  {
    return USBD_FAIL;
  }
}



/**
  * @brief  USBD_CDC_EP0_RxReady
  *         处理 EP0 接收就绪事件
  * @param  pdev: 设备实例
  * @return 状态
  * @details 在 EP0 数据接收完成后执行待处理的类控制命令。
  */
static uint8_t  USBD_CDC_EP0_RxReady (USBD_HandleTypeDef *pdev)
{ 
  USBD_CDC_HandleTypeDef   *hcdc = (USBD_CDC_HandleTypeDef*) pdev->pClassData;
  
  if((pdev->pUserData != NULL) && (hcdc->CmdOpCode != 0xFF))
  {
    ((USBD_CDC_ItfTypeDef *)pdev->pUserData)->Control(hcdc->CmdOpCode,
                                                      (uint8_t *)hcdc->data,
                                                      hcdc->CmdLength);
      hcdc->CmdOpCode = 0xFF; 
      
  }
  return USBD_OK;
}

/**
  * @brief  USBD_CDC_GetFSCfgDesc
  *         返回全速配置描述符
  * @param  length: 数据长度指针
  * @return 指向描述符缓冲区的指针
  * @details 返回全速模式下使用的 CDC 配置描述符及其长度。
  */
static uint8_t  *USBD_CDC_GetFSCfgDesc (uint16_t *length)
{
  *length = sizeof (USBD_CDC_CfgFSDesc);
  return USBD_CDC_CfgFSDesc;
}

/**
  * @brief  USBD_CDC_GetHSCfgDesc
  *         返回高速配置描述符
  * @param  length: 数据长度指针
  * @return 指向描述符缓冲区的指针
  * @details 返回高速模式下使用的 CDC 配置描述符及其长度。
  */
static uint8_t  *USBD_CDC_GetHSCfgDesc (uint16_t *length)
{
  *length = sizeof (USBD_CDC_CfgHSDesc);
  return USBD_CDC_CfgHSDesc;
}

/**
  * @brief  USBD_CDC_GetOtherSpeedCfgDesc
  *         返回其他速度配置描述符
  * @param  length: 数据长度指针
  * @return 指向描述符缓冲区的指针
  * @details 返回其他速度配置描述符及其长度。
  */
static uint8_t  *USBD_CDC_GetOtherSpeedCfgDesc (uint16_t *length)
{
  *length = sizeof (USBD_CDC_OtherSpeedCfgDesc);
  return USBD_CDC_OtherSpeedCfgDesc;
}

/**
* @brief  USBD_CDC_GetDeviceQualifierDescriptor
*         返回设备限定描述符
* @param  length: 数据长度指针
* @return 指向描述符缓冲区的指针
* @details 返回 USB 设备限定描述符及其长度。
*/
uint8_t  *USBD_CDC_GetDeviceQualifierDescriptor (uint16_t *length)
{
  *length = sizeof (USBD_CDC_DeviceQualifierDesc);
  return USBD_CDC_DeviceQualifierDesc;
}

/**
* @brief  USBD_CDC_RegisterInterface
*         注册 CDC 接口回调
  * @param  pdev: 设备实例
  * @param  fops: CDC 接口回调函数
  * @return 状态
  * @details 保存调用方提供的 CDC 接口回调表。
  */
uint8_t  USBD_CDC_RegisterInterface  (USBD_HandleTypeDef   *pdev, 
                                      USBD_CDC_ItfTypeDef *fops)
{
  uint8_t  ret = USBD_FAIL;
  
  if(fops != NULL)
  {
    pdev->pUserData= fops;
    ret = USBD_OK;    
  }
  
  return ret;
}

/**
  * @brief  USBD_CDC_SetTxBuffer
  *         设置发送缓冲区
  * @param  length: 数据长度
  * @return 状态
  * @details 设置后续 IN 传输使用的数据缓冲区和长度。
  */
uint8_t  USBD_CDC_SetTxBuffer  (USBD_HandleTypeDef   *pdev,
                                uint8_t  *pbuff,
                                uint16_t length)
{
  USBD_CDC_HandleTypeDef   *hcdc = (USBD_CDC_HandleTypeDef*) pdev->pClassData;
  
  hcdc->TxBuffer = pbuff;
  hcdc->TxLength = length;  
  
  return USBD_OK;  
}


/**
  * @brief  USBD_CDC_SetRxBuffer
  *         设置接收缓冲区
  * @param  pbuff: 接收缓冲区指针
  * @return 状态
  * @details 设置后续 OUT 接收使用的数据缓冲区。
  */
uint8_t  USBD_CDC_SetRxBuffer  (USBD_HandleTypeDef   *pdev,
                                   uint8_t  *pbuff)
{
  USBD_CDC_HandleTypeDef   *hcdc = (USBD_CDC_HandleTypeDef*) pdev->pClassData;
  
  hcdc->RxBuffer = pbuff;
  
  return USBD_OK;
}

/**
  * @brief  USBD_CDC_TransmitPacket
  *         在 IN 端点上发送数据包
  * @param  pdev: 设备实例
  * @return 状态
  * @details 在发送端点空闲时提交一个 CDC 数据包。
  */
uint8_t  USBD_CDC_TransmitPacket(USBD_HandleTypeDef *pdev)
{      
  USBD_CDC_HandleTypeDef   *hcdc = (USBD_CDC_HandleTypeDef*) pdev->pClassData;
  
  if(pdev->pClassData != NULL)
  {
    if(hcdc->TxState == 0)
    {
      /* 发送传输进行中 */
      hcdc->TxState = 1;
      
      /* 发送下一个数据包 */
      USBD_LL_Transmit(pdev,
                       CDC_IN_EP,
                       hcdc->TxBuffer,
                       hcdc->TxLength);
      
      return USBD_OK;
    }
    else
    {
      return USBD_BUSY;
    }
  }
  else
  {
    return USBD_FAIL;
  }
}


/**
  * @brief  USBD_CDC_ReceivePacket
  *         准备 OUT 端点以接收数据
  * @param  pdev: 设备实例
  * @return 状态
  * @details 按当前 USB 链路速度重新准备 OUT 端点接收。
  */
uint8_t  USBD_CDC_ReceivePacket(USBD_HandleTypeDef *pdev)
{      
  USBD_CDC_HandleTypeDef   *hcdc = (USBD_CDC_HandleTypeDef*) pdev->pClassData;
  
  /* 挂起或恢复 USB OUT 处理 */
  if(pdev->pClassData != NULL)
  {
    if(pdev->dev_speed == USBD_SPEED_HIGH  ) 
    {      
      /* 准备 OUT 端点以接收下一个数据包 */
      USBD_LL_PrepareReceive(pdev,
                             CDC_OUT_EP,
                             hcdc->RxBuffer,
                             CDC_DATA_HS_OUT_PACKET_SIZE);
    }
    else
    {
      /* 准备 OUT 端点以接收下一个数据包 */
      USBD_LL_PrepareReceive(pdev,
                             CDC_OUT_EP,
                             hcdc->RxBuffer,
                             CDC_DATA_FS_OUT_PACKET_SIZE);
    }
    return USBD_OK;
  }
  else
  {
    return USBD_FAIL;
  }
}
/**
  * @}
  */ 

/**
  * @}
  */ 

/**
  * @}
  */ 

/************************ (C) STMicroelectronics 版权所有 *****文件结束****/
