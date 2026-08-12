/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
  ******************************************************************************
  * @file    EEPROM_Emulation/src/eeprom.c
  * @author  MCD Application Team
  * @version V1.0.0
  * @date    2011年10月10日
  * @brief   本文件提供所有 EEPROM 仿真固件函数。
  ******************************************************************************
  * @attention
  *
  * 本固件仅作为指导用途,旨在为客户提供与其产品相关的
  * 编程信息,以节省客户的时间。因此,对于因此类固件内容
  * 和/或客户使用其中所含编程信息与其产品相关而
  * 引起的任何索赔,意法半导体不承担任何直接或间接或
  * 后果性损害的责任。
  *
  * <h2><center>&copy; 版权所有 2011 STMicroelectronics</center></h2>
  ******************************************************************************
  */

/** @addtogroup EEPROM_Emulation
  * @{
  */

/* 头文件 ------------------------------------------------------------------*/
#include "uhsdr_mcu.h"
#include "config_storage.h"
/* 设备电压范围假定为 [2.7V 至 3.6V],操作将
       按字(word)进行 */
#define VOLTAGE_RANGE           VOLTAGE_RANGE_3

/* 页 0 和页 1 的基地址与结束地址 */
#define PAGE0_BASE_ADDRESS    ((uint32_t)(EEPROM_START_ADDRESS + 0x0000))
#define PAGE0_END_ADDRESS     ((uint32_t)(EEPROM_START_ADDRESS + (PAGE_SIZE - 1)))

#define PAGE1_BASE_ADDRESS    ((uint32_t)(EEPROM_START_ADDRESS + PAGE_SIZE))
#define PAGE1_END_ADDRESS     ((uint32_t)(EEPROM_START_ADDRESS + (2 * PAGE_SIZE - 1)))

/* 用于 EEPROM 仿真的闪存页 */
#define PAGE0                  ((uint16_t)0x0000)
#define PAGE1                 ((uint16_t)0x0001)

/* 无有效页定义 */
#define NO_VALID_PAGE         ((uint16_t)0x00AB)

/* 页状态定义 */
#define ERASED                ((uint16_t)0xFFFF)     /* 页为空 */
#define RECEIVE_DATA          ((uint16_t)0xEEEE)     /* 页被标记为接收数据 */
#define VALID_PAGE            ((uint16_t)0x0000)     /* 页包含有效数据 */

/* 读和写的有效页定义 */
#define READ_FROM_VALID_PAGE  ((uint8_t)0x00)
#define RECEIVE_WRITE_PAGE   ((uint8_t)0x01)
#define WRITE_TO_VALID_PAGE   ((uint8_t)0x02)


/* 页已满定义 */
#define PAGE_FULL             ((uint8_t)0x80)


// 公共头文件
#ifndef USE_HAL_DRIVER
    #define USE_HAL_DRIVER
#endif
#include "uhsdr_board.h"
#ifdef STM32F7
#include "stm32f7xx_hal_flash_ex.h"
#elif defined(STM32H7)
#include "stm32h7xx_hal_flash_ex.h"
#elif defined(STM32F4)
#include "stm32f4xx_hal_flash_ex.h"
#endif
/* 头文件 ------------------------------------------------------------------*/
#include "uhsdr_flash.h"

/* 私有类型定义 -----------------------------------------------------------*/
/* 私有宏定义 ------------------------------------------------------------*/
#define VAR_ADDR_START  (0xAA01)
// 为了不破坏现有的 mcHF 闪存配置读取,
// 必须保持此值不变。否则它只是一个任意数字。

/* 私有宏 -------------------------------------------------------------*/
/* 私有变量 ---------------------------------------------------------*/

/* 用于在读取序列中存储变量值的全局变量 */
static uint16_t DataVar = 0;

/* 用户定义的虚拟地址:禁止使用 0xFFFF 值 */

