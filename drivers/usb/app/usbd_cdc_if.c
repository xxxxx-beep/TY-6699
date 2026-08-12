/**
  ******************************************************************************
  * @file           : usbd_cdc_if.c
 * @brief          : USB CDC 接口层实现文件。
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
#include "usbd_cdc_if.h"
#include "cat_driver.h"
#include "usb_device.h"
#include "usbd_composite.h"
#include "usbd_composite_desc.h"

/* USER CODE BEGIN INCLUDE */
/* USER CODE END INCLUDE */

/** @addtogroup STM32_USB_OTG_DEVICE_LIBRARY
  * @{
  */

/** @defgroup USBD_CDC 
 * @brief USB 设备核心模块
  * @{
  */ 

/** @defgroup USBD_CDC_Private_TypesDefinitions
  * @{
  */ 
/* USER CODE BEGIN PRIVATE_TYPES */
/* USER CODE END PRIVATE_TYPES */ 
/**
  * @}
  */ 

/** @defgroup USBD_CDC_Private_Defines
  * @{
  */ 
/* USER CODE BEGIN PRIVATE_DEFINES */
/* Define the sizes of the CDC receive and transmit buffers. */
/* These macros may be redefined or removed as needed. */
#define APP_RX_DATA_SIZE  64
#define APP_TX_DATA_SIZE  2048
/* USER CODE END PRIVATE_DEFINES */
/**
  * @}
  */ 
/** @defgroup USBD_CDC_Private_Macros
  * @{
  */ 
/* USER CODE BEGIN PRIVATE_MACRO */
/* USER CODE END PRIVATE_MACRO */

/**
  * @}
  */ 
  
/** @defgroup USBD_CDC_Private_Variables
  * @{
  */


/* Create the receive and transmit buffers. */
/* These macros may be redefined or removed as needed. */
/* Buffer holding data received through USB. */
uint8_t UserRxBufferFS[APP_RX_DATA_SIZE];

/* Buffer holding data transmitted through USB CDC. */
uint8_t UserTxBufferFS   [APP_TX_DATA_SIZE];

uint32_t CDC_Tx_PtrIn  = 0;
uint32_t CDC_Tx_PtrOut = 0;
uint32_t CDC_Tx_Length  = 0;

uint8_t  CDC_Tx_State = 0;

typedef struct
{
    uint32_t speed;
    uint8_t stop;
    uint8_t parity;
    uint8_t bits;
} CdvVcp_LineCoding_t;

static CdvVcp_LineCoding_t CDC_Linecoding =
{
        // 9600 baud, 8 data bits, no parity
        .speed = 9600,
        .stop  = 0, // 1 stop bit
        .bits  = 8, // 8 data bits
        .parity = 0, // No parity
};

/* USER CODE BEGIN PRIVATE_VARIABLES */
/* USER CODE END PRIVATE_VARIABLES */

/**
  * @}
  */ 
  
/** @defgroup USBD_CDC_IF_Exported_Variables
  * @{
  */ 
  __IO CdcVcp_CtrlLines_t  cdcvcp_ctrllines;
/* USER CODE BEGIN EXPORTED_VARIABLES */
/* USER CODE END EXPORTED_VARIABLES */

/**
  * @}
  */ 
  
/** @defgroup USBD_CDC_Private_FunctionPrototypes
  * @{
  */
/**
 * @brief  在 FS USB IP 上初始化 CDC 媒体底层。
 * @return 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t CDC_Init_FS     (void);
/**
 * @brief  反初始化 CDC 媒体底层。
 * @return 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t CDC_DeInit_FS   (void);
/**
 * @brief  处理 CDC 类请求。
 * @param  cmd    命令码
 * @param  pbuf   包含命令数据（请求参数）的缓冲区
 * @param  length 要发送的数据量（字节）
 * @return 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t CDC_Control_FS  (uint8_t cmd, uint8_t* pbuf, uint16_t length);
/**
 * @brief  处理通过 USB OUT 端点接收的数据并通过 CDC 接口转发。
 * @param  pbuf 指向接收数据缓冲区的指针
 * @param  Len  指向接收数据长度（字节）的指针
 * @return 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t CDC_Receive_FS  (uint8_t* pbuf, uint32_t *Len);
/**
 * @brief  处理 USB 帧起始 (SOF) 事件，周期性触发 IN 管道数据发送。
 * @param  pdev USB 设备句柄
 * @return 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t  CDC_SOF (USBD_HandleTypeDef *pdev);
/**
 * @brief  处理 IN 端点数据发送完成事件。
 * @param  pdev USB 设备句柄
 * @return CDC 发送状态
 */
static int8_t  CDC_DataIn (USBD_HandleTypeDef *pdev);

/* USER CODE BEGIN PRIVATE_FUNCTIONS_DECLARATION */
/* USER CODE END PRIVATE_FUNCTIONS_DECLARATION */

/**
  * @}
  */ 
  
