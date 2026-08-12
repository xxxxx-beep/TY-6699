/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                               mcHF QRP 收发信机                                 **
 **                             K Atanassov - M0NKA 2014                            **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  文件名:                                                                        **
 **  描述:                                                                          **
 **  最后修改:                                                                      **
 **  许可:          GNU GPLv3                                                       **
 ************************************************************************************/

// 公共头文件
#include "uhsdr_board.h"
#include "uhsdr_hw_i2c.h"

#include "serial_eeprom.h"

// 仅用于 MAX_VAR_ADDR
#include "ui_configuration.h"

typedef struct SerialEEPROM_Configuration
{
    uint8_t device_type;
    uint8_t use_type;
    bool    detection;
} SerialEEPROM_Configuration_t;

// static SerialEEPROM_Configuration_t ser_eeprom_config; 已停用

const SerialEEPROM_EEPROMTypeDescriptor SerialEEPROM_eepromTypeDescs[SERIAL_EEPROM_DESC_NUM] = {
        // 0
        {
                .size = 0,
                .supported = false,
                .pagesize = 0,
                .name = "No EEPROM"
        },
        // 1
        {
                .size = 0,
                .supported = false,
                .pagesize = 0,
                .name = "Wrong Signature"
        },
        // 2
        {
                .size = 0,
                .supported = false,
                .pagesize = 0,
                .name = "Unknown Type"
        },
        // 3
        {
                .size = 0,
                .supported = false,
                .pagesize = 0,
                .name = "Not used"
        },
        // 4
        {
                .size = 0,
                .supported = false,
                .pagesize = 64,
                .name = "Not used"
        },
        // 5
        {
                .size = 0,
                .supported = false,
                .pagesize = 0,
                .name = "Not used"
        },
        // 6
        {
                .size = 0,
                .supported = false,
                .pagesize = 0,
                .name = "Not used"
        },
        // 7
        {
                .size = 128,
                .supported = false,
                .pagesize = 8,
                .name = "24xx01"
        },
        // 8
        {
                .size = 256,
                .supported = false,
                .pagesize = 8,
                .name = "24xx02"
        },
        // 9
        {
                .size = 2*256,
                .supported = false,
                .pagesize = 16,
                .name = "24xx04"
        },
        // 10
        {
                .size = 1*1024,
                .supported = false,
                .pagesize = 16,
                .name = "24xx08"
        },
        // 11
        {
                .size = 2*1024,
                .supported = false,
                .pagesize = 16,
                .name = "24xx16"
        },
        // 12
        {
                .size = 4*1024,
                .supported = false,
                .pagesize = 32,
                .name = "24xx32"
        },
        // 13
        {
                .size = 8*1024,
                .supported = false,
                .pagesize = 32,
                .name = "24xx64"
        },
        // 14
        {
                .size = 16*1024,
                .supported = false,
                .pagesize = 64,
                .name = "24xx128"
        },
        // 15
        {
                .size = 32*1024,
                .supported = true,
                .pagesize = 64,
                .name = "24xx256"
        },
        // 16
        {
                .size = 64*1024,
                .supported = true,
                .pagesize = 128,
                .name = "24xx512"
        },
        // 17
        {
                .size = 128*1024,
                .supported = true,
                .pagesize = 128,
                .name = "24xx1025"
        },
        // 18
        {
                .size = 128 * 1024,
                .supported = true,
                .pagesize = 128,
                .name = "24xx1026/CM01"
        },
        // 19
        {
                .size = 256*1024,
                .supported = true,
                .pagesize = 256,
                .name = "24CM02"
        }
};

typedef struct
{
    uint8_t devaddr;
    uint16_t addr;
    uint16_t addr_size;
} SerialEEPROM_24CXX_Descriptor;

static SerialEEPROM_24CXX_Descriptor serialEeprom_desc;
// 这只能在单个 EEPROM 和单线程下使用
// 不是线程安全的,如需多线程请改用局部变量



