/**
  ******************************************************************************
  * @file    usbh_hid_parser.c 
  * @author  MCD Application Team
  * @version V3.2.2
  * @date    07-July-2015
  * @brief   本文件是 usbh_hid_parser.c 的头文件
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

/* 防止递归包含的定义 -----------------------------------------------*/ 
#ifndef __USBH_HID_PARSER_H
#define __USBH_HID_PARSER_H

#ifdef __cplusplus
 extern "C" {
#endif

/* 头文件包含 ------------------------------------------------------------------*/
#include "usbh_hid.h"
#include "usbh_hid_usage.h"

/** @addtogroup USBH_LIB
  * @{
  */

/** @addtogroup USBH_CLASS
  * @{
  */

/** @addtogroup USBH_HID_CLASS
  * @{
  */
  
/** @defgroup USBH_HID_PARSER
  * @brief 本文件是 usbh_hid_parser.c 的头文件
  * @{
  */ 


/** @defgroup USBH_HID_PARSER_Exported_Types
  * @{
  */ 
typedef struct 
{
  uint8_t  *data;
  uint32_t size;
  uint8_t  shift;
  uint8_t  count;
  uint8_t  sign;
  uint32_t logical_min;  /*设备可返回的最小值*/
  uint32_t logical_max;  /*设备可返回的最大值*/
  uint32_t physical_min; /*读取可报告的最小值*/
  uint32_t physical_max; /*读取可报告的最大值*/
  uint32_t resolution;
} 
HID_Report_ItemTypedef;


/**
 * @brief  HID_ReadItem
 *         读取一个报告数据项。
 * @param  ri: 报告数据项
 * @param  ndx: 报告索引
 * @return 状态(0:失败/其他值:数据项的值)
 */
uint32_t HID_ReadItem (HID_Report_ItemTypedef *ri, uint8_t ndx);
/**
 * @brief  HID_WriteItem
 *         写入一个报告数据项。
 * @param  ri: 报告数据项
 * @param  value: 要写入的物理值
 * @param  ndx: 报告索引
 * @return 状态(1:失败/ 0:成功)
 */
uint32_t HID_WriteItem(HID_Report_ItemTypedef *ri, uint32_t value, uint8_t ndx);


/**
  * @}
  */ 

#ifdef __cplusplus
}
#endif

#endif /* __USBH_HID_PARSER_H */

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
