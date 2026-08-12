/**
  ******************************************************************************
  * @file    usbd_audio.c
  * @author  MCD Application Team
  * @version V2.4.2
  * @date    11-December-2015
  * @brief   本文件提供音频核心功能。
  *
  * @verbatim
  *      
  *          ===================================================================      
  *                                音频类说明
  *           此驱动程序遵循《USB 设备类定义：音频设备 V1.0（1998 年 3 月 18 日）》实现音频类 1.0。
  *           本驱动程序实现规范中的以下方面：
  *             - 设备描述符管理
  *             - 配置描述符管理
  *             - 标准 AC 接口描述符管理
  *             - 1 个音频流接口（单声道、PCM、立体声模式）
  *             - 1 个音频流端点
  *             - 1 个音频终端输入（1 个通道）
  *             - 音频类专用 AC 接口
  *             - 音频类专用 AS 接口
  *             - 音频控制请求：仅支持 SET_CUR 和 GET_CUR 请求（用于静音）
  *             - 音频特性单元（仅支持静音控制）
  *             - 音频同步类型：异步
  *             - 单一固定音频采样率（可在 usbd_conf.h 文件中配置）
  *          当前音频类版本支持以下音频特性：
  *             - 脉冲编码调制（PCM）格式
  *             - 采样率：48KHz。
  *             - 位分辨率：16
  *             - 通道数：2
  *             - 不支持音量控制
  *             - 支持静音/取消静音
  *             - 异步端点
  *          
  * @note     在高速模式下使用 DMA 时，事务处理过程中涉及 DMA 的所有变量和数据结构
  *           都应按 32 位对齐。
  *           
  *      
  *  @endverbatim
  *
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; COPYRIGHT 2015 STMicroelectronics</center></h2>
  *
  * Licensed under MCD-ST Liberty SW License Agreement V2, (the "License");
  * You may not use this file except in compliance with the License.
  * You may obtain a copy of the License at:
  *
  *        http://www.st.com/software_license_agreement_liberty_v2
  *
  * Unless required by applicable law or agreed to in writing, software 
  * distributed under the License is distributed on an "AS IS" BASIS, 
  * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
  * See the License for the specific language governing permissions and
  * limitations under the License.
  *
  ******************************************************************************
  */ 

/* Includes ------------------------------------------------------------------*/
#include "usbd_desc.h"
#include "usbd_audio_cdc_comp.h"
#include "usbd_ctlreq.h"
#include "uhsdr_board.h"


/** @addtogroup STM32_USB_DEVICE_LIBRARY
  * @{
  */


/** @defgroup USBD_AUDIO 
  * @brief usbd 核心模块
  * @{
  */ 

/** @defgroup USBD_AUDIO_Private_TypesDefinitions
  * @{
  */ 
/**
  * @}
  */ 


/** @defgroup USBD_AUDIO_Private_Defines
  * @{
  */ 

/**
  * @}
  */ 


/** @defgroup USBD_AUDIO_Private_Macros
  * @{
  */ 

                                         
/**
  * @}
  */ 




/** @defgroup USBD_AUDIO_Private_FunctionPrototypes
  * @{
  */


#define AUDIO_CONTROL_MUTE                            0x0001
#define AUDIO_CONTROL_VOLUME                          0x0002

#define AUDIO_FORMAT_TYPE_I                           0x01
#define AUDIO_FORMAT_TYPE_III                         0x03

#define USB_ENDPOINT_TYPE_ISOCHRONOUS                 0x01
#define AUDIO_ENDPOINT_GENERAL                        0x01

#define AUDIO_REQ_GET_CUR                             0x81
#define AUDIO_REQ_GET_MIN                             0x82
#define AUDIO_REQ_GET_MAX                             0x83
#define AUDIO_REQ_GET_RES                             0x84


// mcHF USB配置如下

/* 音频频率 * 数据大小（2字节）* 通道数（立体声：2） */
#define MCHF_AUDIO_OUT_PACKET                              (uint32_t)(((USBD_AUDIO_FREQ * USBD_AUDIO_OUT_CHANNELS * 2) /1000))