/* 私有函数原型 -----------------------------------------------*/
/* 私有函数 ---------------------------------------------------------*/
static HAL_StatusTypeDef Flash_Format();
static uint16_t Flash_FindPage(uint8_t Operation);
static uint16_t Flash_WriteVariableToPage(uint16_t VirtAddress, uint16_t Data, uint8_t pageType);
static uint16_t Flash_PageTransfer(uint16_t VirtAddress);


/**
 * @brief 擦除指定的闪存扇区
 * @param sector 要擦除的扇区编号
 * @return 成功返回 HAL_OK,否则返回错误码
 */
HAL_StatusTypeDef Flash_Erase(uint32_t sector)
{
FLASH_EraseInitTypeDef flashEraseOp;
uint32_t sectorError = 0;

flashEraseOp.Sector = sector;
flashEraseOp.NbSectors = 1;
flashEraseOp.VoltageRange = VOLTAGE_RANGE;
flashEraseOp.TypeErase = FLASH_TYPEERASE_SECTORS;

#if defined(STM32H7)
flashEraseOp.Banks = FLASH_BANK_1;
#endif

return HAL_FLASHEx_Erase(&flashEraseOp, &sectorError);

}
/**
 * @brief 获取变量 ID 对应的虚拟地址
 * 本代码封装了原先对映射表的直接使用。
 * 由于我们除了映射到偏移量之外从未使用过映射表,
 * 因此现在改用代码将 ID(从 0 开始)转换为地址(从 VAR_ADDR_START 开始)。
 * 这样可以完全向后兼容已存储的设置。
 * @param id 变量 ID(从 0 开始)
 * @return 对应的虚拟地址
 */
uint16_t Flash_GetVirtAddrForId(uint16_t id) {
    return VAR_ADDR_START + id;
}

/**
 * @brief 向闪存指定地址写入一个 32 位字(虚拟地址+数据)
 * @param toAddress 目标闪存地址
 * @param value 要写入的 16 位数据
 * @param virtaddr 变量的虚拟地址
 * @return 成功返回 HAL_OK,否则返回错误码
 */
static HAL_StatusTypeDef Flash_Program(uint32_t toAddress,uint16_t value, uint16_t virtaddr)
{
	HAL_StatusTypeDef retval = HAL_ERROR;
	uint32_t word = (((uint32_t)virtaddr) << 16)| value;
	// 将两个参数合并为一个 32 位字
#if defined(STM32F4) || defined(STM32F7)
    retval = HAL_FLASH_Program(FLASH_TYPEPROGRAM_WORD,toAddress, word);
#elif defined(STM32H7)
    // 此代码用于在 256 位闪存字上模拟 32 位宽度的写入
    // 这使写入 256 位位置的次数增加了 8 倍,但我们别无选择,
    // 要么这样,要么浪费高达 78.5% 的配置闪存
    uint32_t data[8];
    uint32_t* startaddr = (uint32_t*)(toAddress & ~0xFFFFFFE0);
    // 掩掉低 5 位,必须读取 8x4 = 32 字节并对齐到 32 字节地址;
    uint32_t wordidx = (toAddress % 32) / 4; // 现在确定我们的数据存放位置
    for (int idx = 0; idx < 8; idx++)
    {
        if (idx != wordidx)
        {
            data[idx] = startaddr[idx];
        }
        else
        {
            data[idx] = word;
        }

    }
    retval = HAL_FLASH_Program(FLASH_TYPEPROGRAM_FLASHWORD,toAddress, (uint32_t)&data[0]);
#else
    #error "No support for unknown processor implemented"
#endif

	return retval;
}

/**
 * @brief 检查指定页是否已完全擦除
 * @param page 页编号(PAGE0 或 PAGE1)
 * @return 已完全擦除返回 true,否则返回 false
 */
static bool Flash_PageIsErased(uint8_t page)
{
    bool retval = true;
    uint32_t* pagePtr = (uint32_t*)(page==PAGE0?PAGE0_BASE_ADDRESS:PAGE1_BASE_ADDRESS);
    for (uint16_t idx = 0; idx < PAGE_SIZE/sizeof(uint32_t);idx++)
    {
        if (pagePtr[idx] != 0xFFFFFFFF)
        {
            retval =false;
            break;
        }
    }
    return retval;
}
/**
 * @brief 检查指定页,如未擦除则进行擦除
 * @param page 页编号(PAGE0 或 PAGE1)
 * @return 成功返回 HAL_OK,否则返回错误码
 */
