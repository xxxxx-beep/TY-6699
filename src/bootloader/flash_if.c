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
#include "uhsdr_board_config.h"

#if defined(STM32F7)
    #include "stm32f7xx_hal_flash.h"
#elif defined(STM32H7)
    #include "stm32h7xx_hal_flash.h"
#elif defined(STM32F4)
    #include "stm32f4xx_hal_flash.h"
#else
    #error Unknown processor
#endif

#include "flash_if.h"
#include <string.h>


#define FLASH_NO_SECTOR (0xFFFFFFFF)

/* Flash 扇区的基地址 */
typedef struct
{
    uint32_t addr;
} flash_sectorinfo_t;
// 如果 Flash 布局变得更复杂,该结构体可用于存储更多信息,
// 例如 bank 编号、扇区编号等
// 目前尚未使用

static const flash_sectorinfo_t flash_sector_addr[] = {
#if defined(STM32F4) || defined(STM32F7)
{ 0x08000000 }, /* 扇区 0 的基地址,16 Kbyte */
{ 0x08004000 }, /* 扇区 1 的基地址,16 Kbyte */
{ 0x08008000 }, /* 扇区 2 的基地址,16 Kbyte */
{ 0x0800C000 }, /* 扇区 3 的基地址,16 Kbyte */
{ 0x08010000 }, /* 扇区 4 的基地址,64 Kbyte */
{ 0x08020000 }, /* 扇区 5 的基地址,128 Kbyte */
{ 0x08040000 }, /* 扇区 6 的基地址,128 Kbyte */
{ 0x08060000 }, /* 扇区 7 的基地址,128 Kbyte */
{ 0x08080000 }, /* 扇区 8 的基地址,128 Kbyte */
{ 0x080A0000 }, /* 扇区 9 的基地址,128 Kbyte */
{ 0x080C0000 }, /* 扇区 10 的基地址,128 Kbyte */
{ 0x080E0000 }, /* 扇区 11 的基地址,128 Kbyte */
{ 0x08100000 }, /* 扇区 11 的末尾+1 地址 (1 MB Flash 结束) */
#elif defined(STM32H7)
{ 0x08000000 }, /* 扇区 0 的基地址,bank 1,128 Kbyte */
{ 0x08020000 }, /* 扇区 1 的基地址,128 Kbyte */
{ 0x08040000 }, /* 扇区 2 的基地址,128 Kbyte */
{ 0x08060000 }, /* 扇区 3 的基地址,128 Kbyte */
{ 0x08080000 }, /* 扇区 4 的基地址,128 Kbyte */
{ 0x080A0000 }, /* 扇区 5 的基地址,128 Kbyte */
{ 0x080C0000 }, /* 扇区 6 的基地址,128 Kbyte */
{ 0x080E0000 }, /* 扇区 7 的基地址,128 Kbyte */
{ 0x08100000 }, /* 扇区 0 的基地址,bank 2,128 Kbyte */
{ 0x08120000 }, /* 扇区 1 的基地址,128 Kbyte */
{ 0x08140000 }, /* 扇区 2 的基地址,128 Kbyte */
{ 0x08160000 }, /* 扇区 3 的基地址,128 Kbyte */
{ 0x08180000 }, /* 扇区 4 的基地址,128 Kbyte */
{ 0x081A0000 }, /* 扇区 5 的基地址,128 Kbyte */
{ 0x081C0000 }, /* 扇区 6 的基地址,128 Kbyte */
{ 0x081E0000 }, /* 扇区 7 的基地址,128 Kbyte */
{ 0x08200000 }, /* 扇区 7 的末尾+1 地址,128 Kbyte */
#endif
};


static const uint32_t flash_sector_max = sizeof(flash_sector_addr)/sizeof(flash_sectorinfo_t)-1;
// 表尾多了一个条目,因此扇区数量需要减一

#define RESET 0
#define SET 1

/**
  * @brief 返回指定地址对应的 Flash 扇区信息索引
  * @param Address 待查询的地址
  * @return 该地址对应的 Flash 扇区索引;地址不在 Flash 范围内时返回 FLASH_NO_SECTOR
  */
static uint32_t flashIf_GetSectorInfoIndex(uint32_t Address)
{
    uint32_t sector = FLASH_NO_SECTOR; // 无效扇区的索引,地址不在 Flash 范围内时返回该值

    for (int idx = 0; idx < flash_sector_max; idx++)
    {
        if (Address >= flash_sector_addr[idx].addr && Address < flash_sector_addr[idx+1].addr)
        {
            sector = idx;
            break;
        }
    }
    return sector;
}

/**
 * @brief 返回扇区信息索引对应的 Flash 扇区编号
 *
 * @param idx 扇区信息索引
 * @return Flash 扇区编号;索引无效时返回 FLASH_NO_SECTOR
 */
