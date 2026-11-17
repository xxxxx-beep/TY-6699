/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **               a powerful firmware for STM32 based SDR transceivers              **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  File name:                                                                     **
 **  Description:                                                                   **
 **  Last Modified:                                                                 **
 **  Licence:		GNU GPLv3                                                      **
 ************************************************************************************/

// SI570 0-100 摄氏度的频移表。
// 测量在 20 米波段（56 MHz）进行。
//
// 此补偿表以 14.000 MHz 为基准。KA7OEI 于 2014 年 10 月在温控环境中使用 GPS 基准测量；
// 17 摄氏度以下和 70 摄氏度以上的数值为外推值。
//
// 温度以 43 摄氏度为归一化基准；Si570 与温度传感器热连接后，通电不久即可达到该温度。
//
// 不同 Si570 器件的精确频率/温度特性有所不同，但这些数值大致符合典型 AT 切型晶体的
// 温度/频率曲线。
//
#include "uhsdr_board.h"
#include "soft_tcxo.h"
#include "radio_management.h"
#include "osc_interface.h"
#include "uhsdr_hw_i2c.h"

LoTcxo lo;

// -------------------------------------------------------------------------------------
// 温度传感器
// ------------------
#define MCP_ADDR                (0x90)

// MCP 寄存器
#define MCP_TEMP                (0x00)
#define MCP_CONFIG              (0x01)
#define MCP_HYSTR               (0x02)
#define MCP_LIMIT               (0x03)

// MCP 配置寄存器位
#define MCP_ONE_SHOT            (7)
#define MCP_ADC_RES             (5)
#define MCP_FAULT_QUEUE         (3)
#define MCP_ALERT_POL           (2)
#define MCP_INT_MODE            (1)
#define MCP_SHUTDOWN            (0)
#define R_BIT                   (1)
#define W_BIT                   (0)

#define MCP_ADC_RES_9           0
#define MCP_ADC_RES_10          1
#define MCP_ADC_RES_11          2
#define MCP_ADC_RES_12          3

#define MCP_POWER_UP            0
#define MCP_POWER_DOWN          1

/**
 * @brief 将 MCP9801 原始温度数据转换为千分之一摄氏度值。
 * @param temp 指向两个字节原始温度数据的指针。
 * @return 转换后的温度值。
 */
static int32_t MCP9801_ConvExternalTemp(uint8_t *temp)
{
    int32_t  ts = 0;

    ts = temp[1];

    ts += (int8_t)temp[0] << 8;
    ts *= 10000;
    ts /= 256;

    return ts;
}


/**
 * @brief 配置 MCP9801 外部温度传感器以监测 Si570 温度。
 * @return 0 表示检测到且工作正常，1 表示 I2C 上未检测到，2 表示其他错误。
 */
static uint8_t MCP9801_InitExternalTempSensor()
{
    uint8_t config, retval = 0;
    uint16_t res;

    // 读取配置寄存器
    res = UhsdrHw_I2C_ReadRegister(MCP_I2C, MCP_ADDR, MCP_CONFIG, 1, &config);
    if(res != 0)
    {
        retval = 1;
    }
    else
    {
        // 修改分辨率
        config &= ~(3 << MCP_ADC_RES);
        config |= (MCP_ADC_RES_12 << MCP_ADC_RES);

        // 修改电源模式
        config &= ~(1 << MCP_SHUTDOWN);
        config |= (MCP_POWER_UP << MCP_SHUTDOWN);

        // 写入配置寄存器
        res = UhsdrHw_I2C_WriteRegister(MCP_I2C, MCP_ADDR, MCP_CONFIG, 1, config);
        if(res != 0)
        {
            retval = 2;
        }
    }
    return retval;
}


/**
 * @brief 读取 MCP9801 外部温度传感器。
 * @param temp 用于接收温度值的指针。
 * @return 0 表示成功，2 表示参数无效或读取失败。
 */
static uint8_t MCP9801_ReadExternalTempSensor(int32_t *temp)
{
    uint8_t	data[2];
    uint8_t retval = 0;


    // 读取温度
    if(temp != NULL && UhsdrHw_I2C_ReadBlock(MCP_I2C, MCP_ADDR, MCP_TEMP, 1, data, 2) == 0)
    {
        *temp = MCP9801_ConvExternalTemp(data);
    }
    else
    {
        retval = 2;
    }
    return retval;
}