#define MEM_DEVICE_WRITE_ADDR 0xA0
// 串行 EEPROM 功能,由 DF8OE 编写

/**
 * @brief 检查串行 EEPROM 设备是否已连接
 * @return 连接正常返回 HAL_OK,否则返回错误码
 */
static uint16_t SerialEEPROM_24Cxx_DeviceConnected()
{
    uint16_t retVal = UhsdrHw_I2C_DeviceReady(&hi2c2,MEM_DEVICE_WRITE_ADDR);
    return retVal;
}


/**
 * @brief 根据 EEPROM 类型调整 I2C 设备地址和内存地址
 * @param Mem_Type EEPROM 类型编号
 * @param devaddr_ptr 指向设备地址的输出指针
 * @param Addr_ptr 指向内存地址的指针(输入/输出)
 */
static void SerialEEPROM_24Cxx_AdjustAddrs(const uint8_t Mem_Type, uint8_t* devaddr_ptr, uint32_t* Addr_ptr)
{

    *devaddr_ptr = MEM_DEVICE_WRITE_ADDR;

    if (*Addr_ptr > 0xFFFF) {
        switch (Mem_Type)
        {
        case 17: // 24LC1025
            *devaddr_ptr = MEM_DEVICE_WRITE_ADDR + 8;            // 24LC1025
            break;
        case  18:
            *devaddr_ptr = MEM_DEVICE_WRITE_ADDR + 2;            // 24LC1026
            break;
        case  19: // 24CM02
            *devaddr_ptr = MEM_DEVICE_WRITE_ADDR + ((*Addr_ptr & 0x30000) >> 15); // 高位地址第 16、17 位决定 I2C 地址偏移
            break;
        }
        *Addr_ptr &= 0xFFFF; // 在所有情况下都将地址掩码为 16 位
    }
}

/**
 * @brief 对指定地址执行 ACK 轮询,等待 EEPROM 写操作完成
 * @param Addr EEPROM 内存地址
 * @param Mem_Type EEPROM 类型编号
 * @return 设备就绪返回 HAL_OK,否则返回错误码
 */
static uint16_t SerialEEPROM_24Cxx_ackPolling(uint32_t Addr, uint8_t Mem_Type)
{
    uint8_t devaddr;

    SerialEEPROM_24Cxx_AdjustAddrs(Mem_Type,&devaddr,&Addr);

    uint16_t retVal = UhsdrHw_I2C_DeviceReady(&hi2c2,devaddr); // != HAL_OK?0xFD00:0;
    return retVal;
}

/**
 * @brief 准备传输描述符(设备地址与内存地址宽度)
 * @param Addr EEPROM 内存地址
 * @param Mem_Type EEPROM 类型编号
 * @param eeprom_desc_ptr 指向要填充的 EEPROM 描述符的指针
 */
static void SerialEEPROM_24Cxx_StartTransfer_Prep(uint32_t Addr, uint8_t Mem_Type, SerialEEPROM_24CXX_Descriptor* eeprom_desc_ptr)
{
    SerialEEPROM_24Cxx_AdjustAddrs(Mem_Type,&eeprom_desc_ptr->devaddr,&Addr);

    eeprom_desc_ptr->addr = (uint16_t)((0xFFFF)&(Addr));
    if (Mem_Type > 8)
    {
        eeprom_desc_ptr->addr_size = I2C_MEMADD_SIZE_16BIT;
    }
    else
    {
        eeprom_desc_ptr->addr_size = I2C_MEMADD_SIZE_8BIT;
    }
}

/**
 * @brief 向串行 EEPROM 写入单个字节
 * @param Addr EEPROM 内存地址
 * @param Data 要写入的数据字节
 * @param Mem_Type EEPROM 类型编号
 * @return 成功返回 0,否则返回 I2C 错误码
 */
