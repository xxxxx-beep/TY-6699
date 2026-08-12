/**
 ******************************************************************************
 * @file    USBD_COMP.c
 * @author  DB4PLE
 * @version V1.0.0
 * @date    11-December-2015
 * @brief   本文件提供复合设备（Composite）类的核心功能函数。
 *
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
#include "usbd_desc.h"
#include "usbd_ctlreq.h"
#include "uhsdr_board.h"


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


/**
 * @}
 */




/** @defgroup USBD_COMP_Private_FunctionPrototypes
 * @{
 */

static uint8_t  USBD_COMP_Init (USBD_HandleTypeDef *pdev,
        uint8_t cfgidx);

static uint8_t  USBD_COMP_DeInit (USBD_HandleTypeDef *pdev,
        uint8_t cfgidx);

static uint8_t  USBD_COMP_Setup (USBD_HandleTypeDef *pdev,
        USBD_SetupReqTypedef *req);

static uint8_t  *USBD_COMP_GetCfgDesc (uint16_t *length);

static uint8_t  *USBD_COMP_GetDeviceQualifierDesc (uint16_t *length);

static uint8_t  USBD_COMP_DataIn (USBD_HandleTypeDef *pdev, uint8_t epnum);

static uint8_t  USBD_COMP_DataOut (USBD_HandleTypeDef *pdev, uint8_t epnum);

static uint8_t  USBD_COMP_EP0_RxReady (USBD_HandleTypeDef *pdev);

static uint8_t  USBD_COMP_EP0_TxReady (USBD_HandleTypeDef *pdev);

static uint8_t  USBD_COMP_SOF (USBD_HandleTypeDef *pdev);

static uint8_t  USBD_COMP_IsoINIncomplete (USBD_HandleTypeDef *pdev, uint8_t epnum);

static uint8_t  USBD_COMP_IsoOutIncomplete (USBD_HandleTypeDef *pdev, uint8_t epnum);

/**
 * @}
 */

 /** @defgroup USBD_COMP_Private_Variables
  * @{
  */ 

USBD_ClassTypeDef  USBD_COMP =
{
        USBD_COMP_Init,
        USBD_COMP_DeInit,
        USBD_COMP_Setup,
        USBD_COMP_EP0_TxReady,
        USBD_COMP_EP0_RxReady,
        USBD_COMP_DataIn,
        USBD_COMP_DataOut,
        USBD_COMP_SOF,
        USBD_COMP_IsoINIncomplete,
        USBD_COMP_IsoOutIncomplete,
        USBD_COMP_GetCfgDesc,
        USBD_COMP_GetCfgDesc,
        USBD_COMP_GetCfgDesc,
        USBD_COMP_GetDeviceQualifierDesc,
};

USBD_COMP_ItfTypeDef USBD_COMP_fops_FS;

/* USB 标准设备描述符 */
__ALIGN_BEGIN static uint8_t USBD_COMP_DeviceQualifierDesc[USB_LEN_DEV_QUALIFIER_DESC] __ALIGN_END=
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

/** @defgroup USBD_COMP_Private_Functions
 * @{
 */

/**
 * @brief  USBD_COMP_Init
 *         初始化复合设备的所有子类接口
 * @param  pdev: 设备实例句柄
 * @param  cfgidx: 配置索引
 * @retval 状态
 */


/**
 * @brief  切换到指定子类的运行上下文（恢复该子类的类数据与用户数据指针）
 * @param  pdev: 设备实例句柄
 * @param  class: 指向子类信息结构体的指针
 */
static inline void switchToClass(USBD_HandleTypeDef *pdev,USBD_ClassCompInfo* class)
{
    pdev->pClassData = class->classData;
    pdev->pUserData = class->userData;
}
/**
 * @brief  保存指定子类的运行上下文（保存该子类的类数据与用户数据指针）
 * @param  pdev: 设备实例句柄
 * @param  class: 指向子类信息结构体的指针
 */
static inline void saveClass(USBD_HandleTypeDef *pdev,USBD_ClassCompInfo* class)
{
    class->classData = pdev->pClassData;
    class->userData = pdev->pUserData;
}


static uint8_t  USBD_COMP_Init (USBD_HandleTypeDef *pdev,
        uint8_t cfgidx)
{
    uint8_t retval = USBD_OK;

    for (int i = 0; i < CLASS_NUM && retval == USBD_OK; i++)
    {
        switchToClass(pdev,&dev_instance[i]);
        retval = dev_instance[i].class->Init(pdev,cfgidx);
        saveClass(pdev,&dev_instance[i]);
    }
    return retval;
}

/**
 * @brief  USBD_COMP_DeInit
 *         去初始化复合设备的所有子类
 * @param  pdev: 设备实例句柄
 * @param  cfgidx: 配置索引
 * @retval 状态
 */
