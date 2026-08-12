/**
  ******************************************************************************
  * @file    USBD_COMP_cdc_comp.h
  * @author  MCD Application Team/ mcHF Devel
  * @version V2.4.2
  * @date    11-December-2015
 * @brief   USBD_COMP.c 文件的头文件。
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; COPYRIGHT 2015 STMicroelectronics</center></h2>
  *
 * 本软件依据 MCD-ST Liberty 软件许可协议 V2（以下简称"许可"）授权；
 * 除非遵守许可条款，否则不得使用本文件。
 * 可在以下地址获取许可副本：
 *
 *        http://www.st.com/software_license_agreement_liberty_v2
 *
 * 除非适用法律要求或书面同意，本软件按"原样"分发，
 * 不附带任何明示或暗示的保证或条件，
 * 包括但不限于适销性、特定用途适用性及不侵权的保证。
 * 有关许可项下的具体权限与限制，
 * 请参见许可协议。
  *
  ******************************************************************************
  */
 
/* 定义宏以防止头文件被重复包含 -------------------------------------*/
#ifndef __USB_COMPOSITE_H
#define __USB_COMPOSITE_H

#ifdef __cplusplus
 extern "C" {
#endif

/* 包含头文件 ------------------------------------------------------------------*/
#include  "usbd_ioreq.h"

/** @addtogroup STM32_USB_DEVICE_LIBRARY
  * @{
  */
  
/** @defgroup USBD_COMP
  * @brief 本文件是 USBD_COMP.c 的头文件
  * @{
  */ 


/** @defgroup USBD_COMP_Exported_Defines
  * @{
  */ 
    
/**
  * @}
  */ 


/** @defgroup USBD_CORE_Exported_TypesDefinitions
  * @{
  */

 typedef struct
 {
     USBD_ClassTypeDef* class;
     void* classData;
     void* userData;
     uint16_t ctrlIf;
     uint16_t minIf;
     uint16_t maxIf;
 } USBD_ClassCompInfo;

#define USBD_MAX_EP 3

 typedef struct
{
    uint8_t in[USBD_MAX_EP+1];
    uint8_t out[USBD_MAX_EP+1];
} usbd_ep_map_t;


#define CLASS_AUDIO 0
#define CLASS_CDC 1
#define CLASS_NUM 2
#define CLASS_UNUSED 0xFF

extern usbd_ep_map_t usbdEpMap;

extern USBD_ClassCompInfo dev_instance[CLASS_NUM];

#define USB_AUDIO_CONFIG_DESC_SIZ                        (9+101+73 + 8 + 66 + 9 +7)
extern uint8_t USBD_COMP_CfgDesc[USB_AUDIO_CONFIG_DESC_SIZ];


typedef struct
{
}
USBD_COMP_HandleTypeDef;


typedef struct
{
}USBD_COMP_ItfTypeDef;
/**
  * @}
  */ 



/** @defgroup USBD_CORE_Exported_Macros
  * @{
  */ 
#define AUDIO_DESCRIPTOR_TYPE                         0x21
#define USB_DEVICE_CLASS_AUDIO                        0x01
#define AUDIO_SUBCLASS_AUDIOCONTROL                   0x01
#define AUDIO_SUBCLASS_AUDIOSTREAMING                 0x02
#define AUDIO_PROTOCOL_UNDEFINED                      0x00
#define AUDIO_STREAMING_GENERAL                       0x01
#define AUDIO_STREAMING_FORMAT_TYPE                   0x02

/* 音频描述符类型 */
#define AUDIO_INTERFACE_DESCRIPTOR_TYPE               0x24
#define AUDIO_ENDPOINT_DESCRIPTOR_TYPE                0x25

/* 音频控制接口描述符子类型 */
#define AUDIO_CONTROL_HEADER                          0x01
#define AUDIO_CONTROL_INPUT_TERMINAL                  0x02
#define AUDIO_CONTROL_OUTPUT_TERMINAL                 0x03
#define AUDIO_CONTROL_FEATURE_UNIT                    0x06

#define AUDIO_INTERFACE_DESC_SIZE                     9
#define USB_AUDIO_DESC_SIZ                            0x09
#define AUDIO_STANDARD_ENDPOINT_DESC_SIZE             0x09
#define AUDIO_STREAMING_ENDPOINT_DESC_SIZE            0x07

/**
  * @}
  */ 

/** @defgroup USBD_CORE_Exported_Variables
  * @{
  */ 

extern USBD_ClassTypeDef  USBD_COMP;
#define USBD_COMP_CLASS    &USBD_COMP
/**
  * @}
  */ 

/** @defgroup USB_CORE_Exported_Functions
  * @{
  */ 
/**
 * @brief  注册复合设备类的接口回调
 * @param  pdev: 设备实例句柄
 * @param  fops: 复合设备接口回调结构体指针
 * @retval 状态
 */
uint8_t  USBD_COMP_RegisterInterface  (USBD_HandleTypeDef   *pdev,
                                        USBD_COMP_ItfTypeDef *fops);

/**
  * @}
  */ 

#ifdef __cplusplus
}
#endif

#endif  /* __USB_COMPOSITE_H */
/**
  * @}
  */ 

/**
  * @}
  */ 
  
/************************ (C) COPYRIGHT STMicroelectronics *****文件结束****/
