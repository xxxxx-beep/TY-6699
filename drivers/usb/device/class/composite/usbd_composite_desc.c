/**
 ******************************************************************************
 * @file    USBD_COMP.c
 * @author  MCD Application Team
 * @version V2.4.2
 * @date    11-December-2015
 * @brief   本文件提供音频核心功能函数。
 *
 * @verbatim
 *
 *          ===================================================================
 *                                AUDIO 类描述
 *          ===================================================================
 *           本驱动遵循 "USB Device Class Definition for Audio Devices V1.0 Mar 18, 98"
 *           规范管理 Audio Class 1.0。
 *           本驱动实现了该规范的以下方面：
 *             - 设备描述符管理
 *             - 配置描述符管理
 *             - 标准 AC 接口描述符管理
 *             - 1 个音频流接口（单通道、PCM、立体声模式）
 *             - 1 个音频流端点
 *             - 1 个音频输入终端（1 通道）
 *             - 音频类特定 AC 接口
 *             - 音频类特定 AS 接口
 *             - AudioControl 请求：仅支持 SET_CUR 和 GET_CUR 请求（用于静音）
 *             - 音频功能单元（仅限静音控制）
 *             - 音频同步类型：异步
 *             - 单一固定音频采样率（可在 usbd_conf.h 文件中配置）
 *          当前音频类版本支持以下音频特性：
 *             - 脉冲编码调制（PCM）格式
 *             - 采样率：48KHz
 *             - 位深：16 位
 *             - 通道数：2
 *             - 无音量控制
 *             - 静音/取消静音功能
 *             - 异步端点
 *
 * @note     在 HS 模式下使用 DMA 时，事务处理过程中涉及 DMA 的所有变量和
 *           数据结构都应 32 位对齐。
 *
 *
 *  @endverbatim
 *
 ******************************************************************************
 * @attention
 *
 * <h2><center>&copy; COPYRIGHT 2015 STMicroelectronics</center></h2>
 *
 * 本软件依据 MCD-ST Liberty 软件许可协议 V2（以下简称"许可"）授权；
 * 除非遵守许可条款，否则不得使用本文件。
 * 可在以下地址获取许可副本：
 *
 *        http://www.st.com/software_license_agreement_liberty_v2
 *
 * 除非适用法律要求或书面同意，本软件按"原样"分发，
 * 不附带任何明示或暗示的保证或条件，
 * 包括但不限于适销性、特定用途适用性及不侵权的保证。
 * 有关许可项下的具体权限与限制，
 * 请参见许可协议。
 *
 ******************************************************************************
 */

/* 包含头文件 ------------------------------------------------------------------*/
#include <drivers/usb/device/class/composite/usbd_composite.h>
#include <drivers/usb/device/class/composite/usbd_composite_desc.h>
#include "usbd_desc.h"
#include "usbd_ctlreq.h"
#include "uhsdr_board.h"
#include "usbd_cdc.h"
#include "usbd_audio_cdc_comp.h"
#include "usbd_audio_if.h"
#include "usbd_cdc_if.h"


/** @addtogroup STM32_USB_DEVICE_LIBRARY
 * @{
 */


/** @defgroup USBD_COMP
 * @brief USB 设备核心模块
 * @{
 */

/** @defgroup USBD_COMP_Private_TypesDefinitions
 * @{
 */
/**
 * @}
 */


/** @defgroup USBD_COMP_Private_Defines
 * @{
 */

/**
 * @}
 */


/** @defgroup USBD_COMP_Private_Macros
 * @{
 */
#define AUDIO_SAMPLE_FREQ(frq)      (uint8_t)(frq), (uint8_t)((frq >> 8)), (uint8_t)((frq >> 16))


/**
 * @}
 */




/** @defgroup USBD_COMP_Private_FunctionPrototypes
 * @{
 */