USBD_CDC_ItfTypeDef USBD_Interface_fops_FS = 
{
  CDC_Init_FS,
  CDC_DeInit_FS,
  CDC_Control_FS,  
  CDC_Receive_FS,
  CDC_SOF,
  CDC_DataIn
};




/* 私有函数 ---------------------------------------------------------*/
/**
 * @brief  CDC_Init_FS
 *         在 FS USB IP 上初始化 CDC 媒体底层
 * @param  无
 * @retval 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t CDC_Init_FS(void)
{ 
  /* USER CODE BEGIN 3 */ 
  /* 设置应用缓冲区 */
  USBD_CDC_SetTxBuffer(&hUsbDeviceFS, UserTxBufferFS, 0);
  USBD_CDC_SetRxBuffer(&hUsbDeviceFS, UserRxBufferFS);
  return (USBD_OK);
  /* USER CODE END 3 */ 
}

/**
 * @brief  CDC_DeInit_FS
 *         反初始化 CDC 媒体底层
 * @param  无
 * @retval 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t CDC_DeInit_FS(void)
{
  /* USER CODE BEGIN 4 */ 
  return (USBD_OK);
  /* USER CODE END 4 */ 
}

/**
 * @brief  CDC_Control_FS
 *         处理 CDC 类请求
 * @param  cmd    命令码
 * @param  pbuf   包含命令数据（请求参数）的缓冲区
 * @param  length 要发送的数据量（字节）
 * @retval 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t CDC_Control_FS  (uint8_t cmd, uint8_t* pbuf, uint16_t length)
{ 
  /* USER CODE BEGIN 5 */
  switch (cmd)
  {
  case CDC_SEND_ENCAPSULATED_COMMAND:
 
    break;

  case CDC_GET_ENCAPSULATED_RESPONSE:
 
    break;

  case CDC_SET_COMM_FEATURE:
 
    break;

  case CDC_GET_COMM_FEATURE:

    break;

  case CDC_CLEAR_COMM_FEATURE:

    break;

  /*******************************************************************************/
  /* 线路编码 (Line Coding) 结构                                                */
  /*-----------------------------------------------------------------------------*/
  /* 偏移量 | 字段        | 大小 | 取值   | 说明                                 */
  /* 0      | dwDTERate   |   4  | 数值   |数据终端速率，单位为比特每秒*/
  /* 4      | bCharFormat |   1  | 数值   | 停止位                               */
  /*                                        0 - 1 个停止位                       */
  /*                                        1 - 1.5 个停止位                     */
  /*                                        2 - 2 个停止位                       */
  /* 5      | bParityType |  1   | 数值   | 校验位                               */
  /*                                        0 - 无校验                           */
  /*                                        1 - 奇校验                           */ 
  /*                                        2 - 偶校验                           */
  /*                                        3 - 标记 (Mark)                      */
  /*                                        4 - 空号 (Space)                     */
  /* 6      | bDataBits  |   1   | 数值 数据位（5、6、7、8 或 16）。             */
  /*******************************************************************************/
  case CDC_SET_LINE_CODING:
      // Copy only the requested line coding. It is not currently used,
      //      but is retained so the host can query the current coding
      //      and receive a valid response.
	memcpy(&CDC_Linecoding,pbuf,sizeof(CDC_Linecoding));
    break;
  case CDC_GET_LINE_CODING:     
    memcpy(pbuf,&CDC_Linecoding,length);
    break;

  case CDC_SET_CONTROL_LINE_STATE:
  {
      // The received wValue is passed in the buffer.
      uint16_t wValue = *(uint16_t*)&(pbuf[0]);
      cdcvcp_ctrllines.dtr = (wValue & 0x01)?1:0;
      cdcvcp_ctrllines.rts = (wValue & 0x02)?1:0;
      break;
  }

    break;

  case CDC_SEND_BREAK:
    break;    
    
  default:
    break;
  }

  return (USBD_OK);
  /* USER CODE END 5 */
}

/**
 * @brief  CDC_Receive_FS
 *         通过 USB OUT 端点接收的数据经此函数
 *         通过 CDC 接口转发。
 *
 *         @note
 *         在退出本函数之前，该函数会阻塞 USB 端点上
 *         任何 OUT 数据包的接收。如果在 CDC 接口上的传输
 *         完成之前退出本函数（例如使用 DMA 控制器），
 *         将会导致在之前的数据尚未发送完毕时就接收到更多数据。
 *
 * @param  Buf 待接收数据的缓冲区
 * @param  Len 接收到的数据长度（字节）
 * @retval 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t CDC_Receive_FS (uint8_t* Buf, uint32_t *Len)
{
  /* USER CODE BEGIN 6 */
    for (uint32_t i = 0; i < *Len; i++)
    {
        CatDriver_InterfaceBufferAddData(Buf[i]);
    }

  USBD_CDC_SetRxBuffer(&hUsbDeviceFS, &Buf[0]);
  USBD_CDC_ReceivePacket(&hUsbDeviceFS);
  return (USBD_OK);
  /* USER CODE END 6 */ 
}