#define AUDIO_OUT_EP                0x02
#define AUDIO_IN_EP                 0x83
#define AUDIO_CTRL_IF               0x02
#define AUDIO_OUT_IF                0x03
#define AUDIO_IN_IF                 0x04
#define AUDIO_TOTAL_IF_NUM          0x03



#define OUT_PACKET_NUM                                   4
/* 音频传输缓冲区的总大小 */
#define TOTAL_OUT_BUF_SIZE                           ((uint32_t)(AUDIO_OUT_PACKET * OUT_PACKET_NUM))


uint8_t  IsocOutBuff [TOTAL_OUT_BUF_SIZE * 2];
uint8_t* IsocOutWrPtr = IsocOutBuff;
uint8_t* IsocOutRdPtr = IsocOutBuff;

/**
 * @brief 推进输出环形缓冲区并处理一个接收的数据包。
 * @param pdev USB 设备实例。
 * @param haudio 音频类状态。
 * @param ops 音频接口回调。
 */
static void audio_out_packet(USBD_HandleTypeDef* pdev, USBD_AUDIO_HandleTypeDef   *haudio, USBD_AUDIO_ItfTypeDef *ops)
{
    /* 初始化期间已准备好第一个缓冲区段。数据包现已到达，将其传递到下一层。 */
    /* 环形缓冲区使用 OUT_PACKET_NUM + 1 个逻辑槽位，并为安全起见分配两倍 OUT_PACKET_NUM 个槽位。 */
    /* 所有可用缓冲区均已消耗时，停止播放 */
    if (IsocOutWrPtr >= (IsocOutBuff + (AUDIO_OUT_PACKET * OUT_PACKET_NUM)))
    {
        /* 所有缓冲区已满：回绕 */
        IsocOutWrPtr = IsocOutBuff;
    }
    else
    {
        /* 增加缓冲区指针 */
        IsocOutWrPtr += AUDIO_OUT_PACKET;
    }

    /* 切换帧索引 */
    /*
    ((USB_OTG_CORE_HANDLE*)pdev)->dev.out_ep[epnum].even_odd_frame =
        (((USB_OTG_CORE_HANDLE*)pdev)->dev.out_ep[epnum].even_odd_frame)? 0:1;

*/
    /* 准备输出端点以接收下一个音频数据包 */
   USBD_LL_PrepareReceive(pdev,
                     AUDIO_OUT_EP,
                     (uint8_t*)(IsocOutWrPtr),
                     AUDIO_OUT_PACKET);

    if (haudio->PlayFlag)
    {
        haudio->PlayFlag = 5;
        /* 开始播放接收的数据包 */
        ops->AudioCmd(IsocOutRdPtr,
                AUDIO_OUT_PACKET,
                AUDIO_CMD_PLAY);

        /* 增加缓冲区指针；所有缓冲区已满时回绕 */
        if (IsocOutRdPtr >= (IsocOutBuff + (AUDIO_OUT_PACKET * OUT_PACKET_NUM)))
        {
            /* 回绕到缓冲区起始位置 */
            IsocOutRdPtr = IsocOutBuff;
        }
        else
        {
            /* 增加到下一个子缓冲区 */
            IsocOutRdPtr += AUDIO_OUT_PACKET;
        }
    }

    /* 增加缓冲区指针；所有缓冲区已满时回绕 */

    /* 仅当缓冲区达到一半容量时触发流启动 */
    if (haudio->PlayFlag == 0)
    {
        if (IsocOutWrPtr >= (IsocOutBuff + ((AUDIO_OUT_PACKET * OUT_PACKET_NUM) / 2)))
        {
            /* 启用流启动 */
            haudio->PlayFlag = 5;
        }
    }
}

/**
 * @brief 准备输出流，并在倒计时结束时停止播放。
 * @param pdev USB 设备实例。
 * @param haudio 音频类状态。
 * @param ops 音频接口回调。
 */