HAL_StatusTypeDef Flash_Check_And_EraseIfNeeded(uint8_t page)
{
    HAL_StatusTypeDef retval = HAL_OK;
    if (Flash_PageIsErased(page) == false)
    {
        retval =Flash_Erase(page == PAGE0? PAGE0_ID : PAGE1_ID);
    }
    return retval;
}


/**
 * @brief 将整页数据从源页传输到目标页
 * @param fromPage 源页编号
 * @param toPage 目标页编号
 * @param skip 是否跳过指定地址的变量
 * @param skipAddress 要跳过的虚拟地址(skip 为 true 时有效)
 * @return 成功返回 HAL_OK,否则返回闪存错误码
 */
static uint16_t Flash_TransferFullPage(uint8_t fromPage, uint8_t toPage, bool skip, uint16_t skipAddress)
{
    uint32_t toPageBaseAddress = toPage==PAGE0?PAGE0_BASE_ADDRESS:PAGE1_BASE_ADDRESS;
    // uint32_t fromPageBaseAddress = fromPage==PAGE0?PAGE0_BASE_ADDRESS:PAGE1_BASE_ADDRESS;

    uint16_t retval = HAL_OK;

    /* 将数据从 Page0 传输到 Page1 */
    for (uint16_t VarIdx = 0; retval == HAL_OK && VarIdx < NB_OF_VAR; VarIdx++)
    {
        uint16_t virtAddress = Flash_GetVirtAddrForId(VarIdx);

        if ((*(__IO uint16_t*)(toPageBaseAddress + 6)) != virtAddress && (!skip || virtAddress != skipAddress))
        {
            /* 读取变量的最新更新值 */
            uint16_t ReadStatus = Flash_ReadVariable(virtAddress, &DataVar);
            /* 如果找到了对应该虚拟地址的变量 */
            if (ReadStatus != 0x1)
            {
                /* 将变量传输到 Page1 */
                retval = Flash_WriteVariableToPage(virtAddress, DataVar, RECEIVE_WRITE_PAGE);
                /* 如果编程操作失败,返回闪存错误码 */
                if (retval != HAL_OK)
                {
                    break;
                }
            }
        }
    }
    /* 将 toPage 标记为有效页 */
    retval = Flash_Program(toPageBaseAddress, VALID_PAGE, 0xFFFF);
    /* 如果编程操作失败,返回闪存错误码 */
    if (retval == HAL_OK)
    {
        /* 擦除 Page0 */
        retval = Flash_Erase(fromPage);
        /* 如果擦除操作失败,返回闪存错误码 */
    }
    return retval;
}


/**
  * @brief  在掉电导致页状态损坏的情况下,
  *   将页恢复到已知良好状态。
  * @param  无。
  * @retval - 闪存错误码:写闪存出错时
  *         - HAL_OK:成功时
  */
