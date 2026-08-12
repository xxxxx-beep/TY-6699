/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **              基于 STM32 的 SDR 收发信机的功能强大的固件                         **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  文件名:                                                                        **
 **  描述:                                                                          **
 **  最后修改:                                                                      **
 **  许可:		GNU GPLv3                                                            **
 ************************************************************************************/

#include <unistd.h>
#include "dma.h"
#include "spi.h"
#include "gpio.h"

#include "uhsdr_board.h"
#include "flash_if.h"
#include "uhsdr_boot_hw.h"
#include "command.h"
#include "fatfs.h"
#include "usb_host.h"
#include "bootloader_main.h"
#include "ui_lcd_hy28.h"


FATFS USBDISKFatFs;           /* USB 磁盘逻辑驱动器的文件系统对象 */
FIL MyFile;                   /* 文件对象 */
char USBDISKPath[4];          /* USB 主机逻辑驱动器路径 */

bool boot_failed;

extern USBH_HandleTypeDef hUsbHostHS;
/**
 * @brief 检测 USB 主机设备是否已连接
 *
 * @return 非零表示 USB 设备已连接,零表示未连接
 */
static uint8_t Bootloader_USBConnected()
{
    return hUsbHostHS.device.is_connected;
}


static const char*  bl_help[] =
{
        TRX_NAME " Bootloader",
        "Firmware Name: " BASE_FILE,
        "USB Drive Mode",
        "Release Band- to skip firmware update",
        "",
        "DFU Update Mode",
        "Keep Power pressed until finish.",
        "Release Band+ to start DFU Mode.",
        "Screen may go white. This is ok.",
        "PC should recognize new USB device.",
};


/**
 * @brief 初始化引导加载程序所用的显示屏及背光
 */
static void Bootloader_DisplayInit()
{
    MX_DMA_Init();
    MX_SPI2_Init();
    MX_GPIO_Init();

    // 我们需要将触摸屏 CS 信号置为高电平,否则
    // SPI 显示屏将无法被检测到
    GPIO_InitTypeDef GPIO_InitStructure;

    GPIO_InitStructure.Pull     = GPIO_PULLUP;
    GPIO_InitStructure.Speed    = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStructure.Mode     = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStructure.Pin = TP_CS;

    HAL_GPIO_Init(TP_CS_PIO, &GPIO_InitStructure);

    GPIO_SetBits(TP_CS_PIO, TP_CS);

    UiLcdHy28_Init();
    UiLcdHy28_LcdClear(Black);
    mchfBl_PinOn(BACKLIGHT);

}

// bin 读写: 0 1 2 3 4
// dfu     0 1 5 4 6 7 8 9

/**
 * @brief 显示 USB 驱动器模式的引导加载程序信息屏幕
 */
static void Bootloader_InfoScreen()
{
    Bootloader_DisplayInit();
    Bootloader_PrintLine(bl_help[0]);
    Bootloader_PrintLine(bl_help[1]);
    Bootloader_PrintLine(bl_help[2]);
    Bootloader_PrintLine(bl_help[4]);
    Bootloader_PrintLine(bl_help[3]);
    Bootloader_PrintLine(bl_help[4]);
}

/**
 * @brief 显示 DFU 更新模式的引导加载程序信息屏幕
 */
static void Bootloader_InfoScreenDFU()
{
    Bootloader_DisplayInit();
    Bootloader_PrintLine(bl_help[0]);
    Bootloader_PrintLine(bl_help[1]);
    Bootloader_PrintLine(bl_help[5]);
    Bootloader_PrintLine(bl_help[4]);
    Bootloader_PrintLine(bl_help[6]);
    Bootloader_PrintLine(bl_help[7]);
    Bootloader_PrintLine(bl_help[8]);
    Bootloader_PrintLine(bl_help[9]);
}

/**
 * @brief USB 主机空闲状态处理,负责闪烁绿色 LED 并检测电源按键以关机
 */