static void audio_out_packet_prepare(USBD_HandleTypeDef* pdev, USBD_AUDIO_HandleTypeDef   *haudio, USBD_AUDIO_ItfTypeDef *ops)
{
    if (haudio->PlayFlag)
    {
        haudio->PlayFlag--;
        if (haudio->PlayFlag == 0)
        {
            /* 暂停音频流 */
            ops->AudioCmd(IsocOutBuff,   /* 样本缓冲区指针 */
                    AUDIO_OUT_PACKET,          /* 以字节计的样本数 */
                    AUDIO_CMD_PAUSE);          /* 要处理的命令 */

            /* 停止进入播放循环 */
            haudio->PlayFlag = 0;

            /* 重置缓冲区指针 */
            IsocOutRdPtr = IsocOutBuff;
            IsocOutWrPtr = IsocOutBuff;
        }
    }
}




// 本地内容
#define USB_AUDIO_IN_NUM_BUF 8
#define USB_AUDIO_IN_PKT_SIZE   (AUDIO_IN_PACKET/2)
// 以样本计而非以字节计的大小
#define USB_AUDIO_IN_BUF_SIZE (USB_AUDIO_IN_NUM_BUF * USB_AUDIO_IN_PKT_SIZE)



static int16_t Silence[USB_AUDIO_IN_PKT_SIZE];

typedef struct {
    int16_t  buffer[USB_AUDIO_IN_BUF_SIZE]; // 用于存放接收端滤波后的 PCM 数据。
    uint16_t buffer_tail;
    uint16_t buffer_head;
    uint16_t buffer_overflow;
} audio_buffer_t;

static volatile audio_buffer_t in;

/**
 * @brief 向输入环形缓冲区追加一个 PCM 样本。
 * @param sample PCM sample to append.
 */
void UsbdAudio_PutSample(int16_t sample)
{
    in.buffer[in.buffer_head] = sample;
    in.buffer_head=  (in.buffer_head + 1) %USB_AUDIO_IN_BUF_SIZE;
    // 检查输入缓冲区是否已满。
    if (in.buffer_head == in.buffer_tail)
    {
        // 丢弃数据可能导致轻微失真；正常情况下不应发生。
        in.buffer_overflow++;
    }
}

/**
 * @brief 返回下一个完整的 PCM 输入数据包（如果可用）。
 * @return Pointer to a packet, or NULL when insufficient samples are buffered.
 */
volatile int16_t* audio_in_buffer_next_pkt()
{
    int16_t *retval;
    uint16_t room;
    uint16_t temp_head = in.buffer_head;
    room = ((((temp_head < in.buffer_tail)?USB_AUDIO_IN_BUF_SIZE:0) + temp_head) - in.buffer_tail);
    if (room >= USB_AUDIO_IN_PKT_SIZE)
    {
        retval = (int16_t*)&in.buffer[in.buffer_tail];
    }
    else
    {
        retval = NULL;
    }
    return retval;
}
/**
 * @brief 从环形缓冲区释放一个输入数据包。
 * @param ptr Packet previously returned by audio_in_buffer_next_pkt().
 */
void audio_in_buffer_pop_pkt(int16_t* ptr)
{
    if (ptr)
    {
        // 数据可用且数据包已消费；释放其空间。
        in.buffer_tail = (in.buffer_tail+USB_AUDIO_IN_PKT_SIZE)%USB_AUDIO_IN_BUF_SIZE;
    }
}

/**
 * @brief 使用 PCM 数据或静音填充 USB 输入端点 FIFO。
 * @param pdev USB 设备实例。
 */
static void audio_in_fill_ep_fifo(void *pdev)
  {
      uint8_t *pkt = (uint8_t*)audio_in_buffer_next_pkt();
      static uint16_t fill_buffer = (USB_AUDIO_IN_NUM_BUF/2) + 1;

      if (fill_buffer == 0 && pkt)
      {
          USBD_LL_Transmit(pdev,AUDIO_IN_EP, pkt, AUDIO_IN_PACKET);
          audio_in_buffer_pop_pkt((int16_t*)pkt);
      }
      else
      {
          if (fill_buffer == 0)
          {
              fill_buffer = USB_AUDIO_IN_NUM_BUF/2 + 1;
          }
          fill_buffer--;
          // 输入缓冲区数据不足时发送静音。
          USBD_LL_Transmit(pdev,AUDIO_IN_EP, (uint8_t*)Silence, AUDIO_IN_PACKET);
      }
  }