#define TCXO_TBL_SIZE 100
const short tcxo_table_20m[TCXO_TBL_SIZE] =
{
    -165,   //   0 摄氏度
    -162,   //   1 摄氏度
    -160,   //   2 摄氏度
    -157,   //   3 摄氏度
    -155,   //   4 摄氏度
    -152,   //   5 摄氏度
    -150,   //   6 摄氏度
    -148,   //   7 摄氏度
    -144,   //   8 摄氏度
    -142,   //   9 摄氏度
    -136,   //  10 摄氏度
    -132,   //  11 摄氏度
    -130,   //  12 摄氏度
    -129,   //  13 摄氏度
    -126,   //  14 摄氏度
    -121,   //  15 摄氏度
    -116,   //  16 摄氏度
    -112,   //  17 摄氏度
    -108,   //  18 摄氏度
    -103,   //  19 摄氏度
    -99,    //  20 摄氏度
    -95,    //  21 摄氏度
    -90,    //  22 摄氏度
    -86,    //  23 摄氏度
    -81,    //  24 摄氏度
    -75,    //  25 摄氏度
    -70,    //  26 摄氏度
    -66,    //  27 摄氏度
    -61,    //  28 摄氏度
    -57,    //  29 摄氏度
    -53,    //  30 摄氏度
    -46,    //  31 摄氏度
    -42,    //  32 摄氏度
    -38,    //  33 摄氏度
    -32,    //  34 摄氏度
    -28,    //  35 摄氏度
    -25,    //  36 摄氏度
    -20,    //  37 摄氏度
    -17,    //  38 摄氏度
    -13,    //  39 摄氏度
    -9,     //  40 摄氏度
    -5,     //  41 摄氏度
    -2,     //  42 摄氏度
    1,      //  43 摄氏度
    4,      //  44 摄氏度
    7,      //  45 摄氏度
    10,     //  46 摄氏度
    12,     //  47 摄氏度
    15,     //  48 摄氏度
    16,     //  49 摄氏度
    18,     //  50 摄氏度
    20,     //  51 摄氏度
    21,     //  52 摄氏度
    22,     //  53 摄氏度
    23,     //  54 摄氏度
    23,     //  55 摄氏度
    24,     //  56 摄氏度
    23,     //  57 摄氏度
    23,     //  58 摄氏度
    22,     //  59 摄氏度
    21,     //  60 摄氏度
    20,     //  61 摄氏度
    18,     //  62 摄氏度
    16,     //  63 摄氏度
    14,     //  64 摄氏度
    11,     //  65 摄氏度
    7,      //  66 摄氏度
    3,      //  67 摄氏度
    -1,     //  68 摄氏度
    -5,     //  69 摄氏度
    -11,    //  70 摄氏度
    -17,    //  71 摄氏度
    -24,    //  72 摄氏度
    -31,    //  73 摄氏度
    -38,    //  74 摄氏度
    -45,    //  75 摄氏度
    -52,    //  76 摄氏度
    -58,    //  77 摄氏度
    -67,    //  78 摄氏度
    -71,    //  79 摄氏度
    -77,    //  80 摄氏度
    -83,    //  81 摄氏度
    -89,    //  82 摄氏度
    -95,    //  83 摄氏度
    -102,   //  84 摄氏度
    -108,   //  85 摄氏度
    -115,   //  86 摄氏度
    -121,   //  87 摄氏度
    -127,   //  88 摄氏度
    -134,   //  89 摄氏度
    -141,   //  90 摄氏度
    -147,   //  91 摄氏度
    -153,   //  92 摄氏度
    -159,   //  93 摄氏度
    -166,   //  94 摄氏度
    -177,   //  95 摄氏度
    -184,   //  96 摄氏度
    -190,   //  97 摄氏度
    -197,   //  98 摄氏度
    -203    //  99 摄氏度
};

