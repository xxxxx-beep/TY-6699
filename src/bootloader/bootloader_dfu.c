/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **              基于 STM32 的 SDR 收发信机的功能强大的固件                         **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  文件名:     bootloader_dfu.c                                                   **
 **  描述:       STM32F407 板内软件 USB DFU (ST DfuSe 1.1a) 实现                    **
 **              兼容 STM32CubeProgrammer / DfuSeDemo / dfu-util                    **
 **              - 应用区 (0x08010000..0x080FFFFF): 直接扇区擦写与逐扇区全擦        **
 **              - Bootloader (0x08000000..0x08007FFF): 32KB SRAM 暂存 + RAM 搬运   **
 **              - 虚拟 EEPROM (0x08008000..0x0800FFFF): 严格只读保护               **
 **  许可:       GNU GPLv3                                                          **
 ************************************************************************************/

#include "bootloader_dfu.h"

#include <string.h>

#include "stm32f4xx_hal.h"
#include "usbd_core.h"
#include "usbd_ctlreq.h"
#include "usbd_def.h"
#include "usbd_ioreq.h"

#include "bootloader_main.h"
#include "command.h"
#include "flash_if.h"
#include "uhsdr_boot_hw.h"

/* ============================================================================
 * USB DFU 1.1a / ST DfuSe 常量定义
 * ============================================================================ */

#define DFU_VID                     0x0483U
#define DFU_PID                     0xDF11U
#define DFU_BCD_DEVICE              0x2200U
#define DFU_LANGID_STRING           0x0409U

#define DFU_XFER_SIZE               2048U
#define DFU_DESCRIPTOR_TYPE         0x21U
#define DFU_CONFIG_DESC_SIZE        27U

/* DFU 类请求号 (USB DFU 1.1 Table 3.2) */
#define DFU_REQ_DETACH              0x00U
#define DFU_REQ_DNLOAD              0x01U
#define DFU_REQ_UPLOAD              0x02U
#define DFU_REQ_GETSTATUS           0x03U
#define DFU_REQ_CLRSTATUS           0x04U
#define DFU_REQ_GETSTATE            0x05U
#define DFU_REQ_ABORT               0x06U

/* DfuSe 特殊命令 (wBlockNum == 0) */
#define DFUSE_CMD_GETCOMMANDS       0x00U
#define DFUSE_CMD_SETADDRESSPOINTER 0x21U
#define DFUSE_CMD_ERASE             0x41U

/* DFU 状态码 (USB DFU 1.1 Table 6.1) */
#define DFU_STATE_IDLE              0x02U
#define DFU_STATE_DNLOAD_SYNC       0x03U
#define DFU_STATE_DNLOAD_BUSY       0x04U
#define DFU_STATE_DNLOAD_IDLE       0x05U
#define DFU_STATE_MANIFEST_SYNC     0x06U
#define DFU_STATE_MANIFEST          0x07U
#define DFU_STATE_UPLOAD_IDLE       0x09U
#define DFU_STATE_ERROR             0x0AU

/* DFU 错误码 (USB DFU 1.1 Section 6.1.2) */
#define DFU_STATUS_OK               0x00U
#define DFU_STATUS_ERR_TARGET       0x01U
#define DFU_STATUS_ERR_FILE         0x02U
#define DFU_STATUS_ERR_WRITE        0x03U
#define DFU_STATUS_ERR_ERASE        0x04U
#define DFU_STATUS_ERR_ADDRESS      0x08U
#define DFU_STATUS_ERR_STALLEDPKT   0x0FU

/*
 * DfuSe Flash 布局描述字符串 (UM0412):
 *   Sector 0..1 (0x08000000 - 0x08007FFF): 2 * 16KB, 'g' (BL 自升级: RAM 暂存 + Leave 时搬运)
 *   Sector 2..3 (0x08008000 - 0x0800FFFF): 2 * 16KB, 'a' (虚拟 EEPROM: 严格只读保护)
 *   Sector 4    (0x08010000 - 0x0801FFFF): 1 * 64KB, 'g' (应用起始)
 *   Sector 5..11(0x08020000 - 0x080FFFFF): 7 * 128KB,'g' (应用主区)
 */
#define DFU_FLASH_DESC_STR "@Internal Flash  /0x08000000/02*016Kg,02*016Ka,01*064Kg,07*128Kg"

typedef enum
{
    DFU_OP_NONE = 0,
    DFU_OP_EXEC_DNLOAD,
    DFU_OP_MASS_ERASE_STEP,
    DFU_OP_LEAVE
} DfuPendingOp_t;

/* 供 basesw/mcHF/Inc/usb_device.h 与 USBD Core 使用的设备句柄 */
USBD_HandleTypeDef hUsbDeviceFS;
extern volatile uint8_t bl_usb_fs_is_host;

/* DFU EP0 传输与描述符缓冲 (+4 字节便于 32 位 FIFO 读尾部补零对齐) */
static uint8_t  dfu_xfer_buf[DFU_XFER_SIZE + 4U] __attribute__((aligned(4)));
static uint8_t  dfu_status_buf[6];
static uint8_t  dfu_str_desc[160] __attribute__((aligned(4)));