UsbAudioUnit usbUnits[UnitMax] =
{
    {
        .cs  = AUDIO_CONTROL_VOLUME,
        .cn  = AUDIO_OUT_STREAMING_CTRL,
        .min = -31 * 0x100,
        .max = 0 * 0x100,
        .res = 0x100,
        .cur = -16* 0x100,
        .ptr = &ts.tx_gain[TX_AUDIO_DIG]
    },
    {
        .cs  = AUDIO_CONTROL_VOLUME,
        .cn  = AUDIO_IN_STREAMING_CTRL,
        .min = -31 * 0x100,
        .max = 0 * 0x100,
        .res = 0x100,
        .cur = -16* 0x100,
        .ptr = &ts.rx_gain[RX_AUDIO_DIG].value
    }

};


static uint8_t  USBD_AUDIO_Init (USBD_HandleTypeDef *pdev, 
                               uint8_t cfgidx);

static uint8_t  USBD_AUDIO_DeInit (USBD_HandleTypeDef *pdev, 
                                 uint8_t cfgidx);

static uint8_t  USBD_AUDIO_Setup (USBD_HandleTypeDef *pdev, 
                                USBD_SetupReqTypedef *req);

static uint8_t  *USBD_AUDIO_GetCfgDesc (uint16_t *length);

static uint8_t  *USBD_AUDIO_GetDeviceQualifierDesc (uint16_t *length);

static uint8_t  USBD_AUDIO_DataIn (USBD_HandleTypeDef *pdev, uint8_t epnum);

static uint8_t  USBD_AUDIO_DataOut (USBD_HandleTypeDef *pdev, uint8_t epnum);

static uint8_t  USBD_AUDIO_EP0_RxReady (USBD_HandleTypeDef *pdev);

static uint8_t  USBD_AUDIO_EP0_TxReady (USBD_HandleTypeDef *pdev);

static uint8_t  USBD_AUDIO_SOF (USBD_HandleTypeDef *pdev);

static uint8_t  USBD_AUDIO_IsoINIncomplete (USBD_HandleTypeDef *pdev, uint8_t epnum);

static uint8_t  USBD_AUDIO_IsoOutIncomplete (USBD_HandleTypeDef *pdev, uint8_t epnum);

static void AUDIO_REQ_GetCurrent(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req);

static void AUDIO_REQ_SetCurrent(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req);

/**
  * @}
  */ 

/** @defgroup USBD_AUDIO_Private_Variables
  * @{
  */ 

USBD_ClassTypeDef  USBD_AUDIO = 
{
  USBD_AUDIO_Init,
  USBD_AUDIO_DeInit,
  USBD_AUDIO_Setup,
  USBD_AUDIO_EP0_TxReady,  
  USBD_AUDIO_EP0_RxReady,
  USBD_AUDIO_DataIn,
  USBD_AUDIO_DataOut,
  USBD_AUDIO_SOF,
  USBD_AUDIO_IsoINIncomplete,
  USBD_AUDIO_IsoOutIncomplete,      
  USBD_AUDIO_GetCfgDesc,
  USBD_AUDIO_GetCfgDesc, 
  USBD_AUDIO_GetCfgDesc,
  USBD_AUDIO_GetDeviceQualifierDesc,
};

/* USB 标准设备描述符 */
__ALIGN_BEGIN static uint8_t USBD_AUDIO_DeviceQualifierDesc[USB_LEN_DEV_QUALIFIER_DESC] __ALIGN_END=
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

/** @defgroup USBD_AUDIO_Private_Functions
  * @{
  */ 

/**
  * @brief  USBD_AUDIO_Init
  *         Initialize the AUDIO interface
  * @param  pdev: device instance
  * @param  cfgidx: Configuration index
  * @retval status
  */