static uint32_t flashIf_GetSectorNumber(uint32_t idx)
{
    uint32_t retval = FLASH_NO_SECTOR;
    if (idx < flash_sector_max)
    {
#if defined(STM32F4) || defined(STM32F7)
        retval = idx; // idx == 扇区编号
#elif defined(STM32H7)
        retval = idx % 8; // 2x8 个扇区
#endif
    }
    return retval;
}
#if defined(STM32H7)
/**
 * @brief 返回扇区信息索引对应的 Flash bank 编号(仅 STM32H7)
 *
 * @param idx 扇区信息索引
 * @return Flash bank 编号;索引无效时返回 FLASH_NO_SECTOR
 */
static uint32_t flashIf_GetSectorBank(uint32_t idx)
{
    uint32_t retval = FLASH_NO_SECTOR;
    if (idx < flash_sector_max)
    {
        retval = idx < 8? FLASH_BANK_1:FLASH_BANK_2; // 2x8 个扇区
    }
    return retval;
}
#endif


/**
 * @brief 解锁内部 Flash 存储器,允许擦除和编程操作
 */
void flashIf_FlashUnlock()
{
    HAL_FLASH_Unlock();
}

/**
 * @brief 锁定内部 Flash 存储器
 */
void flashIf_FlashLock()
{
    HAL_FLASH_Lock();
}


/**
 * @brief 获取 Flash 读出保护状态
 *
 * @return SET 表示读出保护已启用,RESET 表示未启用
 */
FlagStatus flashIf_ReadOutProtectionStatus()
{
#if defined(STM32F4)
    return (((FLASH->OPTCR & FLASH_OPTCR_RDP_Msk) >> FLASH_OPTCR_RDP_Pos) != OB_RDP_LEVEL_0) ? SET : RESET;
#else
    FLASH_OBProgramInitTypeDef OBInit;

    HAL_FLASHEx_OBGetConfig(&OBInit);
    FlagStatus readoutstatus = RESET;

    if (OBInit.RDPLevel != OB_RDP_LEVEL0)
    {
        readoutstatus = SET;
    }
    else
    {
        readoutstatus = RESET;
    }
    return readoutstatus;
#endif
}

/**
  * @brief 擦除所需的 FLASH 扇区。
  * @param Address 擦除区域的起始地址
  * @param Length 擦除区域的长度(字节)
  * @return 扇区擦除状态:
  *  HAL_OK: 扇区擦除成功
  *  其他值: 擦除错误
  */
uint32_t flashIf_EraseSectors(uint32_t Address, uint32_t Length)
{
    FLASH_EraseInitTypeDef flashEraseOp;
    uint32_t sectorError = 0;
    uint32_t retval = HAL_ERROR;
    uint32_t flash_end = USER_FLASH_STARTADDRESS + (STM32_GetFlashSize() * 1024U);

    /* 边界校验: 禁止 0 长度、禁止越过物理 Flash 范围, 防止无符号下溢/溢出 */
    if (Length == 0U ||
        Address < APPLICATION_ADDRESS ||
        Address >= flash_end ||
        Length > (flash_end - Address))
    {
        return HAL_ERROR;
    }

    /* 擦除 Flash 扇区 */
    uint32_t startsector = flashIf_GetSectorInfoIndex(Address);
    uint32_t endsector = flashIf_GetSectorInfoIndex(Address + Length - 1U);

    if (startsector != FLASH_NO_SECTOR && endsector != FLASH_NO_SECTOR)
    {
#if defined(STM32F4)
        __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
                               FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
#endif
        retval = HAL_OK;

        for (int idx = startsector; retval == HAL_OK && idx <= endsector; idx++)
        {
            /* 擦除用于存放下载镜像的 FLASH 扇区 */
            flashEraseOp.Sector = flashIf_GetSectorNumber(idx);
            flashEraseOp.NbSectors = 1;
            flashEraseOp.VoltageRange = VOLTAGE_RANGE_3;
            flashEraseOp.TypeErase = FLASH_TYPEERASE_SECTORS;
#if defined(STM32H7)
            flashEraseOp.Banks = flashIf_GetSectorBank(idx);
#endif
            retval = HAL_FLASHEx_Erase(&flashEraseOp, &sectorError);
        }
    }
    return retval;
}

/**
  * @brief 在指定地址处编程一个 256 位字。
  * @param Address 指定要编程的地址。
  * @param Data 指定要编程的数据。
  * @return FLASH 状态:返回值可以是:FLASH_ERROR_PG、
  * FLASH_ERROR_WRP、HAL_OK 或 FLASH_TIMEOUT。
  */