/* ISR 与主循环共享状态 */
static volatile uint8_t        dfu_state           = DFU_STATE_IDLE;
static volatile uint8_t        dfu_status          = DFU_STATUS_OK;
static volatile uint8_t        dfu_alt_setting     = 0U;
static volatile uint16_t       dfu_wblock_num      = 0U;
static volatile uint16_t       dfu_wlength         = 0U;
static volatile uint32_t       dfu_data_ptr        = APPLICATION_ADDRESS;
static volatile uint8_t        dfu_rx_ready        = 0U;
static volatile uint8_t        dfu_buf_locked      = 0U;
static volatile uint8_t        dfu_tx_expect_op    = 0U;
static volatile uint32_t       dfu_session_gen     = 0U;
static volatile DfuPendingOp_t dfu_pending_op      = DFU_OP_NONE;
static volatile uint8_t        dfu_op_armed        = 0U;
static volatile uint32_t       dfu_op_arm_tick     = 0U;
static volatile uint32_t       dfu_op_delay_ms     = 5U;
static volatile uint8_t        dfu_configured      = 0U;
static volatile uint8_t        dfu_busy            = 0U;
static volatile uint32_t       dfu_sectors_erased  = 0U;
static volatile uint32_t       dfu_bytes_written   = 0U;

/* 逐扇区 Mass Erase 状态 (仅擦除应用区 Sector 4..11, 避免单次阻塞 > 2s 触发主机超时) */
static volatile uint8_t        dfu_mass_erase_active    = 0U;
static volatile uint32_t       dfu_mass_erase_next_addr = APPLICATION_ADDRESS;

/* Bootloader RAM 暂存状态 (复用 command.c 的 32 KB bl_shared_32k_buf) */
static volatile uint8_t        bl_stage_active      = 0U;
static volatile uint8_t        bl_stage_dirty       = 0U;
static volatile uint8_t        bl_stage_sector_mask = 0U;
static volatile uint32_t       bl_stage_max_end     = 0U;

/* ============================================================================
 * USB 描述符定义
 * ============================================================================ */

static uint8_t dfu_device_desc[USB_LEN_DEV_DESC] __attribute__((aligned(4))) =
{
    0x12U,
    USB_DESC_TYPE_DEVICE,
    0x00U, 0x02U,                /* bcdUSB = 2.00 */
    0x00U, 0x00U, 0x00U,
    USB_MAX_EP0_SIZE,
    LOBYTE(DFU_VID), HIBYTE(DFU_VID),
    LOBYTE(DFU_PID), HIBYTE(DFU_PID),
    LOBYTE(DFU_BCD_DEVICE), HIBYTE(DFU_BCD_DEVICE),
    USBD_IDX_MFC_STR,
    USBD_IDX_PRODUCT_STR,
    USBD_IDX_SERIAL_STR,
    0x01U
};

static uint8_t dfu_config_desc[DFU_CONFIG_DESC_SIZE] __attribute__((aligned(4))) =
{
    /* Configuration Descriptor (9 bytes) */
    0x09U,
    USB_DESC_TYPE_CONFIGURATION,
    LOBYTE(DFU_CONFIG_DESC_SIZE),
    HIBYTE(DFU_CONFIG_DESC_SIZE),
    0x01U,
    0x01U,
    0x00U,
    0xC0U,                       /* Self-powered */
    0x32U,                       /* 100 mA */

    /* DFU Interface Descriptor (9 bytes) */
    0x09U,
    USB_DESC_TYPE_INTERFACE,
    0x00U,
    0x00U,
    0x00U,                       /* 仅控制端点 EP0 */
    0xFEU,                       /* Application Specific */
    0x01U,                       /* DFU */
    0x02U,                       /* DFU Mode */
    USBD_IDX_INTERFACE_STR,

    /* DFU Functional Descriptor (9 bytes) */
    0x09U,
    DFU_DESCRIPTOR_TYPE,
    0x0BU,                       /* CanDnload | CanUpload | WillDetach */
    0xFFU, 0x00U,                /* wDetachTimeOut: 255 ms */
    LOBYTE(DFU_XFER_SIZE),
    HIBYTE(DFU_XFER_SIZE),       /* wTransferSize: 2048 */
    0x1AU, 0x01U                 /* bcdDFUVersion: 1.1a (DfuSe) */
};

static uint8_t dfu_lang_id_desc[USB_LEN_LANGID_STR_DESC] __attribute__((aligned(4))) =
{
    USB_LEN_LANGID_STR_DESC,
    USB_DESC_TYPE_STRING,
    LOBYTE(DFU_LANGID_STRING),
    HIBYTE(DFU_LANGID_STRING)
};

static const uint8_t dfu_get_commands_resp[3] =
{
    DFUSE_CMD_GETCOMMANDS,
    DFUSE_CMD_SETADDRESSPOINTER,
    DFUSE_CMD_ERASE
};

static uint32_t dfu_get_flash_end(void)
{
    return USER_FLASH_STARTADDRESS + (STM32_GetFlashSize() * 1024U);
}

