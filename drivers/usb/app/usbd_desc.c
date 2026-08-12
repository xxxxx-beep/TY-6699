/**
  ******************************************************************************
  * @file           : usbd_desc.c
  * @version        : v1.0_Cube
 * @brief          : 本文件实现 USB 设备描述符
  ******************************************************************************
  *
 * 版权所有 (c) 2017 STMicroelectronics International N.V.
 * 保留所有权利。
 *
 * 在满足以下条件的前提下，允许以源代码和二进制形式再分发和使用（无论是否修改）：
 *
 * 1. 源代码的再分发必须保留上述版权声明、
 *    本条件列表及以下免责声明。
 * 2. 二进制形式的再分发必须在随分发提供的文档
 *    和/或其他材料中复制上述版权声明、
 *    本条件列表及以下免责声明。
 * 3. 未经书面特别许可，不得使用 STMicroelectronics 的名称或本软件其他
 *    贡献者的名称来认可或推广由本软件衍生的产品。
 * 4. 本软件（包括其修改和/或衍生作品）必须且仅能在由 STMicroelectronics
 *    制造或为其制造的微控制器或微处理器设备上运行。
 * 5. 超出本许可证允许范围的任何再分发和使用均属无效，
 *    并将自动终止您在本许可证下的权利。
 *
 * 本软件由 STMICROELECTRONICS 及贡献者按"原样"提供，
 * 在法律允许的最大范围内，明示或暗示或法定的任何担保
 * （包括但不限于对适销性、特定用途适用性及不侵犯第三方知识产权的
 * 暗示担保）均被否认。在任何情况下，STMICROELECTRONICS 或贡献者
 * 均不对任何直接、间接、附带、特殊、惩戒性或后果性损害承担责任
 * （包括但不限于替代商品或服务的采购；使用、数据或利润的损失；
 * 或业务中断），无论责任理论为何（合同、严格责任或侵权，
 * 包括过失或其他情形），即使已被告知存在此类损害的可能性。
  *
  ******************************************************************************
*/

/* 头文件 ------------------------------------------------------------------*/
#include "usbd_core.h"
#include "usbd_desc.h"
#include "usbd_conf.h"

#include "hardware/uhsdr_board.h"

/** @addtogroup STM32_USB_OTG_DEVICE_LIBRARY
  * @{
  */

/** @defgroup USBD_DESC 
 * @brief USB 设备描述符模块
  * @{
  */ 

/** @defgroup USBD_DESC_Private_TypesDefinitions
  * @{
  */ 
/**
  * @}
  */ 

/** @defgroup USBD_DESC_Private_Defines
  * @{
  */ 
#define USBD_VID                        0x0483
#define USBD_LANGID_STRING              1033
#define USBD_MANUFACTURER_STRING        (uint8_t*)"UHSDR Community (based on STM Drivers)"
#define USBD_PID_FS                     0x5732
#define USBD_PRODUCT_STRING_FS          (uint8_t*)"USB Interface "TRX_ID
#define USBD_SERIALNUMBER_STRING_FS     (uint8_t*)"00000000002A"
#define USBD_CONFIGURATION_STRING_FS    (uint8_t*)"AUDIO/COM Config"
#define USBD_INTERFACE_STRING_FS        (uint8_t*)TRX_ID" Audio Com"

#define USB_SIZ_BOS_DESC            0x0C

/* USER CODE BEGIN 0 */

/* USER CODE END 0*/
/**
  * @}
  */ 

/** @defgroup USBD_DESC_Private_Macros
  * @{
  */ 
/**
  * @}
  */ 

/** @defgroup USBD_DESC_Private_Variables
  * @{
  */ 
/**
 * @brief  返回设备描述符。
 * @param  speed  当前设备速度
 * @param  length 指向数据长度变量的指针
 * @return 指向描述符缓冲区的指针
 */
uint8_t *     USBD_FS_DeviceDescriptor( USBD_SpeedTypeDef speed , uint16_t *length);
/**
 * @brief  返回语言 ID 字符串描述符。
 * @param  speed  当前设备速度
 * @param  length 指向数据长度变量的指针
 * @return 指向描述符缓冲区的指针
 */