static uint8_t  USBD_AUDIO_Init (USBD_HandleTypeDef *pdev, 
                               uint8_t cfgidx)
{
  USBD_AUDIO_HandleTypeDef   *haudio;
  
  /* 打开 OUT 端点 */
  USBD_LL_OpenEP(pdev,
                 AUDIO_OUT_EP,
                 USBD_EP_TYPE_ISOC,
                 AUDIO_OUT_PACKET);

  /* 打开 IN 端点 */
  USBD_LL_OpenEP(pdev,
              AUDIO_IN_EP,
              USBD_EP_TYPE_ISOC,
              AUDIO_IN_PACKET);

  
  /* 分配音频结构 */
  pdev->pClassData = USBD_malloc(sizeof (USBD_AUDIO_HandleTypeDef));
  
  if(pdev->pClassData == NULL)
  {
    return USBD_FAIL; 
  }
  else
  {
    haudio = (USBD_AUDIO_HandleTypeDef*) pdev->pClassData;
    memset(haudio,0,sizeof(USBD_AUDIO_HandleTypeDef));
#if 0
    haudio->offset = AUDIO_OFFSET_UNKNOWN;
    haudio->wr_ptr = 0; 
    haudio->rd_ptr = 0;  
    haudio->rd_enable = 0;
#endif
    /* 初始化音频输出硬件层 */
    if (((USBD_AUDIO_ItfTypeDef *)pdev->pUserData)->Init(USBD_AUDIO_FREQ, AUDIO_DEFAULT_VOLUME, 0) != USBD_OK)
    {
      return USBD_FAIL;
    }
    
    /* 准备输出端点以接收第一个数据包 */ 
    USBD_LL_PrepareReceive(pdev,
                           AUDIO_OUT_EP,
                           IsocOutBuff,
                           AUDIO_OUT_PACKET);      
  }
  return USBD_OK;
}

/**
  * @brief  USBD_AUDIO_Init
  *         反初始化音频层
  * @param  pdev: device instance
  * @param  cfgidx: Configuration index
  * @retval status
  */
static uint8_t  USBD_AUDIO_DeInit (USBD_HandleTypeDef *pdev, 
                                 uint8_t cfgidx)
{
  
  /* 打开 OUT 端点 */
  USBD_LL_CloseEP(pdev,
              AUDIO_OUT_EP);

  /* 打开 OUT 端点 */
  USBD_LL_CloseEP(pdev,
              AUDIO_IN_EP);

  /* 反初始化物理接口组件 */
  if(pdev->pClassData != NULL)
  {
   ((USBD_AUDIO_ItfTypeDef *)pdev->pUserData)->DeInit(0);
    USBD_free(pdev->pClassData);
    pdev->pClassData = NULL;
  }
  return USBD_OK;
}

/**
  * @brief  USBD_AUDIO_Setup
  *         处理音频专用请求
  * @param  pdev: instance
  * @param  req: usb requests
  * @retval status
  */
static uint8_t  USBD_AUDIO_Setup (USBD_HandleTypeDef *pdev, 
                                USBD_SetupReqTypedef *req)
{
  USBD_AUDIO_HandleTypeDef   *haudio;
  uint8_t ret = USBD_OK;
  haudio = (USBD_AUDIO_HandleTypeDef*)pdev->pClassData;
  
  switch (req->bmRequest & USB_REQ_TYPE_MASK)
  {
  case USB_REQ_TYPE_CLASS :
      switch (req->bRequest)
      {
      case AUDIO_REQ_GET_MIN:
      case AUDIO_REQ_GET_MAX:
      case AUDIO_REQ_GET_RES:
      case AUDIO_REQ_GET_CUR:
          AUDIO_REQ_GetCurrent(pdev, req);
          break;

      case AUDIO_REQ_SET_CUR:
          AUDIO_REQ_SetCurrent(pdev, req);
          break;

      default:
          USBD_CtlError (pdev, req);
          ret = USBD_FAIL;
      }
      break;

  case USB_REQ_TYPE_STANDARD:
    switch (req->bRequest)
    {
    case USB_REQ_GET_DESCRIPTOR:      
        // 由复合设备层处理
      break;
      
    case USB_REQ_GET_INTERFACE :
      USBD_CtlSendData (pdev,
                        (uint8_t *)&(haudio->alt_setting),
                        1);
      break;
      
    case USB_REQ_SET_INTERFACE :
      if ((uint8_t)(req->wIndex) <= USBD_MAX_NUM_INTERFACES)
      {
        haudio->alt_setting[req->wIndex] = (uint8_t)(req->wValue);

                if (haudio->alt_setting[AUDIO_IN_IF] == 1)
                {
                    if (!haudio->SendFlag)
                    {
                        haudio->SendFlag = 1;
                    }
                }
                else
                {
                    haudio->SendFlag = 0;
                    USBD_LL_FlushEP(pdev,AUDIO_IN_EP);
                }
      }
      else
      {
        /* 调用错误管理函数（命令将被否定确认 */
        USBD_CtlError (pdev, req);
      }
      break;      
      
    default:
      USBD_CtlError (pdev, req);
      ret = USBD_FAIL;     
    }
  }
  return ret;
}