static void Bootloader_UsbHost_Idle()
{
    static bool power_was_up = false;
    static uint32_t tick;
    uint32_t now = HAL_GetTick();

    if (now >= tick)
    {
        mchfBl_PinToggle(LEDGREEN);
        tick = now + 1024;
    }
    if(mchfBl_ButtonGetState(BUTTON_POWER) == 0)
    {
        // 只有当电源按键在空闲循环中至少被观察到一次"松开后再按下"时才执行关机
        if (power_was_up == true)
        {
            mcHF_PowerOff();
        }
    }
    else
    {
        // 好的,电源按键当前未被按下
        power_was_up = true;
    }

}

/**
 * @brief USB 大容量存储设备应用流程:读出 Flash 保存为固件镜像,并按需将新固件写回 Flash
 *
 * @return 正常情况下返回 0
 */
static int Bootloader_UsbMSCDevice_Application(void)
{

    Bootloader_PowerHoldOn(); // 确保电源供给不被中断

    Bootloader_PrintLine("USB Drive detected.");
    /* 将文件系统对象注册到 FatFs 模块 */
    if(f_mount(&USBDISKFatFs, (TCHAR const*)USBDISKPath, 0) != FR_OK)
    {
        /* FatFs 初始化错误 */
        FlashFail_Handler(BL_ERR_USBPROBLEM);
    }
    else
    {
        // 在开始之前,我们检查 BANDM 按键。
        // 如果它仍被按住,我们将在读取内存之后把固件写入 Flash
        __IO uint32_t was_download = (mchfBl_ButtonGetState(BUTTON_BANDM) == 0);
        /* 读取整个 Flash 内存 */
		if(was_download)
		{
        Bootloader_PrintLine("Firmware will be updated...");
		}
        Bootloader_PrintLine("Saving Flash to \"" UPLOAD_FILE  "\"...");
        COMMAND_UPLOAD();

        /* 检查 BAND- 按键是否被按下 */
        if (was_download)
        {
            /* 写入 Flash 内存 */
            Bootloader_PrintLine("Updating firmware using \"" DOWNLOAD_FILE "\"...");
            COMMAND_DOWNLOAD();
        }
        else
        {
            Bootloader_PrintLine("Skipping firmware update.");
        }

        Bootloader_PrintLine("");
        Bootloader_PrintLine("Finished.");
        Bootloader_PrintLine("");
        Bootloader_PrintLine("Remove drive or press Band- to reboot.");
        Bootloader_PrintLine("Press Power to switch off.");

        // 如果没有检测到显示屏,则关闭背光
        if (mchf_display.DeviceCode == 0x0000)
        {
            mchfBl_PinOff(BACKLIGHT);
        }

        /* 等待用户松开按键 */
        while ((mchfBl_ButtonGetState(BUTTON_BANDM) == 0))
        {}

        /* 等待用户按下按键或拔出 USB 驱动器。如果驱动器被拔出,则直接进入重启 */
        while ((mchfBl_ButtonGetState(BUTTON_BANDM) == 1) && Bootloader_USBConnected() != 0)
        {
            /* 如果电源按键被按下则关机 */
            if(mchfBl_ButtonGetState(BUTTON_POWER) == 0)
            {
                mcHF_PowerOff();
            }
        }

        /* 等待用户松开按键或拔出 USB 驱动器。如果驱动器被拔出,则直接进入重启 */
        while ((mchfBl_ButtonGetState(BUTTON_BANDM) == 0) && Bootloader_USBConnected() != 0)
        {}

        /* 跳转到位于内部 Flash 中的用户应用程序代码 */
        COMMAND_ResetMCU(BOOT_REBOOT);
    }

    // 下面是一个小技巧,用于让 sbrk() 在正确的时机被链接进来,
    // 从而避免出现链接错误
    sbrk(0);
    return(0);
}


/**
 * @brief 板级支持包初始化,配置所需的按键和 LED/电源保持/背光引脚
 */
void BSP_Init(void)
{
    // 我们假设所有需要的 GPIO 端口时钟都已经被打开!!

    /* 初始化 mchf 上的 LED 和用户按键 --------------------*/
    mchfBl_ButtonInit(BUTTON_BANDM, BUTTON_MODE_GPIO);
    mchfBl_ButtonInit(BUTTON_POWER, BUTTON_MODE_GPIO);
    mchfBl_ButtonInit(BUTTON_BANDP, BUTTON_MODE_GPIO);

    mchfBl_LEDInit(LEDGREEN);
    mchfBl_LEDInit(LEDRED);
    mchfBl_LEDInit(PWR_HOLD);
    mchfBl_LEDInit(BACKLIGHT);
}