/**
 * @brief 查询当前 LO 是否支持软件 TCXO 温度补偿
 * @return 支持(即需要外部温度传感器)返回 true；Si5351A 等自带 TCXO 的
 *         振荡器以及尚未探测到振荡器时返回 false
 */
bool SoftTcxo_IsSupported()
{
    // Osc_Init() 尚未运行或振荡器探测失败时 osc 可能为 NULL
    if(osc == NULL || osc->supportsSoftTcxo == NULL)
    {
        return false;
    }
    return osc->supportsSoftTcxo();
}

/**
 * @brief 初始化软件 TCXO 补偿。
 *
 * 仅当当前 LO 需要外部温度传感器时(Si570)才探测 MCP9801。
 * Si5351A 自带 TCXO/晶振,固件不对其做温度补偿,
 * 因此不得在此发起任何 MCP9801 的 I2C 事务。
 */
void SoftTcxo_Init()
{

    lo.comp                 = 0;
    lo.temp                 = 0;
    lo.sensor_present       = false;
    lo.soft_tcxo_supported  = SoftTcxo_IsSupported();

    // 温度传感器设置(仅对支持软件 TCXO 的振荡器)
    if(lo.soft_tcxo_supported)
    {
        lo.sensor_present = MCP9801_InitExternalTempSensor() == 0;
    }
}


/**
 * @brief 测量本地振荡器温度并计算补偿值。
 * @return true 表示已测得温度值。
 */
bool SoftTcxo_HandleLoTemperatureDrift()
{
    int32_t temp = 0;
    int     comp, comp_p;
    float   dtemp, remain, t_index;
    uchar   tblp;

    uint8_t temp_mode = RadioManagement_TcxoGetMode();

    bool retval = false;

    // 当前 LO 不支持软件 TCXO(Si5351A 等自带 TCXO 的振荡器),
    // 传感器不可用,或 TCXO 已禁用时均无需处理
    if(SoftTcxo_IsSupported() && (lo.sensor_present == true) && RadioManagement_TcxoIsEnabled())
    {
        {
            // 获取当前温度
            if(MCP9801_ReadExternalTempSensor(&temp) == 0)
            {
                // 以最高精度获取传感器温度
                dtemp = (float)temp;    // 获取温度
                dtemp /= 10000;         // 转换为十进制度数
                remain = truncf(dtemp); // 获取温度整数部分
                remain = dtemp - remain;    // 获取温度小数部分

                // 仅在启用补偿时处理
                if((temp_mode == TCXO_ON))
                {
                    // 将温度转换为无符号查表索引
                    t_index  = (uchar)((temp%1000000)/100000);
                    t_index *= 10;
                    t_index += (uchar)((temp%100000)/10000);

                    // 检查溢出，保持在查找表范围内
                    if((t_index < 0) || (t_index > 150))        // 温度传感器函数在低于零度时会回绕
                    {
                        t_index = 0;                        // 指向温度表底部
                        dtemp = 0;                          // 清零小数计算
                        remain = 0;
                    }
                    else if(t_index > TCXO_TBL_SIZE - 2)                   // 高温时限制为最大值
                    {
                        t_index = TCXO_TBL_SIZE - 2;                       // 指向温度表顶部附近
                        dtemp = 0;                          // 清零小数计算
                        remain = 0;
                    }

                    tblp = (uchar)t_index;                      // 转换为索引

                    comp = tcxo_table_20m[tblp];                // 获取表中的第一项
                    comp_p = tcxo_table_20m[tblp + 1];          // 获取下一项以确定频率步进的小数部分

                    comp_p = comp_p - comp; //                  // 获取两个步进之间的频率差

                    dtemp = (float)comp_p;  // 转换为浮点数以便计算
                    dtemp *= remain;        // 使用小数部分计算两个步进之间的温度差比例

                    comp += (int)dtemp;     // 将补偿值加到较低的频率步进

                    // 是否需要变更？
                    if(lo.comp != comp)         // 检查补偿值是否发生变化
                    {
                        // 更新频率，但不在 LCD 上反映
                        df.temp_factor = comp;
                        df.temp_factor_changed = true;
                        lo.comp = comp;
                    }
                }
                // 刷新界面
                retval = true;
                lo.temp = temp;
            }
        }
    }
    return retval;
}
