/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                                        UHSDR                                    **
 **                    适用于基于 STM32 的 SDR 收发器的强大固件                     **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **                                                                                 **
 **  许可证:        GNU GPLv3                                                       **
 ************************************************************************************/
#include "uhsdr_board.h"
#include "uhsdr_hmc1023.h"

HMC1023_t hmc1023;

#ifdef USE_HMC1023

#define HMC1023_CS_PIN GPIO_PIN_9
#define HMC1023_CS_PORT GPIOG
#define hspiHmc1023 (hspi6)

#include <spi.h>

#define HMC1023_REG3_FINE_LIMIT  (11)

#define HMC1023_REG2_OPAMP_LIMIT (3)
#define HMC1023_REG2_OPAMP_SHIFT (0)
#define HMC1023_REG2_OPAMP_MASK  (0x03)

#define HMC1023_REG2_DRVR_LIMIT (3)
#define HMC1023_REG2_DRVR_SHIFT (2)
#define HMC1023_REG2_DRVR_MASK (0x03)

#define HMC1023_REG2_GAIN_LIMIT (1)
#define HMC1023_REG2_GAIN_SHIFT (4)
#define HMC1023_REG2_GAIN_MASK (0x01)

#define HMC1023_REG2_BYPASS_LIMIT (1)
#define HMC1023_REG2_BYPASS_SHIFT (5)
#define HMC1023_REG2_BYPASS_MASK (0x01)

#define HMC1023_REG2_COARSE_LIMIT (8)
#define HMC1023_REG2_COARSE_SHIFT (6)
#define HMC1023_REG2_COARSE_MASK (0x0f)

#define HMC1023_REG1_USE_SPI_SETTINGS (1 << 1)
#define HMC1023_REG1_FORCE_CAL_CODE (1 << 4)

/**
 * @brief 在发送模式与接收模式之间切换硬件 SPI 设置,并反之亦然。同时提供发送与接收之间
 * 所需的延时。
 * HMC1023LP5E 要求 STM 发送时 phase == 1EDGE,而 STM 接收采样时为 2EDGE。谁会设计出这样的 SPI 协议?
 * @param is_tx true -> 配置为发送模式,false -> 配置为接收模式
 */
static void hmc1023_ll_spi_tx(bool is_tx)
{

  hspiHmc1023.Init.CLKPhase = is_tx == true? SPI_PHASE_1EDGE : SPI_PHASE_2EDGE;
  if (HAL_SPI_Init(&hspi6) != HAL_OK)
  {
    Error_Handler();
  }
  __HAL_SPI_ENABLE(&hspi6);
}

/**
 * @brief 控制 HMC1023LP5E 的片选。请注意,取消选择时 SDO 输出并不会进入三态!
 * @param on true -> 选中芯片(HMC1023LP5E 输入 EN == LOW),false -> 未选中
 */
static void hmc1023_ll_cs(bool on)
{
    if (on)
    {
        GPIO_ResetBits(HMC1023_CS_PORT,HMC1023_CS_PIN);
    }
    else
    {
        GPIO_SetBits(HMC1023_CS_PORT,HMC1023_CS_PIN);
    }
}

/**
 * @brief 将寄存器值写入 HMC1023LP5E。不会检查该值是否被正确接收!
 * @param regaddr 要写入的寄存器,不做范围检查!
 * @param value 24 位数值
 * @return 失败返回 HMC1023_ERROR,否则返回 HMC1023_OK。
 */
static uint32_t hmc1023_ll_write(uint32_t regaddr, uint32_t value)
{
    uint8_t tx_data[4];
    uint32_t retval = HMC1023_ERROR;

    tx_data[0] = value >> 16;
    tx_data[1] = value >> 8;
    tx_data[2] = value;
    tx_data[3] = 0x5 | (regaddr << 3); // 芯片 ID 与要写入的寄存器;

    hmc1023_ll_cs(true);
    if (HAL_SPI_Transmit(&hspi6,tx_data,4,100) == HAL_OK)
    {
        retval = HMC1023_OK;
    }
    hmc1023_ll_cs(false);
    return retval;
}
/**
 * @brief 从 HMC1023LP5E 读取寄存器值。
 * @param regaddr 要读取的寄存器,不做范围检查!
 * @return 成功时返回 24 位数值,否则返回 HMC1023_ERROR
 */