uint8_t *     USBD_FS_LangIDStrDescriptor( USBD_SpeedTypeDef speed , uint16_t *length);
/**
 * @brief  返回制造商字符串描述符。
 * @param  speed  当前设备速度
 * @param  length 指向数据长度变量的指针
 * @return 指向描述符缓冲区的指针
 */
uint8_t *     USBD_FS_ManufacturerStrDescriptor ( USBD_SpeedTypeDef speed , uint16_t *length);
/**
 * @brief  返回产品字符串描述符。
 * @param  speed  当前设备速度
 * @param  length 指向数据长度变量的指针
 * @return 指向描述符缓冲区的指针
 */
uint8_t *     USBD_FS_ProductStrDescriptor ( USBD_SpeedTypeDef speed , uint16_t *length);
/**
 * @brief  返回序列号字符串描述符。
 * @param  speed  当前设备速度
 * @param  length 指向数据长度变量的指针
 * @return 指向描述符缓冲区的指针
 */
uint8_t *     USBD_FS_SerialStrDescriptor( USBD_SpeedTypeDef speed , uint16_t *length);
/**
 * @brief  返回配置字符串描述符。
 * @param  speed  当前设备速度
 * @param  length 指向数据长度变量的指针
 * @return 指向描述符缓冲区的指针
 */
uint8_t *     USBD_FS_ConfigStrDescriptor( USBD_SpeedTypeDef speed , uint16_t *length);
/**
 * @brief  返回接口字符串描述符。
 * @param  speed  当前设备速度
 * @param  length 指向数据长度变量的指针
 * @return 指向描述符缓冲区的指针
 */
uint8_t *     USBD_FS_InterfaceStrDescriptor( USBD_SpeedTypeDef speed , uint16_t *length);

#ifdef USB_SUPPORT_USER_STRING_DESC
/**
 * @brief  返回用户字符串描述符。
 * @param  speed  当前设备速度
 * @param  idx    字符串描述符索引
 * @param  length 指向数据长度变量的指针
 * @return 指向描述符缓冲区的指针
 */
uint8_t *     USBD_FS_USRStringDesc (USBD_SpeedTypeDef speed, uint8_t idx , uint16_t *length);  
#endif /* USB_SUPPORT_USER_STRING_DESC */  

#if (USBD_LPM_ENABLED == 1)
/**
 * @brief  返回 BOS（设备能力）描述符。
 * @param  speed  当前设备速度
 * @param  length 指向数据长度变量的指针
 * @return 指向描述符缓冲区的指针
 */
uint8_t *USBD_FS_USR_BOSDescriptor(USBD_SpeedTypeDef speed , uint16_t *length);
#endif

USBD_DescriptorsTypeDef FS_Desc =
{
  USBD_FS_DeviceDescriptor,
  USBD_FS_LangIDStrDescriptor, 
  USBD_FS_ManufacturerStrDescriptor,
  USBD_FS_ProductStrDescriptor,
  USBD_FS_SerialStrDescriptor,
  USBD_FS_ConfigStrDescriptor,
  USBD_FS_InterfaceStrDescriptor,
#if (USBD_LPM_ENABLED == 1)  
  USBD_FS_USR_BOSDescriptor,
#endif  
};

#if defined ( __ICCARM__ ) /*!< IAR 编译器 */
  #pragma data_alignment=4   