/**
  * @brief  USBD_AUDIO_GetCfgDesc 
  *         返回配置描述符
  * @param  speed : current device speed
  * @param  length : pointer data length
  * @retval pointer to descriptor buffer
  */
static uint8_t  *USBD_AUDIO_GetCfgDesc (uint16_t *length)
{
  *length = 0;
  return NULL;
}


/**
  * @brief  USBD_AUDIO_DataIn
  *         处理数据 IN 阶段
  * @param  pdev: device instance
  * @param  epnum: endpoint index
  * @retval status
  */
static uint8_t  USBD_AUDIO_DataIn (USBD_HandleTypeDef *pdev, 
        uint8_t epnum)
{
    uint8_t retval = USBD_OK;
    if (epnum == (AUDIO_IN_EP & 0x7f))
    {
        USBD_LL_FlushEP(pdev,AUDIO_IN_EP); // 非常重要！！！
        audio_in_fill_ep_fifo(pdev);
    }
    return retval;
}

/**
  * @brief  USBD_AUDIO_EP0_RxReady
  *         处理 EP0 接收就绪事件
  * @param  pdev: device instance
  * @retval status
  */
static uint8_t  USBD_AUDIO_EP0_RxReady (USBD_HandleTypeDef *pdev)
{
  uint8_t retval = USBD_OK;

  USBD_AUDIO_HandleTypeDef   *haudio;
  haudio = (USBD_AUDIO_HandleTypeDef*)pdev->pClassData;
  
  if (haudio->control.cmd == AUDIO_REQ_SET_CUR)
  {/* In this driver, to simplify code, only SET_CUR request is managed */

    if (haudio->control.unit == AUDIO_OUT_STREAMING_CTRL)
    {
      // ((USBD_AUDIO_ItfTypeDef *)pdev->pUserData)->MuteCtl(haudio->control.data[0]);
      int16_t val = (int16_t)((uint16_t)haudio->control.data[0] | ((uint16_t)haudio->control.data[1])<<8) ;
      retval =((USBD_AUDIO_ItfTypeDef *)pdev->pUserData)->VolumeCtl((val/0x100)+31);
      usbUnits[UnitVolumeTX].cur = val;

      haudio->control.cmd = 0;
      haudio->control.len = 0;
    }
    else
    {
        // ((USBD_AUDIO_ItfTypeDef *)pdev->pUserData)->MuteCtl(haudio->control.data[0]);
        int16_t val = (int16_t)((uint16_t)haudio->control.data[0] | ((uint16_t)haudio->control.data[1])<<8) ;
        retval =((USBD_AUDIO_ItfTypeDef *)pdev->pUserData)->InVolumeCtl((val/0x100)+31);
        usbUnits[UnitVolumeTX].cur = val;

        haudio->control.cmd = 0;
        haudio->control.len = 0;
    }
  } 
  return retval;
}
/**
  * @brief  USBD_AUDIO_EP0_TxReady
  *         处理 EP0 收发就绪事件
  * @param  pdev: device instance
  * @retval status
  */
static uint8_t  USBD_AUDIO_EP0_TxReady (USBD_HandleTypeDef *pdev)
{
  /* 仅处理OUT控制数据 */
  return USBD_OK;
}
/**
  * @brief  USBD_AUDIO_SOF
  *         处理 SOF 事件
  * @param  pdev: device instance
  * @retval status
  */
static uint8_t  USBD_AUDIO_SOF (USBD_HandleTypeDef *pdev)
{
    USBD_AUDIO_HandleTypeDef* haudio = (USBD_AUDIO_HandleTypeDef*) pdev->pClassData;

    if (haudio->SendFlag == 1)
    {
        USBD_LL_FlushEP(pdev,AUDIO_IN_EP);// 非常重要！！！
        audio_in_fill_ep_fifo(pdev);
        haudio->SendFlag = 2;
    }

    audio_out_packet_prepare(pdev, haudio, (USBD_AUDIO_ItfTypeDef *)pdev->pUserData);
    return USBD_OK;
}

