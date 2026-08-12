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
{ 0x08100000 }, /* 扇区 12 的基地址,128 Kbyte */
{ 0x08104000 }, /* 扇区 13 的基地址,16 Kbyte */
{ 0x08108000 }, /* 扇区 14 的基地址,16 Kbyte */
{ 0x0810C000 }, /* 扇区 15 的基地址,16 Kbyte */
{ 0x08110000 }, /* 扇区 16 的基地址,64 Kbyte */
{ 0x08120000 }, /* 扇区 17 的基地址,128 Kbyte */
{ 0x08140000 }, /* 扇区 18 的基地址,128 Kbyte */
{ 0x08160000 }, /* 扇区 19 的基地址,128 Kbyte */
{ 0x08180000 }, /* 扇区 20 的基地址,128 Kbyte */
{ 0x081A0000 }, /* 扇区 21 的基地址,128 Kbyte */
{ 0x081C0000 }, /* 扇区 22 的基地址,128 Kbyte */
{ 0x081E0000 }, /* 扇区 23 的基地址,128 Kbyte */
{ 0x08200000 }, /* 扇区 23 的末尾+1 地址,128 Kbyte */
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

    /* 擦除 Flash 扇区 */
    uint32_t startsector = flashIf_GetSectorInfoIndex(Address);
    uint32_t endsector = flashIf_GetSectorInfoIndex(Address+Length-1);

    if (startsector != FLASH_NO_SECTOR && endsector != FLASH_NO_SECTOR)

    {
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
HAL_StatusTypeDef flashIf_Program256Bit(uint32_t Address, uint32_t Data[8])
{
    HAL_StatusTypeDef retval = HAL_OK;
#ifndef STM32H7
    for (int i=0; retval == HAL_OK && i < 8; i++)
    {
        retval = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD,Address+(i*4), Data[i]);
    }
#else
    retval = HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD,Address, (uint32_t)&Data[0]);
#endif
    return retval;
}