uint16_t Flash_InitA(void)
{

    /*   1
     *     0: V  E  R  ?
     *   V    EB C0 T0 E0
     *   E    C1 V0 E0 E0
     *   R    T1 EB EB EB
     *   ?    E1 E1 EB EB
     *
     *  Cx: 检查并擦除 x
     *  Ex: 擦除 x(0、1 或两者)
     *  Tx: 传输到 x
     *  V0: 将页 0 设为有效页
     */
    uint16_t PageStatus0, PageStatus1;
    uint16_t retval = 0x80;


    // FIXME: F7PORT: 如何摆脱这段代码?修改后,开发板需要重新刷写固件。
    // 如果该工艺支持双 bank 模式,
    // 则打开此选项,否则我们已具备正确的
    // 扇区布局
    #if defined (FLASH_OPTCR_nDBANK)
        HAL_FLASH_OB_Unlock();
        FLASH->OPTCR &= ~FLASH_OPTCR_nDBANK;
        HAL_FLASH_OB_Launch();
        HAL_FLASH_OB_Lock();
    #endif


    /* 获取 Page0 状态 */
    PageStatus0 = (*(__IO uint16_t*)PAGE0_BASE_ADDRESS);
    /* 获取 Page1 状态 */
    PageStatus1 = (*(__IO uint16_t*)PAGE1_BASE_ADDRESS);

    /* 检查无效的头部状态,必要时进行修复 */
    switch (PageStatus0)
    {
    case ERASED:
        if (PageStatus1 == VALID_PAGE) /* Page0 已擦除,Page1 有效 */
        {
            /* 擦除 Page0 */
            retval = Flash_Check_And_EraseIfNeeded(PAGE0);
        }
        else if (PageStatus1 == RECEIVE_DATA) /* Page0 已擦除,Page1 处于接收状态 */
        {
            /* 擦除 Page0 */
            retval = Flash_Check_And_EraseIfNeeded(PAGE0);
            /* 如果擦除操作失败,返回闪存错误码 */
            if (retval == HAL_OK)
            {
                /* 将 Page1 标记为有效页 */
                retval = Flash_Program(PAGE1_BASE_ADDRESS, VALID_PAGE, 0xFFFF);
                /* 如果编程操作失败,返回闪存错误码 */
            }
        }
        break;

    case RECEIVE_DATA:
        if (PageStatus1 == VALID_PAGE) /* Page0 处于接收状态,Page1 有效 */
        {
            retval = Flash_TransferFullPage(PAGE1_ID, PAGE0_ID, false, 0);
            /* 将数据从 Page1 传输到 Page0 */
        }
        else if (PageStatus1 == ERASED) /* Page0 处于接收状态,Page1 已擦除 */
        {
            /* 擦除 Page1 */
            retval = Flash_Check_And_EraseIfNeeded(PAGE0);
            /* 如果擦除操作失败,返回闪存错误码 */
            if (retval == HAL_OK)
            {
                /* 将 Page0 标记为有效页 */
                retval = Flash_Program(PAGE0_BASE_ADDRESS, VALID_PAGE, 0xFFFF);
            }
            /* 如果编程操作失败,返回闪存错误码 */
        }
        break;

    case VALID_PAGE:
        if (PageStatus1 == VALID_PAGE) /* 无效状态 -> 格式化 eeprom */
        {
            /* 擦除 Page0 和 Page1,并将 Page0 设为有效页 */
            retval = Flash_Format();
        }
        else if (PageStatus1 == ERASED) /* Page0 有效,Page1 已擦除 */
        {
            /* 擦除 Page1 */
            retval = Flash_Check_And_EraseIfNeeded(PAGE1);
            /* 如果擦除操作失败,返回闪存错误码 */
        }
        else if (PageStatus1 == RECEIVE_DATA)/* Page0 有效,Page1 处于接收状态 */
        {
            retval = Flash_TransferFullPage(PAGE0_ID, PAGE1_ID, false, 0);
        }
        else
        {
            /* Page1 处于无效状态 -> 格式化 eeprom 页 1 */
            retval = Flash_Check_And_EraseIfNeeded(PAGE1);
        }
        break;

    default:
        if (PageStatus1 == VALID_PAGE) /* Page0 处于无效状态 -> 格式化 eeprom 页 0 */
        {
            /* 擦除 Page0 */
            retval = Flash_Check_And_EraseIfNeeded(PAGE0);
        }
    }

    if (retval == 0x80)
    {
        /* 如果确实出现故障,我们尝试通过擦除整个闪存来恢复 */
        retval = Flash_Format();
    }
    return retval;
}

// 代理函数
/**
 * @brief 初始化 EEPROM 仿真(代理函数,负责解锁/加锁闪存)
 * @return 成功返回 HAL_OK,否则返回闪存错误码
 */
uint16_t Flash_Init(void)
{
    uint16_t res;


    HAL_FLASH_Unlock();
    res = Flash_InitA();
    HAL_FLASH_Lock();

    return res;
}

