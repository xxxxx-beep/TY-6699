/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 ******************************************************************************
 * @author  MCD Application Team
 * @version V1.0.0
 * @date    28-October-2011
 * @brief   本文件提供所有 IAP(在应用编程)命令函数。
 ******************************************************************************
 * @attention
 *
 * 本固件仅供参考,旨在为客户提供其产品的编码信息,以节省
 * 客户的时间。因此,对于因此类固件内容所含信息和/或客户将其
 * 用于其产品而引发的任何索赔,意法半导体不承担任何
 * 直接、间接或连带损害的责任。
 *
 * <h2><center>&copy; COPYRIGHT 2011 STMicroelectronics</center></h2>
 ******************************************************************************
 */

/* 头文件 ------------------------------------------------------------------*/
#include "command.h"
#include "uhsdr_mcu.h"
#include "fatfs.h"
#include "uhsdr_boot_hw.h"
#include "bootloader_main.h"
#include "ui_lcd_hy28.h"

/* 私有类型定义 -----------------------------------------------------------*/
/* 私有宏定义 -----------------------------------------------------------*/

#define BUFFER_SIZE        ((uint16_t)512*64)

// 64k Flash 被引导加载程序和配置存储区占用

/* 私有宏 ------------------------------------------------------------*/
/* 私有变量 ---------------------------------------------------------*/
/* 32 KB 共享缓冲: U 盘模式下用于读写固件文件, DFU 模式下用于暂存新 Bootloader 镜像 */
uint8_t bl_shared_32k_buf[BUFFER_SIZE] __attribute__ ((aligned (4)));
#define RAM_Buf bl_shared_32k_buf

static FIL file;
static FIL fileR;

/* 私有函数原型 -----------------------------------------------*/
/* 私有函数 ---------------------------------------------------------*/

/**
 * @brief 延时等待指定毫秒数,若期间电源按键被按下则关机
 *
 * @param time 延时时间(毫秒)
 */
void Wait(int time)
{
    HAL_Delay(time);
    // 我们持续显示错误信息,直到用户按下电源键...
    if(mchfBl_ButtonGetState(BUTTON_POWER) == 0)
    {
        mcHF_PowerOff();
    }
}

static const char* error_help[] =
{
        "No error",
        "USB problem",
        DOWNLOAD_FILE " not found",
        "Flash memory too small",
        "Problem writing " UPLOAD_FILE,
        "Problem reading" DOWNLOAD_FILE,
        "Flash programming problem",
        "Flash erase problem",
        "Flash write protected",
};

// USB 错误处理
/**
 * @brief Flash 操作失败处理程序,在屏幕上显示错误码并用红色 LED 闪烁指示
 *
 * @param redCount 错误码,同时决定红色 LED 的闪烁次数
 */
void FlashFail_Handler(mchf_bootloader_error_t redCount)
{
    mchfBl_PinOff(LEDGREEN);
    mchfBl_PinOff(LEDRED);

    char txt[16] = "Error Code  X";
    txt[12] = redCount + '0';

    Bootloader_PrintLine("");
    Bootloader_PrintLine(txt);
    Bootloader_PrintLine(error_help[redCount]);


    while(1)
    {
        if (mchf_display.DeviceCode == 0x0000)
        {
            mchfBl_PinOff(BACKLIGHT);
        }
        Wait(600);
        for(int i = 0; i < redCount; i++)
        {
            mchfBl_PinOff(LEDRED);
            Wait(300);
            mchfBl_PinOn(LEDRED);
            Wait(300);
            mchfBl_PinOff(LEDRED);
            Wait(300);
        }
        Wait(600);
        mchfBl_PinOn(BACKLIGHT);
        Wait(900);
    }
}


// 启动失败错误处理
/**
 * @brief 启动失败处理程序,通过背光闪烁次数指示失败原因
 *
 * @param count 背光闪烁次数
 */
void BootFail_Handler(uint8_t count)
{
    mchfBl_PinOff(BACKLIGHT);
    Wait(700);

    while(1)
    {
        for(uint8_t i = 0; i < count; i++)
        {
            Wait(300);
            mchfBl_PinOn(BACKLIGHT);
            Wait(300);
            mchfBl_PinOff(BACKLIGHT);
            Wait(700);
        }
        Wait(700);
    }
}


/**
 * @brief 对内部 Flash 存储器编程
 *
 * @return 错误码,成功时为 BL_ERR_NONE
 */
