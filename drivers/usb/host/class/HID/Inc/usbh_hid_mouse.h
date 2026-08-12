/**
  ******************************************************************************
  * @file    usbh_hid_mouse.h 
  * @author  MCD Application Team
  * @version V3.2.2
  * @date    07-July-2015
  * @brief   本文件包含 usbh_hid_mouse.c 的所有函数原型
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
#ifndef __USBH_HID_MOUSE_H
#define __USBH_HID_MOUSE_H

#ifdef __cplusplus
 extern "C" {
#endif

/* 头文件包含 ------------------------------------------------------------------*/
#include "usbh_hid.h"

/** @addtogroup USBH_LIB
  * @{
  */

/** @addtogroup USBH_CLASS
  * @{
  */

/** @addtogroup USBH_HID_CLASS
  * @{
  */

/** @defgroup USBH_HID_MOUSE
  * @brief 本文件是 usbh_hid_mouse.c 的头文件
  * @{
  */ 


/** @defgroup USBH_HID_MOUSE_Exported_Types
  * @{
  */ 

typedef struct _HID_MOUSE_Info
{
  uint8_t              x; 
  uint8_t              y;  
  uint8_t              buttons[3];
}
HID_MOUSE_Info_TypeDef;

/**
  * @}
  */ 

/** @defgroup USBH_HID_MOUSE_Exported_Defines
  * @{
  */ 
/**
  * @}
  */ 

/** @defgroup USBH_HID_MOUSE_Exported_Macros
  * @{
  */ 
/**
  * @}
  */ 

/** @defgroup USBH_HID_MOUSE_Exported_Variables
  * @{
  */ 
/**
  * @}
  */ 

/** @defgroup USBH_HID_MOUSE_Exported_FunctionsPrototype
  * @{
  */ 
/**
 * @brief  USBH_HID_MouseInit
 *         初始化 HID 鼠标。
 * @param  phost: 主机句柄
 * @return USBH 状态
 */
USBH_StatusTypeDef USBH_HID_MouseInit(USBH_HandleTypeDef *phost);
/**
 * @brief  USBH_HID_GetMouseInfo
 *         返回鼠标信息。
 * @param  phost: 主机句柄
 * @return 鼠标信息结构体指针,解码失败时返回 NULL
 */
HID_MOUSE_Info_TypeDef *USBH_HID_GetMouseInfo(USBH_HandleTypeDef *phost);

/**
  * @}
  */ 

#ifdef __cplusplus
}
#endif

#endif /* __USBH_HID_MOUSE_H */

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
