/**
  ******************************************************************************
  * @file           : usbd_desc.h
  * @version        : v1.0_Cube
 * @brief          : usbd_desc 文件的头文件。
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

/* 防止递归包含的宏定义 -------------------------------------*/
#ifndef __USBD_DESC__H__
#define __USBD_DESC__H__

#ifdef __cplusplus
 extern "C" {
#endif
/* 头文件 ------------------------------------------------------------------*/
#include "usbd_def.h"

/** @addtogroup STM32_USB_OTG_DEVICE_LIBRARY
  * @{
  */
  
/** @defgroup USB_DESC
 * @brief USB 设备库文件的通用宏定义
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

#define AUDIO_SAMPLE_FREQ(frq)      (uint8_t)(frq), (uint8_t)((frq >> 8)), (uint8_t)((frq >> 16))
#define AUDIO_IN_PACKET                              (uint32_t)(((USBD_AUDIO_IN_FREQ * USBD_AUDIO_IN_CHANNELS * 2) /1000))
#define AUDIO_PACKET_SZE(frq,channels)          (uint8_t)(((frq * channels * 2)/1000) & 0xFF), \
                                       (uint8_t)((((frq * channels * 2)/1000) >> 8) & 0xFF)
#define SAMPLE_FREQ(frq)               (uint8_t)(frq), (uint8_t)((frq >> 8)), (uint8_t)((frq >> 16))


#define USB_INTERFACE_ASSOCIATION_DESCRIPTOR_TYPE 0x0B
#define USB_INTERFACE_ASSOCIATION_DESC_SIZE 0x08

#define USB_DEVICE_CLASS_MISCELLANEOUS 0xEF


#define CDC_DESCRIPTOR_TYPE                     0x21

#define DEVICE_CLASS_CDC                        0x02
#define DEVICE_SUBCLASS_CDC                     0x00


#define USB_DEVICE_DESCRIPTOR_TYPE              0x01
#define USB_CONFIGURATION_DESCRIPTOR_TYPE       0x02
#define USB_STRING_DESCRIPTOR_TYPE              0x03
#define USB_INTERFACE_DESCRIPTOR_TYPE           0x04
#define USB_ENDPOINT_DESCRIPTOR_TYPE            0x05

#define STANDARD_ENDPOINT_DESC_SIZE             0x09

#define USB_ENDPOINT_TYPE_ISOCHRONOUS                 0x01
#define AUDIO_ENDPOINT_GENERAL                        0x01

#define AUDIO_INPUT_TERMINAL_DESC_SIZE                0x0C
#define AUDIO_OUTPUT_TERMINAL_DESC_SIZE               0x09
#define AUDIO_STREAMING_INTERFACE_DESC_SIZE           0x07

#define AUDIO_CONTROL_MUTE                            0x0001
#define AUDIO_CONTROL_VOLUME                          0x0002



#define CDC_IN_EP                   0x81  /* EP1 用于数据输入 (IN) */
#define CDC_OUT_EP                  0x01  /* EP1 用于数据输出 (OUT) */
#define CDC_CMD_EP                  0x82  /* EP2 用于 CDC 命令 */
#define CDC_CTRL_IF                 0x00
#define CDC_DATA_IF                 0x01
#define CDC_TOTAL_IF_NUM            0x02

#define AUDIO_OUT_EP                0x02
#define AUDIO_IN_EP                 0x83
#define AUDIO_CTRL_IF               0x02
#define AUDIO_OUT_IF                0x03
#define AUDIO_IN_IF                 0x04
#define AUDIO_TOTAL_IF_NUM          0x03

/** @defgroup USB_DESC_Exported_Defines
  * @{
  */

/**
  * @}
  */ 

/** @defgroup USBD_DESC_Exported_TypesDefinitions
  * @{
  */
/**
  * @}
  */ 

/** @defgroup USBD_DESC_Exported_Macros
  * @{
  */ 
/**
  * @}
  */ 

/** @defgroup USBD_DESC_Exported_Variables
  * @{
  */ 
extern USBD_DescriptorsTypeDef FS_Desc;
/**
  * @}
  */ 

/** @defgroup USBD_DESC_Exported_FunctionsPrototype
  * @{
  */ 
  
/**
  * @}
  */ 
#ifdef __cplusplus
}
#endif

#endif /* __USBD_DESC_H */

/**
  * @}
  */ 

/**
* @}
*/ 
/************************ 意法半导体 (C) 版权所有 *****文件结束****/
