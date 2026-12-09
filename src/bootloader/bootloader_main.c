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

#include "spi.h"

#include "uhsdr_board.h"
#include "flash_if.h"
#include "uhsdr_boot_hw.h"
#include "command.h"
#include "fatfs.h"
#include "usb_host.h"
#include "bootloader_main.h"
#include "bootloader_dfu.h"
#include "ui_lcd_hy28.h"


FATFS USBDISKFatFs;           /* USB 磁盘逻辑驱动器的文件系统对象 */
FIL MyFile;                   /* 文件对象 */
char USBDISKPath[4];          /* USB 主机逻辑驱动器路径 */

bool boot_failed;
static bool boot_enter_dfu;
static bool usb_auto_download;
static uint8_t current_line;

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


static const char* const bl_help[] =
{
        TRX_NAME " Bootloader",
        "Firmware Name: " BASE_FILE,
        "Type-C USB Drive Mode",
        "Release Band- to skip update",
        "",
        "Type-C DFU / Auto-USB Mode",
        "VID:0483 PID:DF11 (FW & BL)",
        "Plug Type-C to PC or U-Drive",
        "CubeProg / DfuSe / dfu-util",
        "Power: Off  Band-: Commit BL",
};

/**
 * @brief 初始化引导加载程序所用的显示屏及背光
 */
static void Bootloader_DisplayInit()
{
    /* 仅开启 LCD 所需的 GPIO 端口时钟, 避免 MX_GPIO_Init() 注册无用的 EXTI 中断 */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();

    MX_SPI2_Init();

    // 我们需要将触摸屏 CS 信号置为高电平,否则 SPI 显示屏将无法被检测到
    mchfBl_LEDInit(TPCS_PIN);
    mchfBl_PinOn(TPCS_PIN);

    UiLcdHy28_Init();
    UiLcdHy28_LcdClear(Black);
    current_line = 0U;
    mchfBl_PinOn(BACKLIGHT);
}

static void Bootloader_PrintHelpSeq(const uint8_t* seq, uint8_t count)
{
    Bootloader_DisplayInit();
    for (uint8_t i = 0U; i < count; i++)
    {
        Bootloader_PrintLine(bl_help[seq[i]]);
    }
}

static void Bootloader_InfoScreen()
{
    static const uint8_t seq[] = { 0, 1, 2, 4, 3, 4 };
    Bootloader_PrintHelpSeq(seq, sizeof(seq));
}

static void Bootloader_InfoScreenDFU()
{
    static const uint8_t seq[] = { 0, 1, 5, 4, 6, 7, 8, 9 };
    Bootloader_PrintHelpSeq(seq, sizeof(seq));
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
        // 在开始之前,我们检查 BANDM 按键(或自动探测触发标志)。
        // 如果按住 BAND- 或由 Type-C 自动探测进入,将在备份后写入新固件
        __IO uint32_t was_download = usb_auto_download || (mchfBl_ButtonGetState(BUTTON_BANDM) == 0);
        usb_auto_download = false;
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
    const uint32_t* const APPLICATION_PTR = (const uint32_t*)ApplicationAddress;
    uint32_t sp        = APPLICATION_PTR[0];
    uint32_t reset_vec = APPLICATION_PTR[1];
    uint32_t flash_end = USER_FLASH_STARTADDRESS + (STM32_GetFlashSize() * 1024U);

    /* 校验主栈指针落在 STM32F407 128 KB 主 SRAM 内且 8 字节对齐 */
    if (sp < linker_ram_start_addr ||
        sp > (linker_ram_start_addr + (128U * 1024U)) ||
        (sp & 7U) != 0U)
    {
        return false;
    }

    /* 校验复位向量带 Thumb 位且落在有效 Flash 区域内 */
    if ((reset_vec & 1U) == 0U ||
        reset_vec < ApplicationAddress ||
        reset_vec >= flash_end)
    {
        return false;
    }

    return true;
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

        // 禁用 systick 中断并清零控制寄存器
        HAL_SuspendTick();
        SysTick->CTRL = 0U;
        SysTick->LOAD = 0U;
        SysTick->VAL  = 0U;

        // 将时钟恢复到默认状态
        HAL_RCC_DeInit();

        // 清除中断使能寄存器和中断挂起寄存器
        const size_t icer_count = sizeof(NVIC->ICER)/sizeof(NVIC->ICER[0]);

        for (size_t i = 0; i <icer_count; i++)
        {
            NVIC->ICER[i]=0xFFFFFFFF;
            NVIC->ICPR[i]=0xFFFFFFFF;
        }

        // 清除可能挂起的 SysTick / PendSV 系统异常
        SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk | SCB_ICSR_PENDSVCLR_Msk;

        // 切换向量表到目标应用程序基地址
        SCB->VTOR = ApplicationAddress;
        __DSB();
        __ISB();

        // 先切换 MSP, 再开启中断并直接通过寄存器跳转, 避免旧栈帧/中途抢占问题
        __asm volatile ("msr msp, %[stack]\n\t"
                        "cpsie i\n\t"
                        "bx %[entry]"
                        :
                        : [stack] "r" (APPLICATION_PTR[0]),
                          [entry] "r" (APPLICATION_PTR[1])
                        : "memory");
        __builtin_unreachable();
    }
}

