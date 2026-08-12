/**
 ******************************************************************************
 * @file           : usbd_audio_if.c
 * @brief          : 通用媒体访问层。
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
 ******************************************************************************
 */

/* 头文件 ------------------------------------------------------------------*/
#include "usbd_audio_if.h"
/* USER CODE BEGIN INCLUDE */
#include "uhsdr_board.h"
#include "audio_driver.h"
/* USER CODE END INCLUDE */

/** @addtogroup STM32_USB_OTG_DEVICE_LIBRARY
 * @{
 */

/** @defgroup USBD_AUDIO 
 * @brief USB 设备核心模块
 * @{
 */

/** @defgroup USBD_AUDIO_Private_TypesDefinitions
 * @{
 */
/* USER CODE BEGIN PRIVATE_TYPES */
/* USER CODE END PRIVATE_TYPES */ 
/**
 * @}
 */

/** @defgroup USBD_AUDIO_Private_Defines
 * @{
 */
/* USER CODE BEGIN PRIVATE_DEFINES */
/* USER CODE END PRIVATE_DEFINES */

/**
 * @}
 */

/** @defgroup USBD_AUDIO_Private_Macros
 * @{
 */
/* USER CODE BEGIN PRIVATE_MACRO */
/* USER CODE END PRIVATE_MACRO */

/**
 * @}
 */

/** @defgroup USBD_AUDIO_IF_Private_Variables
 * @{
 */
/* USER CODE BEGIN PRIVATE_VARIABLES */
/* USER CODE END PRIVATE_VARIABLES */

/**
 * @}
 */

/** @defgroup USBD_AUDIO_IF_Exported_Variables
 * @{
 */
extern USBD_HandleTypeDef hUsbDeviceFS;
/* USER CODE BEGIN EXPORTED_VARIABLES */
/* USER CODE END EXPORTED_VARIABLES */

/**
 * @}
 */

/** @defgroup USBD_AUDIO_Private_FunctionPrototypes
 * @{
 */
/**
 * @brief  在 USB FS IP 上初始化音频媒体底层。
 * @param  AudioFreq 播放音频流所用的音频采样率
 * @param  Volume    初始音量等级（从 0（静音）到 100（最大））
 * @param  options   保留供将来使用
 * @return 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t  AUDIO_Init_FS         (uint32_t  AudioFreq, uint32_t Volume, uint32_t options);
/**
 * @brief  反初始化音频媒体底层。
 * @param  options 保留供将来使用
 * @return 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t  AUDIO_DeInit_FS       (uint32_t options);
/**
 * @brief  处理音频命令。
 * @param  pbuf 指向待发送数据缓冲区的指针
 * @param  size 要发送的数据量（字节）
 * @param  cmd  命令操作码
 * @return 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t  AUDIO_AudioCmd_FS     (uint8_t* pbuf, uint32_t size, uint8_t cmd);
/**
 * @brief  控制音频音量。
 * @param  vol 音量等级（0..100）
 * @return 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t  AUDIO_VolumeCtl_FS    (uint8_t vol);
/**
 * @brief  控制音频静音。
 * @param  cmd 命令操作码
 * @return 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t  AUDIO_MuteCtl_FS      (uint8_t cmd);
/**
 * @brief  处理音频周期性传输完成事件。
 * @param  cmd 命令操作码
 * @return 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t  AUDIO_PeriodicTC_FS   (uint8_t cmd);
/**
 * @brief  获取音频状态。
 * @return 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t  AUDIO_GetState_FS     (void);
/**
 * @brief  控制音频输入（接收路径）音量。
 * @param  vol 音量等级
 * @return 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t  AUDIO_InVolumeCtl_FS  (uint8_t vol);


/* 音频状态机状态 */
typedef enum
{
    AUDIO_STATE_INACTIVE =           0x00,
    AUDIO_STATE_ACTIVE,
    AUDIO_STATE_PLAYING,
    AUDIO_STATE_PAUSED,
    AUDIO_STATE_STOPPED,
    AUDIO_STATE_ERROR
} USB_AUDIO_MACHINE_State_t;



/* USER CODE BEGIN PRIVATE_FUNCTIONS_DECLARATION */
static USB_AUDIO_MACHINE_State_t AudioState = AUDIO_STATE_INACTIVE;

typedef enum
{
    USB_DIG_AUDIO_OUT_INIT = 0,
    USB_DIG_AUDIO_OUT_IDLE,
    USB_DIG_ADUIO_OUT_TX,
} USB_AUDIO_State_t;