HAL_StatusTypeDef flashIf_ProgramBuffer(uint32_t Address, const uint8_t* Data, uint32_t Length)
{
    HAL_StatusTypeDef retval = HAL_OK;
    uint32_t offset = 0;
    uint32_t flash_end = USER_FLASH_STARTADDRESS + (STM32_GetFlashSize() * 1024U);

    if (Length == 0U)
    {
        return HAL_OK;
    }
    if (Data == NULL ||
        Address < APPLICATION_ADDRESS ||
        Address >= flash_end ||
        Length > (flash_end - Address))
    {
        return HAL_ERROR;
    }

#if defined(STM32F4)
    /* 编程前清除历史错误标志,避免前次异常阻塞本次写入 */
    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_EOP | FLASH_FLAG_OPERR | FLASH_FLAG_WRPERR |
                           FLASH_FLAG_PGAERR | FLASH_FLAG_PGPERR | FLASH_FLAG_PGSERR);
#endif

    /* 先处理非 4 字节对齐的头部 */
    while (retval == HAL_OK && offset < Length && ((Address + offset) & 3U) != 0U)
    {
        retval = HAL_FLASH_Program(FLASH_TYPEPROGRAM_BYTE, Address + offset, Data[offset]);
        offset++;
    }

    /* 主体按 32 位字写入以提升烧录速度 */
    while (retval == HAL_OK && (Length - offset) >= 4U)
    {
        uint32_t word = 0;
        memcpy(&word, &Data[offset], sizeof(word));
        retval = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD, Address + offset, word);
        offset += 4U;
    }

    /* 处理不足 4 字节的尾部 */
    while (retval == HAL_OK && offset < Length)
    {
        retval = HAL_FLASH_Program(FLASH_TYPEPROGRAM_BYTE, Address + offset, Data[offset]);
        offset++;
    }

    return retval;
}

#if defined(STM32F4)
void __attribute__((section(".ramfunc"), noinline, long_call, noreturn))
flashIf_CommitBootloaderFromRam(const uint32_t* image_buf,
                                uint32_t length,
                                uint8_t sector_mask,
                                uint32_t reset_code)
{
    /* 纯寄存器实现: 执行期间严禁访问任何位于内部 Flash 的代码或只读常量 */
    if ((FLASH->CR & FLASH_CR_LOCK) != 0U)
    {
        FLASH->KEYR = 0x45670123U;
        FLASH->KEYR = 0xCDEF89ABU;
    }

    while ((FLASH->SR & FLASH_SR_BSY) != 0U) {}
    /* 清除全部状态与错误标志 (EOP/OPERR/WRPERR/PGAERR/PGPERR/PGSERR) */
    FLASH->SR = 0x000000F3U;

    /* 仅允许擦除 Sector 0 与 Sector 1 (0x08000000 - 0x08007FFF), 绝不触碰 Sector 2-3 EEPROM */
    uint8_t mask = (uint8_t)(sector_mask & 0x03U);
    if (length > 16384U)
    {
        mask |= 0x03U;
    }
    if (mask == 0U)
    {
        mask = 0x01U;
    }

    for (uint32_t sec = 0U; sec < 2U; sec++)
    {
        if ((mask & (1U << sec)) != 0U)
        {
            while ((FLASH->SR & FLASH_SR_BSY) != 0U) {}
            FLASH->CR = FLASH_CR_SER | (sec << 3U) | FLASH_CR_PSIZE_1;
            FLASH->CR |= FLASH_CR_STRT;
            __DSB();
            while ((FLASH->SR & FLASH_SR_BSY) != 0U) {}
            FLASH->CR = 0U;
        }
    }

    /* 按 32 位字将 SRAM 暂存镜像写入 0x08000000 */
    uint32_t clamped = (length > BOOTLOADER_FLASH_SIZE) ? BOOTLOADER_FLASH_SIZE : length;
    uint32_t words   = (clamped + 3U) >> 2U;
    volatile uint32_t* dst = (volatile uint32_t*)USER_FLASH_STARTADDRESS;

    FLASH->CR = FLASH_CR_PG | FLASH_CR_PSIZE_1;
    for (uint32_t i = 0U; i < words; i++)
    {
        dst[i] = image_buf[i];
        __DSB();
        while ((FLASH->SR & FLASH_SR_BSY) != 0U) {}
    }

    FLASH->CR = FLASH_CR_LOCK;

    /* 复位指令与数据缓存, 确保重启后取到新镜像 */
    FLASH->ACR &= ~(FLASH_ACR_ICEN | FLASH_ACR_DCEN);
    FLASH->ACR |= (FLASH_ACR_ICRST | FLASH_ACR_DCRST);
    FLASH->ACR &= ~(FLASH_ACR_ICRST | FLASH_ACR_DCRST);
    __DSB();
    __ISB();

    /* 写入启动标记并执行硬件软件复位 (SCB->AIRCR.SYSRESETREQ) */
    *(__IO uint32_t*)SRAM2_BASE = reset_code;
    __DSB();
    SCB->AIRCR = (0x5FAUL << SCB_AIRCR_VECTKEY_Pos) |
                 (SCB->AIRCR & SCB_AIRCR_PRIGROUP_Msk) |
                 SCB_AIRCR_SYSRESETREQ_Msk;
    __DSB();
    for (;;)
    {
        __NOP();
    }
}
#endif

