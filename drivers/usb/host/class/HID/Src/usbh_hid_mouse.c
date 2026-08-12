/**
  ******************************************************************************
  * @file    usbh_hid_mouse.c 
  * @author  MCD Application Team
  * @version V3.2.2
  * @date    07-July-2015
  * @brief   本文件是 USB 主机 HID 鼠标处理的应用层。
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

/* 头文件包含 ------------------------------------------------------------------*/
#include "usbh_hid_mouse.h"
#include "usbh_hid_parser.h"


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
  * @brief    本文件包含 USB 主机 HID 类的 HID 层处理程序。
  * @{
  */ 

/** @defgroup USBH_HID_MOUSE_Private_TypesDefinitions
  * @{
  */ 
/**
  * @}
  */ 


/** @defgroup USBH_HID_MOUSE_Private_Defines
  * @{
  */ 
/**
  * @}
  */ 


/** @defgroup USBH_HID_MOUSE_Private_Macros
  * @{
  */ 
/**
  * @}
  */ 

/** @defgroup USBH_HID_MOUSE_Private_FunctionPrototypes
  * @{
  */ 
/**
 * @brief  USBH_HID_MouseDecode
 *         解码鼠标数据。
 * @param  phost: 主机句柄
 * @return USBH 状态
 */
static USBH_StatusTypeDef USBH_HID_MouseDecode(USBH_HandleTypeDef *phost);

/**
  * @}
  */ 


/** @defgroup USBH_HID_MOUSE_Private_Variables
  * @{
  */
HID_MOUSE_Info_TypeDef    mouse_info;
uint32_t                  mouse_report_data[1];

/* 定义如何访问 HID 鼠标报告中各数据项的结构体 */
/* 访问按键 1 的状态。 */
static const HID_Report_ItemTypedef prop_b1={
  (uint8_t *)mouse_report_data+0, /*数据*/
  1,     /*位宽*/
  0,     /*位移*/
  0,     /*数量(仅用于数组项)*/
  0,     /*是否有符号?*/
  0,     /*读取可返回的最小值*/
  1,     /*读取可返回的最大值*/
  0,     /*设备可报告的最小值*/
  1,     /*设备可报告的最大值*/
  1      /*分辨率*/
};

/* 访问按键 2 的状态。 */
static const HID_Report_ItemTypedef prop_b2={
  (uint8_t *)mouse_report_data+0, /*数据*/
  1,     /*位宽*/
  1,     /*位移*/
  0,     /*数量(仅用于数组项)*/  
  0,     /*是否有符号?*/
  0,     /*读取可返回的最小值*/
  1,     /*读取可返回的最大值*/
  0,     /*设备可报告的最小值*/
  1,     /*设备可报告的最大值*/
  1      /*分辨率*/
};

/* 访问按键 3 的状态。 */
static const HID_Report_ItemTypedef prop_b3={
  (uint8_t *)mouse_report_data+0, /*数据*/
  1,     /*位宽*/
  2,     /*位移*/
  0,     /*数量(仅用于数组项)*/
  0,     /*是否有符号?*/
  0,     /*读取可返回的最小值*/
  1,     /*读取可返回的最大值*/
  0,     /*设备可报告的最小值*/
  1,     /*设备可报告的最大值*/
  1      /*分辨率*/
};

/* 访问 x 坐标变化量。 */
static const HID_Report_ItemTypedef prop_x={
  (uint8_t *)mouse_report_data+1, /*数据*/
  8,     /*位宽*/
  0,     /*位移*/
  0,     /*数量(仅用于数组项)*/  
  1,     /*是否有符号?*/
  0,     /*读取可返回的最小值*/
  0xFFFF,/*读取可返回的最大值*/
  0,     /*设备可报告的最小值*/
  0xFFFF,/*设备可报告的最大值*/
  1      /*分辨率*/
};

/* 访问 y 坐标变化量。 */
static const HID_Report_ItemTypedef prop_y={
  (uint8_t *)mouse_report_data+2, /*数据*/
  8,     /*位宽*/
  0,     /*位移*/
  0,     /*数量(仅用于数组项)*/  
  1,     /*是否有符号?*/
  0,     /*读取可返回的最小值*/
  0xFFFF,/*读取可返回的最大值*/
  0,     /*设备可报告的最小值*/
  0xFFFF,/*设备可报告的最大值*/
  1      /*分辨率*/
};


/**
  * @}
  */ 


/** @defgroup USBH_HID_MOUSE_Private_Functions
  * @{
  */ 

/**
  * @brief  USBH_HID_MouseInit
  *         初始化 HID 鼠标。
  * @param  phost: 主机句柄
  * @retval USBH 状态
  */
USBH_StatusTypeDef USBH_HID_MouseInit(USBH_HandleTypeDef *phost)
{
  HID_HandleTypeDef *HID_Handle =  (HID_HandleTypeDef *) phost->pActiveClass->pData;

  mouse_info.x=0;
  mouse_info.y=0;
  mouse_info.buttons[0]=0;
  mouse_info.buttons[1]=0;
  mouse_info.buttons[2]=0;
  
  mouse_report_data[0]=0;
  
  if(HID_Handle->length > sizeof(mouse_report_data))
  {
    HID_Handle->length = sizeof(mouse_report_data);
  }
  HID_Handle->pData = (uint8_t *)mouse_report_data;
  hid_fifo_init(&HID_Handle->fifo, phost->device.Data, HID_QUEUE_SIZE * sizeof(mouse_report_data));

  return USBH_OK;  
}

/**
  * @brief  USBH_HID_GetMouseInfo
  *         返回鼠标信息。
  * @param  phost: 主机句柄
  * @retval 鼠标信息结构体指针
  */
HID_MOUSE_Info_TypeDef *USBH_HID_GetMouseInfo(USBH_HandleTypeDef *phost)
{
 if(USBH_HID_MouseDecode(phost)== USBH_OK)
 {
  return &mouse_info;
 }
 else
 {
  return NULL; 
 }
}

/**
  * @brief  USBH_HID_MouseDecode
  *         解码鼠标数据。
  * @param  phost: 主机句柄
  * @retval USBH 状态
  */
static USBH_StatusTypeDef USBH_HID_MouseDecode(USBH_HandleTypeDef *phost)
{
  HID_HandleTypeDef *HID_Handle = (HID_HandleTypeDef *) phost->pActiveClass->pData;
  
  if(HID_Handle->length == 0)
  {
    return USBH_FAIL;
  }
  /*填充报告 */
  if(hid_fifo_read(&HID_Handle->fifo, &mouse_report_data, HID_Handle->length) ==  HID_Handle->length)
  {
    
    /*解码报告 */
    mouse_info.x = (int16_t )HID_ReadItem((HID_Report_ItemTypedef *) &prop_x, 0);
    mouse_info.y = (int16_t )HID_ReadItem((HID_Report_ItemTypedef *) &prop_y, 0);
    
    mouse_info.buttons[0]=(uint8_t)HID_ReadItem((HID_Report_ItemTypedef *) &prop_b1, 0);
    mouse_info.buttons[1]=(uint8_t)HID_ReadItem((HID_Report_ItemTypedef *) &prop_b2, 0);
    mouse_info.buttons[2]=(uint8_t)HID_ReadItem((HID_Report_ItemTypedef *) &prop_b3, 0);
    
    return USBH_OK;  
  }
  return   USBH_FAIL;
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

/**
  * @}
  */


/**
  * @}
  */
/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