#if 0
/**
  * @brief  USBD_AUDIO_SOF
  *         处理 SOF 事件
  * @param  pdev: device instance
  * @retval status
  */
void  USBD_AUDIO_Sync (USBD_HandleTypeDef *pdev, AUDIO_OffsetTypeDef offset)
{
  int8_t shift = 0;
  USBD_AUDIO_HandleTypeDef   *haudio;
  haudio = (USBD_AUDIO_HandleTypeDef*)pdev->pClassData;
  
  haudio->offset =  offset; 
  
  
  if(haudio->rd_enable == 1)
  {
    haudio->rd_ptr += AUDIO_TOTAL_BUF_SIZE/2;
    
    if (haudio->rd_ptr == AUDIO_TOTAL_BUF_SIZE)
    {
      /* roll back */
      haudio->rd_ptr = 0;
    }
  }
  
  if(haudio->rd_ptr > haudio->wr_ptr)
  {
    if((haudio->rd_ptr - haudio->wr_ptr) < AUDIO_OUT_PACKET)
    {
      shift = -4;
    }
    else if((haudio->rd_ptr - haudio->wr_ptr) > (AUDIO_TOTAL_BUF_SIZE - AUDIO_OUT_PACKET))
    {
      shift = 4;
    }    

  }
  else
  {
    if((haudio->wr_ptr - haudio->rd_ptr) < AUDIO_OUT_PACKET)
    {
      shift = 4;
    }
    else if((haudio->wr_ptr - haudio->rd_ptr) > (AUDIO_TOTAL_BUF_SIZE - AUDIO_OUT_PACKET))
    {
      shift = -4;
    }  
  }

  if(haudio->offset == AUDIO_OFFSET_FULL)
  {
    ((USBD_AUDIO_ItfTypeDef *)pdev->pUserData)->AudioCmd(&haudio->buffer[0],
                                                         AUDIO_TOTAL_BUF_SIZE/2 - shift,
                                                         AUDIO_CMD_PLAY); 
      haudio->offset = AUDIO_OFFSET_NONE;           
  }
}
#endif
/**
  * @brief  USBD_AUDIO_IsoINIncomplete
  *         处理 ISO IN 数据未完成事件
  * @param  pdev: device instance
  * @param  epnum: endpoint index
  * @retval status
  */
static uint8_t  USBD_AUDIO_IsoINIncomplete (USBD_HandleTypeDef *pdev, uint8_t epnum)
{

  return USBD_OK;
}
/**
  * @brief  USBD_AUDIO_IsoOutIncomplete
  *         处理 ISO OUT 数据未完成事件
  * @param  pdev: device instance
  * @param  epnum: endpoint index
  * @retval status
  */
static uint8_t  USBD_AUDIO_IsoOutIncomplete (USBD_HandleTypeDef *pdev, uint8_t epnum)
{

  return USBD_OK;
}
/**
  * @brief  USBD_AUDIO_DataOut
  *         处理数据 OUT 阶段
  * @param  pdev: device instance
  * @param  epnum: endpoint index
  * @retval status
  */