/**
  * @brief  返回与所传入虚拟地址对应的最后一次存储的变量数据(如果找到)
  * @param  addr: 变量虚拟地址(内部转换为 VirtAddress)
  * @param  value: 存放读取到的变量值的指针
  * @retval 成功或错误状态:
  *           - 0: 找到了变量
  *           - 1: 未找到变量
  *           - NO_VALID_PAGE: 未找到有效页。
  */
uint16_t Flash_ReadVariable(uint16_t addr, uint16_t* value)
{
    uint16_t VirtAddress = Flash_GetVirtAddrForId(addr);
    uint16_t ValidPage;
    uint16_t AddressValue = 0x5555, ReadStatus = 1;
    uint32_t Address = EEPROM_START_ADDRESS, PageStartAddress = EEPROM_START_ADDRESS;

    /* 获取用于读操作的活动页 */
    ValidPage = Flash_FindPage(READ_FROM_VALID_PAGE);

    /* 检查是否存在有效页 */
    if (ValidPage == NO_VALID_PAGE)
    {
        return  NO_VALID_PAGE;
    }

    /* 获取有效页的起始地址 */
    PageStartAddress = (uint32_t)(EEPROM_START_ADDRESS + (uint32_t)(ValidPage * PAGE_SIZE));

    /* 获取有效页的结束地址 */
    Address = (uint32_t)((EEPROM_START_ADDRESS - 2) + (uint32_t)((1 + ValidPage) * PAGE_SIZE));

    /* 从末尾开始检查每个活动页地址 */
    while (Address > (PageStartAddress + 2))
    {
        /* 获取当前位置的内容,用于与虚拟地址比较 */
        AddressValue = (*(__IO uint16_t*)Address);

        /* 将读取到的地址与虚拟地址进行比较 */
        if (AddressValue == VirtAddress)
        {
            /* 获取 Address-2 处的内容,即变量值 */
            *value = (*(__IO uint16_t*)(Address - 2));

            /* 如果读取到了变量值,复位 ReadStatus 标志 */
            ReadStatus = 0;

            break;
        }
        else
        {
            /* 下一个地址位置 */
            Address = Address - 4;
        }
    }

    /* 返回 ReadStatus 值:(0:变量存在,1:变量不存在) */
    return ReadStatus;
}

/**
  * @brief  在必要时向 EEPROM 中写入/更新变量数据。
  * @param  addr: 变量虚拟地址(内部转换为 VirtAddress)
  * @param  value: 要写入的 16 位数据
  * @retval 成功或错误状态:
  *           - HAL_OK: 成功时
  *           - PAGE_FULL: 有效页已满时
  *           - NO_VALID_PAGE: 未找到有效页时
  *           - 闪存错误码: 写闪存出错时
  */
uint16_t Flash_UpdateVariable(uint16_t addr, uint16_t value)
{
    uint16_t DataRead = 0;
    uint16_t Status = 0;
    Status = Flash_ReadVariable(addr,&DataRead);
    // 找到了变量,且数据内容与新值相同
    // -> 无需再次写入
    if (Status == 0 && DataRead == value)
    {
        Status = HAL_OK;
    }
    else
    {
        Status = Flash_WriteVariable(addr, value);
    }
    return Status;
}

/**
  * @brief  向 EEPROM 中写入/更新变量数据。
  * @param  addr: 变量虚拟地址(内部转换为 VirtAddress)
  * @param  value: 要写入的 16 位数据
  * @retval 成功或错误状态:
  *           - HAL_OK: 成功时
  *           - PAGE_FULL: 有效页已满时
  *           - NO_VALID_PAGE: 未找到有效页时
  *           - 闪存错误码: 写闪存出错时
  */