static uint32_t hmc1023_ll_read(uint32_t regaddr)
{

    uint32_t retval = HMC1023_ERROR;
    // 将要读取的寄存器地址写入寄存器 0
    if (hmc1023_ll_write(0,regaddr) == HAL_OK)
    {
        uint8_t tx_data[4] = { 0, 0, 0, 0};
        uint8_t rx_data[4];

        hmc1023_ll_spi_tx(false);
        // 通过 HAL 重新配置应能产生足够的延时
        hmc1023_ll_cs(true);

        // 此时所有 tx_data 均为零,我们尝试使用
        // 接收 SPI 配置进行读取
        if (HAL_SPI_TransmitReceive(&hspi6,tx_data,rx_data, 4,100) == HAL_OK)
        {
            if (( rx_data[3] & 0x07) == 5)  // 找到了正确的"芯片 ID"
            {
                retval = rx_data[0] << 16 | rx_data[1] << 8 | rx_data[2];
            }
        }

        hmc1023_ll_cs(false);
        hmc1023_ll_spi_tx(true);

    }

    return retval;
}

/**
 * @brief 检测 HMC1023LP5E 是否存在。
 * @return 若通过读取到正确的 ID 检测到 HMC1023LP5E 则返回 true
 */
static bool hmc1023_ll_presence()
{
    uint32_t value = hmc1023_ll_read(0);
    return (value == 0x114080);
}

/**
 * @brief 设置寄存器 2 中的位
 * @param bits 要设置的实际位值(从零开始,之后会进行移位)
 * @param limit bits 允许的最大值(允许范围为 0...limit)
 * @param mask 位的掩码(从零开始,之后会进行移位)
 * @param shift 掩码的位置(到达最终位置需要左移的位数)
 */

static void hmc1023_set_reg2_bits(uint8_t bits,uint8_t limit, uint32_t mask, uint8_t shift)
{
    if (bits <= limit)
    {
        const uint32_t shifted_mask = (mask << shift);
        const uint32_t shifted_bits = (bits << shift);

        if ( (hmc1023.reg2 & shifted_mask)  != shifted_bits)
        {
            MODIFY_REG(hmc1023.reg2,shifted_mask,shifted_bits);
            hmc1023_ll_write(2,hmc1023.reg2);
        }
    }
}

/**
 * @brief 设置粗调带宽,约为 5 / 7 / 10 / 14 / 20 / 28 / 40 / 50 / 72
 * 注意:未校准时会有 +/-20% 的偏差!
 * @param coarse 0 - 8
 */
void hmc1023_set_coarse(uint8_t value)
{
    hmc1023_set_reg2_bits(value,HMC1023_REG2_COARSE_LIMIT,HMC1023_REG2_COARSE_MASK, HMC1023_REG2_COARSE_SHIFT);
}

/**
 * @brief 控制 HMC1023LP5E 运放偏置
 * @param value: 0 - 3(值越大,偏置越高)
 */
void hmc1023_set_bias_opamp(uint8_t value)
{
    hmc1023_set_reg2_bits(value,HMC1023_REG2_OPAMP_LIMIT,HMC1023_REG2_OPAMP_MASK, HMC1023_REG2_OPAMP_SHIFT);
}

/**
 * @brief 控制 HMC1023LP5E 驱动器偏置
 * @param value: 0 - 3(值越大,偏置越高)
 */
void hmc1023_set_bias_drvr(uint8_t value)
{
    hmc1023_set_reg2_bits(value,HMC1023_REG2_DRVR_LIMIT,HMC1023_REG2_DRVR_MASK, HMC1023_REG2_DRVR_SHIFT);
}

/**
 * @brief 开启或关闭 10dB 放大器
 * @param on true 开启 / false 关闭
 */
void hmc1023_set_gain(bool on)
{
    hmc1023_set_reg2_bits(on?1:0,HMC1023_REG2_GAIN_LIMIT,HMC1023_REG2_GAIN_MASK, HMC1023_REG2_GAIN_SHIFT);
}