/* USB AUDIO 设备配置描述符 */
__ALIGN_BEGIN uint8_t USBD_COMP_CfgDesc[USB_AUDIO_CONFIG_DESC_SIZ] __ALIGN_END =
{
        /* 配置 1 */
        0x09,                                 /* bLength（描述符长度） */
        USB_DESC_TYPE_CONFIGURATION,            // USB_CONFIGURATION_DESCRIPTOR_TYPE,    /* bDescriptorType（描述符类型） */
        LOBYTE(USB_AUDIO_CONFIG_DESC_SIZ),       /* wTotalLength（描述符总长度，109 字节） */
        HIBYTE(USB_AUDIO_CONFIG_DESC_SIZ),
        0x05,                                 /* bNumInterfaces（接口数量） */
        0x01,                                 /* bConfigurationValue（配置值） */
        0x00,                                 /* iConfiguration（配置字符串索引） */
        0xC0,                                 /* bmAttributes（总线供电） */
        0x32,                                 /* bMaxPower = 100 mA（最大功耗） */
        /* 09 字节 */
        /*---------------------------------------------------------------------------*/
        USB_INTERFACE_ASSOCIATION_DESC_SIZE,
        USB_INTERFACE_ASSOCIATION_DESCRIPTOR_TYPE,
        CDC_CTRL_IF,                          /* 第一个接口 */
        CDC_TOTAL_IF_NUM,                     /* bNumInterfaces（接口数量） */
        0x02,               /* bInterfaceClass（接口类） */
        0x02,          /* bInterfaceSubClass（接口子类） */
        0x01,             /* bInterfaceProtocol（接口协议） */
        0x00,                                 /* 字符串索引 */

        /* 接口描述符 */
        0x09,   /* bLength（描述符长度）：接口描述符大小 */
        USB_DESC_TYPE_INTERFACE,  /* bDescriptorType（描述符类型）：接口 */
        /* 接口描述符类型 */
        CDC_CTRL_IF,   /* bInterfaceNumber（接口编号） */
        0x00,   /* bAlternateSetting（备用设置） */
        0x01,   /* bNumEndpoints（端点数量）：使用 1 个端点 */
        0x02,   /* bInterfaceClass（接口类）：通信接口类 */
        0x02,   /* bInterfaceSubClass（接口子类）：抽象控制模型 */
        0x01,   /* bInterfaceProtocol（接口协议）：通用 AT 命令 */
        0x00,   /* iInterface（接口字符串索引） */

        /* 头部功能描述符 */
        0x05,   /* bLength（描述符长度）：端点描述符大小 */
        0x24,   /* bDescriptorType（描述符类型）：CS_INTERFACE */
        0x00,   /* bDescriptorSubtype（描述符子类型）：头部功能描述符 */
        0x10,   /* bcdCDC：规范版本号 */
        0x01,

        /* 呼叫管理功能描述符 */
        0x05,   /* bFunctionLength（功能描述符长度） */
        0x24,   /* bDescriptorType（描述符类型）：CS_INTERFACE */
        0x01,   /* bDescriptorSubtype（描述符子类型）：呼叫管理功能描述符 */
        0x00,   /* bmCapabilities（能力）：D0+D1 */
        0x01,   /* bDataInterface（数据接口）：1 */

        /* ACM 功能描述符 */
        0x04,   /* bFunctionLength（功能描述符长度） */
        0x24,   /* bDescriptorType（描述符类型）：CS_INTERFACE */
        0x02,   /* bDescriptorSubtype（描述符子类型）：抽象控制管理描述符 */
        0x02,   /* bmCapabilities（能力） */

        /* 联合体功能描述符 */
        0x05,   /* bFunctionLength（功能描述符长度） */
        0x24,   /* bDescriptorType（描述符类型）：CS_INTERFACE */
        0x06,   /* bDescriptorSubtype（描述符子类型）：联合体功能描述符 */
        CDC_CTRL_IF,   /* bMasterInterface（主接口）：通信类接口 */
        CDC_DATA_IF,   /* bSlaveInterface0（从接口 0）：数据类接口 */

        /* 端点 2 描述符 */
        0x07,                           /* bLength（描述符长度）：端点描述符大小 */
        USB_ENDPOINT_DESCRIPTOR_TYPE,   /* bDescriptorType（描述符类型）：端点 */
        CDC_CMD_EP,                     /* bEndpointAddress（端点地址） */
        0x03,                           /* bmAttributes（端点属性）：中断传输 */
        LOBYTE(CDC_CMD_PACKET_SIZE),     /* wMaxPacketSize（最大包长度） */
        HIBYTE(CDC_CMD_PACKET_SIZE),
#ifdef USE_USB_OTG_HS
        0x10,                           /* bInterval（轮询间隔） */
#else
        0xFF,                           /* bInterval（轮询间隔） */
#endif /* USE_USB_OTG_HS */

        /*---------------------------------------------------------------------------*/

        /* 数据类接口描述符 */
        0x09,   /* bLength（描述符长度）：端点描述符大小 */
        USB_DESC_TYPE_INTERFACE,  /* bDescriptorType（描述符类型） */
        CDC_DATA_IF,   /* bInterfaceNumber（接口编号） */
        0x00,   /* bAlternateSetting（备用设置） */
        0x02,   /* bNumEndpoints（端点数量）：使用 2 个端点 */
        0x0A,   /* bInterfaceClass（接口类）：CDC */
        0x00,   /* bInterfaceSubClass（接口子类） */
        0x00,   /* bInterfaceProtocol（接口协议） */
        0x00,   /* iInterface（接口字符串索引） */

        /* 端点 OUT 描述符 */
        0x07,   /* bLength（描述符长度）：端点描述符大小 */
        USB_ENDPOINT_DESCRIPTOR_TYPE,      /* bDescriptorType（描述符类型）：端点 */
        CDC_OUT_EP,                        /* bEndpointAddress（端点地址） */
        0x02,                              /* bmAttributes（端点属性）：批量传输 */
        LOBYTE(CDC_DATA_FS_OUT_PACKET_SIZE),  /* wMaxPacketSize（最大包长度） */
        HIBYTE(CDC_DATA_FS_OUT_PACKET_SIZE),
        0x00,                              /* bInterval（轮询间隔）：批量传输时忽略 */

        /* 端点 IN 描述符 */
        0x07,   /* bLength（描述符长度）：端点描述符大小 */
        USB_ENDPOINT_DESCRIPTOR_TYPE,      /* bDescriptorType（描述符类型）：端点 */
        CDC_IN_EP,                         /* bEndpointAddress（端点地址） */
        0x02,                              /* bmAttributes（端点属性）：批量传输 */
        LOBYTE(CDC_DATA_FS_IN_PACKET_SIZE),  /* wMaxPacketSize（最大包长度） */
        HIBYTE(CDC_DATA_FS_IN_PACKET_SIZE),
        0x00,                               /* bInterval（轮询间隔）：批量传输时忽略 */

        USB_INTERFACE_ASSOCIATION_DESC_SIZE,
        USB_INTERFACE_ASSOCIATION_DESCRIPTOR_TYPE,
        AUDIO_CTRL_IF,                        /* 第一个接口 */
        AUDIO_TOTAL_IF_NUM,                   /* bNumInterfaces（接口数量） */
        USB_DEVICE_CLASS_AUDIO,               /* bInterfaceClass（接口类） */
        AUDIO_SUBCLASS_AUDIOCONTROL,          /* bInterfaceSubClass（接口子类） */
        AUDIO_PROTOCOL_UNDEFINED,             /* bInterfaceProtocol（接口协议） */
        0x00,                                 /* 字符串索引 */

        /* USB 音频标准接口描述符 */
        AUDIO_INTERFACE_DESC_SIZE,            /* bLength（描述符长度） */
        USB_DESC_TYPE_INTERFACE,        /* bDescriptorType（描述符类型） */
        AUDIO_CTRL_IF,                                 /* bInterfaceNumber（接口编号） */
        0x00,                                 /* bAlternateSetting（备用设置） */
        0x00,                                 /* bNumEndpoints（端点数量） */
        USB_DEVICE_CLASS_AUDIO,               /* bInterfaceClass（接口类） */
        AUDIO_SUBCLASS_AUDIOCONTROL,          /* bInterfaceSubClass（接口子类） */
        AUDIO_PROTOCOL_UNDEFINED,             /* bInterfaceProtocol（接口协议） */
        0x00,                                 /* iInterface（接口字符串索引） */

        /* 09 字节 */
        // 以下为 AudioControl 描述符
        /* USB 扬声器类特定 AC 接口描述符 */
        AUDIO_INTERFACE_DESC_SIZE + 1,            /* bLength（描述符长度） */
        AUDIO_INTERFACE_DESCRIPTOR_TYPE,      /* bDescriptorType（描述符类型） */
        AUDIO_CONTROL_HEADER,                 /* bDescriptorSubtype（描述符子类型） */
        0x00,          /* 1.00 */             /* bcdADC（ADC 规范版本） */
        0x01,
        61  + 9 + 7,
        0x00,
        0x02,                                 /* bInCollection（集合中的接口数） */
        AUDIO_OUT_IF,                         /* baInterfaceNr（接口编号） */
        AUDIO_IN_IF,                          /* baInterfaceNr（接口编号） */

        /* 09 字节 */
        /* USB 扬声器输入终端描述符 */
        AUDIO_INPUT_TERMINAL_DESC_SIZE,       /* bLength（描述符长度） */
        AUDIO_INTERFACE_DESCRIPTOR_TYPE,      /* bDescriptorType（描述符类型） */
        AUDIO_CONTROL_INPUT_TERMINAL,         /* bDescriptorSubtype（描述符子类型） */
        0x01,                                 /* bTerminalID（终端 ID） */
        0x01,                                 /* wTerminalType（终端类型）AUDIO_TERMINAL_USB_STREAMING 0x0101 */
        0x01,
        0x00,                                 /* bAssocTerminal（关联终端） */
		/* bNrChannels 冲突
		 * 在 "Type III Format"（实际上是 Type I）描述符中，bNrChannels 被设置为 2
		 * 但在输入终端描述符中，bNrChannels 为 1
		 * 而且即使按单声道算，wChannelConfig 也是错误的 */
        0x02,                                 /* bNrChannels（通道数） */
        0x03,                                 /* wChannelConfig（通道配置）0x0000 单声道；0x03, 0x00（左/右前置） */
        0x00,
        0x00,                                 /* iChannelNames（通道名字符串索引） */
        0x00,                                 /* iTerminal（终端字符串索引） */
        /* 12 字节 */

        /* USB 扬声器音频功能单元描述符 */
        0x09,                                 /* bLength（描述符长度） */
        AUDIO_INTERFACE_DESCRIPTOR_TYPE,      /* bDescriptorType（描述符类型） */
        AUDIO_CONTROL_FEATURE_UNIT,           /* bDescriptorSubtype（描述符子类型） */
        AUDIO_OUT_STREAMING_CTRL,             /* bUnitID（单元 ID） */
        0x01,                                 /* bSourceID（源 ID） */
        0x01,                                 /* bControlSize（控制大小） */
        AUDIO_CONTROL_VOLUME,                   /* bmaControls(0)（控制位图） */
        0x00,                                 /* bmaControls(1)（控制位图） */
        0x00,                                 /* iTerminal（终端字符串索引） */
        /* 09 字节 */

        /* USB 扬声器输出终端描述符 */
        0x09,      /* bLength（描述符长度） */
        AUDIO_INTERFACE_DESCRIPTOR_TYPE,      /* bDescriptorType（描述符类型） */
        AUDIO_CONTROL_OUTPUT_TERMINAL,        /* bDescriptorSubtype（描述符子类型） */
        0x03,                                 /* bTerminalID（终端 ID） */
        0x01,                                 /* wTerminalType（终端类型）0x0301 */
        0x03,
        0x00,                                 /* bAssocTerminal（关联终端） */
        0x02,                                 /* bSourceID（源 ID） */
        0x00,                                 /* iTerminal（终端字符串索引） */
        /* 09 字节 */

        /* USB 麦克风输入终端描述符 */
        0x0C,                         // 描述符大小（字节）
        AUDIO_INTERFACE_DESCRIPTOR_TYPE, // CS_INTERFACE 描述符类型
        AUDIO_CONTROL_INPUT_TERMINAL,    // INPUT_TERMINAL 描述符子类型
        0x04,                         // 本终端的 ID
        0x01,0x02,                    // 终端为麦克风 (0x01,0x02)
        0x00,                         // 无关联
        USBD_AUDIO_IN_CHANNELS,       // 单通道或双通道
        0x03,0x00,                    /* wChannelConfig（通道配置）0x0000 单声道；0x03, 0x00（左/右前置） */
        0x00,                         // 未使用
        0x00,                         // 未使用

        /* USB 麦克风输出终端描述符 */
        0x09,                            // 描述符大小（字节）(bLength)
        AUDIO_INTERFACE_DESCRIPTOR_TYPE, // CS_INTERFACE 描述符类型 (bDescriptorType)
        AUDIO_CONTROL_OUTPUT_TERMINAL,   // OUTPUT_TERMINAL 描述符子类型 (bDescriptorSubtype)
        0x05,                            // 本终端的 ID (bTerminalID)
        0x01, 0x01,                      // USB 流 (wTerminalType)
        0x00,                            // 未使用 (bAssocTerminal)
        0x07,                            // 来自输入终端 (bSourceID)
        0x00,                            // 未使用 (iTerminal)

        /* USB 扬声器音频功能单元描述符 */
        0x09,                                 /* bLength（描述符长度） */
        AUDIO_INTERFACE_DESCRIPTOR_TYPE,      /* bDescriptorType（描述符类型） */
        AUDIO_CONTROL_FEATURE_UNIT,           /* bDescriptorSubtype（描述符子类型） */
        0x06,                                 /* bUnitID（单元 ID） */
        0x04,                                 /* bSourceID（源 ID） */
        0x01,                                 /* bControlSize（控制大小） */
        AUDIO_CONTROL_VOLUME,                 /* bmaControls(0)（控制位图） */
        0x00,                                 /* bmaControls(1)（控制位图） */
        0x00,                                 /* iTerminal（终端字符串索引） */
        /* 09 字节 */

        /* AC 选择器单元描述符 */
        0x07, //    bLength（描述符长度）
        0x24, //    bDescriptorType（描述符类型）
        0x05, //    bDescriptorSubtype（描述符子类型）
        0x07, //    bUnitID（单元 ID）
        0x01, //    bBrInPins（输入引脚数）
        0x06, //    baSourceID(1)（源 ID）
        0x00, //    iSelector（选择器字符串索引）

        // ========================================== AudioControl 部分结束
        /* USB 扬声器标准 AS 接口描述符 - 音频流零带宽 */
        /* 接口 1，备用设置 0 */
        AUDIO_INTERFACE_DESC_SIZE,  /* bLength（描述符长度） */
        USB_DESC_TYPE_INTERFACE,        /* bDescriptorType（描述符类型） */
        AUDIO_OUT_IF,                                 /* bInterfaceNumber（接口编号） */
        0x00,                                 /* bAlternateSetting（备用设置） */
        0x00,                                 /* bNumEndpoints（端点数量） */
        USB_DEVICE_CLASS_AUDIO,               /* bInterfaceClass（接口类） */
        AUDIO_SUBCLASS_AUDIOSTREAMING,        /* bInterfaceSubClass（接口子类） */
        AUDIO_PROTOCOL_UNDEFINED,             /* bInterfaceProtocol（接口协议） */
        0x00,                                 /* iInterface（接口字符串索引） */
        /* 09 字节 */

        /* USB 扬声器标准 AS 接口描述符 - 音频流工作模式 */
        /* 接口 1，备用设置 1 */
        AUDIO_INTERFACE_DESC_SIZE,  /* bLength（描述符长度） */
        USB_DESC_TYPE_INTERFACE,        /* bDescriptorType（描述符类型） */
        AUDIO_OUT_IF,                         /* bInterfaceNumber（接口编号） */
        0x01,                                 /* bAlternateSetting（备用设置） */
        0x01,                                 /* bNumEndpoints（端点数量） */
        USB_DEVICE_CLASS_AUDIO,               /* bInterfaceClass（接口类） */
        AUDIO_SUBCLASS_AUDIOSTREAMING,        /* bInterfaceSubClass（接口子类） */
        AUDIO_PROTOCOL_UNDEFINED,             /* bInterfaceProtocol（接口协议） */
        0x00,                                 /* iInterface（接口字符串索引） */
        /* 09 字节 */

        /* USB 扬声器音频流接口描述符 */
        AUDIO_STREAMING_INTERFACE_DESC_SIZE,  /* bLength（描述符长度） */
        AUDIO_INTERFACE_DESCRIPTOR_TYPE,      /* bDescriptorType（描述符类型） */
        AUDIO_STREAMING_GENERAL,              /* bDescriptor（描述符子类型） */
        0x01,                                 /* bTerminalLink（终端链接） */
        0x01,                                 /* bDelay（延迟） */
        0x01,                                 /* wFormatTag（格式标签）AUDIO_FORMAT_PCM 0x0001 */
        0x00,
        /* 07 字节 */

        /* USB 扬声器音频 Type I 格式接口描述符 */
        0x0B,                                 /* bLength（描述符长度） */
        AUDIO_INTERFACE_DESCRIPTOR_TYPE,      /* bDescriptorType（描述符类型） */
        AUDIO_STREAMING_FORMAT_TYPE,          /* bDescriptorSubtype（描述符子类型） */
		/* 此处使用了 "Type III" 格式描述符，但 AS 接口描述符中的 wFormatTag 被设置为 PCM
		 * （Type III 不是 PCM）。由于 Type III 并不常用，此处应为 Type I */
        AUDIO_FORMAT_TYPE_I,                  /* bFormatType（格式类型） */
        0x02,                                 /* bNrChannels（通道数） */
        0x02,                                 /* bSubFrameSize（子帧大小）：每帧 2 字节（16 位） */
        16,                                   /* bBitResolution（位深）：每采样 16 位 */
        0x01,                                 /* bSamFreqType（采样率类型）：仅支持一种采样率 */
        SAMPLE_FREQ(USBD_AUDIO_FREQ),         /* 音频采样率，以 3 字节编码 */
        /* 11 字节 */

        /* 端点 1 - 标准描述符 */
        AUDIO_STANDARD_ENDPOINT_DESC_SIZE,    /* bLength（描述符长度） */
        USB_ENDPOINT_DESCRIPTOR_TYPE,         /* bDescriptorType（描述符类型） */
        AUDIO_OUT_EP,                         /* bEndpointAddress（端点地址）：1 个 OUT 端点 */
        USB_ENDPOINT_TYPE_ISOCHRONOUS,        /* bmAttributes（端点属性） */
        AUDIO_PACKET_SZE(USBD_AUDIO_FREQ,USBD_AUDIO_OUT_CHANNELS),    /* wMaxPacketSize（最大包长度，字节）（采样率 × 2（立体声） × 2（半字）） */
        0x01,                                 /* bInterval（轮询间隔） */
        0x00,                                 /* bRefresh（刷新） */
        0x00,                                 /* bSynchAddress（同步端点地址） */
        /* 09 字节 */

        /* 端点 - 音频流描述符 */
        AUDIO_STREAMING_ENDPOINT_DESC_SIZE,   /* bLength（描述符长度） */
        AUDIO_ENDPOINT_DESCRIPTOR_TYPE,       /* bDescriptorType（描述符类型） */
        AUDIO_ENDPOINT_GENERAL,               /* bDescriptor（描述符子类型） */
        0x00,                                 /* bmAttributes（端点属性） */
        0x00,                                 /* bLockDelayUnits（锁定延迟单位） */
        0x00,                                 /* wLockDelay（锁定延迟） */
        0x00,
        /* 07 字节 */

        /* 从这里开始是麦克风部分 */
        /* USB 麦克风标准 AS 接口描述符（备用设置 0）(CODE == 3) */ // 零带宽接口

		/*
		* 麦克风标准 AS 接口描述符 - 音频流零带宽
		* 接口 1，备用设置 0
		*/
		AUDIO_INTERFACE_DESC_SIZE,    // 描述符大小（字节）(bLength)
        USB_DESC_TYPE_INTERFACE,      // INTERFACE 描述符类型 (bDescriptorType) 0x04
        AUDIO_IN_IF, // 本接口的编号 (bInterfaceNumber) ?????????? (3<) (1<<) (1<M)
        0x00,                         // 本备用设置的编号 (bAlternateSetting)
        0x00,                         // 0 个端点 (bNumEndpoints)
        USB_DEVICE_CLASS_AUDIO,       // AUDIO 音频类 (bInterfaceClass)
        AUDIO_SUBCLASS_AUDIOSTREAMING, // AUDIO_STREAMING 音频流子类 (bInterfaceSubclass)
		AUDIO_PROTOCOL_UNDEFINED,     // 未使用 (bInterfaceProtocol)
        0x00,                         // 未使用 (iInterface)

        /* USB 麦克风标准 AS 接口描述符（备用设置 1）(CODE == 4) */

		/*
		* 麦克风标准 AS 接口描述符 - 音频流零带宽
		* 接口 1，备用设置 1
		*/
		AUDIO_INTERFACE_DESC_SIZE,   // 描述符大小（字节）(bLength)
        USB_DESC_TYPE_INTERFACE,     // INTERFACE 描述符类型 (bDescriptorType)
        AUDIO_IN_IF, // 本接口的编号 (bInterfaceNumber)
        0x01,                         // 本备用设置的编号 (bAlternateSetting)
        0x01,                         // 1 个端点 (bNumEndpoints)
        USB_DEVICE_CLASS_AUDIO,       // AUDIO 音频类 (bInterfaceClass)
        AUDIO_SUBCLASS_AUDIOSTREAMING,   // AUDIO_STREAMING 音频流子类 (bInterfaceSubclass)
		AUDIO_PROTOCOL_UNDEFINED,     // 未使用 (bInterfaceProtocol)
        0x00,                         // 未使用 (iInterface)

        /* USB 麦克风类特定 AS 通用接口描述符 (CODE == 5) */
		AUDIO_STREAMING_INTERFACE_DESC_SIZE, // 描述符大小（字节）(bLength)
        AUDIO_INTERFACE_DESCRIPTOR_TYPE, // CS_INTERFACE 描述符类型 (bDescriptorType) 0x24
        AUDIO_STREAMING_GENERAL,         // GENERAL 子类型 (bDescriptorSubtype) 0x01
        0x05,             // 输出终端的单元 ID (bTerminalLink)
        0x01,                         // 接口延迟 (bDelay)
        0x01,0x00,                    // PCM 格式 (wFormatTag)

        /* USB 麦克风 Type I 格式类型描述符 (CODE == 6) */
		/* 麦克风音频 Type I 格式接口描述符 */
        0x0B,                        // 描述符大小（字节）(bLength)
        AUDIO_INTERFACE_DESCRIPTOR_TYPE,// CS_INTERFACE 描述符类型 (bDescriptorType) 0x24
        AUDIO_STREAMING_FORMAT_TYPE,   // FORMAT_TYPE 子类型 (bDescriptorSubtype) 0x02
        0x01,                        // FORMAT_TYPE_I (bFormatType)
        USBD_AUDIO_IN_CHANNELS,                        // 单通道或双通道 (bNrChannels)
        0x02,                        // 每个音频子帧 2 字节 (bSubFrameSize)
        0x10,                        // 每采样 16 位 (bBitResolution)
        0x01,                        // 仅支持一种采样率 (bSamFreqType)
        (USBD_AUDIO_IN_FREQ&0xFF),((USBD_AUDIO_IN_FREQ>>8)&0xFF),0x00,  // (tSamFreq)（不完整！！！）

        /* USB 麦克风标准端点描述符 (CODE == 8) */ // 标准 AS 等时音频数据端点描述符
		/* 端点 1 - 标准描述符 */
		AUDIO_STANDARD_ENDPOINT_DESC_SIZE, // 描述符大小（字节）(bLength)
		USB_DESC_TYPE_ENDPOINT, // ENDPOINT 描述符 (bDescriptorType)
        AUDIO_IN_EP,                    // IN 端点 1 (bEndpointAddress)
        USB_ENDPOINT_TYPE_ISOCHRONOUS, // 等时传输，非共享 (bmAttributes)//USB_ENDPOINT_TYPE_asynchronous USB_ENDPOINT_TYPE_ISOCHRONOUS
        (AUDIO_IN_PACKET&0xFF),((AUDIO_IN_PACKET>>8)&0xFF),                  // 每包字节数 (wMaxPacketSize)
        0x01,                       // 每帧一个包 (bInterval)
        0x00,                       // 未使用 (bRefresh)
        0x00,                       // 未使用 (bSynchAddress)

        /* USB 麦克风类特定等时音频数据端点描述符 */
        0x07,                              // 描述符大小（字节）(bLength)
        AUDIO_ENDPOINT_DESCRIPTOR_TYPE,    // CS_ENDPOINT 描述符类型 (bDescriptorType) 0x25
        AUDIO_ENDPOINT_GENERAL,            // GENERAL 子类型 (bDescriptorSubtype) 0x01
        0x00,                              // 无采样率控制、无音调控制、无包填充 (bmAttributes)
        0x00,                              // 未使用 (bLockDelayUnits)
        0x00,0x00,                         // 未使用 (wLockDelay)
} ;


const usbd_ep_map_t usbdEpMap =
{
        .in = { CLASS_UNUSED, CLASS_CDC, CLASS_CDC, CLASS_AUDIO },
        .out = { CLASS_UNUSED, CLASS_CDC, CLASS_AUDIO, CLASS_UNUSED }
};

USBD_ClassCompInfo dev_instance[CLASS_NUM] =
{
        {
                .class = &USBD_AUDIO,
                .userData = &USBD_AUDIO_fops_FS,
                .ctrlIf = AUDIO_CTRL_IF,
                .minIf = AUDIO_CTRL_IF,
                .maxIf = AUDIO_IN_IF
        },
        {
                .class = &USBD_CDC,
                .userData = &USBD_Interface_fops_FS,
                .ctrlIf = CDC_CTRL_IF,
                .minIf = CDC_CTRL_IF,
                .maxIf = CDC_DATA_IF
        }
};