/**
 * @brief 通过给出某 STM32 应用程序的中断向量表起始地址跳转到该应用程序
 */

// __attribute__ ( ( naked ) )
extern const uint32_t* _linker_ram_start; // 该符号来自链接脚本
static const uint32_t linker_ram_start_addr = (uint32_t)&_linker_ram_start;

/**
 * @brief 检查给定地址是否指向一个有效的中断向量表
 *
 * 检查方式很简单(目前我们只检查栈指针是否指向 RAM 区域内)
 *
 * @param ApplicationAddress 指向中断向量表起始地址的 32 位值
 * @return true 表示可以尝试使用该地址
 */
bool uhsdrBl_IsValidApplication(uint32_t ApplicationAddress)
{
    // TODO: 更好的检查
    // 检查栈指针是否指向一个合理的 RAM 区域(常规 RAM 起始地址 + 1MB)
    uint32_t* const APPLICATION_PTR = (uint32_t*)ApplicationAddress;
    return  APPLICATION_PTR[0] <= (linker_ram_start_addr + (1024 * 1024)) && ( APPLICATION_PTR[0] >= linker_ram_start_addr);
}

/**
 * @brief 使用复位向量跳转到新代码,
 *
 * 将处理器带入默认状态(几乎与复位状态相同,但外设及其时钟除外),
 * 设置栈指针,然后跳转到指定地址。除非 IsValidApplication 检查失败,
 * 否则该函数通常不会返回。
 *
 * @param ApplicationAddress 复位向量的起始地址(不是代码本身的起始地址!)
 */
void UhsdrBl_JumpToApplication(uint32_t ApplicationAddress)
{

    if (uhsdrBl_IsValidApplication(ApplicationAddress))
    {
        uint32_t* const APPLICATION_PTR = (uint32_t*)ApplicationAddress;

        // 禁用所有中断
        __disable_irq();

        // 禁用 systick 中断
        HAL_SuspendTick();

        // 将时钟恢复到默认状态
        HAL_RCC_DeInit();

        // 清除中断使能寄存器和中断挂起寄存器
        const size_t icer_count = sizeof(NVIC->ICER)/sizeof(NVIC->ICER[0]);

        for (size_t i = 0; i <icer_count; i++)
        {
            NVIC->ICER[i]=0xFFFFFFFF;
            NVIC->ICPR[i]=0xFFFFFFFF;
        }

        // 重新使能所有中断
        __enable_irq();

        __set_MSP(APPLICATION_PTR[0]);
        /* 跳转到用户应用程序 */
        ((pFunction) APPLICATION_PTR[1])();
    }
}

/**
 * @brief 引导加载程序主入口
 *
 * 根据按键状态决定进入 DFU 模式、升级模式,或直接跳转到用户固件。
 *
 * @return 正常情况下返回 0
 */
int Bootloader_Main()
{
    double i,border;
	/* 防止异常的启动死循环 */
	if( *(__IO uint32_t*)(SRAM2_BASE) != BOOT_REBOOT)
	{
  	  border = 300000; // 固件之前未运行或处于关机状态时的长延迟
  	}
	else
	{
  	  border = 10; // 请求重启时的短延迟
    }
  	for (i = 0; i < border; i++)
	{
	  ;
	}

    /* 初始化 */
    BSP_Init();

    Bootloader_PowerHoldOn();
    HAL_Delay(50);

    if (boot_failed == true)
    {
        BootFail_Handler(3);
    }
    else if (mchfBl_ButtonGetState(BUTTON_BANDP) == 0)
    {
        Bootloader_InfoScreenDFU();
        // BANDP 被按下,请求进入 DFU 启动
        while (mchfBl_ButtonGetState(BUTTON_BANDP) == 0) {};
        COMMAND_ResetMCU(BOOT_DFU);
    }
    /* 测试 mchf 上的 BAND- 按键是否未被按下 */
    else if (mchfBl_ButtonGetState(BUTTON_BANDM) == 1)
    {
        /* 检查向量表:测试用户代码是否从地址
           "APPLICATION_ADDRESS" 开始烧写。
           我们通过读取存储在 APPLICATION_ADDRESS 处的栈指针值,
           并粗略检查它是否指向 RAM 空间地址来判断
         */
        // 我们在这里走重启流程,以便关闭所有中断,让一切恢复到
        // 复位后的原始状态,避免中断仍然使能等问题。
        // 我们曾经遇到过,调试起来非常痛苦,参见 GitHub 上的 #1610!
        if (uhsdrBl_IsValidApplication(APPLICATION_ADDRESS))
        {
            UhsdrBl_JumpToApplication(APPLICATION_ADDRESS);
        }
        else
        {
            BootFail_Handler(2);
        }
        // 永远不会执行到这里,因为是死循环
    }

    /* 初始化升级模式显示 */
    Bootloader_InfoScreen();
    mchfBl_PinOn(BACKLIGHT);
    // 现在给用户一个机会松开 BAND- 按键
    HAL_Delay(3000);
    return 0;
}