uint16_t Flash_WriteVariable(uint16_t addr, uint16_t value)
{
    uint16_t retval = 0;
    uint16_t VirtAddress = Flash_GetVirtAddrForId(addr);

    HAL_FLASH_Unlock();

    /* 将变量的虚拟地址和值写入 EEPROM */
    retval = Flash_WriteVariableToPage(VirtAddress, value,WRITE_TO_VALID_PAGE);

    /* 如果 EEPROM 活动页已满 */
    if (retval == PAGE_FULL)
    {
        /* 执行页传输并重试写入 */
        retval = Flash_PageTransfer(VirtAddress);
        if (retval == HAL_OK)
        {
            retval = Flash_WriteVariableToPage(VirtAddress, value,WRITE_TO_VALID_PAGE);
        }
    }

    HAL_FLASH_Lock();

    /* 返回最后一次操作的状态 */
    return retval;
}

/**
  * @brief  擦除 PAGE 和 PAGE1,并向 PAGE 写入 VALID_PAGE 头部
  * @param  无
  * @retval EEPROM 格式化期间执行的最后一次操作(闪存写入或擦除)
  *         的状态
  */
static HAL_StatusTypeDef Flash_Format(void)
{
    HAL_StatusTypeDef FlashStatus;

    /* 擦除 Page0 */
    FlashStatus = Flash_Erase(PAGE0_ID);

    /* 如果擦除操作失败,返回闪存错误码 */
    if (FlashStatus != HAL_OK)
    {
        return FlashStatus;
    }

    /* 将 Page0 设为有效页:在 Page0 基地址处写入 VALID_PAGE */
    FlashStatus = Flash_Program(PAGE0_BASE_ADDRESS, VALID_PAGE, 0xFFFF);

    /* 如果编程操作失败,返回闪存错误码 */
    if (FlashStatus != HAL_OK)
    {
        return FlashStatus;
    }

    /* 擦除 Page1 */
    FlashStatus = Flash_Erase(PAGE1_ID);

    /* 返回 Page1 擦除操作的状态 */
    return FlashStatus;
}

/**
  * @brief  查找用于写或读操作的有效页
  * @param  Operation: 要在有效页上执行的操作。
  *   该参数可以是以下值之一:
  *     @arg READ_FROM_VALID_PAGE: 从有效页读取
  *     @arg WRITE_IN_VALID_PAGE: 向有效页写入
  * @retval 有效页编号(PAGE 或 PAGE1),如果未找到有效页
  *   则返回 NO_VALID_PAGE
  */
static uint16_t Flash_FindPage(uint8_t Operation)
{
    uint16_t PageStatus0, PageStatus1;

    /* 获取 Page0 的当前状态 */
    PageStatus0 = (*(__IO uint16_t*)PAGE0_BASE_ADDRESS);

    /* 获取 Page1 的当前状态 */
    PageStatus1 = (*(__IO uint16_t*)PAGE1_BASE_ADDRESS);

    uint16_t retval = NO_VALID_PAGE;

    /* 写或读操作 */
    switch (Operation)
    {
    case RECEIVE_WRITE_PAGE:   /* ---- 写操作 ---- */
        if (PageStatus1 == VALID_PAGE)
        {
            /* Page0 正在接收数据 */
            if (PageStatus0 == RECEIVE_DATA)
            {
                retval = PAGE0;         /* Page0 有效 */
            }
        }
        else if (PageStatus0 == VALID_PAGE)
        {
            /* Page1 正在接收数据 */
            if (PageStatus1 == RECEIVE_DATA)
            {
                retval = PAGE1;         /* Page1 有效 */
            }
        }
        break;

    case READ_FROM_VALID_PAGE:  /* ---- 读操作 ---- */
        if (PageStatus0 == VALID_PAGE)
        {
            retval = PAGE0;           /* Page0 有效 */
        }
        else if (PageStatus1 == VALID_PAGE)
        {
            retval = PAGE1;           /* Page1 有效 */
        }
        break;
    case WRITE_TO_VALID_PAGE:  /* ---- 读操作 ---- */
        if (PageStatus0 == VALID_PAGE)
        {
            retval = PAGE0;           /* Page0 有效 */
        }
        else if (PageStatus1 == VALID_PAGE)
        {
            retval = PAGE1;           /* Page1 有效 */
        }
    }

    return retval;
}