static uint8_t  USBD_AUDIO_DataOut (USBD_HandleTypeDef *pdev, 
                              uint8_t epnum)
{
  USBD_AUDIO_HandleTypeDef   *haudio;
  haudio = (USBD_AUDIO_HandleTypeDef*)pdev->pClassData;
  
  if (epnum == AUDIO_OUT_EP)
  {

    audio_out_packet(pdev, haudio, (USBD_AUDIO_ItfTypeDef *)pdev->pUserData);

#if 0
    /* 增加缓冲区指针；所有缓冲区已满时回绕 */

    haudio->wr_ptr += AUDIO_OUT_PACKET;
    
    if (haudio->wr_ptr == AUDIO_TOTAL_BUF_SIZE)
    {/* 所有缓冲区已满：回绕 */
      haudio->wr_ptr = 0;
      
      if(haudio->offset == AUDIO_OFFSET_UNKNOWN)
      {
        ((USBD_AUDIO_ItfTypeDef *)pdev->pUserData)->AudioCmd(&haudio->buffer[0],
                                                             AUDIO_TOTAL_BUF_SIZE/2,
                                                             AUDIO_CMD_START);
          haudio->offset = AUDIO_OFFSET_NONE;
      }
    }
    
    if(haudio->rd_enable == 0)
    {
      if (haudio->wr_ptr == (AUDIO_TOTAL_BUF_SIZE / 2))
      {
        haudio->rd_enable = 1; 
      }
    }
    
    /* 准备输出端点以接收下一个音频数据包 */
    USBD_LL_PrepareReceive(pdev,
                           AUDIO_OUT_EP,
                           &haudio->buffer[haudio->wr_ptr], 
                           AUDIO_OUT_PACKET);  
#endif
  }
  
  return USBD_OK;
}

/**
  * @brief  AUDIO_Req_GetCurrent
  *         处理 GET_CUR 音频控制请求。
  * @param  pdev: instance
  * @param  req: setup class request
  * @retval status
  */
static void AUDIO_REQ_GetCurrent(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req)
{  
  USBD_AUDIO_HandleTypeDef   *haudio;
  haudio = (USBD_AUDIO_HandleTypeDef*) pdev->pClassData;
  
  UsbAudioUnit *unit = &usbUnits[HIBYTE(req->wIndex) == AUDIO_OUT_STREAMING_CTRL?UnitVolumeTX:UnitVolumeRX];
  // 根据索引查找正确的单元

  memset(haudio->control.data, 0, 64);
  int16_t* word =(int16_t*) &haudio->control.data[0];

  switch(req->bRequest)
  {
  case AUDIO_REQ_GET_MIN:
      word[0] = unit->min;
      break;
  case AUDIO_REQ_GET_MAX:
      word[0] = unit->max;
      break;
  case AUDIO_REQ_GET_RES:
      word[0] = unit->res;
      break;
  case AUDIO_REQ_GET_CUR:
      // 从应用层读取当前值并进行转换。
      // 这不是最理想的方法。
      unit->cur = (((int16_t)(*unit->ptr))-31)*0x100;
      word[0] = unit->cur;
      break;
  }

  /* 发送当前静音状态 */
  USBD_CtlSendData (pdev, 
                    haudio->control.data,
                    req->wLength);
}

/**
  * @brief  AUDIO_Req_SetCurrent
  *         处理 SET_CUR 音频控制请求。
  * @param  pdev: instance
  * @param  req: setup class request
  * @retval status
  */
static void AUDIO_REQ_SetCurrent(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req)
{ 
  USBD_AUDIO_HandleTypeDef   *haudio;
  haudio = (USBD_AUDIO_HandleTypeDef*)pdev->pClassData;
  
  if (req->wLength)
  {
    /* 准备通过 EP0 接收缓冲区 */
    USBD_CtlPrepareRx (pdev,
                       haudio->control.data,                                  
                       req->wLength);    
    
    haudio->control.cmd = AUDIO_REQ_SET_CUR;     /* 设置请求值 */
    haudio->control.len = req->wLength;          /* 设置请求数据长度 */
    haudio->control.unit = HIBYTE(req->wIndex);  /* 设置请求目标单元 */
  }
}


/**
* @brief  DeviceQualifierDescriptor 
*         返回设备限定描述符
* @param  length : pointer data length
* @retval pointer to descriptor buffer
*/
static uint8_t  *USBD_AUDIO_GetDeviceQualifierDesc (uint16_t *length)
{
  *length = sizeof (USBD_AUDIO_DeviceQualifierDesc);
  return USBD_AUDIO_DeviceQualifierDesc;
}

/**
* @brief  USBD_AUDIO_RegisterInterface
* @param  fops: 音频接口回调
* @retval status
*/
uint8_t  USBD_AUDIO_RegisterInterface  (USBD_HandleTypeDef   *pdev, 
                                        USBD_AUDIO_ItfTypeDef *fops)
{
  if(fops != NULL)
  {
    pdev->pUserData= fops;
  }
  return 0;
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

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/