uint16_t SerialEEPROM_24Cxx_Write(uint32_t Addr, uint8_t Data, uint8_t Mem_Type)
{
    SerialEEPROM_24Cxx_StartTransfer_Prep(Addr, Mem_Type,&serialEeprom_desc);
    uint16_t retVal = UhsdrHw_I2C_WriteRegister(SERIALEEPROM_I2C,serialEeprom_desc.devaddr,serialEeprom_desc.addr,serialEeprom_desc.addr_size,Data);

    if (!retVal)
    {
        retVal = SerialEEPROM_24Cxx_ackPolling(Addr,Mem_Type);
    }

    return retVal;
}


/**
 * @brief 从串行 EEPROM 读取单个字节
 * @param Addr EEPROM 内存地址
 * @param Mem_Type EEPROM 类型编号
 * @return 成功时返回读取的字节值,否则返回 I2C 错误码
 */
uint16_t SerialEEPROM_24Cxx_Read(uint32_t Addr, uint8_t Mem_Type)
{
    uint8_t value;
    SerialEEPROM_24Cxx_StartTransfer_Prep(Addr, Mem_Type,&serialEeprom_desc);
    uint16_t retVal = UhsdrHw_I2C_ReadRegister(SERIALEEPROM_I2C,serialEeprom_desc.devaddr,serialEeprom_desc.addr,serialEeprom_desc.addr_size,&value);
    if (!retVal)
    {
        retVal = value;
    }
    return retVal;
}

/**
 * @brief 从串行 EEPROM 批量读取数据
 * @param Addr 起始 EEPROM 地址
 * @param buffer 用于存放读取数据的缓冲区
 * @param length 要读取的字节数
 * @param Mem_Type EEPROM 类型编号
 * @return 成功返回 0,否则返回 I2C 错误码
 */
uint16_t SerialEEPROM_24Cxx_ReadBulk(uint32_t Addr, uint8_t *buffer, uint16_t length, uint8_t Mem_Type)
{
    uint16_t retVal = 0xFFFF;
    if (Mem_Type < SERIAL_EEPROM_DESC_NUM) {
        uint32_t page, count;
        count = 0;

        page =SerialEEPROM_eepromTypeDescs[Mem_Type].pagesize;

        while(count < length)
        {
            if (length - count < page)
            {
                // 确保不会读取超出请求的数量!否则会造成缓冲区溢出!
                page = (length - count);
            }
            SerialEEPROM_24Cxx_StartTransfer_Prep(Addr + count, Mem_Type,&serialEeprom_desc);
            retVal = UhsdrHw_I2C_ReadBlock(SERIALEEPROM_I2C,serialEeprom_desc.devaddr,serialEeprom_desc.addr,serialEeprom_desc.addr_size,&buffer[count],page);
            count+=page;
            if (retVal)
            {
                break;
            }
        }
    }
    return retVal;
}

/**
 * 从 Addr 开始,将一段连续的内存区域写入 I2C EEPROM。
 * @param Addr  EEPROM 中第一个字节的位置,可以是 EEPROM 容量内的任意地址
 * @param buffer 要复制的源内存
 * @param length 要复制的字节数
 * @param Mem_Type 当前使用的 EEPROM 类型
 * @return 成功返回 0,否则返回 I2C 错误码
 */