/**
 * @brief 将十进制无符号数写入字符缓冲区(避免引入 stdio/snprintf 增加体积)
 */
static char* bl_append_u32(char* dst, uint32_t val)
{
    char tmp[10];
    uint32_t n = 0U;
    do
    {
        tmp[n++] = (char)('0' + (val % 10U));
        val /= 10U;
    } while (val != 0U);
    while (n > 0U)
    {
        *dst++ = tmp[--n];
    }
    return dst;
}

/**
 * @brief 在 DFU 界面固定行刷新状态文本(右补空格覆盖旧字符)
 */
static void Bootloader_DFU_ShowStatusLine(const char* text)
{
    char line[39];
    uint32_t i = 0U;
    while (i < (sizeof(line) - 1U) && text[i] != '\0')
    {
        line[i] = text[i];
        i++;
    }
    while (i < (sizeof(line) - 1U))
    {
        line[i++] = ' ';
    }
    line[sizeof(line) - 1U] = '\0';
    UiLcdHy28_PrintText(4, 4 + 9 * 16, line, White, Black, 0);
}

static void Bootloader_DFU_ShowStatusNum(const char* prefix, uint32_t val, const char* suffix)
{
    char msg[36];
    char* p = msg;
    while (*prefix != '\0') { *p++ = *prefix++; }
    p = bl_append_u32(p, val);
    while (*suffix != '\0') { *p++ = *suffix++; }
    *p = '\0';
    Bootloader_DFU_ShowStatusLine(msg);
}

static const char* const dfu_banner_text[] =
{
    "Waiting for USB...",
    "USB Ready",
    "Flash Erased",
    "Done, rebooting...",
    "Flashing BL! DO NOT OFF",
    "BL RAM OK! Leave/Band-",
    "No FW -> DFU Recovery",
};

/**
 * @brief 运行板内软件 USB DFU 模式(不依赖 STM32 ROM 与 PA9 VBUS)
 *
 * 电源保持引脚在进入前已自锁, 无需一直按住电源键。
 * 主机下发 Leave/Detach 后自动提交(若暂存了 BL)并复位; 空闲时按电源键关机。
 */
static void Bootloader_RunDFU(bool recovery_mode, bool display_ready)
{
    if (!display_ready)
    {
        Bootloader_InfoScreenDFU();
    }
    Bootloader_DFU_ShowStatusLine(dfu_banner_text[recovery_mode ? 6U : 0U]);
    Bootloader_DFU_Start();

    bool     power_was_up    = false;
    bool     bandm_was_up    = false;
    uint32_t blink_tick      = HAL_GetTick();
    uint32_t last_written_kb = 0xFFFFFFFFU;
    uint8_t  last_banner     = 0xFFU;

    for (;;)
    {
        BootloaderDfuStatus_t st;
        Bootloader_DFU_GetStatus(&st);

        if (st.leaving && st.bl_staged && last_banner != 4U)
        {
            last_banner = 4U;
            Bootloader_DFU_ShowStatusLine(dfu_banner_text[4]);
        }

        Bootloader_DFU_Task();
        Bootloader_DFU_GetStatus(&st);

        uint32_t now = HAL_GetTick();
        if (!st.usb_configured)
        {
            if ((int32_t)(now - blink_tick) >= 0)
            {
                mchfBl_PinToggle(LEDGREEN);
                blink_tick = now + 512U;
            }
        }
        else
        {
            mchfBl_PinOn(LEDGREEN);
        }

        /* 根据状态变化刷新屏幕底部状态行 */
        uint8_t banner = recovery_mode ? 6U : 0U;
        if (st.leaving)                     { banner = st.bl_staged ? 4U : 3U; }
        else if (st.last_status != 0U)      { banner = 8U; }
        else if (st.bl_staged && !st.in_session) { banner = 5U; }
        else if (st.bytes_written > 0U)     { banner = 7U; }
        else if (st.sectors_erased > 0U)    { banner = 2U; }
        else if (st.usb_configured)         { banner = 1U; }

        uint32_t written_kb = st.bytes_written >> 10;
        if (banner != last_banner || (banner == 7U && written_kb != last_written_kb))
        {
            last_banner     = banner;
            last_written_kb = written_kb;
            if (banner <= 6U)
            {
                Bootloader_DFU_ShowStatusLine(dfu_banner_text[banner]);
            }
            else if (banner == 7U)
            {
                Bootloader_DFU_ShowStatusNum(st.bl_staged ? "BL RAM: " : "Written: ", written_kb, " KB");
            }
            else
            {
                Bootloader_DFU_ShowStatusNum("DFU Error: ", st.last_status, "");
            }
        }

        /* 若主机未发送 :leave, 允许空闲时按 Band- 手动提交已暂存的新 BL */
        if (mchfBl_ButtonGetState(BUTTON_BANDM) == 0)
        {
            if (bandm_was_up && st.bl_staged && !st.in_session && !st.busy && !st.leaving)
            {
                Bootloader_DFU_ShowStatusLine(dfu_banner_text[4]);
                if (!Bootloader_DFU_CommitStagedBL())
                {
                    Bootloader_DFU_ShowStatusLine("Invalid BL image!");
                }
                bandm_was_up = false;
            }
        }
        else
        {
            bandm_was_up = true;
        }

        /* 仅在完全空闲(非下载会话、非擦写、非离开)状态下响应电源键关机 */
        if (mchfBl_ButtonGetState(BUTTON_POWER) == 0)
        {
            if (power_was_up && !st.in_session && !st.busy && !st.leaving)
            {
                Bootloader_DFU_Stop();
                mcHF_PowerOff();
            }
        }
        else
        {
            power_was_up = true;
        }
    }
}