#endif
/* USB 标准设备描述符 */
__ALIGN_BEGIN uint8_t USBD_FS_DeviceDesc[USB_LEN_DEV_DESC] __ALIGN_END =
  {
    0x12,                       /* 描述符长度 bLength */
    USB_DESC_TYPE_DEVICE,       /* 描述符类型 bDescriptorType */
#if (USBD_LPM_ENABLED == 1)
    0x01,                       /* USB 规范版本号 bcdUSB */ /* 更改为 USB 2.01 版本
                                               以支持 USBCV3.0 的 LPM L1 挂起
                                               恢复测试 */
#else  
    0x00,                       /* USB 规范版本号 bcdUSB */
#endif
    0x02,
	/* 通常只在设备级别设置 bDeviceClass。
	 * 大多数类规范选择在接口级别标识自身，
	 * 因此将 bDeviceClass 设置为 0x00。
	 * 这样允许单个设备支持多个类。 */
    0x00,                       /* 设备类 bDeviceClass（0xEF） */
    0x00,                       /* 设备子类 bDeviceSubClass（0x02） */
    0x01,                       /* 设备协议 bDeviceProtocol */
    USB_MAX_EP0_SIZE,          /* 端点 0 最大包长 bMaxPacketSize */
    LOBYTE(USBD_VID),           /* 厂商 ID 低字节 idVendor */
    HIBYTE(USBD_VID),           /* 厂商 ID 高字节 idVendor */
    LOBYTE(USBD_PID_FS),           /* 产品 ID 低字节 idProduct */
    HIBYTE(USBD_PID_FS),           /* 产品 ID 高字节 idProduct */
    0x00,                       /* 设备版本号 bcdDevice rel. 2.00 */
    0x02,
    USBD_IDX_MFC_STR,           /* 制造商字符串索引 */
    USBD_IDX_PRODUCT_STR,       /* 产品字符串索引 */
    USBD_IDX_SERIAL_STR,        /* 序列号字符串索引 */
    USBD_MAX_NUM_CONFIGURATION  /* 配置数量 bNumConfigurations */
  } ; 
/* USB 设备描述符 */
/* BOS（设备能力）描述符 */
#if (USBD_LPM_ENABLED == 1)
#if defined ( __ICCARM__ ) /*!< IAR 编译器 */
  #pragma data_alignment=4   
#endif
__ALIGN_BEGIN  uint8_t USBD_FS_BOSDesc[USB_SIZ_BOS_DESC] __ALIGN_END =
{
  0x5,
  USB_DESC_TYPE_BOS,
  0xC,
  0x0,
  0x1,  /* 1 个设备能力 */
        /* 设备能力 */
  0x7,
  USB_DEVICE_CAPABITY_TYPE,
  0x2,
  0x2, /* 置位 LPM 能力位 */
  0x0,
  0x0,
  0x0
};
#endif

#if defined ( __ICCARM__ ) /*!< IAR 编译器 */
  #pragma data_alignment=4   
#endif

/* USB 标准设备描述符 */
__ALIGN_BEGIN uint8_t USBD_LangIDDesc[USB_LEN_LANGID_STR_DESC] __ALIGN_END =
{
     USB_LEN_LANGID_STR_DESC,         
     USB_DESC_TYPE_STRING,       
     LOBYTE(USBD_LANGID_STRING),
     HIBYTE(USBD_LANGID_STRING), 
};

#if defined ( __ICCARM__ ) /*!< IAR 编译器 */
  #pragma data_alignment=4   
#endif
__ALIGN_BEGIN uint8_t USBD_StrDesc[USBD_MAX_STR_DESC_SIZ] __ALIGN_END;
/**
  * @}
  */ 

/** @defgroup USBD_DESC_Private_FunctionPrototypes
  * @{
  */ 
/**
  * @}
  */ 

/** @defgroup USBD_DESC_Private_Functions
  * @{
  */ 

/**
* @brief  USBD_FS_DeviceDescriptor
*         返回设备描述符
* @param  speed 当前设备速度
* @param  length 指向数据长度变量的指针
* @retval 指向描述符缓冲区的指针
*/
uint8_t *  USBD_FS_DeviceDescriptor( USBD_SpeedTypeDef speed , uint16_t *length)
{
  *length = sizeof(USBD_FS_DeviceDesc);
  return USBD_FS_DeviceDesc;
}

/**
* @brief  USBD_FS_LangIDStrDescriptor
*         返回语言 ID 字符串描述符
* @param  speed 当前设备速度
* @param  length 指向数据长度变量的指针
* @retval 指向描述符缓冲区的指针
*/
uint8_t *  USBD_FS_LangIDStrDescriptor( USBD_SpeedTypeDef speed , uint16_t *length)
{
  *length =  sizeof(USBD_LangIDDesc);  
  return USBD_LangIDDesc;
}