uint16_t SerialEEPROM_24Cxx_WriteBulk(uint32_t Addr, const uint8_t *buffer, uint16_t length, uint8_t Mem_Type)
{
    uint16_t retVal = 0;
    if (Mem_Type < SERIAL_EEPROM_DESC_NUM) {
        uint32_t count = 0;

        const uint32_t page = SerialEEPROM_eepromTypeDescs[Mem_Type].pagesize;


        while(retVal == 0 && count < length)
        {
            SerialEEPROM_24Cxx_StartTransfer_Prep(Addr + count, Mem_Type,&serialEeprom_desc);

            uint32_t transfer_size = page;

            // 如果起始地址不在页边界上,
            // 则修正 transfer_size 以保证保持在单个页内。
            // 这只会发生在第一次批量写入时(如果发生的话),
            // 之后 Addr + count 就会对齐到页边界

            transfer_size -= ((Addr+count) % page);

            if (length - count < transfer_size)
            {
                transfer_size = length - count;
            }

            retVal = UhsdrHw_I2C_WriteBlock(SERIALEEPROM_I2C,serialEeprom_desc.devaddr,serialEeprom_desc.addr,serialEeprom_desc.addr_size,&buffer[count],transfer_size);
            count+=transfer_size;
            if (retVal)
            {
                break;
            }
            retVal = SerialEEPROM_24Cxx_ackPolling(Addr,Mem_Type);
        }
    }
    return retVal;
}

/**
 * @brief 通常采用非破坏性探测来识别所用的 EEPROM,某些情况下会对设备进行写入(随后恢复被修改的数据)
 * 本代码利用硬件特性来识别所连接的 I2C EEPROM,不使用也不需要任何预存签名等信息
 * @return 识别出的 EEPROM 芯片类型,无法识别时返回 EEPROM_SER_UNKNOWN
 */