static uint32_t dfu_read_u32_le(const uint8_t* p)
{
    return ((uint32_t)p[0]) |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static void dfu_format_hex(uint32_t value, char* out, uint8_t nibbles)
{
    static const char hex_chars[] = "0123456789ABCDEF";
    for (uint8_t i = 0U; i < nibbles; i++)
    {
        uint8_t shift = (uint8_t)((nibbles - 1U - i) * 4U);
        out[i] = hex_chars[(value >> shift) & 0x0FU];
    }
}

/* ============================================================================
 * Bootloader RAM 暂存辅助函数
 * ============================================================================ */

static void bl_stage_init_if_needed(void)
{
    if (bl_stage_active == 0U)
    {
        /* 首次进入 BL 暂存时先镜像现有 32 KB Flash, 确保只改 Sector 0 时 Sector 1 不丢失 */
        memcpy(bl_shared_32k_buf, (const void*)USER_FLASH_STARTADDRESS, BOOTLOADER_FLASH_SIZE);
        bl_stage_active      = 1U;
        bl_stage_dirty       = 0U;
        bl_stage_sector_mask = 0U;
        bl_stage_max_end     = 0U;
    }
}

static bool dfu_is_valid_staged_bl(void)
{
    if (bl_stage_dirty == 0U ||
        bl_stage_max_end < 0x200U ||
        bl_stage_max_end > BOOTLOADER_FLASH_SIZE)
    {
        return false;
    }

    uint32_t sp    = dfu_read_u32_le(&bl_shared_32k_buf[0]);
    uint32_t reset = dfu_read_u32_le(&bl_shared_32k_buf[4]);

    /* 校验新 BL 的主栈指针 (128 KB SRAM 且 8 字节对齐) 与复位向量 (Thumb 位且落在 Sector 0-1) */
    if (sp < SRAM_BASE || sp > (SRAM_BASE + (128U * 1024U)) || (sp & 7U) != 0U)
    {
        return false;
    }
    if ((reset & 1U) == 0U ||
        reset < USER_FLASH_STARTADDRESS ||
        reset >= BOOTLOADER_FLASH_END)
    {
        return false;
    }
    return true;
}

/* ============================================================================
 * USBD 描述符回调
 * ============================================================================ */

static uint8_t* DFU_GetDeviceDescriptor(USBD_SpeedTypeDef speed, uint16_t* length)
{
    (void)speed;
    *length = sizeof(dfu_device_desc);
    return dfu_device_desc;
}

static uint8_t* DFU_GetLangIDStrDescriptor(USBD_SpeedTypeDef speed, uint16_t* length)
{
    (void)speed;
    *length = sizeof(dfu_lang_id_desc);
    return dfu_lang_id_desc;
}

static uint8_t* DFU_GetStr(const char* s, uint16_t* length)
{
    USBD_GetString((uint8_t*)s, dfu_str_desc, length);
    return dfu_str_desc;
}

static uint8_t* DFU_GetManufacturerStrDescriptor(USBD_SpeedTypeDef speed, uint16_t* length)
{
    (void)speed;
    return DFU_GetStr("STMicroelectronics", length);
}

static uint8_t* DFU_GetProductStrDescriptor(USBD_SpeedTypeDef speed, uint16_t* length)
{
    (void)speed;
    return DFU_GetStr("6699 SDR DFU", length);
}

static uint8_t* DFU_GetSerialStrDescriptor(USBD_SpeedTypeDef speed, uint16_t* length)
{
    (void)speed;
    const uint32_t* uid = (const uint32_t*)UID_BASE;
    char serial[13];
    dfu_format_hex(uid[0] + uid[2], &serial[0], 8U);
    dfu_format_hex(uid[1] >> 16, &serial[8], 4U);
    serial[12] = '\0';
    return DFU_GetStr(serial, length);
}

static uint8_t* DFU_GetConfigurationStrDescriptor(USBD_SpeedTypeDef speed, uint16_t* length)
{
    (void)speed;
    return DFU_GetStr("DFU", length);
}

static uint8_t* DFU_GetInterfaceStrDescriptor(USBD_SpeedTypeDef speed, uint16_t* length)
{
    (void)speed;
    return DFU_GetStr(DFU_FLASH_DESC_STR, length);
}

static USBD_DescriptorsTypeDef dfu_descriptors =
{
    DFU_GetDeviceDescriptor,
    DFU_GetLangIDStrDescriptor,
    DFU_GetManufacturerStrDescriptor,
    DFU_GetProductStrDescriptor,
    DFU_GetSerialStrDescriptor,
    DFU_GetConfigurationStrDescriptor,
    DFU_GetInterfaceStrDescriptor
};

/* ============================================================================
 * DFU 类协议处理 (中断上下文：严禁在 ISR 中执行阻塞 Flash 擦写)
 * ============================================================================ */

static void dfu_reset_session_state(void)
{
    dfu_session_gen++;
    dfu_state             = DFU_STATE_IDLE;
    dfu_status            = DFU_STATUS_OK;
    dfu_alt_setting       = 0U;
    dfu_wblock_num        = 0U;
    dfu_wlength           = 0U;
    dfu_data_ptr          = APPLICATION_ADDRESS;
    dfu_rx_ready          = 0U;
    dfu_tx_expect_op      = 0U;
    dfu_busy              = 0U;
    dfu_mass_erase_active = 0U;
    /* 如果主机已触发离开 DFU 复位流程, USB 复位时不要取消重启/提交 */
    if (dfu_pending_op != DFU_OP_LEAVE)
    {
        dfu_pending_op = DFU_OP_NONE;
        dfu_op_armed   = 0U;
    }
}

static uint8_t DFU_Init(USBD_HandleTypeDef* pdev, uint8_t cfgidx)
{
    (void)cfgidx;
    /* 必须设置非空 pClassData, 否则 USBD_LL_Reset 不会回调 DFU_DeInit */
    pdev->pClassData = dfu_xfer_buf;
    dfu_reset_session_state();
    dfu_configured = 1U;
    return USBD_OK;
}

static uint8_t DFU_DeInit(USBD_HandleTypeDef* pdev, uint8_t cfgidx)
{
    (void)cfgidx;
    pdev->pClassData = NULL;
    dfu_configured   = 0U;
    dfu_reset_session_state();
    return USBD_OK;
}

static uint32_t dfu_sector_erase_timeout_ms(uint32_t addr)
{
    if (addr < BOOTLOADER_FLASH_END)
    {
        /* Sector 0-1 在下载阶段仅暂存于 SRAM */
        return 5U;
    }
    /* 按 DS8626 x32 最坏值加余量: Sector 4 (64KB) max 1.1s, Sector 5..11 (128KB) max 2.0s */
    return (addr >= 0x08020000U) ? 2200U : 1200U;
}

static uint32_t dfu_estimate_poll_timeout_ms(void)
{
    if (dfu_wblock_num == 0U)
    {
        if (dfu_wlength >= 1U && dfu_xfer_buf[0] == DFUSE_CMD_SETADDRESSPOINTER)
        {
            return 5U;
        }
        if (dfu_wlength >= 1U && dfu_xfer_buf[0] == DFUSE_CMD_ERASE)
        {
            if (dfu_wlength == 1U)
            {
                /* 逐扇区全擦第一步: Sector 4 (64KB) */
                return 1200U;
            }
            if (dfu_wlength == 5U)
            {
                return dfu_sector_erase_timeout_ms(dfu_read_u32_le(&dfu_xfer_buf[1]));
            }
        }
        return 10U;
    }
    if (dfu_data_ptr < BOOTLOADER_FLASH_END)
    {
        return 5U;
    }
    /* 2048 B = 512 次 32 位写入 (DS8626 max ~51 ms), 上报 100 ms 留足余量 */
    return 100U;
}

static void dfu_handle_getstatus(USBD_HandleTypeDef* pdev)
{
    uint32_t poll_ms = 0U;

    if (dfu_state == DFU_STATE_DNLOAD_SYNC && dfu_rx_ready != 0U)
    {
        dfu_rx_ready     = 0U;
        dfu_state        = DFU_STATE_DNLOAD_BUSY;
        dfu_busy         = 1U;
        poll_ms          = dfu_estimate_poll_timeout_ms();
        dfu_pending_op   = DFU_OP_EXEC_DNLOAD;
        dfu_op_armed     = 0U;
        dfu_op_delay_ms  = 5U;
        dfu_tx_expect_op = 1U;
    }
    else if (dfu_state == DFU_STATE_DNLOAD_BUSY &&
             dfu_mass_erase_active != 0U &&
             dfu_pending_op == DFU_OP_NONE &&
             dfu_buf_locked == 0U)
    {
        /* 逐扇区 Mass Erase: 上一扇区已完成, 主机再次轮询时安排下一个扇区 */
        poll_ms          = dfu_sector_erase_timeout_ms(dfu_mass_erase_next_addr);
        dfu_pending_op   = DFU_OP_MASS_ERASE_STEP;
        dfu_op_armed     = 0U;
        dfu_op_delay_ms  = 5U;
        dfu_tx_expect_op = 1U;
    }
    else if (dfu_state == DFU_STATE_MANIFEST_SYNC)
    {
        dfu_state        = DFU_STATE_MANIFEST;
        poll_ms          = 50U;
        dfu_pending_op   = DFU_OP_LEAVE;
        dfu_op_armed     = 0U;
        dfu_op_delay_ms  = 50U;
        dfu_tx_expect_op = 1U;
    }
    else if (dfu_state == DFU_STATE_DNLOAD_BUSY || dfu_state == DFU_STATE_MANIFEST)
    {
        poll_ms = 50U;
    }

    dfu_status_buf[0] = dfu_status;
    dfu_status_buf[1] = (uint8_t)(poll_ms & 0xFFU);
    dfu_status_buf[2] = (uint8_t)((poll_ms >> 8) & 0xFFU);
    dfu_status_buf[3] = (uint8_t)((poll_ms >> 16) & 0xFFU);
    dfu_status_buf[4] = dfu_state;
    dfu_status_buf[5] = 0x00U;

    USBD_CtlSendData(pdev, dfu_status_buf, 6U);
}

static uint8_t dfu_handle_upload(USBD_HandleTypeDef* pdev, USBD_SetupReqTypedef* req)
{
    if (dfu_buf_locked != 0U ||
        (dfu_state != DFU_STATE_IDLE &&
         dfu_state != DFU_STATE_UPLOAD_IDLE &&
         dfu_state != DFU_STATE_DNLOAD_IDLE))
    {
        USBD_CtlError(pdev, req);
        return USBD_FAIL;
    }

    if (req->wLength == 0U)
    {
        dfu_state = DFU_STATE_IDLE;
        return USBD_OK;
    }

    if (req->wLength > DFU_XFER_SIZE)
    {
        dfu_status = DFU_STATUS_ERR_STALLEDPKT;
        dfu_state  = DFU_STATE_ERROR;
        USBD_CtlError(pdev, req);
        return USBD_FAIL;
    }

    if (req->wValue == 0U)
    {
        /* DfuSe Get Command: 返回支持的命令列表 */
        uint16_t len = MIN(req->wLength, (uint16_t)sizeof(dfu_get_commands_resp));
        dfu_state = DFU_STATE_UPLOAD_IDLE;
        USBD_CtlSendData(pdev, (uint8_t*)dfu_get_commands_resp, len);
        return USBD_OK;
    }

    if (req->wValue >= 2U)
    {
        /* 与 U 盘备份保持一致: 开启读保护时禁止通过 UPLOAD 读出 Flash */
        if (flashIf_ReadOutProtectionStatus() != RESET)
        {
            dfu_status = DFU_STATUS_ERR_TARGET;
            dfu_state  = DFU_STATE_ERROR;
            USBD_CtlError(pdev, req);
            return USBD_FAIL;
        }

        uint32_t flash_end = dfu_get_flash_end();
        uint32_t offset    = (uint32_t)(req->wValue - 2U) * DFU_XFER_SIZE;
        uint32_t addr      = dfu_data_ptr + offset;

        if (addr >= USER_FLASH_STARTADDRESS && addr < flash_end)
        {
            uint32_t avail    = flash_end - addr;
            uint16_t send_len = (req->wLength <= avail) ? req->wLength : (uint16_t)avail;

            /* 拷入 4 字节对齐的 SRAM 缓冲并在尾部补零, 防止 USB_WritePacket 32 位取数越过 Flash 末端 */
            for (uint16_t i = 0U; i < send_len; i++)
            {
                uint32_t cur = addr + i;
                if (bl_stage_dirty != 0U && cur < BOOTLOADER_FLASH_END)
                {
                    dfu_xfer_buf[i] = bl_shared_32k_buf[cur - USER_FLASH_STARTADDRESS];
                }
                else
                {
                    dfu_xfer_buf[i] = *(const uint8_t*)cur;
                }
            }
            for (uint16_t i = send_len; (i & 3U) != 0U; i++)
            {
                dfu_xfer_buf[i] = 0U;
            }

            dfu_state = (send_len < req->wLength || req->wLength < DFU_XFER_SIZE)
                            ? DFU_STATE_IDLE
                            : DFU_STATE_UPLOAD_IDLE;
            USBD_CtlSendData(pdev, dfu_xfer_buf, send_len);
            return USBD_OK;
        }
        if (addr == flash_end)
        {
            dfu_state = DFU_STATE_IDLE;
            USBD_CtlSendData(pdev, dfu_xfer_buf, 0U);
            return USBD_OK;
        }

        dfu_status = DFU_STATUS_ERR_ADDRESS;
        dfu_state  = DFU_STATE_ERROR;
        USBD_CtlError(pdev, req);
        return USBD_FAIL;
    }

    USBD_CtlError(pdev, req);
    return USBD_FAIL;
}

static uint8_t DFU_Setup(USBD_HandleTypeDef* pdev, USBD_SetupReqTypedef* req)
{
    uint8_t req_type = req->bmRequest & USB_REQ_TYPE_MASK;
    bool    is_in    = ((req->bmRequest & 0x80U) != 0U);

    /* 仅接口 0 有效 */
    if (LOBYTE(req->wIndex) != 0U)
    {
        goto stall;
    }

    /* 收到新 SETUP 意味着旧 EP0 传输已结束, 避免后续无关 IN 误触发挂起任务 */
    dfu_tx_expect_op = 0U;

    if (req_type == USB_REQ_TYPE_CLASS)
    {
        switch (req->bRequest)
        {
        case DFU_REQ_DETACH:
            if (is_in || req->wLength != 0U || dfu_buf_locked != 0U)
            {
                goto stall;
            }
            if (bl_stage_dirty != 0U && !dfu_is_valid_staged_bl())
            {
                dfu_status = DFU_STATUS_ERR_FILE;
                dfu_state  = DFU_STATE_ERROR;
                goto stall;
            }
            dfu_pending_op  = DFU_OP_LEAVE;
            dfu_op_armed    = 1U;
            dfu_op_arm_tick = HAL_GetTick();
            dfu_op_delay_ms = 50U;
            return USBD_OK;

        case DFU_REQ_DNLOAD:
            if (is_in || dfu_buf_locked != 0U ||
                (dfu_state != DFU_STATE_IDLE && dfu_state != DFU_STATE_DNLOAD_IDLE))
            {
                dfu_status = DFU_STATUS_ERR_STALLEDPKT;
                dfu_state  = DFU_STATE_ERROR;
                goto stall;
            }
            if (req->wLength == 0U)
            {
                if (bl_stage_dirty != 0U && !dfu_is_valid_staged_bl())
                {
                    dfu_status = DFU_STATUS_ERR_FILE;
                    dfu_state  = DFU_STATE_ERROR;
                    goto stall;
                }
                dfu_state = DFU_STATE_MANIFEST_SYNC;
                return USBD_OK;
            }
            if (req->wLength > DFU_XFER_SIZE)
            {
                dfu_status = DFU_STATUS_ERR_STALLEDPKT;
                dfu_state  = DFU_STATE_ERROR;
                goto stall;
            }
            dfu_wblock_num = req->wValue;
            dfu_wlength    = req->wLength;
            dfu_rx_ready   = 0U;
            dfu_state      = DFU_STATE_DNLOAD_SYNC;
            USBD_CtlPrepareRx(pdev, dfu_xfer_buf, req->wLength);
            return USBD_OK;

        case DFU_REQ_UPLOAD:
            if (!is_in)
            {
                goto stall;
            }
            return dfu_handle_upload(pdev, req);

        case DFU_REQ_GETSTATUS:
            if (!is_in || req->wLength < 6U)
            {
                goto stall;
            }
            dfu_handle_getstatus(pdev);
            return USBD_OK;

        case DFU_REQ_CLRSTATUS:
        case DFU_REQ_ABORT:
            if (is_in || req->wLength != 0U || dfu_buf_locked != 0U ||
                dfu_state == DFU_STATE_DNLOAD_BUSY ||
                (req->bRequest == DFU_REQ_CLRSTATUS &&
                 dfu_state != DFU_STATE_ERROR && dfu_state != DFU_STATE_IDLE))
            {
                goto stall;
            }
            dfu_reset_session_state();
            return USBD_OK;

        case DFU_REQ_GETSTATE:
        {
            static uint8_t state_byte;
            if (!is_in || req->wLength < 1U)
            {
                goto stall;
            }
            state_byte = dfu_state;
            USBD_CtlSendData(pdev, &state_byte, 1U);
            return USBD_OK;
        }

        default:
            goto stall;
        }
    }

    if (req_type == USB_REQ_TYPE_STANDARD)
    {
        if (req->bRequest == USB_REQ_GET_DESCRIPTOR &&
            is_in && (uint8_t)(req->wValue >> 8) == DFU_DESCRIPTOR_TYPE)
        {
            USBD_CtlSendData(pdev, &dfu_config_desc[18], MIN(9U, req->wLength));
            return USBD_OK;
        }
        if (req->bRequest == USB_REQ_GET_INTERFACE && is_in && req->wLength >= 1U)
        {
            static uint8_t alt;
            alt = dfu_alt_setting;
            USBD_CtlSendData(pdev, &alt, 1U);
            return USBD_OK;
        }
        if (req->bRequest == USB_REQ_SET_INTERFACE &&
            !is_in && req->wLength == 0U && LOBYTE(req->wValue) == 0U)
        {
            dfu_alt_setting = 0U;
            return USBD_OK;
        }
        if (req->bRequest == USB_REQ_GET_STATUS && is_in && req->wLength >= 2U)
        {
            static uint8_t zero_status[2] = {0U, 0U};
            USBD_CtlSendData(pdev, zero_status, 2U);
            return USBD_OK;
        }
    }

stall:
    USBD_CtlError(pdev, req);
    return USBD_FAIL;
}

static uint8_t DFU_EP0_RxReady(USBD_HandleTypeDef* pdev)
{
    if (dfu_state == DFU_STATE_DNLOAD_SYNC)
    {
        /* 校验主机实际送达的累计字节数, 防止短包让缓冲残留数据进入烧录 */
        uint32_t last_pkt = USBD_LL_GetRxDataSize(pdev, 0U);
        uint32_t prev_rx  = pdev->ep_out[0].total_length - pdev->ep_out[0].rem_length;
        if ((prev_rx + last_pkt) == dfu_wlength)
        {
            dfu_rx_ready = 1U;
        }
        else
        {
            dfu_status = DFU_STATUS_ERR_STALLEDPKT;
            dfu_state  = DFU_STATE_ERROR;
        }
    }
    return USBD_OK;
}

static uint8_t DFU_EP0_TxSent(USBD_HandleTypeDef* pdev)
{
    (void)pdev;
    /* 仅当本次 EP0 IN 确实是对应的 DFU_GETSTATUS 回复时才允许武装挂起任务 */
    if (dfu_tx_expect_op != 0U && dfu_pending_op != DFU_OP_NONE && dfu_op_armed == 0U)
    {
        dfu_tx_expect_op = 0U;
        dfu_op_arm_tick  = HAL_GetTick();
        dfu_op_armed     = 1U;
    }
    return USBD_OK;
}

static uint8_t* DFU_GetCfgDesc(uint16_t* length)
{
    *length = sizeof(dfu_config_desc);
    return dfu_config_desc;
}

static USBD_ClassTypeDef usbd_dfu_class =
{
    DFU_Init,
    DFU_DeInit,
    DFU_Setup,
    DFU_EP0_TxSent,
    DFU_EP0_RxReady,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    DFU_GetCfgDesc,
    NULL,
    NULL
};

/* ============================================================================
 * 主循环 Flash 擦写执行与对外接口
 * ============================================================================ */

static uint32_t dfu_next_app_sector_addr(uint32_t addr)
{
    /* Sector 4 为 64 KB (0x08010000), Sector 5..11 为 128 KB (0x08020000 起) */
    if (addr < 0x08020000U)
    {
        return 0x08020000U;
    }
    return addr + 0x00020000U;
}

static uint8_t dfu_erase_one_app_sector(uint32_t erase_addr)
{
    uint8_t err = DFU_STATUS_OK;
    mchfBl_PinOn(LEDRED);
    flashIf_FlashUnlock();
    if (flashIf_EraseSectors(erase_addr, 1U) == HAL_OK)
    {
        dfu_sectors_erased++;
    }
    else
    {
        err = DFU_STATUS_ERR_ERASE;
    }
    flashIf_FlashLock();
    mchfBl_PinOff(LEDRED);
    return err;
}

static void dfu_commit_op_result(uint32_t snap_gen, uint8_t err, bool keep_busy_mass_erase)
{
    __disable_irq();
    dfu_buf_locked = 0U;
    if (snap_gen == dfu_session_gen)
    {
        dfu_status = err;
        __DMB();
        if (err != DFU_STATUS_OK)
        {
            dfu_mass_erase_active = 0U;
            dfu_state             = DFU_STATE_ERROR;
            dfu_busy              = 0U;
        }
        else if (keep_busy_mass_erase)
        {
            dfu_state = DFU_STATE_DNLOAD_BUSY;
            dfu_busy  = 1U;
        }
        else
        {
            dfu_mass_erase_active = 0U;
            dfu_state             = DFU_STATE_DNLOAD_IDLE;
            dfu_busy              = 0U;
        }
    }
    __enable_irq();
}

static void dfu_execute_download(uint16_t wblock, uint16_t wlen, uint32_t data_ptr, uint32_t snap_gen)
{
    uint32_t flash_end            = dfu_get_flash_end();
    uint8_t  err                  = DFU_STATUS_OK;
    bool     keep_busy_mass_erase = false;

    if (wblock == 0U)
    {
        /* DfuSe 特殊命令 */
        if (wlen == 5U && dfu_xfer_buf[0] == DFUSE_CMD_SETADDRESSPOINTER)
        {
            uint32_t new_addr = dfu_read_u32_le(&dfu_xfer_buf[1]);
            if (new_addr >= USER_FLASH_STARTADDRESS && new_addr <= flash_end)
            {
                __disable_irq();
                if (snap_gen == dfu_session_gen)
                {
                    dfu_data_ptr = new_addr;
                }
                __enable_irq();
            }
            else
            {
                err = DFU_STATUS_ERR_ADDRESS;
            }
        }
        else if (wlen == 1U && dfu_xfer_buf[0] == DFUSE_CMD_ERASE)
        {
            /* 逐扇区全擦仅擦除应用区 (Sector 4..11), 每次只擦 1 个扇区防主机超时 */
            err = dfu_erase_one_app_sector(APPLICATION_ADDRESS);
            if (err == DFU_STATUS_OK)
            {
                uint32_t next_addr = dfu_next_app_sector_addr(APPLICATION_ADDRESS);
                if (next_addr < flash_end)
                {
                    dfu_mass_erase_next_addr = next_addr;
                    dfu_mass_erase_active    = 1U;
                    keep_busy_mass_erase     = true;
                }
            }
        }
        else if (wlen == 5U && dfu_xfer_buf[0] == DFUSE_CMD_ERASE)
        {
            uint32_t erase_addr = dfu_read_u32_le(&dfu_xfer_buf[1]);
            if (erase_addr >= USER_FLASH_STARTADDRESS && erase_addr < BOOTLOADER_FLASH_END)
            {
                /* Bootloader 扇区 (Sector 0-1): 仅在 SRAM 暂存区标记擦除, 绝不在线擦 Flash */
                bl_stage_init_if_needed();
                if (erase_addr < (USER_FLASH_STARTADDRESS + 16384U))
                {
                    memset(&bl_shared_32k_buf[0], 0xFF, 16384U);
                    bl_stage_sector_mask |= 0x01U;
                }
                else
                {
                    memset(&bl_shared_32k_buf[16384U], 0xFF, 16384U);
                    bl_stage_sector_mask |= 0x02U;
                }
                dfu_sectors_erased++;
            }
            else if (erase_addr >= APPLICATION_ADDRESS && erase_addr < flash_end)
            {
                err = dfu_erase_one_app_sector(erase_addr);
            }
            else
            {
                /* 拒绝擦除 Sector 2-3 (0x08008000 - 0x0800FFFF 虚拟 EEPROM) 及非法地址 */
                err = DFU_STATUS_ERR_ADDRESS;
            }
        }
        else
        {
            err = DFU_STATUS_ERR_TARGET;
        }
    }
    else if (wblock >= 2U)
    {
        uint32_t offset = (uint32_t)(wblock - 2U) * DFU_XFER_SIZE;
        uint32_t addr   = data_ptr + offset;
        uint32_t len    = wlen;

        if (addr >= USER_FLASH_STARTADDRESS &&
            addr < BOOTLOADER_FLASH_END &&
            len <= (BOOTLOADER_FLASH_END - addr))
        {
            /* 写入 Bootloader RAM 暂存区 (严格限制在 0x08000000 - 0x08007FFF) */
            bl_stage_init_if_needed();
            uint32_t rel = addr - USER_FLASH_STARTADDRESS;
            memcpy(&bl_shared_32k_buf[rel], dfu_xfer_buf, len);
            if ((rel + len) > bl_stage_max_end)
            {
                bl_stage_max_end = rel + len;
            }
            if (rel < 16384U)
            {
                bl_stage_sector_mask |= 0x01U;
            }
            if ((rel + len) > 16384U)
            {
                bl_stage_sector_mask |= 0x02U;
            }
            bl_stage_dirty = 1U;
            dfu_bytes_written += len;
        }
        else if (addr >= APPLICATION_ADDRESS &&
                 addr < flash_end &&
                 len <= (flash_end - addr))
        {
            mchfBl_PinOn(LEDRED);
            flashIf_FlashUnlock();
            if (flashIf_ProgramBuffer(addr, dfu_xfer_buf, len) == HAL_OK)
            {
                dfu_bytes_written += len;
            }
            else
            {
                err = DFU_STATUS_ERR_WRITE;
            }
            flashIf_FlashLock();
            mchfBl_PinOff(LEDRED);
        }
        else
        {
            /* 拒绝写入虚拟 EEPROM (0x08008000 - 0x0800FFFF) 或越界地址 */
            err = DFU_STATUS_ERR_ADDRESS;
        }
    }
    else
    {
        err = DFU_STATUS_ERR_TARGET;
    }

    dfu_commit_op_result(snap_gen, err, keep_busy_mass_erase);
}

static void dfu_execute_mass_erase_step(uint32_t sector_addr, uint32_t snap_gen)
{
    uint32_t flash_end            = dfu_get_flash_end();
    uint8_t  err                  = dfu_erase_one_app_sector(sector_addr);
    bool     keep_busy_mass_erase = false;

    if (err == DFU_STATUS_OK)
    {
        uint32_t next_addr = dfu_next_app_sector_addr(sector_addr);
        if (next_addr < flash_end)
        {
            dfu_mass_erase_next_addr = next_addr;
            keep_busy_mass_erase     = true;
        }
    }

    dfu_commit_op_result(snap_gen, err, keep_busy_mass_erase);
}

bool Bootloader_DFU_CommitStagedBL(void)
{
    if (!dfu_is_valid_staged_bl())
    {
        return false;
    }

    Bootloader_DFU_Stop();
    HAL_Delay(50);

    mchfBl_PinOn(LEDRED);
    mchfBl_PinOff(LEDGREEN);

    /* 彻底关闭中断与 SysTick, 随后进入 SRAM 驻留搬运函数擦写 Sector 0-1 并复位 */
    __disable_irq();
    SysTick->CTRL = 0U;
    flashIf_CommitBootloaderFromRam((const uint32_t*)bl_shared_32k_buf,
                                    bl_stage_max_end,
                                    bl_stage_sector_mask,
                                    BOOT_REBOOT);
}

void Bootloader_DFU_Start(void)
{
    bl_usb_fs_is_host     = 0U;
    dfu_configured        = 0U;
    dfu_sectors_erased    = 0U;
    dfu_bytes_written     = 0U;
    dfu_pending_op        = DFU_OP_NONE;
    dfu_op_armed          = 0U;
    dfu_buf_locked        = 0U;
    bl_stage_active       = 0U;
    bl_stage_dirty        = 0U;
    bl_stage_sector_mask  = 0U;
    bl_stage_max_end      = 0U;
    dfu_reset_session_state();

    USBD_Init(&hUsbDeviceFS, &dfu_descriptors, DEVICE_FS);
    USBD_RegisterClass(&hUsbDeviceFS, &usbd_dfu_class);
    USBD_Start(&hUsbDeviceFS);
}

void Bootloader_DFU_Stop(void)
{
    /* USBD_Stop 已断开 D+ 上拉并关闭中断, 随后即关机或硬件复位, 无需再调 DeInit */
    USBD_Stop(&hUsbDeviceFS);
    dfu_configured = 0U;
}

void Bootloader_DFU_Task(void)
{
    if (dfu_pending_op == DFU_OP_NONE || dfu_op_armed == 0U)
    {
        return;
    }

    if ((HAL_GetTick() - dfu_op_arm_tick) < dfu_op_delay_ms)
    {
        return;
    }

    DfuPendingOp_t op;
    uint16_t       snap_wblock;
    uint16_t       snap_wlen;
    uint32_t       snap_data_ptr;
    uint32_t       snap_gen;
    uint32_t       snap_mass_addr;

    /* 原子领取完整任务快照并锁定 dfu_xfer_buf, 防止 ISR 在擦写期间覆盖缓冲区 */
    __disable_irq();
    if (dfu_pending_op == DFU_OP_NONE || dfu_op_armed == 0U)
    {
        __enable_irq();
        return;
    }
    op             = dfu_pending_op;
    snap_wblock    = dfu_wblock_num;
    snap_wlen      = dfu_wlength;
    snap_data_ptr  = dfu_data_ptr;
    snap_gen       = dfu_session_gen;
    snap_mass_addr = dfu_mass_erase_next_addr;
    dfu_pending_op = DFU_OP_NONE;
    dfu_op_armed   = 0U;
    if (op == DFU_OP_EXEC_DNLOAD || op == DFU_OP_MASS_ERASE_STEP)
    {
        dfu_buf_locked = 1U;
    }
    __enable_irq();

    if (op == DFU_OP_EXEC_DNLOAD)
    {
        dfu_execute_download(snap_wblock, snap_wlen, snap_data_ptr, snap_gen);
    }
    else if (op == DFU_OP_MASS_ERASE_STEP)
    {
        dfu_execute_mass_erase_step(snap_mass_addr, snap_gen);
    }
    else if (op == DFU_OP_LEAVE)
    {
        if (bl_stage_dirty != 0U)
        {
            if (Bootloader_DFU_CommitStagedBL())
            {
                return;
            }
            /* 校验失败时保留现有 BL, 恢复到错误态 */
            dfu_status = DFU_STATUS_ERR_FILE;
            dfu_state  = DFU_STATE_ERROR;
            return;
        }

        /* 主动断开 USB 并短暂延时, 若应用合法则用 BOOT_FIRMWARE 跳过启动按键直接进应用 */
        Bootloader_DFU_Stop();
        HAL_Delay(50);
        COMMAND_ResetMCU(uhsdrBl_IsValidApplication(APPLICATION_ADDRESS) ? BOOT_FIRMWARE : BOOT_REBOOT);
    }
}

void Bootloader_DFU_GetStatus(BootloaderDfuStatus_t* out)
{
    if (out == NULL)
    {
        return;
    }
    uint8_t st          = dfu_state;
    out->usb_configured = (dfu_configured != 0U);
    out->busy           = (dfu_busy != 0U || dfu_buf_locked != 0U);
    out->in_session     = (st == DFU_STATE_DNLOAD_SYNC ||
                           st == DFU_STATE_DNLOAD_BUSY ||
                           st == DFU_STATE_DNLOAD_IDLE ||
                           st == DFU_STATE_MANIFEST_SYNC ||
                           st == DFU_STATE_MANIFEST);
    out->leaving        = (dfu_pending_op == DFU_OP_LEAVE || st == DFU_STATE_MANIFEST);
    out->bl_staged      = (bl_stage_dirty != 0U);
    out->dfu_state      = st;
    out->last_status    = dfu_status;
    out->sectors_erased = dfu_sectors_erased;
    out->bytes_written  = dfu_bytes_written;
}