/**
 * @brief 在 Type-C (USB_OTG_FS) 口先以 Host 模式探测 U 盘 2 秒
 *
 * 探测到 U 盘接入则返回 true (保持 Host 运行, 进入 U 盘自动升级);
 * 超时未检测到 U 盘则硬件复位 USB_OTG_FS 并返回 false, 供随后切换软件 DFU。
 */
static bool Bootloader_ProbeUsbDrive(void)
{
    Bootloader_InfoScreenDFU();
    Bootloader_DFU_ShowStatusLine("Probing USB Drive (2s)...");

    MX_USB_HOST_Init();
    uint32_t deadline = HAL_GetTick() + 2000U;
    while ((int32_t)(HAL_GetTick() - deadline) < 0)
    {
        MX_USB_HOST_Process();
        if (Bootloader_USBConnected() != 0U)
        {
            usb_auto_download = true;
            UiLcdHy28_LcdClear(Black);
            current_line = 0U;
            Bootloader_PrintLine(bl_help[0]);
            Bootloader_PrintLine("Type-C USB Drive Auto-Update");
            Bootloader_PrintLine("");
            return true;
        }
    }

    MX_USB_HOST_DeInit();
    return false;
}

/**
 * @brief 引导加载程序主入口
 *
 * 返回 1 表示 USB Host 已在探测阶段初始化完成, 0 表示需由 main() 初始化 USB Host。
 */
int Bootloader_Main()
{
    volatile uint32_t i;
    uint32_t border;
    uint32_t boot_flag = *(__IO uint32_t*)(SRAM2_BASE);

    /* 防止异常的启动死循环 */
    if (boot_flag == BOOT_REBOOT || boot_enter_dfu)
    {
        if (boot_flag == BOOT_REBOOT)
        {
            *(__IO uint32_t*)(SRAM2_BASE) = BOOT_CLEARED;
        }
        border = 10U; // 请求重启或进入 DFU 时的短延迟
    }
    else
    {
        border = 300000U; // 固件之前未运行或处于关机状态时的长延迟
    }
    for (i = 0U; i < border; i++)
    {
        __NOP();
    }

    /* 初始化 */
    BSP_Init();

    Bootloader_PowerHoldOn();
    HAL_Delay(50);

    if (boot_enter_dfu)
    {
        /* 主固件主动软重启请求 DFU: 直接进入软件 USB DFU */
        boot_enter_dfu = false;
        Bootloader_RunDFU(false, false);
    }

    bool bandp_pressed = (mchfBl_ButtonGetState(BUTTON_BANDP) == 0U);
    bool bandm_pressed = (mchfBl_ButtonGetState(BUTTON_BANDM) == 0U);

    if (!boot_failed && !bandp_pressed && !bandm_pressed)
    {
        if (uhsdrBl_IsValidApplication(APPLICATION_ADDRESS))
        {
            UhsdrBl_JumpToApplication(APPLICATION_ADDRESS);
        }
        /* 无有效固件: 标记恢复模式, 落入下方统一自动探测/DFU 流程 */
        boot_failed = true;
    }

    if (boot_failed || bandp_pressed)
    {
        /* 按住 Band+ 或无有效固件恢复: 先在 Type-C 口探测 U 盘 2s, 无盘自动切软件 DFU */
        if (Bootloader_ProbeUsbDrive())
        {
            return 1;
        }
        Bootloader_RunDFU(boot_failed, true);
    }

    /* 按住 Band- 开机: 直接进入 Type-C U 盘升级模式 */
    usb_auto_download = false;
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
        /* 本板 PA9 未接 USB VBUS, 无法使用 STM32F407 内置 ROM DFU;
         * 改为完成正常时钟初始化后进入板内软件 USB DFU (关 VBUS 检测)。 */
        boot_enter_dfu = true;
        return;
    }

    if(*(uint32_t*)(SRAM2_BASE) == BOOT_FIRMWARE)
    {
        *(uint32_t*)(SRAM2_BASE) = BOOT_CLEARED;
        UhsdrBl_JumpToApplication(APPLICATION_ADDRESS);
        boot_failed = true;
    }

}

#include "uhsdr_board_config.h"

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
