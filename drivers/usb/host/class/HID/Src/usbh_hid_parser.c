/**
  ******************************************************************************
  * @file    usbh_hid_parser.c
  * @author  MCD Application Team
  * @version V3.2.2
  * @date    07-July-2015
  * @brief   本文件为 USB 主机 HID 类的 HID 报告解析器。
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
  
/** @defgroup USBH_HID_PARSER 
  * @brief    本文件包含 USB 主机 HID 类的 HID 解析器。
  * @{
  */ 

/** @defgroup USBH_HID_PARSER_Private_TypesDefinitions
  * @{
  */ 
/**
  * @}
  */ 


/** @defgroup USBH_HID_PARSER_Private_Defines
  * @{
  */ 
/**
  * @}
  */ 


/** @defgroup USBH_HID_PARSER_Private_Macros
  * @{
  */ 
/**
  * @}
  */ 

/** @defgroup USBH_HID_PARSER_Private_FunctionPrototypes
  * @{
  */ 

/**
  * @}
  */ 


/** @defgroup USBH_HID_PARSER_Private_Variables
  * @{
  */

/**
  * @}
  */ 


/** @defgroup USBH_HID_PARSER_Private_Functions
  * @{
  */ 

/**
  * @brief  HID_ReadItem
  *         读取一个报告数据项。
  * @param  ri: 报告数据项
  * @param  ndx: 报告索引
* @retval 状态(0:失败/其他值:数据项的值)
  */
uint32_t HID_ReadItem(HID_Report_ItemTypedef *ri, uint8_t ndx)
{
  uint32_t val=0;
  uint32_t x=0;
  uint32_t bofs;
  uint8_t *data=ri->data;
  uint8_t shift=ri->shift;
  
  /* Obtain the logical value of this data item. */

  /* For an array, ri->data may require an offset. */
  if (ri->count > 0)
  { 
    /* Reject attempts to read beyond the array. */
    if (ri->count <= ndx)
    {
      return(0);
    }
    
    /* Calculate the bit offset. */
    bofs = ndx*ri->size;
    bofs += shift;
    /* Derive the byte offset and bit shift from the bit offset. */
    data+=bofs/8;
    shift=(uint8_t)(bofs%8);
  }
  /* Read data bytes in little-endian order. */
  for(x=0; x < ((ri->size & 0x7) ? (ri->size/8)+1 : (ri->size/8)); x++)
  {
    val=(uint32_t)(*data << (x*8));
  }    
  val=(val >> shift) & ((1<<ri->size)-1);
  
  if (val < ri->logical_min || val > ri->logical_max)
  {
    return(0);
  }
  
  /* Convert the logical value to a physical value. */
  /* Determine whether the value is negative. */
  if ((ri->sign) && (val & (1<<(ri->size-1))))
  {
    /* Sign-extend the negative value to 32 bits. */
    int vs=(int)((-1 & ~((1<<(ri->size))-1)) | val);
    
    if(ri->resolution == 1)
    {
      return((uint32_t)vs);
    }
    return((uint32_t)(vs*ri->resolution));
  }
  else
  {
    if(ri->resolution == 1)
    {
      return(val);
    }
    return(val*ri->resolution);    
  }  
}

/**
  * @brief  HID_WriteItem
  *         写入一个报告数据项。
  * @param  ri: 报告数据项
  * @param  value: 要写入的物理值
  * @param  ndx: 报告索引
  * @retval 状态(1:失败/ 0:成功)
  */
uint32_t HID_WriteItem(HID_Report_ItemTypedef *ri, uint32_t value, uint8_t ndx)
{
  uint32_t x;
  uint32_t mask;
  uint32_t bofs;
  uint8_t *data=ri->data;
  uint8_t shift=ri->shift;
  
  if (value < ri->physical_min || value > ri->physical_max)  
  {
    return(1);
  }
  
    /* For an array, ri->data may require an offset. */
  if (ri->count > 0)
  {
    /* Reject attempts to read beyond the array. */
    if (ri->count >= ndx)
    {
      return(0);
    }
    /* 计算位偏移 */
    bofs = ndx*ri->size;
    bofs += shift;
    /* 由位偏移计算字节偏移与位移。 */
    data+=bofs/8;
    shift=(uint8_t)(bofs%8);

  }

  /* 将物理值转换为逻辑值。 */
  if (ri->resolution != 1)
  {
    value=value/ri->resolution;
  }

  /* 按小端字节序将逻辑值写入报告。 */
  mask=(uint32_t)((1<<ri->size)-1);
  value = (value & mask) << shift;
  
  for(x=0; x < ((ri->size & 0x7) ? (ri->size/8)+1 : (ri->size/8)); x++)
  {
    *(ri->data+x)=(uint8_t)((*(ri->data+x) & ~(mask>>(x*8))) | ((value>>(x*8)) & (mask>>(x*8))));
  }
  return(0);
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
