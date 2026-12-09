/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **              基于 STM32 的 SDR 收发信机的功能强大的固件                         **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  文件名:     bootloader_dfu.h                                                   **
 **  描述:       板内软件 USB DFU (ST DfuSe 1.1a) 驱动接口                          **
 **              支持应用区直刷 (0x08010000+) 与 RAM 暂存自升级 BL (0x08000000+)    **
 **  许可:       GNU GPLv3                                                          **
 ************************************************************************************/

#ifndef _BOOTLOADER_DFU_H
#define _BOOTLOADER_DFU_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief DFU 运行期可视化状态快照（供引导程序界面与 LED 指示使用）
 */
typedef struct
{
    bool     usb_configured; /* USB 主机是否已完成枚举与配置 */
    bool     busy;           /* 是否正在执行 Flash 擦除或编程 */
    bool     in_session;     /* 是否处于活跃下载/离开会话（禁止电源键中断） */
    bool     leaving;        /* 是否已收到离开 DFU 请求、准备提交/复位 */
    bool     bl_staged;      /* 是否已在 SRAM 中暂存待提交的新 Bootloader */
    uint8_t  dfu_state;      /* USB DFU 状态机当前状态 */
    uint8_t  last_status;    /* 最近一次 DFU 错误码 (0 表示正常) */
    uint32_t sectors_erased; /* 本次会话已擦除扇区计数 */
    uint32_t bytes_written;  /* 本次会话已写入字节计数 */
} BootloaderDfuStatus_t;

/**
 * @brief 初始化并启动 USB OTG FS 软件 DFU 设备 (VID=0483, PID=DF11, DfuSe 1.1a)
 *
 * 复用 usbd_conf.c (vbus_sensing_enable = DISABLE), 不依赖 PA9 VBUS 硬件检测。
 */
void Bootloader_DFU_Start(void);

/**
 * @brief 停止 USB DFU 设备并断开 D+ 上拉
 */
void Bootloader_DFU_Stop(void);

/**
 * @brief 主循环周期任务：在安全时序下执行挂起的 Flash 擦除、编程与离开 DFU 提交/复位
 */
void Bootloader_DFU_Task(void);

/**
 * @brief 手动提交 SRAM 中已暂存的新 Bootloader（用于主机未发 :leave 时按键确认刷入）
 *
 * 校验失败时返回 false 且不改动 Flash；校验通过后进入 SRAM 搬运并硬件复位，永不返回。
 *
 * @return false 表示无有效暂存 BL 镜像
 */
bool Bootloader_DFU_CommitStagedBL(void);

/**
 * @brief 获取当前 DFU 会话状态快照
 *
 * @param out 输出状态结构体指针
 */
void Bootloader_DFU_GetStatus(BootloaderDfuStatus_t* out);

#ifdef __cplusplus
}
#endif

#endif /* _BOOTLOADER_DFU_H */