/**
* @brief  USBD_FS_ProductStrDescriptor
*         返回产品字符串描述符
* @param  speed 当前设备速度
* @param  length 指向数据长度变量的指针
* @retval 指向描述符缓冲区的指针
*/
uint8_t *  USBD_FS_ProductStrDescriptor( USBD_SpeedTypeDef speed , uint16_t *length)
{
  if(speed == 0)
  {   
    USBD_GetString (USBD_PRODUCT_STRING_FS, USBD_StrDesc, length);
  }
  else
  {
    USBD_GetString (USBD_PRODUCT_STRING_FS, USBD_StrDesc, length);    
  }
  return USBD_StrDesc;
}

/**
* @brief  USBD_FS_ManufacturerStrDescriptor
*         返回制造商字符串描述符
* @param  speed 当前设备速度
* @param  length 指向数据长度变量的指针
* @retval 指向描述符缓冲区的指针
*/
uint8_t *  USBD_FS_ManufacturerStrDescriptor( USBD_SpeedTypeDef speed , uint16_t *length)
{
  USBD_GetString (USBD_MANUFACTURER_STRING, USBD_StrDesc, length);
  return USBD_StrDesc;
}

/**
* @brief  USBD_FS_SerialStrDescriptor
*         返回序列号字符串描述符
* @param  speed 当前设备速度
* @param  length 指向数据长度变量的指针
* @retval 指向描述符缓冲区的指针
*/
uint8_t *  USBD_FS_SerialStrDescriptor( USBD_SpeedTypeDef speed , uint16_t *length)
{
  if(speed  == USBD_SPEED_HIGH)
  {    
    USBD_GetString (USBD_SERIALNUMBER_STRING_FS, USBD_StrDesc, length);
  }
  else
  {
    USBD_GetString (USBD_SERIALNUMBER_STRING_FS, USBD_StrDesc, length);    
  }
  return USBD_StrDesc;
}

/**
* @brief  USBD_FS_ConfigStrDescriptor
*         返回配置字符串描述符
* @param  speed 当前设备速度
* @param  length 指向数据长度变量的指针
* @retval 指向描述符缓冲区的指针
*/
uint8_t *  USBD_FS_ConfigStrDescriptor( USBD_SpeedTypeDef speed , uint16_t *length)
{
  if(speed  == USBD_SPEED_HIGH)
  {  
    USBD_GetString (USBD_CONFIGURATION_STRING_FS, USBD_StrDesc, length);
  }
  else
  {
    USBD_GetString (USBD_CONFIGURATION_STRING_FS, USBD_StrDesc, length); 
  }
  return USBD_StrDesc;  
}

/**
* @brief  USBD_FS_InterfaceStrDescriptor
*         返回接口字符串描述符
* @param  speed 当前设备速度
* @param  length 指向数据长度变量的指针
* @retval 指向描述符缓冲区的指针
*/
uint8_t *  USBD_FS_InterfaceStrDescriptor( USBD_SpeedTypeDef speed , uint16_t *length)
{
  if(speed == 0)
  {
    USBD_GetString (USBD_INTERFACE_STRING_FS, USBD_StrDesc, length);
  }
  else
  {
    USBD_GetString (USBD_INTERFACE_STRING_FS, USBD_StrDesc, length);
  }
  return USBD_StrDesc;  
}
#if (USBD_LPM_ENABLED == 1)
/**
  * @brief  USBD_FS_USR_BOSDescriptor
  *         返回 BOS（设备能力）描述符
  * @param  speed 当前设备速度
  * @param  length 指向数据长度变量的指针
  * @retval 指向描述符缓冲区的指针
  */
uint8_t *USBD_FS_USR_BOSDescriptor(USBD_SpeedTypeDef speed , uint16_t *length)
{
  *length = sizeof(USBD_FS_BOSDesc);
  return (uint8_t*)USBD_FS_BOSDesc;
}
#endif
/**
  * @}
  */ 

/**
  * @}
  */ 

/**
  * @}
  */ 

/************************ 意法半导体 (C) 版权所有 *****文件结束****/