static uint8_t  USBD_COMP_DeInit (USBD_HandleTypeDef *pdev,
        uint8_t cfgidx)
{
    uint8_t retval = USBD_OK;

    for (int i = 0; i < CLASS_NUM && retval == USBD_OK; i++)
    {
        switchToClass(pdev,&dev_instance[i]);
        retval = dev_instance[i].class->DeInit(pdev,cfgidx);
        saveClass(pdev,&dev_instance[i]);
    }
    return retval;
}

/**
 * @brief  USBD_COMP_FindDescriptor
 *         在配置描述符中查找指定类型的描述符
 * @param  desc_type: 要查找的描述符类型
 * @retval 指向所找到描述符的指针，未找到时返回 NULL
 */

static uint8_t* USBD_COMP_FindDescriptor(uint8_t desc_type)
{

    uint8_t* retval = NULL;
    uint16_t desc_len;
    uint8_t* desc_ptr = USBD_COMP_GetCfgDesc(&desc_len);

    for (int32_t i = 0; i < desc_len; i += desc_ptr[i])
    {
        if (desc_ptr[i+1] == desc_type)
        {
            retval = &desc_ptr[i];
            break;
        }
    }
    return retval;
}

/**
 * @brief  USBD_COMP_Setup
 *         处理复合设备类的特定请求
 * @param  pdev: 设备实例句柄
 * @param  req: USB 控制请求
 * @retval 状态
 */