/**
 * @brief  CDC_Transmit_FS
 *         经此函数将待发送数据通过 CDC 接口
 *         从 USB IN 端点发送出去。
 *         @note
 *
 *
 * @param  Buf 待发送数据的缓冲区
 * @param  Len 要发送的数据长度（字节）
 * @retval 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL 或 USBD_BUSY
 */
uint8_t CDC_Transmit_FS(uint8_t* Buf, uint16_t Len)
{
  uint8_t result = USBD_OK;
  /* USER CODE BEGIN 7 */ 
  uint32_t tx_counter = 0;

  while (tx_counter < Len)
  {
      UserTxBufferFS[CDC_Tx_PtrIn] = *(Buf+tx_counter);

      CDC_Tx_PtrIn++;

      /* 避免缓冲区溢出 */
      if (CDC_Tx_PtrIn >= APP_TX_DATA_SIZE)
      {
          CDC_Tx_PtrIn = 0;
      }

      tx_counter++;
  }
  /* USER CODE END 7 */ 
  return result;
}

/* USER CODE BEGIN PRIVATE_FUNCTIONS_IMPLEMENTATION */
/* USER CODE END PRIVATE_FUNCTIONS_IMPLEMENTATION */

/**
  * @}
  */ 

/**
  * @}
  */ 

/************************ 意法半导体 (C) 版权所有 *****文件结束****/


/**
 * @brief  发起 CDC 数据发送，设置发送缓冲区并在 IN 端点上启动数据包发送。
 * @param  pdev USB 设备句柄
 */
static void CDC_InitiateTransmit(USBD_HandleTypeDef *pdev)
{
    uint16_t USB_Tx_ptr;
    uint16_t USB_Tx_length;

    if (CDC_Tx_Length > CDC_DATA_FS_IN_PACKET_SIZE)
    {
        USB_Tx_ptr = CDC_Tx_PtrOut;
        USB_Tx_length = CDC_DATA_FS_IN_PACKET_SIZE;

        CDC_Tx_PtrOut += CDC_DATA_FS_IN_PACKET_SIZE;
        CDC_Tx_Length -= CDC_DATA_FS_IN_PACKET_SIZE;
    }
    else
    {
        USB_Tx_ptr = CDC_Tx_PtrOut;
        USB_Tx_length = CDC_Tx_Length;

        CDC_Tx_PtrOut += CDC_Tx_Length;
        CDC_Tx_Length = 0;
    }

    CDC_Tx_State = 1;

    USBD_CDC_SetTxBuffer(pdev,
            &UserTxBufferFS[USB_Tx_ptr],
            USB_Tx_length);
    /* 准备将在 IN 端点上发送的可用数据缓冲区 */
    USBD_CDC_TransmitPacket(pdev);

}

/**
 * @brief  CDC_Handle_USBAsynchXfer
 *         向 USB 发送数据
 * @param  pdev 设备实例句柄
 * @retval 无
 */
static void CDC_Handle_USBAsynchXfer (USBD_HandleTypeDef *pdev)
{

    if(CDC_Tx_State != 1)
    {

        if (CDC_Tx_PtrOut == APP_TX_DATA_SIZE)
        {
            CDC_Tx_PtrOut = 0;
        }

        if(CDC_Tx_PtrOut == CDC_Tx_PtrIn)
        {
            CDC_Tx_Length = 0;
            CDC_Tx_State = 0;
        }
        else
        {
            if(CDC_Tx_PtrOut > CDC_Tx_PtrIn) /* 缓冲区回绕 */
            {
                CDC_Tx_Length = APP_TX_DATA_SIZE - CDC_Tx_PtrOut;

            }
            else
            {
                CDC_Tx_Length = CDC_Tx_PtrIn - CDC_Tx_PtrOut;

            }
            CDC_InitiateTransmit(pdev);
        }
    }
}

/**
 * @brief  处理 IN 端点数据发送完成事件，若有剩余数据则继续发起发送。
 * @param  pdev USB 设备句柄
 * @return CDC 发送状态
 */
static int8_t  CDC_DataIn (USBD_HandleTypeDef *pdev)
{
    if (CDC_Tx_State == 1)
    {
        if (CDC_Tx_Length == 0)
        {
            CDC_Tx_State = 0;
        }
        else
        {
            CDC_InitiateTransmit(pdev);
        }
    }

    return CDC_Tx_State;
}

/**
 * @brief  处理 USB 帧起始 (SOF) 事件，周期性检查并发送待发数据。
 * @param  pdev USB 设备句柄
 * @return 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t  CDC_SOF (USBD_HandleTypeDef *pdev)
{
    static uint32_t FrameCount = 0;

    if (FrameCount++ == 2) // Execute once every two frames
    {
        /* 复位帧计数器 */
        FrameCount = 0;

        /* 检查待通过 IN 管道发送的数据 */
        CDC_Handle_USBAsynchXfer(pdev);
    }

    return USBD_OK;
}