/**
 * @brief 开启或关闭低通滤波器旁路
 * @param on true 开启 / false 关闭
 */
void hmc1023_set_bypass(bool on)
{
    hmc1023_set_reg2_bits(on?1:0,HMC1023_REG2_BYPASS_LIMIT,HMC1023_REG2_BYPASS_MASK, HMC1023_REG2_BYPASS_SHIFT);
}

/**
 * @brief 在粗调频率的约 0.803 倍到约 1.183 倍之间调节低通滤波器带宽
 * 注意:未校准时会有 +/-20% 的偏差!
 * @param fine 0 - 11
 */
void hmc1023_set_fine(uint8_t fine)
{
    if (fine < HMC1023_REG3_FINE_LIMIT)
    {
        if ( (hmc1023.reg3)  != fine )
        {
            hmc1023.reg3 = fine;
            hmc1023_ll_write(3,hmc1023.reg3);
        }
    }
}

/**
 * @brief 使用 HMC1023LP5E 寄存器设置来控制粗调和细调低通滤波器带宽
 * 请注意,这将同时通过 SPI 启用粗调和细调带宽,与数据手册中所述的
 * 自动校准不兼容。
 * @param on true -> 使用 reg2/reg3 中的带宽设置,false -> 使用内部默认值
 */
void hmc1023_use_spi_settings(bool on)
{
    const uint32_t target_bits = on == true ? (HMC1023_REG1_USE_SPI_SETTINGS | HMC1023_REG1_FORCE_CAL_CODE) : 0;
    const uint32_t target_mask = (HMC1023_REG1_USE_SPI_SETTINGS | HMC1023_REG1_FORCE_CAL_CODE);
    if ((hmc1023.reg1 & target_mask) != target_bits)
    {
        MODIFY_REG(hmc1023.reg1, target_mask, target_bits);
        hmc1023_ll_write(1,hmc1023.reg1);
    }
}

/**
 * @brief 配置 SPI 总线 6 和片选 GPIO PG9,以检测并控制 HMC1023LP5E 低通滤波器
 * 低通滤波器是否存在通过 hmc1023.present 返回
 * 即使未检测到低通滤波器,也不会将硬件配置恢复到原始状态!
 */
void hmc1023_init()
{

    // TODO: 移至 HAL 配置
    /* 配置 GPIO 引脚输出电平 */
    HAL_GPIO_WritePin(HMC1023_CS_PORT, HMC1023_CS_PIN, GPIO_PIN_SET);

    GPIO_InitTypeDef GPIO_InitStruct;
    /* 配置 GPIO 引脚 : PFPin PFPin PFPin */
    GPIO_InitStruct.Pin = HMC1023_CS_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(HMC1023_CS_PORT, &GPIO_InitStruct);

    // 以正确的数据配置 SPI
    hspiHmc1023.Init.Mode = SPI_MODE_MASTER;
    hspiHmc1023.Init.Direction = SPI_DIRECTION_2LINES;
    hspiHmc1023.Init.DataSize = SPI_DATASIZE_8BIT;
    hspiHmc1023.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspiHmc1023.Init.CLKPhase = SPI_PHASE_1EDGE;
    hspiHmc1023.Init.NSS = SPI_NSS_SOFT;
    hspiHmc1023.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
    hspiHmc1023.Init.FirstBit = SPI_FIRSTBIT_MSB;

    hmc1023_ll_spi_tx(true);
    // 确保我们处于正确的发送配置,
    // 读写代码均假定处于该配置


    hmc1023.present = hmc1023_ll_presence();

    if (hmc1023.present)
    {
        hmc1023.reg1 = hmc1023_ll_read(1);
        hmc1023.reg2 = hmc1023_ll_read(2);
        hmc1023.reg2 = hmc1023_ll_read(3);
        hmc1023_use_spi_settings(true);
        hmc1023_set_bias_opamp(1);
        hmc1023_set_bias_opamp(0);
    }
}
#endif // UI_BRD_OVI40