static uint8_t  USBD_COMP_Setup (USBD_HandleTypeDef *pdev,
        USBD_SetupReqTypedef *req)
{
    uint16_t len;
    uint8_t *pbuf;
    uint8_t ret = USBD_OK;
    uint8_t done = 0;

    switch (req->bmRequest & USB_REQ_TYPE_MASK)
    {
    case USB_REQ_TYPE_CLASS :
        switch(req->bmRequest & USB_REQ_RECIPIENT_MASK)
        {
        case USB_REQ_RECIPIENT_INTERFACE:
            for (int i = 0; i < CLASS_NUM; i++)
            {
                uint8_t interface = req->wValue >> 8;
                if (interface >= dev_instance[i].minIf && interface <= dev_instance[i].maxIf)
                {
                    switchToClass(pdev,&dev_instance[i]);
                    ret = dev_instance[i].class->Setup(pdev,req);
                    done = 1;
                    break;
                }
            }
            break;
        default:
            break;
        }
        if (done != 1)
        {
            USBD_CtlError (pdev, req);
            ret = USBD_FAIL;
        }
        break;

    case USB_REQ_TYPE_STANDARD:
        switch (req->bRequest)
        {
        case USB_REQ_GET_DESCRIPTOR:
        {
            pbuf = USBD_COMP_FindDescriptor(req->wValue >> 8);

            if(pbuf != NULL)
            {
                len = MIN(pbuf[0], req->wLength);

                USBD_CtlSendData (pdev,
                        pbuf,
                        len);
            }
        }
        break;

        case USB_REQ_GET_INTERFACE :
        case USB_REQ_SET_INTERFACE :
            if ((uint8_t)(req->wIndex) <= USBD_MAX_NUM_INTERFACES)
            {
                for (int i = 0; i < CLASS_NUM; i++)
                {
                    if (req->wIndex >= dev_instance[i].minIf && req->wIndex <= dev_instance[i].maxIf)
                    {
                        switchToClass(pdev,&dev_instance[i]);
                        ret = dev_instance[i].class->Setup(pdev,req);
                        done = 1;
                        break;
                    }
                }

            }
            else
            {
                /* 调用错误处理函数（该命令将被 NACK 应答） */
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
 * @brief  USBD_COMP_GetCfgDesc
 *         返回配置描述符
 * @param  length: 指向数据长度的指针
 * @retval 指向描述符缓冲区的指针
 */
static uint8_t  *USBD_COMP_GetCfgDesc (uint16_t *length)
{
    *length = sizeof (USBD_COMP_CfgDesc);
    return USBD_COMP_CfgDesc;
}


/**
 * @brief  USBD_COMP_DataIn
 *         处理数据 IN 阶段
 * @param  pdev: 设备实例句柄
 * @param  epnum: 端点编号
 * @retval 状态
 */
static uint8_t  USBD_COMP_DataIn (USBD_HandleTypeDef *pdev,
        uint8_t epnum)
{
    uint8_t retval = USBD_OK;
    if (epnum <= USBD_MAX_EP)
    {
        uint8_t classIdx = usbdEpMap.in[epnum];

        if (classIdx < CLASS_NUM)
        {
            if (dev_instance[classIdx].class->DataIn != NULL)
            {
                switchToClass(pdev,&dev_instance[classIdx]);
                retval = dev_instance[classIdx].class->DataIn(pdev,epnum);
            }
        }
    }
    return retval;
}

/**
 * @brief  USBD_COMP_EP0_RxReady
 *         处理 EP0 接收就绪事件
 * @param  pdev: 设备实例句柄
 * @retval 状态
 */
static uint8_t  USBD_COMP_EP0_RxReady (USBD_HandleTypeDef *pdev)
{
    uint8_t retval = USBD_OK;
    for (int i = 0; i < CLASS_NUM; i++)
    {
            if (dev_instance[i].class->EP0_RxReady != NULL)
            {
                switchToClass(pdev,&dev_instance[i]);
                retval = dev_instance[i].class->EP0_RxReady(pdev);
            }
            if (retval != USBD_OK)
            {
                break;
            }
    }
    return retval;
}
/**
 * @brief  USBD_COMP_EP0_TxReady
 *         处理 EP0 发送就绪事件
 * @param  pdev: 设备实例句柄
 * @retval 状态
 */
static uint8_t  USBD_COMP_EP0_TxReady (USBD_HandleTypeDef *pdev)
{
    uint8_t retval = USBD_OK;
    for (int i = 0; i < CLASS_NUM; i++)
    {
            if (dev_instance[i].class->EP0_TxSent != NULL)
            {
                switchToClass(pdev,&dev_instance[i]);
                retval = dev_instance[i].class->EP0_TxSent(pdev);
            }
            if (retval != USBD_OK)
            {
                break;
            }
    }
    return retval;
}
/**
 * @brief  USBD_COMP_SOF
 *         处理 SOF（帧起始）事件
 * @param  pdev: 设备实例句柄
 * @retval 状态
 */
static uint8_t  USBD_COMP_SOF (USBD_HandleTypeDef *pdev)
{
    uint8_t retval = USBD_OK;
    for (int i = 0; i < CLASS_NUM; i++)
    {
            if (dev_instance[i].class->SOF != NULL)
            {
                switchToClass(pdev,&dev_instance[i]);
                retval = dev_instance[i].class->SOF(pdev);
                if (retval != USBD_OK)
                {
                    break;
                }
            }
    }
    return retval;
}


/**
 * @brief  USBD_COMP_IsoINIncomplete
 *         处理等时 IN 传输未完成事件
 * @param  pdev: 设备实例句柄
 * @param  epnum: 端点编号
 * @retval 状态
 */
static uint8_t  USBD_COMP_IsoINIncomplete (USBD_HandleTypeDef *pdev, uint8_t epnum)
{
    uint8_t retval = USBD_OK;
    for (int i = 0; i < CLASS_NUM; i++)
    {
            if (dev_instance[i].class->IsoINIncomplete != NULL)
            {
                switchToClass(pdev,&dev_instance[i]);
                retval = dev_instance[i].class->IsoINIncomplete(pdev, epnum);
                if (retval != USBD_OK)
                {
                    break;
                }
            }
    }
    return retval;
}
/**
 * @brief  USBD_COMP_IsoOutIncomplete
 *         处理等时 OUT 传输未完成事件
 * @param  pdev: 设备实例句柄
 * @param  epnum: 端点编号
 * @retval 状态
 */
static uint8_t  USBD_COMP_IsoOutIncomplete (USBD_HandleTypeDef *pdev, uint8_t epnum)
{
    uint8_t retval = USBD_OK;
    for (int i = 0; i < CLASS_NUM; i++)
    {
            if (dev_instance[i].class->IsoOUTIncomplete != NULL)
            {
                switchToClass(pdev,&dev_instance[i]);
                retval = dev_instance[i].class->IsoOUTIncomplete(pdev, epnum);
                if (retval != USBD_OK)
                {
                    break;
                }
            }
    }
    return retval;
}
/**
 * @brief  USBD_COMP_DataOut
 *         处理数据 OUT 阶段
 * @param  pdev: 设备实例句柄
 * @param  epnum: 端点编号
 * @retval 状态
 */
static uint8_t  USBD_COMP_DataOut (USBD_HandleTypeDef *pdev,
        uint8_t epnum)
{
    uint8_t retval = USBD_OK;
    if (epnum <= USBD_MAX_EP)
    {
        uint8_t classIdx = usbdEpMap.out[epnum];

        if (classIdx < CLASS_NUM)
        {
            if (dev_instance[classIdx].class->DataOut != NULL)
            {
                switchToClass(pdev,&dev_instance[classIdx]);
                retval = dev_instance[classIdx].class->DataOut(pdev,epnum);
            }
        }
    }
    return retval;
}



/**
 * @brief  USBD_COMP_GetDeviceQualifierDesc
 *         返回设备限定描述符
 * @param  length: 指向数据长度的指针
 * @retval 指向描述符缓冲区的指针
 */
static uint8_t  *USBD_COMP_GetDeviceQualifierDesc (uint16_t *length)
{
    *length = sizeof (USBD_COMP_DeviceQualifierDesc);
    return USBD_COMP_DeviceQualifierDesc;
}

/**
 * @brief  USBD_COMP_RegisterInterface
 *         注册复合设备接口回调
 * @param  pdev: 设备实例句柄
 * @param  fops: 复合设备接口回调结构体指针
 * @retval 状态
 */
uint8_t  USBD_COMP_RegisterInterface  (USBD_HandleTypeDef   *pdev,
        USBD_COMP_ItfTypeDef *fops)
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