USB_AUDIO_State_t usb_dig_audio_state = USB_DIG_AUDIO_OUT_INIT;


/**
 * @}
 */

/** @defgroup usbd_audio_out_if_Private_Functions
 * @{
 */

#define USB_AUDIO_OUT_NUM_BUF 16
#define USB_AUDIO_OUT_PKT_SIZE   (AUDIO_OUT_PACKET/2)
#define USB_AUDIO_OUT_BUF_SIZE (USB_AUDIO_OUT_NUM_BUF * USB_AUDIO_OUT_PKT_SIZE)

static volatile int16_t out_buffer[USB_AUDIO_OUT_BUF_SIZE]; // Buffer for filtered PCM data received from the input
static volatile uint16_t out_buffer_tail;
static volatile uint16_t out_buffer_head;
static volatile uint16_t out_buffer_overflow;
static volatile uint16_t out_buffer_underflow;

/**
 * @brief  向音频输出环形缓冲区写入一个采样。
 * @param  sample 要写入的音频采样值
 */
static void audio_out_put_buffer(int16_t sample)
{

    uint32_t next_head = (out_buffer_head + 1) %USB_AUDIO_OUT_BUF_SIZE;

    if (next_head != out_buffer_head)
    {
        out_buffer[out_buffer_head] = sample;
        out_buffer_head = next_head;
    }
    else
    {
        // Data is dropped here; this should not normally happen, but
        //        losing a few samples would cause only minor distortion.
        out_buffer_overflow++;
    }
}

/**
 * @brief  计算音频输出环形缓冲区中当前已存储的数据量。
 * @return 缓冲区中已存储的采样数量
 */
uint16_t audio_out_buffer_fill()
{
    uint16_t temp_head = out_buffer_head;
    return ((((temp_head < out_buffer_tail)?USB_AUDIO_OUT_BUF_SIZE:0) + temp_head) - out_buffer_tail);
}

/**
 * @brief  获取下一个可用数据包的起始地址。
 * @param  len 需要的采样数量
 * @return 数据足够时返回指向数据的指针，否则返回 NULL
 */
volatile int16_t* audio_out_buffer_next_pkt(uint32_t len)
{
    if (audio_out_buffer_fill() >= len)
    {
        return &out_buffer[out_buffer_tail];
    }
    else
    {

        return NULL;
    }
}
/**
 * @brief  释放已读取数据包占用的缓冲区空间。
 * @param  ptr 指向已读取数据包的指针
 * @param  len 要释放的采样数量
 */
static void audio_out_buffer_pop_pkt(volatile int16_t* ptr, uint32_t len)
{
    if (ptr)
    {
        // Data is present and this packet has been consumed;
        //        release the corresponding buffer space.
        out_buffer_tail = (out_buffer_tail+len)%USB_AUDIO_OUT_BUF_SIZE;
    }
}

/**
 * @brief  将 USB 接收的音频数据填充到发送缓冲区。
 * @param  buffer 指向待填充音频采样缓冲区的指针
 * @param  len    要填充的立体声采样数量
 */
void UsbdAudio_FillTxBuffer(AudioSample_t *buffer, uint32_t len)
{
    volatile int16_t *pkt = audio_out_buffer_next_pkt(2*len);

    static uint16_t fill_buffer = 1;
    if (fill_buffer == 0 && pkt)
    {
        for (uint32_t idx = len; idx; idx--)
        {
            // Arrange USB input samples precisely for the I2S representation;
            //        this is unusual on F4 during 32-bit transfers (mixed byte order).
            // On other systems, expand 16-bit USB audio to 32 bits.
            // For 16-bit audio, no conversion is required here.
            buffer->l = I2S_Int16_2_AudioSample(*pkt++);
            buffer->r = I2S_Int16_2_AudioSample(*pkt++);
            buffer++;
        }
        audio_out_buffer_pop_pkt(pkt,2*len);
    }
    else
    {
        if (fill_buffer == 0)
        {
            out_buffer_underflow++;
            fill_buffer = 1;
        }
        if (audio_out_buffer_next_pkt((USB_AUDIO_OUT_BUF_SIZE*2)/3) != NULL)
        {
            fill_buffer = 0;
        }
        // Output silence when the buffer does not contain enough data.
        for (uint32_t idx = len; idx; idx--)
        {
            buffer->l = 0;
            buffer->r = 0;
            buffer++;
        }
    }
}