/**
  * @brief  检查活动页是否已满,并将变量写入 EEPROM。
  * @param  VirtAddress: 变量的 16 位虚拟地址
  * @param  Data: 作为变量值写入的 16 位数据
  * @retval 成功或错误状态:
  *           - HAL_OK: 成功时
  *           - PAGE_FULL: 有效页已满时
  *           - NO_VALID_PAGE: 未找到有效页时
  *           - 闪存错误码: 写闪存出错时
  */
static uint16_t Flash_WriteVariableToPage(uint16_t VirtAddress, uint16_t Data, uint8_t pageType)
{
    uint16_t retval = PAGE_FULL;

    uint16_t ReceivePage;
    uint32_t Address = EEPROM_START_ADDRESS, PageEndAddress = EEPROM_START_ADDRESS+PAGE_SIZE;

    /* 获取用于写操作的有效页 */
    ReceivePage = Flash_FindPage(pageType);

    /* 检查是否存在有效页 */
    if (ReceivePage == NO_VALID_PAGE)
    {
        retval = NO_VALID_PAGE;
    }
    else
    {
        /* 获取有效页的起始地址 */
        Address = (uint32_t)(EEPROM_START_ADDRESS + (uint32_t)(ReceivePage * PAGE_SIZE));

        /* 获取有效页的结束地址 */
        PageEndAddress = (uint32_t)((EEPROM_START_ADDRESS - 2) + (uint32_t)((1 + ReceivePage) * PAGE_SIZE));

        /* 从开头开始检查每个活动页地址 */
        for (;Address < PageEndAddress;Address += 4)
        {
            /* 验证 Address 和 Address+2 处的内容是否均为 0xFFFFFFFF */
            if ((*(__IO uint32_t*)Address) == 0xFFFFFFFF)
            {
                /* 写入变量数据 */
                retval = Flash_Program(Address, Data, VirtAddress);
                break;
            }
        }
    }

    return retval;
}

/**
  * @brief  将最后更新的变量数据从已满的页传输到
  *   一个空页。
  * @param  VirtAddress: 当前正在写入的变量的 16 位虚拟地址
  *         (传输时跳过该变量,因为它即将被写入新页)
  * @retval 成功或错误状态:
  *           - HAL_OK: 成功时
  *           - PAGE_FULL: 有效页已满时
  *           - NO_VALID_PAGE: 未找到有效页时
  *           - 闪存错误码: 写闪存出错时
  */
static uint16_t Flash_PageTransfer(uint16_t VirtAddress)
{
    uint32_t NewPageAddress;
    uint16_t ValidPage;
    uint16_t NewPage;
    uint16_t retval = HAL_OK;

    /* 获取用于读操作的活动页 */
    ValidPage = Flash_FindPage(READ_FROM_VALID_PAGE);

    if (ValidPage == PAGE1)       /* Page1 有效 */
    {
        /* 变量将被移入的新页地址 */
        NewPageAddress = PAGE0_BASE_ADDRESS;
        NewPage = PAGE0;
    }
    else if (ValidPage == PAGE0)  /* Page0 有效 */
    {
        /* 变量将被移入的新页地址 */
        NewPageAddress = PAGE1_BASE_ADDRESS;
        NewPage = PAGE1;
    }
    else
    {
        retval = NO_VALID_PAGE;       /* 没有有效页 */
    }

    if (retval == HAL_OK )
    {
        /* 将新页的状态设置为 RECEIVE_DATA 状态 */
        retval = Flash_Program(NewPageAddress, RECEIVE_DATA, 0xFFFF);
        /* 如果编程操作失败,返回闪存错误码 */
        if (retval == HAL_OK)
        {
            retval = Flash_TransferFullPage(ValidPage,NewPage,true,VirtAddress);
        }
    }
    /* 返回最后一次操作的闪存状态 */
    return retval;
}

/**
  * @}
  */

/******************* (C) 版权所有 2011 STMicroelectronics *****文件结束****/