mchf_bootloader_error_t COMMAND_ProgramFlashMemory()
{
    mchf_bootloader_error_t retval = BL_ERR_NONE;

    uint8_t readflag = TRUE;
    uint32_t LastPGAddress = APPLICATION_ADDRESS;

    do
    {
        UINT BytesRead;

        /* 从所选文件中最多读取 32 Kbyte */
        if(f_read (&fileR, RAM_Buf, BUFFER_SIZE, &BytesRead) != FR_OK)
        {
            retval = BL_ERR_READDISK;
        }
        else
        {
            /* 读取的数据少于 "BUFFER_SIZE" Kbyte */
            if (BytesRead < BUFFER_SIZE)
            {
                readflag = FALSE;
            }

            /* 按实际读到的 BytesRead 编程(避免文件末尾残留垃圾写入 Flash), 首次失败立即中止 */
            if (BytesRead > 0U)
            {
                if (flashIf_ProgramBuffer(LastPGAddress, RAM_Buf, BytesRead) != HAL_OK)
                {
                    /* Flash 编程错误 */
                    retval = BL_ERR_FLASHPROG;
                }
                else
                {
                    LastPGAddress += BytesRead;
                }
            }
        }
    } while ((readflag == TRUE) && retval == BL_ERR_NONE);

    return retval;
}

/**
 * @brief 读取 Flash 内容并将其写入磁盘上的镜像文件
 */
void COMMAND_UPLOAD(void)
{

    UINT bytesWritten;
    FRESULT res = FR_OK;

    f_unlink(VERSION);
    f_unlink(AUTHOR);
    /* 执行上传命令时点亮绿色 LED */
    mchfBl_PinOn(LEDGREEN);
    /* 获取读出保护状态 */
    FlagStatus readoutstatus = flashIf_ReadOutProtectionStatus();
    if (readoutstatus == 0)
    {
        /* 如果 Flash 磁盘上已存在上传文件则删除 */
        f_unlink (UPLOAD_FILENAME);

        /* 初始化已写入字节计数器 */
        uint32_t offset = 0;
        uint8_t* address = (uint8_t*)APPLICATION_ADDRESS;


        /* 打开用于写入的二进制文件 */
        res = f_open(&file, UPLOAD_FILENAME, FA_CREATE_ALWAYS | FA_WRITE);
        if (res == FR_OK)
        {
            uint32_t counterread = 0;
            /* 读取 Flash 存储器 */
            while ((offset != flashIf_userFlashSize() && res == FR_OK))
            {
                for (counterread = 0; counterread < BUFFER_SIZE && offset != flashIf_userFlashSize(); counterread++,offset++)
                {
                        RAM_Buf[counterread] = address[offset];
                }
                /* 将缓冲区写入文件 */
                res = f_write (&file, RAM_Buf, counterread, &bytesWritten);
            }
            /* 关闭文件和文件系统 */
            f_close (&file);
        }
        if (res != FR_OK)
        {
            FlashFail_Handler(BL_ERR_WRITEDISK);
        }
    }
    else
    {
        FlashFail_Handler(BL_ERR_FLASHPROTECT);
    }
}

/**
 * @brief 读取固件文件并将其烧写到 Flash
 */
void COMMAND_DOWNLOAD(void)
{
    mchf_bootloader_error_t retval = BL_ERR_NONE;

    /* 解锁 Flash */
    flashIf_FlashUnlock();

    /* Flash 读取/烧写中:红色 LED 点亮 */
    mchfBl_PinOn(LEDRED);

    /* 打开待下载的二进制文件 */
    if (f_open(&fileR, DOWNLOAD_FILENAME, FA_READ) == FR_OK)
    {
        /* 擦除用于存放下载镜像的 Flash 扇区 */
        if (f_size(&fileR) > flashIf_userFlashSize())
        {
            retval = BL_ERR_FLASHTOOSMALL;
        } else if ( flashIf_EraseSectors(APPLICATION_ADDRESS,f_size(&fileR)) != HAL_OK)
        {
            /* Flash 擦除错误 */
            retval = BL_ERR_FLASHERASE;
        } else
        {
            /* 对 Flash 存储器编程 */
            retval = COMMAND_ProgramFlashMemory();
        }

        /* 关闭文件和文件系统 */
        f_close (&fileR);
        ///f_mount(0, NULL);
    }
    else
    {
        /* 二进制文件不可用 */
        retval = BL_ERR_NOIMAGE;
    }

    flashIf_FlashLock();

    if (retval != BL_ERR_NONE)
    {
        FlashFail_Handler(retval);
    }
}

/**
 * @brief 复位重启 mchf
 *
 * @param code 写入 SRAM 的启动代码,决定重启后的行为
 */
void COMMAND_ResetMCU(uint32_t code)
{
    *(__IO uint32_t*)(SRAM2_BASE) = code;
    __DSB();
#if defined(STM32F7)
    // || defined(STM32H7) 如果在这里调用 SCB_CleanDCache,H7 会崩溃,因为我们在 main.c 中一开始就没有启用它!
    SCB_CleanDCache();
#endif
    /* 软件复位 */
    NVIC_SystemReset();
}