static uint8_t SerialEEPROM_24Cxx_DetectProbeHardware()
{
    uint8_t ser_eeprom_type = EEPROM_SER_UNKNOWN;

    const uint8_t testsignatureA = 0x66;
    const uint8_t testsignatureB = 0x77; // 必须与测试签名 1 不同

    const uint16_t testaddr1 = 0x0001;
    const uint16_t testaddr1plus128 = testaddr1 + 0x80;

    // 先进行 8 位测试
    uint16_t test8Byte1 = SerialEEPROM_24Cxx_Read(testaddr1,8);


    // 首先尝试分别用 8 位和 16 位算法读取,判断 EEPROM 是 8 位还是 16 位寻址
    // 如果某种算法成功,即可确定地址宽度
    if(test8Byte1 < 0x100)
    {
        // 8 位寻址
        uint16_t test8Byte2 = SerialEEPROM_24Cxx_Read(testaddr1plus128,8);

        SerialEEPROM_24Cxx_Write(testaddr1,testsignatureB,8);
        SerialEEPROM_24Cxx_Write(testaddr1plus128,testsignatureB,8);

        if (SerialEEPROM_24Cxx_Read(testaddr1,8) == testsignatureB)
        {
            SerialEEPROM_24Cxx_Write(testaddr1,testsignatureA,8);              // 写入测试签名
            ser_eeprom_type = 7;             // 最小的 8 位 EEPROM(128 字节)
            if(SerialEEPROM_24Cxx_Read(testaddr1plus128,8) == testsignatureB)
            {
                ser_eeprom_type = 8;
            }
        }
        SerialEEPROM_24Cxx_Write(testaddr1,test8Byte1,8);         // 写回原有数据
        SerialEEPROM_24Cxx_Write(testaddr1plus128,test8Byte2,8);
    }
    if (ser_eeprom_type == EEPROM_SER_UNKNOWN)
    {
        // 16 位寻址检查
        // 其他存储区(bank)被映射到不同的 I2C
        // 设备地址。我们只需尝试从这些地址读取,
        // 如果读取成功即可确定设备类型。
        // 需要检查每种 EEPROM 类型独有的地址
        // 0xA0 + 0x10000: 0xA8
        if(SerialEEPROM_24Cxx_Read(0x10000,17) < 0x100)
        {
            ser_eeprom_type = 17;            // 24LC1025
        }
        // 0xA0 + 0x10000: 0xA2
        if(SerialEEPROM_24Cxx_Read(0x10000,18) < 0x100)
        {
            ser_eeprom_type = 18;            // 24LC1026
        }
        // 0xA0 + 0x10000: 0xA2 + 0x20000: 0xA4 + 0x30000: 0xA6
        if(SerialEEPROM_24Cxx_Read(0x20000,19) < 0x100)
        {
            ser_eeprom_type = 19;            // 24CM02
        }

        // 不是大容量 EEPROM(即数据大于 64KB)
        //
        // 以下测试需要写入 EEPROM,
        // 我们先记录测试位置的内容,
        // 之后再写回
        if(ser_eeprom_type == EEPROM_SER_UNKNOWN)
        {
            const uint16_t testaddr1plus256 = 0x0100 + testaddr1; // 与之前相同,但间隔为 0x100 == 256 字节
            uint16_t testByte1 = SerialEEPROM_24Cxx_Read(testaddr1,16);         // 读取测试字节的
            uint16_t testByte2 = SerialEEPROM_24Cxx_Read(testaddr1plus256,16);     // 原有内容

            if (testByte1 < 0x100 && testByte2 < 0x100) {

                // 两个位置都读取成功,开始测试
                SerialEEPROM_24Cxx_Write(testaddr1, testsignatureA,16);         // 写入测试签名 1
                SerialEEPROM_24Cxx_Write(testaddr1plus256, testsignatureB,16);         // 写入测试签名 2
                if(SerialEEPROM_24Cxx_Read(testaddr1,16) == testsignatureA && SerialEEPROM_24Cxx_Read(testaddr1plus256,16) == testsignatureB)
                {
                    // 16 位寻址
                    ser_eeprom_type = 9;         // 最小的 16 位 EEPROM

                    // 我们寻找数据的"回绕(looping)",即从
                    // 我们未写入 0x66 的地址处读回
                    // 我们写入地址 0x0003 的 0x66。
                    // 一旦出现回绕,即可确定 EEPROM 的容量,
                    // 因为这类 EEPROM 都会忽略地址中未使用的位
                    for (int shift = 0; shift < 8; shift++) {
                        uint16_t shift_test_addr = (0x200 << shift)+testaddr1;
                        if(SerialEEPROM_24Cxx_Read(shift_test_addr,16) == testsignatureA) {
                            // 现在写入测试签名 2,以确保匹配不是巧合
                            // 即排除 EEPROM 中恰好存在相同内容的情况
                            SerialEEPROM_24Cxx_Write(shift_test_addr,testsignatureB,16);
                            if(SerialEEPROM_24Cxx_Read(testaddr1,16) == testsignatureB) {
                                // 找到了回绕,
                                // 停止检查并设置 EEPROM 类型
                                ser_eeprom_type = 9 + shift;
                                break;
                            }
                            else
                            {
                                // 糟糕:只是巧合,写回原内容并继续
                                SerialEEPROM_24Cxx_Write(shift_test_addr,testsignatureA,16);
                            }
                        }
                    }

                }
                SerialEEPROM_24Cxx_Write(testaddr1,testByte1,16);         // 写回原有数据
                SerialEEPROM_24Cxx_Write(testaddr1plus256,testByte2,16);
            }
        }
    }
    return ser_eeprom_type;
}

/**
 * @brief 读取 EEPROM 签名(类型与使用状态)
 * @param ser_eeprom_type EEPROM 类型编号
 * @param type_p 指向 EEPROM 类型字节的输出指针
 * @param state_p 指向使用状态字节的输出指针
 */
static void SerialEEPROM_Read_Signature(uint8_t ser_eeprom_type, uint16_t* type_p, uint16_t* state_p)
{
    *type_p = SerialEEPROM_24Cxx_Read(0,ser_eeprom_type);
    *state_p = SerialEEPROM_24Cxx_Read(1,ser_eeprom_type);
}

/**
 * @brief 在签名区设置 EEPROM 的使用状态
 * @param state 要设置的状态(本函数实际始终写入 SER_EEPROM_IN_USE)
 * @return 成功返回 0,否则返回 I2C 错误码
 */