/* USER CODE END PRIVATE_FUNCTIONS_DECLARATION */

/**
 * @}
 */

USBD_AUDIO_ItfTypeDef USBD_AUDIO_fops_FS = 
{
        AUDIO_Init_FS,
        AUDIO_DeInit_FS,
        AUDIO_AudioCmd_FS,
        AUDIO_VolumeCtl_FS,
        AUDIO_MuteCtl_FS,
        AUDIO_PeriodicTC_FS,
        AUDIO_GetState_FS,
        AUDIO_InVolumeCtl_FS,
};

/* 私有函数 ---------------------------------------------------------*/
/**
 * @brief  AUDIO_Init_FS
 *         在 USB FS IP 上初始化音频媒体底层
 * @param  AudioFreq 播放音频流所用的音频采样率
 * @param  Volume    初始音量等级（从 0（静音）到 100（最大））
 * @param  options   保留供将来使用
 * @retval 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t AUDIO_Init_FS(uint32_t  AudioFreq, uint32_t Volume, uint32_t options)
{ 
    /* USER CODE BEGIN 0 */
    AudioState = AUDIO_STATE_ACTIVE;
    return (USBD_OK);
    /* USER CODE END 0 */
}

/**
 * @brief  AUDIO_DeInit_FS
 *         反初始化音频媒体底层
 * @param  options 保留供将来使用
 * @retval 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t AUDIO_DeInit_FS(uint32_t options)
{
    /* USER CODE BEGIN 1 */
    AudioState = AUDIO_STATE_INACTIVE;
    return (USBD_OK);
    /* USER CODE END 1 */
}

/**
 * @brief  AUDIO_AudioCmd_FS
 *         处理音频命令。
 * @param  pbuf 指向待发送数据缓冲区的指针
 * @param  size 要发送的数据量（字节）
 * @param  cmd  命令操作码
 * @retval 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */

static uint16_t fill;

static int8_t AUDIO_AudioCmd_FS (uint8_t* pbuf, uint32_t size, uint8_t cmd)
{
    /* USER CODE BEGIN 2 */
    /* 检查当前状态 */
    if ((AudioState == AUDIO_STATE_INACTIVE) || (AudioState == AUDIO_STATE_ERROR))
    {
        AudioState = AUDIO_STATE_ERROR;
        return USBD_FAIL;
    }

    switch (cmd)
    {
    /* 处理播放 (PLAY) 命令 ----------------------------*/
    case AUDIO_CMD_START:
    case AUDIO_CMD_PLAY:
        /* 若当前状态为 Active 或 Stopped */
        if ((AudioState == AUDIO_STATE_ACTIVE) || \
                (AudioState == AUDIO_STATE_STOPPED) || \
                (AudioState == AUDIO_STATE_PAUSED) || \
                (AudioState == AUDIO_STATE_PLAYING))
        {


            if ((ts.txrx_mode == TRX_MODE_RX && (ts.rx_iq_source == RX_IQ_DIG || ts.rx_iq_source == RX_IQ_DIGIQ))
                || (ts.txrx_mode == TRX_MODE_TX && (ts.tx_audio_source == TX_AUDIO_DIG || ts.tx_audio_source == TX_AUDIO_DIGIQ)))
            {
                uint16_t* pkt = (uint16_t*)pbuf;
                uint32_t count;
                static bool too_high = false;

                fill =  audio_out_buffer_fill();
                // USB_AUDIO_OUT_NUM_BUF * USB_AUDIO_OUT_PKT_SIZE（缓冲区总容量）
                bool is_low_space = fill > (3*(USB_AUDIO_OUT_NUM_BUF/4) * USB_AUDIO_OUT_PKT_SIZE);
                bool is_high_space = fill < (USB_AUDIO_OUT_NUM_BUF/4 * USB_AUDIO_OUT_PKT_SIZE);
                bool is_high_ok = fill > (3*(USB_AUDIO_OUT_NUM_BUF/4) * USB_AUDIO_OUT_PKT_SIZE);
                // bool is_low_ok = fill < ((USB_AUDIO_OUT_NUM_BUF/4) * USB_AUDIO_OUT_PKT_SIZE);

                uint16_t num_samples = size/2;

                if (is_high_ok)
                {
                    too_high = false;
                } else  {
                    too_high = is_high_space;
                }


                if (is_low_space)
                {
                    num_samples-=2;
                }
                for (count =0; count < num_samples; count++)
                {
                    audio_out_put_buffer(pkt[count]);
                }
                if (too_high)
                {
                    audio_out_put_buffer(pkt[num_samples-2]);
                    audio_out_put_buffer(pkt[num_samples-1]);
                }

            }
            AudioState = AUDIO_STATE_PLAYING;
            return USBD_OK;
        }
        else /* 不允许的命令 */
        {
            return USBD_FAIL;
        }
        break;

    /* 处理停止 (STOP) 命令 ----------------------------*/
    case AUDIO_CMD_STOP:
        if (AudioState != AUDIO_STATE_PLAYING)
        {
            /* 不支持的命令 */
            return USBD_FAIL;
        }
        else
        {
            AudioState = AUDIO_STATE_STOPPED;
            return USBD_OK;
        }

    /* 处理暂停 (PAUSE) 命令 ---------------------------*/
    case AUDIO_CMD_PAUSE:
        if (AudioState != AUDIO_STATE_PLAYING)
        {
            /* 不支持的命令 */
            return USBD_FAIL;
        }
        else
        {
            AudioState = AUDIO_STATE_PAUSED;
            return USBD_OK;
        }

    /* 不支持的命令 ---------------------------------*/
    default:
        return USBD_FAIL;
    }
    return USBD_OK;
    /* USER CODE END 2 */

}

