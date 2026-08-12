/**
  ******************************************************************************
  * @file           : usbd_audio_if.h
 * @brief          : usbd_audio_if 文件的头文件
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
#ifndef __USBD_AUDIO_IF_H
#define __USBD_AUDIO_IF_H

#ifdef __cplusplus
 extern "C" {
#endif

/* 头文件 ------------------------------------------------------------------*/
#include "usbd_audio_cdc_comp.h"
/* USER CODE BEGIN INCLUDE */
#include "audio_driver.h"
/* USER CODE END INCLUDE */

/** @addtogroup STM32_USB_OTG_DEVICE_LIBRARY
  * @{
  */
  
/** @defgroup USBD_AUDIO_IF
 * @brief 头文件 
  * @{
  */ 

/** @defgroup USBD_AUDIO_IF_Exported_Defines
  * @{
  */ 
/* USER CODE BEGIN EXPORTED_DEFINES */
/* USER CODE END  EXPORTED_DEFINES */

/**
  * @}
  */ 

/** @defgroup USBD_AUDIO_IF_Exported_Types
  * @{
  */  
/* USER CODE BEGIN EXPORTED_TYPES */
/* USER CODE END EXPORTED_TYPES */

/**
  * @}
  */ 

/** @defgroup USBD_AUDIO_IF_Exported_Macros
  * @{
  */ 
/* USER CODE BEGIN EXPORTED_MACRO */
/* USER CODE END EXPORTED_MACRO */

/**
  * @}
  */ 

/** @defgroup USBD_AUDIO_IF_Exported_Variables
  * @{
  */ 
  extern USBD_AUDIO_ItfTypeDef  USBD_AUDIO_fops_FS;

/* USER CODE BEGIN EXPORTED_VARIABLES */
/* USER CODE END EXPORTED_VARIABLES */

/**
  * @}
  */ 

/** @defgroup USBD_AUDIO_IF_Exported_FunctionsPrototype
  * @{
  */ 
/**
 * @brief  处理 DMA 全传输完成事件。
 * @param  无
 * @retval 无
 */
  void TransferComplete_CallBack_FS(void);

/**
 * @brief  处理 DMA 半传输完成事件。
 * @param  无
 * @retval 无
 */
  void HalfTransfer_CallBack_FS(void);

/* USER CODE BEGIN EXPORTED_FUNCTIONS */
/**
 * @brief  向 USB 音频输出缓冲区写入一个采样。
 * @param  sample 要写入的音频采样值
 * @retval 无
 */
  extern void UsbdAudio_PutSample(int16_t sample);
/**
 * @brief  将音频采样数据填充到发送缓冲区。
 * @param  buffer 指向待填充音频采样缓冲区的指针
 * @param  len    要填充的立体声采样数量
 * @retval 无
 */
  void UsbdAudio_FillTxBuffer(AudioSample_t *buffer, uint32_t len);
/* USER CODE END EXPORTED_FUNCTIONS */
/**
  * @}
  */ 

/**
  * @}
  */ 

/**
  * @}
  */ 
  
#ifdef __cplusplus
}
#endif

#endif /* __USBD_AUDIO_IF_H */

/************************ 意法半导体 (C) 版权所有 *****文件结束****/