uint16_t SerialEEPROM_Set_UseStateInSignature(uint8_t state)
{
    return SerialEEPROM_24Cxx_Write(1,SER_EEPROM_IN_USE,ts.ser_eeprom_type);
}

/**
 * @brief 获取签名区中的 EEPROM 使用状态
 * @return 当前使用状态值,或 I2C 错误码
 */
uint16_t SerialEEPROM_Get_UseStateInSignature()
{
    return SerialEEPROM_24Cxx_Read(1,ts.ser_eeprom_type);
}

/**
 * @brief 检测并识别串行 EEPROM
 * @return EEPROM 类型编号(EEPROM_SER_NONE 表示未检测到,其他值对应类型描述符表)
 */
uint8_t SerialEEPROM_Detect() {

    uint16_t ser_eeprom_type = EEPROM_SER_UNKNOWN;

    // 串行 EEPROM 初始化
    if(SerialEEPROM_24Cxx_DeviceConnected() != HAL_OK || SerialEEPROM_24xx_Exists() == false)  // 串行 EEPROM 存在问题,要么不可用,要么存在其他问题
    {
        ser_eeprom_type = EEPROM_SER_NONE;             // 没有可用的串行 EEPROM

    }
    else
    {

        // 这次初始读取会获得任意 EEPROM(8 位或 16 位)的第一个字节,
        // 只要读到的不是表示 EEPROM 为空的 0xff == SER_EERPM_NOT_IN_USE 值,
        // 我们就认为其中的配置信息指明了 EEPROM 的类型及其使用方式
        if(SerialEEPROM_24Cxx_Read(0,16) != SER_EEPROM_NOT_IN_USE)
        {
            ser_eeprom_type = EEPROM_SER_WRONG_SIG;

            // 除非找到正确的签名,否则必须假定 EEPROM 中的数据不正确/已损坏

            uint16_t ser_eeprom_type_read;
            uint16_t ser_eeprom_sig;

            SerialEEPROM_Read_Signature(8, &ser_eeprom_type_read, &ser_eeprom_sig);

            // 所有 8 位(即 256 或 128 字节)EEPROM 在检测期间都被标记为"过小"
            if(ser_eeprom_sig == SER_EEPROM_TOO_SMALL && ser_eeprom_type_read >= SERIAL_EEPROM_DESC_REAL && ser_eeprom_type_read < 9)
            {
                ser_eeprom_type = ser_eeprom_type_read;
            }
            else
            {
                SerialEEPROM_Read_Signature(16, &ser_eeprom_type_read, &ser_eeprom_sig);

                // 要么是刚被初始化的新 EEPROM(ser_eeprom_sig = SER_EEPROM_NOT_IN_USE 且类型有效),
                // 要么是已投入使用的 EEPROM(ser_eeprom_sig = SER_EEPROM_IN_USE 且类型有效)。
                // 请注意,虽然 16 位 EEPROM 不会被写入"过小"签名,但仍可能被后续代码
                // 视为过小。只有在描述符中设置了"supported"标志的 EEPROM,
                // 才会被认为容量足以实际使用
                if((ser_eeprom_sig == SER_EEPROM_IN_USE || ser_eeprom_sig == SER_EEPROM_NOT_IN_USE) && ser_eeprom_type_read < SERIAL_EEPROM_DESC_NUM && ser_eeprom_type_read > 8)
                {
                    ser_eeprom_type = ser_eeprom_type_read;
                }
            }
        }
        else
        {
            ser_eeprom_type = SerialEEPROM_24Cxx_DetectProbeHardware();

            if (ser_eeprom_type >= SERIAL_EEPROM_DESC_REAL && ser_eeprom_type < SERIAL_EEPROM_DESC_NUM)
            {
                SerialEEPROM_24Cxx_Write(0,ser_eeprom_type,ser_eeprom_type);
                if (SerialEEPROM_eepromTypeDescs[ser_eeprom_type].supported == false)
                {
                    SerialEEPROM_24Cxx_Write(1,SER_EEPROM_TOO_SMALL,ser_eeprom_type);
                }
            }
        }
        // 保险起见。绝不能返回超出数组边界的类型编号。
        if (ser_eeprom_type >= SERIAL_EEPROM_DESC_NUM)
        {
            ser_eeprom_type = EEPROM_SER_UNKNOWN;
        }
    }

    return ser_eeprom_type;

}