/**
 * @brief  AUDIO_VolumeCtl_FS
 *         控制音频音量。
 * @param  vol 音量等级（0..100）
 * @retval 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t AUDIO_VolumeCtl_FS (uint8_t vol)
{
    /* USER CODE BEGIN 3 */
    uint16_t source = ts.tx_audio_source == TX_AUDIO_DIGIQ?TX_AUDIO_DIGIQ:TX_AUDIO_DIG;
    ts.tx_gain[source] = vol;
    return (USBD_OK);
    /* USER CODE END 3 */
}

/**
 * @brief  AUDIO_MuteCtl_FS
 *         控制音频静音。
 * @param  cmd 命令操作码
 * @retval 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t AUDIO_MuteCtl_FS (uint8_t cmd)
{
    /* USER CODE BEGIN 4 */
    return (USBD_OK);
    /* USER CODE END 4 */
}

/**
 * @brief  AUDIO_PeriodicTC_FS
 *         处理音频周期性传输完成事件。
 * @param  cmd 命令操作码
 * @retval 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t AUDIO_PeriodicTC_FS (uint8_t cmd)
{
    /* USER CODE BEGIN 5 */
    return (USBD_OK);
    /* USER CODE END 5 */
}

/**
 * @brief  AUDIO_GetState_FS
 *         获取音频状态。
 * @param  无
 * @retval 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t AUDIO_GetState_FS (void)
{
    /* USER CODE BEGIN 6 */
    return (USBD_OK);
    /* USER CODE END 6 */
}

#if 0
/**
 * @brief  处理 DMA 全传输完成事件。
 * @param  无
 * @retval 无
 */
void TransferComplete_CallBack_FS(void)
{
    /* USER CODE BEGIN 7 */
    USBD_AUDIO_Sync(&hUsbDeviceFS, AUDIO_OFFSET_FULL);
    /* USER CODE END 7 */
}

/**
 * @brief  处理 DMA 半传输完成事件。
 * @param  无
 * @retval 无
 */
void HalfTransfer_CallBack_FS(void)
{ 
    /* USER CODE BEGIN 8 */
    USBD_AUDIO_Sync(&hUsbDeviceFS, AUDIO_OFFSET_HALF);
    /* USER CODE END 8 */
}

/* USER CODE BEGIN PRIVATE_FUNCTIONS_IMPLEMENTATION */
/* USER CODE END PRIVATE_FUNCTIONS_IMPLEMENTATION */

/**
 * @}
 */

/**
 * @}
 */
#endif

/************************ 意法半导体 (C) 版权所有 *****文件结束****/
/**
 * @brief  控制音频输入（接收路径）音量。
 * @param  vol 音量等级
 * @return 操作结果：所有操作正常时为 USBD_OK，否则为 USBD_FAIL
 */
static int8_t  AUDIO_InVolumeCtl_FS    (uint8_t vol)
{
    /* 调用底层音量设置函数 */
    ts.rx_gain[RX_AUDIO_DIG].value = vol;
    return USBD_OK;
}

