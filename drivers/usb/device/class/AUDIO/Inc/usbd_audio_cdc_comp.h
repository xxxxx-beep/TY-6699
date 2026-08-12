/**
  ******************************************************************************
  * @file    usbd_audio_cdc_comp.h
  * @author  MCD Application Team/ mcHF 开发团队
  * @version V2.4.2
  * @date    2015年12月11日
  * @brief   usbd_audio.c 文件的头文件。
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; 版权所有 2015 意法半导体</center></h2>
  *
  * 根据 MCD-ST Liberty SW 许可协议 V2（以下简称"许可"）获得许可；
  * 除非符合许可要求，否则不得使用本文件。
  * 您可以在以下网址获取许可副本：
  *
  *        http://www.st.com/software_license_agreement_liberty_v2
  *
  * 除非适用法律要求或书面同意，否则
  * 根据许可分发的软件按"原样"分发，
  * 不提供任何形式的明示或暗示保证或条件。
  * 有关许可下管理权限和限制的具体语言，
  * 请参阅许可。
  *
  ******************************************************************************
  */
 
/* 防止递归包含的定义 -------------------------------------*/
#ifndef __USB_AUDIO_COMP_H
#define __USB_AUDIO_COMP_H

#ifdef __cplusplus
 extern "C" {
#endif

/* 包含 ------------------------------------------------------------------*/
#include  "usbd_ioreq.h"
#include  "usbd_desc.h"
/** @addtogroup STM32_USB_DEVICE_LIBRARY
  * @{
  */
  
/** @defgroup USBD_AUDIO
  * @brief 本文件是 usbd_audio.c 的头文件
  * @{
  */ 


/** @defgroup USBD_AUDIO_Exported_Defines
  * @{
  */ 
///#define AUDIO_OUT_EP                                  0x01

// #define USB_AUDIO_CONFIG_DESC_SIZ                     109


#define USBD_AUDIO_OUT_CHANNELS 2
#define USBD_AUDIO_IN_CHANNELS 2

#define USBD_AUDIO_IN_OUT_DIV 1
// USBD_IN_AUDIO_IN_OUT_DIV 必须设置为 1 到 3 之间的整数
// 以保持在 audio_driver.c audio_rx_processor 中现有代码的限制范围内
#define USBD_AUDIO_IN_FREQ (USBD_AUDIO_FREQ/USBD_AUDIO_IN_OUT_DIV)


#define AUDIO_CONTROL_MUTE                            0x0001

#define AUDIO_FORMAT_TYPE_I                           0x01
#define AUDIO_FORMAT_TYPE_III                         0x03

#define AUDIO_ENDPOINT_GENERAL                        0x01

#define AUDIO_REQ_GET_CUR                             0x81
#define AUDIO_REQ_SET_CUR                             0x01

#define AUDIO_OUT_STREAMING_CTRL                      0x02
#define AUDIO_IN_STREAMING_CTRL                       0x06



#define AUDIO_OUT_PACKET                              (uint32_t)(((USBD_AUDIO_FREQ * 2 * 2) /1000)) 
#define AUDIO_DEFAULT_VOLUME                          70
    
/* 音频传输缓冲区中的子包数量。您可以修改此值，但请始终确保
  它是偶数且大于 3 */
#define AUDIO_OUT_PACKET_NUM                          16
/* 音频传输缓冲区的总大小 */
#define AUDIO_TOTAL_BUF_SIZE                          ((uint32_t)(AUDIO_OUT_PACKET * AUDIO_OUT_PACKET_NUM))
    
    /* 音频命令枚举 */
typedef enum
{
  AUDIO_CMD_START = 1,
  AUDIO_CMD_PLAY,
  AUDIO_CMD_STOP,
  AUDIO_CMD_PAUSE
}AUDIO_CMD_TypeDef;


typedef enum
{
  AUDIO_OFFSET_NONE = 0,
  AUDIO_OFFSET_HALF,
  AUDIO_OFFSET_FULL,  
  AUDIO_OFFSET_UNKNOWN,    
}
AUDIO_OffsetTypeDef;
/**
  * @}
  */ 


/** @defgroup USBD_CORE_Exported_TypesDefinitions
  * @{
  */
 typedef struct
{
   uint8_t cmd;   
   uint8_t data[USB_MAX_EP0_SIZE];  
   uint8_t len;  
   uint8_t unit;    
}
USBD_AUDIO_ControlTypeDef; 



typedef struct
{
  __IO uint32_t             alt_setting[USBD_MAX_NUM_INTERFACES+1];
  // uint8_t                   buffer[AUDIO_TOTAL_BUF_SIZE];
  // AUDIO_OffsetTypeDef       offset;
  // uint8_t                    rd_enable;
  // uint16_t                   rd_ptr;
  // uint16_t                   wr_ptr;
  USBD_AUDIO_ControlTypeDef control;
  uint32_t SendFlag;
  uint32_t PlayFlag;
}
USBD_AUDIO_HandleTypeDef; 


typedef struct
{
    int8_t  (*Init)         (uint32_t  AudioFreq, uint32_t Volume, uint32_t options);
    int8_t  (*DeInit)       (uint32_t options);
    int8_t  (*AudioCmd)     (uint8_t* pbuf, uint32_t size, uint8_t cmd);
    int8_t  (*VolumeCtl)    (uint8_t vol);
    int8_t  (*MuteCtl)      (uint8_t cmd);
    int8_t  (*PeriodicTC)   (uint8_t cmd);
    int8_t  (*GetState)     (void);
    int8_t  (*InVolumeCtl)    (uint8_t vol);
}USBD_AUDIO_ItfTypeDef;
/**
  * @}
  */ 



/** @defgroup USBD_CORE_Exported_Macros
  * @{
  */ 

/**
  * @}
  */ 

/** @defgroup USBD_CORE_Exported_Variables
  * @{
  */ 

extern USBD_ClassTypeDef  USBD_AUDIO;
#define USBD_AUDIO_CLASS    &USBD_AUDIO
/**
  * @}
  */ 

/** @defgroup USB_CORE_Exported_Functions
  * @{
  */ 
/**
 * @brief  注册音频接口
 * @param  pdev 设备句柄
 * @param  fops 音频接口操作函数指针
 * @retval 状态
 */
uint8_t  USBD_AUDIO_RegisterInterface  (USBD_HandleTypeDef   *pdev, 
                                        USBD_AUDIO_ItfTypeDef *fops);

/**
 * @brief  音频同步处理
 * @param  pdev 设备句柄
 * @param  offset 偏移状态
 * @retval 无
 */
void  USBD_AUDIO_Sync (USBD_HandleTypeDef *pdev, AUDIO_OffsetTypeDef offset);
/**
  * @}
  */ 

typedef struct UsbAudioUnit_s
{
    uint8_t cs;
    uint8_t cn;
    int16_t min;
    int16_t max;
    uint16_t res;
    int16_t cur;
    __IO uint8_t* ptr; // 指向数据结构的指针，用于在其他地方存储音量
} UsbAudioUnit;

// 输入 / 输出音量；
enum
{
    UnitVolumeTX = 0,
    UnitVolumeRX,
    UnitMax
};
extern UsbAudioUnit usbUnits[UnitMax];

#ifdef __cplusplus
}
#endif

#endif  /* __USB_AUDIO_COMP_H */
/**
  * @}
  */ 

/**
  * @}
  */ 
  
/************************ (C) 版权所有 意法半导体 *****文件结束****/