/**
 * @brief 清除指定地址的变量(写入 0xFFFF)
 * @param addr 要清除的变量地址
 */
static void SerialEEPROM_Clear_Variable(uint16_t addr)
{
        const uint8_t empty_var[2] = { 0xff, 0xff };
        SerialEEPROM_24Cxx_WriteBulk(addr*2, empty_var,2, ts.ser_eeprom_type);
}

/**
 * @brief 清除 EEPROM 中的所有变量
 */
void  SerialEEPROM_Clear_AllVariables()
{
    // 变量 0 是保留的签名变量
    for(uint16_t count=1; count <= MAX_VAR_ADDR; count++)
    {
        SerialEEPROM_Clear_Variable(count);
    }
}

/**
 * @brief 清除 EEPROM 签名
 */
void  SerialEEPROM_Clear_Signature()
{
    // 变量 0 是保留的签名变量
    ts.ser_eeprom_type = SerialEEPROM_24Cxx_DetectProbeHardware();
    SerialEEPROM_Clear_Variable(0);
}


/**
 * @brief 检查是否存在任意 24xx 系列串行 EEPROM
 * @return 存在返回 true,否则返回 false
 */
bool SerialEEPROM_24xx_Exists()
{
    return SerialEEPROM_24Cxx_Read(0,8)  < 0x100;
}


//
// 串行 EEPROM 函数的接口
//
/**
 * @brief 从串行 EEPROM 读取 16 位变量
 * @param addr 变量地址
 * @param value 指向用于存放读取值的指针
 * @return 成功返回 HAL_OK,否则返回 I2C 错误码
 */
uint16_t SerialEEPROM_ReadVariable(uint16_t addr, uint16_t *value)      // 串行 EEPROM 读取函数
{
    uint8_t bytes[2];


    uint16_t retval = SerialEEPROM_24Cxx_ReadBulk(addr*2,bytes, 2, ts.ser_eeprom_type);

    if (retval == HAL_OK)
    {
        *value =  ((uint16_t)bytes[0])<<8;
        *value |= bytes[1];
    }

    return retval;
}

/**
 * @brief 仅在新值与已存储值不同时才更新变量,减少不必要的写入
 * @param addr 变量地址
 * @param value 要写入的 16 位值
 * @return 成功返回 0,否则返回 I2C 错误码
 */
uint16_t SerialEEPROM_UpdateVariable(uint16_t addr, uint16_t value)
{
        uint16_t value_read = 0;
        uint16_t retval = SerialEEPROM_ReadVariable(addr,&value_read);
        if  (retval != 0 || value_read != value )
        {
            retval = SerialEEPROM_WriteVariable(addr,value);
        }
        return retval;
}

/**
 * @brief 向串行 EEPROM 写入 16 位变量
 * @param addr 变量地址
 * @param value 要写入的 16 位值
 * @return 成功返回 0,否则返回 I2C 错误码
 */
uint16_t SerialEEPROM_WriteVariable(uint16_t addr, uint16_t value)      // 串行 EEPROM 写入函数,写入无符号 16 位值
{
    uint8_t bytes[2];

    bytes[0] = (uint8_t)((value&(0xFF00))>>8);
    bytes[1] = (uint8_t)(value&(0x00FF));

    return SerialEEPROM_24Cxx_WriteBulk(addr*2, bytes, 2, ts.ser_eeprom_type);
}