extern ApplicationTypeDef Appli_state;

/**
 * @brief USB 主机应用状态机处理,根据 USB 主机应用状态执行相应操作
 */
void Bootloader_UsbHostApplication()
{
    switch(Appli_state)
    {
    case APPLICATION_READY:
      Bootloader_UsbMSCDevice_Application();
      Appli_state = APPLICATION_IDLE;
      break;
    case APPLICATION_DISCONNECT:
      f_mount(NULL, (TCHAR const*)"", 0);
      Appli_state = APPLICATION_IDLE;
      break;
    case APPLICATION_IDLE:
    default:
      break;

    }

    Bootloader_UsbHost_Idle();
}

/*
 * 如果启用了数据缓存,该做法将不可行,因为那样需要先刷新对 SRAM2_BASE 的写入,
 * 但在这里 Flash 本来就不应该被启用!
 */
/**
 * @brief 检查 SRAM 中的启动目标标志并跳转到相应的启动目标(DFU 模式或用户固件)
 */
void Bootloader_CheckAndGoForBootTarget()
{

    if(*(uint32_t*)(SRAM2_BASE) == BOOT_DFU)
    {
        *(uint32_t*)(SRAM2_BASE) = BOOT_CLEARED;
#if defined(STM32F4)
        __HAL_REMAPMEMORY_SYSTEMFLASH();

        const uint32_t dfu_boot_start = 0x00000000;
#elif defined(STM32F7)
        const uint32_t dfu_boot_start = 0x1FF00000;
        // 如果处于双启动模式(该模式是正常工作所必需的),
        // 我们需要修正配置
    #if defined (FLASH_OPTCR_nDBANK)
        if ((FLASH->OPTCR & (FLASH_OPTCR_nDBANK_Msk|FLASH_OPTCR_nDBOOT_Msk)) != FLASH_OPTCR_nDBOOT)
        {
            if (HAL_FLASH_OB_Unlock() == HAL_OK)
            {
                FLASH->OPTCR |= FLASH_OPTCR_nDBOOT; // 置位 == 禁用双启动
                FLASH->OPTCR &= ~FLASH_OPTCR_nDBANK; // 清零 == 使能双 bank 模式
                HAL_FLASH_OB_Launch();
                HAL_FLASH_OB_Lock();
            }
        }
    #endif
#elif defined(STM32H7)
        const uint32_t dfu_boot_start = 0x1FF09800;
#endif
        UhsdrBl_JumpToApplication(dfu_boot_start);
        // 在地址 dfu_boot_start 处启动 STM32Fxxx 引导加载程序;
    }

    if(*(uint32_t*)(SRAM2_BASE) == BOOT_FIRMWARE)
    {
        *(uint32_t*)(SRAM2_BASE) = BOOT_CLEARED;
        UhsdrBl_JumpToApplication(APPLICATION_ADDRESS);
        // 在地址 dfu_boot_start 处启动 STM32Fxxx 引导加载程序;
        boot_failed = true;
    }

}

#include "uhsdr_board_config.h"

static uint8_t current_line;

/**
 * @brief 在 LCD 上逐行打印引导加载程序信息
 *
 * @param txt 要打印的文本行
 */
void Bootloader_PrintLine(const char* txt)
{
    UiLcdHy28_PrintText(4,4+current_line*16,txt,Yellow,Black,0);
    current_line++;
}
