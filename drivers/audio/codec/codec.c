/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
**                                                                                 **
**                               mcHF QRP Transceiver                              **
**                             K Atanassov - M0NKA 2014                            **
**                                                                                 **
**---------------------------------------------------------------------------------**
**                                                                                 **
**  File name:                                                                     **
**  Description:                                                                   **
**  Last Modified:                                                                 **
**  Licence:		GNU GPLv3                                                      **
************************************************************************************/

// Common
#include "uhsdr_board.h"
#include "audio_driver.h"
#include "radio_management.h"

#include <stdio.h>

#include "uhsdr_hw_i2c.h"
#include "codec.h"

// I2C 地址
#define W8731_ADDR_0                    0x1A        // CS = 0，MODE 接地
#define W8731_ADDR_1                    0x1B        // CS = 1，MODE 接地

// 通过 I2C 接口发送的 7 位编解码器地址
#define CODEC_ADDRESS                   (W8731_ADDR_0<<1)

// Registers
#define W8731_LEFT_LINE_IN              0x00        // 0000000
#define W8731_RIGHT_LINE_IN             0x01        // 0000001
#define W8731_LEFT_HEADPH_OUT           0x02        // 0000010
#define W8731_RIGHT_HEADPH_OUT          0x03        // 0000011
#define W8731_ANLG_AU_PATH_CNTR         0x04        // 0000100
#define W8731_DIGI_AU_PATH_CNTR         0x05        // 0000101
#define W8731_POWER_DOWN_CNTR           0x06        // 0000110
#define W8731_DIGI_AU_INTF_FORMAT       0x07        // 0000111
#define W8731_SAMPLING_CNTR             0x08        // 0001000
#define W8731_ACTIVE_CNTR               0x09        // 0001001
#define W8731_RESET                     0x0F        // 0001111

// -------------------------------------------------

//#define W8731_DEEMPH_CNTR                 0x06        // WM8731 编解码器去加重已启用
#define W8731_DEEMPH_CNTR               0x00        // WM8731 编解码器去加重已禁用


#define W8731_HEADPH_OUT_ZCEN     0x0080      // bit 7 W8731_LEFT_HEADPH_OUT / W8731_RIGHT_HEADPH_OUT
#define W8731_HEADPH_OUT_HPBOTH   0x0100      // bit 8 W8731_LEFT_HEADPH_OUT / W8731_RIGHT_HEADPH_OUT
#define W8731_LINE_IN_LRBOTH   0x0100      // bit 8 W8731_LEFT_LINE_IN_OUT / W8731_RIGHT_LINE_IN

#define W8731_ANLG_AU_PATH_CNTR_DACSEL      (0x10)
#define W8731_ANLG_AU_PATH_CNTR_INSEL_MIC       (0x04)
#define W8731_ANLG_AU_PATH_CNTR_INSEL_LINE       (0x00)
#define W8731_ANLG_AU_PATH_CNTR_MUTEMIC     (0x02)
#define W8731_ANLG_AU_PATH_CNTR_MICBBOOST   (0x01)
#define W8731_DIGI_AU_INTF_FORMAT_PHILIPS 0x02
#define W8731_DIGI_AU_INTF_FORMAT_PCM     0x00
#define W8731_DIGI_AU_INTF_FORMAT_16B     (0x0 << 2)
#define W8731_DIGI_AU_INTF_FORMAT_20B     (0x1 << 2)
#define W8731_DIGI_AU_INTF_FORMAT_24B     (0x2 << 2)
#define W8731_DIGI_AU_INTF_FORMAT_32B     (0x3 << 2)

#define W8731_DIGI_AU_INTF_FORMAT_I2S_PROTO W8731_DIGI_AU_INTF_FORMAT_PHILIPS

#define W8731_POWER_DOWN_CNTR_POWEROFF  (0x80)
#define W8731_POWER_DOWN_CNTR_CLKOUTPD  (0x40)
#define W8731_POWER_DOWN_CNTR_OSCPD     (0x20)
#define W8731_POWER_DOWN_CNTR_OUTPD     (0x10)
#define W8731_POWER_DOWN_CNTR_DACPD     (0x08)
#define W8731_POWER_DOWN_CNTR_ADCPD     (0x04)
#define W8731_POWER_DOWN_CNTR_MICPD     (0x02)
#define W8731_POWER_DOWN_CNTR_LINEPD    (0x01)

#define W8731_SAMPLING_CNTR_BOSR        (0x0002)

#define W8731_SAMPLING_CNTR_96K         (0x0007 << 2)
#define W8731_SAMPLING_CNTR_48K         (0x0000 << 2)
#define W8731_SAMPLING_CNTR_32K         (0x0006 << 2)
#define W8731_SAMPLING_CNTR_8K          (0x0003 << 2)


#define W8731_VOL_MAX 0x50

#define W8731_POWER_DOWN_CNTR_MCHF_ALL_ON    (W8731_POWER_DOWN_CNTR_CLKOUTPD|W8731_POWER_DOWN_CNTR_OSCPD)
// 除振荡器和输出外全部开启，因为不需要它们，时钟来自 STM

#define W8731_POWER_DOWN_CNTR_MCHF_MIC_OFF    (W8731_POWER_DOWN_CNTR_CLKOUTPD|W8731_POWER_DOWN_CNTR_OSCPD|W8731_POWER_DOWN_CNTR_MICPD)

typedef struct
{
    bool present;
} mchf_codec_t;


__IO mchf_codec_t mchf_codecs[CODEC_NUM];

// FIXME：目前使用 32 位传输大小，但不会改变 ADC/DAC 分辨率，后者无论如何都是 24 位。
// 最终应减小到 24 位（这还要求 I2S/SAI 外设使用 24 位）。

#if defined(USE_32_IQ_BITS)
    #define IQ_WORD_SIZE WORD_SIZE_32
#else
    #define IQ_WORD_SIZE WORD_SIZE_16
#endif

#if defined(USE_32_AUDIO_BITS)
    #define AUDIO_WORD_SIZE WORD_SIZE_32
#else
    #define AUDIO_WORD_SIZE WORD_SIZE_16
#endif

#ifdef UI_BRD_OVI40
#include "dac.h"
/**
 * @brief 通过 DAC 控制外部功放音量。
 * @param vol 音量，范围为 0 到 CODEC_SPEAKER_MAX_VOLUME。
 */
static void AudioPA_Volume(uint8_t vol)
{
    uint32_t lv = vol>CODEC_SPEAKER_MAX_VOLUME?CODEC_SPEAKER_MAX_VOLUME:vol;
    HAL_DAC_SetValue(&hdac,DAC_CHANNEL_1,DAC_ALIGN_12B_R, (lv * 4095)/CODEC_SPEAKER_MAX_VOLUME);
}
/**
 * @brief 通过 DAC 控制外部功放的声音输出。
 * @param enable true 表示启用放大，false 表示关断电源。
 */
static void AudioPA_Enable(bool enable)
{
    if (enable)
    {
        GPIO_SetBits(AUDIO_PA_EN_PIO,AUDIO_PA_EN);
    }
    else
    {
        GPIO_ResetBits(AUDIO_PA_EN_PIO,AUDIO_PA_EN);
    }
}
#endif
/**
 * @brief 向编解码器寄存器写入 16 位数据字。
 * @return I2C 错误码。
 */
static uint32_t Codec_WriteRegister(I2C_HandleTypeDef* hi2c, uint8_t RegisterAddr, uint16_t RegisterValue)
{
    // 按 WM8731 格式组装 2 字节数据
    uint8_t Byte1 = ((RegisterAddr<<1)&0xFE) | ((RegisterValue>>8)&0x01);
    uint8_t Byte2 = RegisterValue&0xFF;
    return UhsdrHw_I2C_WriteRegister(hi2c, CODEC_ADDRESS, Byte1, 1, Byte2);
}

/**
 * @brief 复位并配置 WM8731 编解码器。
 * @param hi2c 连接到编解码器的 I2C 外设。
 * @param AudioFreq 音频采样率，单位为 Hz。
 * @param word_size 串行音频字长。
 * @return 复位事务返回的 HAL 状态。
 */
static uint32_t Codec_ResetCodec(I2C_HandleTypeDef* hi2c, uint32_t AudioFreq, CodecSampleWidth_t word_size)
{
    uint32_t retval = HAL_OK;

    retval = Codec_WriteRegister(hi2c, W8731_RESET, 0);
    // 复位寄存器
    if( retval == HAL_OK)
    {
        // 寄存器 00：左线路输入（0 dB，取消静音）
        Codec_WriteRegister(hi2c, W8731_LEFT_LINE_IN,0x001F);

        // 寄存器 01：右线路输入（0 dB，取消静音）
        Codec_WriteRegister(hi2c, W8731_RIGHT_LINE_IN,0x001F);

        // 寄存器 02：左耳机输出（0 dB）
        //Codec_WriteRegister(0x02,0x0079);
        // 寄存器 03：右耳机输出（0 dB）
        //Codec_WriteRegister(0x03,0x0079);


        // 寄存器 04：模拟音频路径控制（选择 DAC、ADC 线路输入、静音麦克风）
        Codec_WriteRegister(hi2c, W8731_ANLG_AU_PATH_CNTR,
                W8731_ANLG_AU_PATH_CNTR_DACSEL |
                W8731_ANLG_AU_PATH_CNTR_INSEL_LINE |
                W8731_ANLG_AU_PATH_CNTR_MUTEMIC);

        // 寄存器 05：数字音频路径控制（禁用所有滤波器）
        // De-emphasis control, bx11x - 48kHz
        //                      bx00x - 关闭
        // DAC 软静音：b1xxx - 开启静音
        //             b0xxx - 关闭静音
        //
        Codec_WriteRegister(hi2c, W8731_DIGI_AU_PATH_CNTR,W8731_DEEMPH_CNTR);

        // 寄存器 06：掉电控制（关闭时钟、振荡器和麦克风）
        Codec_WriteRegister(hi2c, W8731_POWER_DOWN_CNTR,W8731_POWER_DOWN_CNTR_MCHF_MIC_OFF);


        // 寄存器 07：数字音频接口格式（I2S、16/32 位、从模式）
        uint16_t size_reg_val;

        switch(word_size)
        {
            case WORD_SIZE_32:
                size_reg_val = W8731_DIGI_AU_INTF_FORMAT_32B;
                break;
            case WORD_SIZE_24:
                size_reg_val = W8731_DIGI_AU_INTF_FORMAT_24B;
                break;
            case WORD_SIZE_16:
            default:
                size_reg_val = W8731_DIGI_AU_INTF_FORMAT_16B;
                break;
        }

        Codec_WriteRegister(hi2c, W8731_DIGI_AU_INTF_FORMAT,W8731_DIGI_AU_INTF_FORMAT_I2S_PROTO|size_reg_val);


        // 寄存器 08：采样控制（正常、256 倍、48 kHz ADC/DAC）
        // 主时钟：12.288 MHz
        uint16_t samp_reg_val;

        switch (AudioFreq)
        {
        case 32000:
            samp_reg_val = W8731_SAMPLING_CNTR_32K;
            break;
        case 8000:
            samp_reg_val = W8731_SAMPLING_CNTR_8K;
            break;
        case 96000:
            samp_reg_val = W8731_SAMPLING_CNTR_96K;
            break;
        case 48000:
        default:
            samp_reg_val = W8731_SAMPLING_CNTR_48K;
            break;
        }

        Codec_WriteRegister(hi2c, W8731_SAMPLING_CNTR,samp_reg_val);

        // 寄存器 09：激活控制
        // 现在启动编解码器数字接口
        Codec_WriteRegister(hi2c, W8731_ACTIVE_CNTR,0x0001);
    }
    return retval;

}

/**
 * @brief 初始化编解码器
 * @param AudioFreq 音频采样率，单位为 Hz
 * @param word_size 应设置为 WORD_SIZE_16，因为尚未实现其他字长
 */
uint32_t Codec_Reset(uint32_t AudioFreq)
{

    uint32_t retval;
#ifdef UI_BRD_MCHF
    retval = Codec_ResetCodec(CODEC_I2C, AudioFreq, IQ_WORD_SIZE);
#else
    retval = Codec_ResetCodec(CODEC_ANA_I2C, AudioFreq, AUDIO_WORD_SIZE);
    if (retval == 0)
    {
        mchf_codecs[1].present = true;
        retval = Codec_ResetCodec(CODEC_IQ_I2C, AudioFreq, IQ_WORD_SIZE);
    }
#endif
    if (retval == 0)
    {
        mchf_codecs[0].present = true;

#ifdef UI_BRD_OVI40
        AudioPA_Enable(true);
#endif

        Codec_VolumeSpkr(0); // 静音扬声器
        Codec_VolumeLineOut(ts.txrx_mode); // 根据模式配置线路输出


    }
    return retval;
}

/**
 * @brief 双峰出现时调用此函数；它会重启 I2S 音频流，可能修复该问题
 */
void Codec_RestartI2S()
{
    // 寄存器 09：激活控制
    Codec_WriteRegister(CODEC_IQ_I2C, W8731_ACTIVE_CNTR,0x0000);
    non_os_delay(); // 此处不能使用 HAL_Delay，因为音频中断优先级更高，会阻止时钟节拍。
    // 寄存器 09：激活控制
    Codec_WriteRegister(CODEC_IQ_I2C, W8731_ACTIVE_CNTR,0x0001);
}

/**
 * @brief 在发送模式且选择麦克风时启用麦克风并设置增益；接收模式或音频源不是麦克风时不执行任何操作。
 * @param txrx_mode 要配置的收发模式。
 */
void Codec_SwitchMicTxRxMode(uint8_t txrx_mode)
{
    // 仅当处于发送模式且选择麦克风时调整硬件（否则会破坏接收）
    if(txrx_mode == TRX_MODE_TX && ts.tx_audio_source == TX_AUDIO_MIC)
    {
        // 设置麦克风增益并相应调整麦克风增强
        // 寄存器 04：模拟音频路径控制（选择 DAC、ADC 麦克风输入、启用麦克风）

        // non_os_delay();

        if(ts.tx_gain[TX_AUDIO_MIC] > 50)	 		// 主动调整麦克风增益和麦克风增强
        {
            Codec_WriteRegister(CODEC_ANA_I2C, W8731_ANLG_AU_PATH_CNTR,
                    W8731_ANLG_AU_PATH_CNTR_DACSEL |
                    W8731_ANLG_AU_PATH_CNTR_INSEL_MIC|
                    W8731_ANLG_AU_PATH_CNTR_MICBBOOST); // 开启麦克风增强

            ts.tx_mic_gain_mult = (ts.tx_gain[TX_AUDIO_MIC] - 35)/3;			// above 50, rescale software amplification
        }
        else
        {
            Codec_WriteRegister(CODEC_ANA_I2C, W8731_ANLG_AU_PATH_CNTR,
                    W8731_ANLG_AU_PATH_CNTR_DACSEL |
                    W8731_ANLG_AU_PATH_CNTR_INSEL_MIC);	// 关闭麦克风增强

            ts.tx_mic_gain_mult = ts.tx_gain[TX_AUDIO_MIC];
        }
    }
}

/**
 * @brief 报告麦克风是否为当前模拟发送源。
 * @return 当语音模式选择麦克风输入时返回 true。
 */
static bool is_microphone_active()
{
	return ts.tx_audio_source == TX_AUDIO_MIC && (ts.dmod_mode != DEMOD_CW && is_demod_rtty() == false && is_demod_psk() == false);
}

/**
 * @brief 为平滑切换发送模式设置相关参数；应在调用实际切换函数前调用
 * @param current_txrx_mode 当前模式，而非目标模式（此处假定为 TRX_MODE_TX）
 */
void Codec_PrepareTx(uint8_t current_txrx_mode)
{
	Codec_LineInGainAdj(0); // 如果处于线路输入模式，暂时静音线路输入音频，直到切换到发送模式

	bool uses_mic_input = is_microphone_active();

	if (uses_mic_input)  // 当前处于麦克风输入模式
	{
		ts.tx_mic_gain_mult = 0; // 切换到发送模式期间暂时将麦克风增益设为零
		Codec_WriteRegister(CODEC_ANA_I2C, W8731_ANLG_AU_PATH_CNTR,
				W8731_ANLG_AU_PATH_CNTR_DACSEL
						| W8731_ANLG_AU_PATH_CNTR_INSEL_LINE
						| W8731_ANLG_AU_PATH_CNTR_MUTEMIC);
		// 使用编解码器静音麦克风（不会产生咔嗒声），并保持或切换线路输入开启
		Codec_WriteRegister(CODEC_ANA_I2C, W8731_POWER_DOWN_CNTR,
				W8731_POWER_DOWN_CNTR_MCHF_ALL_ON);
		// 现在开启包括麦克风前置放大器和偏置在内的所有放大器
	}

	// 平移模式是否启用，且我们尚未静音音频输出？
	if ((ts.iq_freq_mode) && (current_txrx_mode == TRX_MODE_RX))
	{
		Codec_VolumeSpkr(0);
		Codec_VolumeLineOut(TRX_MODE_TX); // 静音音频编解码器，以抑制切换到发送模式时约 6 kHz 的啁啾声
	}


	if (uses_mic_input)
	{
		HAL_Delay(10);
		// 暂停片刻，因为使用麦克风输入时编解码器芯片在任务完成前有自身的延迟！
		// 否则会发送可听噪声
	}
}


/**
 * @brief 根据收发模式和选定音频源配置编解码器。
 * @param txrx_mode 要配置的收发模式。
 */
void Codec_SwitchTxRxMode(uint8_t txrx_mode)
{
    // 第一步：静音
    Codec_VolumeSpkr(0);
    Codec_VolumeLineOut(txrx_mode);

    if(txrx_mode == TRX_MODE_RX)
    {
        // 静音线路输入
        Codec_LineInGainAdj(0);

        // 寄存器 04：模拟音频路径控制（选择 DAC、ADC 线路输入、静音麦克风）
        Codec_WriteRegister(CODEC_ANA_I2C, W8731_ANLG_AU_PATH_CNTR,
                W8731_ANLG_AU_PATH_CNTR_DACSEL|
                W8731_ANLG_AU_PATH_CNTR_INSEL_LINE|
                W8731_ANLG_AU_PATH_CNTR_MUTEMIC);

        // 寄存器 06：掉电控制（关闭时钟、振荡器和麦克风）
        // COMMENT:  It would be tempting to set bit 1 "MICPD" of "W8731_POWER_DOWN_CTR" to zero to disable mic power down
        // and maintain microphone bias during receive, but this seems to cause problems on receive (e.g. deafness) even
        // if the microphone is muted and "mic boost" is disabled.  (KA7OEI 20151030)

        Codec_WriteRegister(CODEC_ANA_I2C, W8731_POWER_DOWN_CNTR,W8731_POWER_DOWN_CNTR_MCHF_MIC_OFF);	// 关闭麦克风偏置
    }
    else		// 当前为发送模式
    {
        if(RadioManagement_UsesTxSidetone())
        {
            Codec_TxSidetoneSetgain(txrx_mode);	// 设置侧音电平
        }
        else	 	// 非 CW 或 TUNE 模式
        {

            // 选择音频源，或保持当前设置
            // PHONE 输出静音，普通输出路径连接到发送调制器
            // 输入音频通过 4066 开关进行路由

            if(ts.tx_audio_source == TX_AUDIO_MIC)
            {
                // 现在根据增益设置启用模拟路径
                // 可选择启用或不启用增强
                Codec_SwitchMicTxRxMode(txrx_mode);
            }
            else if (ts.tx_audio_source != TX_AUDIO_DIG || ts.tx_audio_source != TX_AUDIO_DIGIQ)
            {
                // 仅当不是数字发送输入源时才调整增益
                Codec_LineInGainAdj(ts.tx_gain[ts.tx_audio_source]);
                // 在线路输入模式下设置线路输入增益
            }
        }
    }
}

/**
 * @brief 根据发送功率因子计算并设置侧音增益
 *
 * 该函数计算侧音的相对电平，并适当设置耳机增益
 * 以使侧音电平大致保持不变。
 * 结果似乎略有偏差，尤其是在发送功率极高或极低时
 * 的情况下；需要进一步研究。
 *
 */

/**
 * @brief 设置发送模式下的扬声器侧音电平。
 * @param txrx_mode 当前收发模式。
 */
void Codec_TxSidetoneSetgain(uint8_t txrx_mode)
{
// 注意：此函数也会从上方 Codec_RX_TX() 之外的位置调用！

    if(txrx_mode == TRX_MODE_TX)  		// 不处于发送模式时直接返回
    {
        float32_t vcalc = 0;

        if(ts.cw_sidetone_gain)	 	// 仅当侧音增益非零时计算
        {
            float32_t pf = ts.tx_power_factor;	// 获取发送缩放功率因子
            if ( pf == 0 )
            {
                pf = 0.001; // 接近零，但可防止下一公式出现除零（1/0）。
            }

            float32_t signal_level_db = 10* log10f(1/(pf*pf));
            // 对功率因子平方（即信号能量）取反
            // since we are calculating attenuation of the original signal (assuming normalization to 1.0)
            // 取对数
            // 再乘以 10 转换为分贝

            float32_t sidetone_level_db = 6.0 *((float32_t)ts.cw_sidetone_gain-5);
            // 获取侧音增益（电平）设置
            // 加上所需侧音增益的分贝偏移

            vcalc = signal_level_db + sidetone_level_db;		// 将计算得到的增益加到所需侧音增益上

            if(vcalc > 127)  			// 将计算结果限制在衰减器的范围内
            {
                vcalc = 127;
            }
            else if	(vcalc < 0)
            {
                vcalc = 0;
            }
        }

        Codec_VolumeSpkr(vcalc/5); // 除以 5，将分贝转换为音量控制步进
    }
}


/**
 * @brief audio volume control in TX and RX modes for speaker [left headphone]
 * @param vol speaker / headphone volume in range  [0 - CODEC_SPEAKER_MAX_VOLUME], unit is dB, 0 represents muting, one increment represents 5db
 */

void Codec_VolumeSpkr(uint8_t vol)
{
#ifdef UI_BRD_MCHF
    uint32_t lv = vol*5>W8731_VOL_MAX?W8731_VOL_MAX:vol*5;
    // 将最大值限制为 80

    lv += 0x2F; // 音量偏移；包括 0x2F 在内的所有更低值均表示静音
    // 寄存器 02：扬声器可变音量，在过零点改变以防止可听咔嗒声
    //    Codec_WriteRegister(W8731_LEFT_HEADPH_OUT,lv); // (lv | W8731_HEADPH_OUT_ZCEN));
    Codec_WriteRegister(CODEC_ANA_I2C, W8731_LEFT_HEADPH_OUT,(lv | W8731_HEADPH_OUT_ZCEN));
#else
    // 外部功放控制
    AudioPA_Volume(vol);
#endif
}
/**
 * @brief audio volume control in TX and RX modes for lineout [right headphone]
 *
 * At RX Lineout is always on with constant level (control via ts.lineout_gain)
 * At TX only if no frequency translation is active AND TX lineout mute is not set OR in CW
 * (because we send always without frequency translation in CW)
 *
 * @param txrx_mode txrx for which volume is to be set
 */
void Codec_VolumeLineOut(uint8_t txrx_mode)
{

    uint16_t lov =  ts.lineout_gain + 0x2F;
    // 根据收发器配置选择性地静音“右耳机”输出（线路输出）

#ifdef UI_BRD_MCHF
    // 仅当使用 MCHF_UI（IQ 和音频共用同一编解码器）时需要
    // 仅在发送时才能监听发送输出
    if (
            (txrx_mode == TRX_MODE_TX)
            &&
            ((ts.flags1 & FLAGS1_MUTE_LINEOUT_TX) || (ts.iq_freq_mode && ts.dmod_mode != DEMOD_CW))
       )
    {
        // CW 始终在无平移的情况下发送，不受接收 iq_freq_mode 影响
        // 平移模式启用，或平移模式关闭但发送期间应静音线路输出
        Codec_WriteRegister(CODEC_ANA_I2C, W8731_RIGHT_HEADPH_OUT,0);  // 发送期间静音线路输出
    }
    else    // 接收模式：线路输出始终启用
    {
        Codec_WriteRegister(CODEC_ANA_I2C, W8731_RIGHT_HEADPH_OUT,lov);   // 在 AGC 设置下选择 0.5 VRMS 对应的值
    }
#elif defined(UI_BRD_OVI40)
    UNUSED(txrx_mode);
    // OVI40 上线路输出和耳机使用特殊的共用接口。
    // 由于配备独立的 IQ 编解码器，因此无需在此切换线路输出或耳机
    Codec_WriteRegister(CODEC_ANA_I2C, W8731_RIGHT_HEADPH_OUT, lov | W8731_HEADPH_OUT_ZCEN | W8731_HEADPH_OUT_HPBOTH );   // 在 AGC 设置下选择 0.5 VRMS 对应的值
#endif
}

/**
 * @brief 静音或取消静音编解码器的数模转换器输出。
 * @param state true 表示静音，false 表示取消静音。
 */
void Codec_MuteDAC(bool state)
{
    if(state)
    {
        Codec_WriteRegister(CODEC_ANA_I2C, W8731_DIGI_AU_PATH_CNTR,(W8731_DEEMPH_CNTR|0x08));	// 静音
    }
    else
    {
        Codec_WriteRegister(CODEC_ANA_I2C, W8731_DIGI_AU_PATH_CNTR,(W8731_DEEMPH_CNTR));		// 取消静音
    }
}

/**
 * @brief Sets the Codec WM8371 line input gain for both channels
 * @param gain in range of [0-255]
 */
/**
 * @brief Sets line-input gain on both codec channels.
 * @param hi2c I2C peripheral connected to the codec.
 * @param gain Line-input gain value.
 */
static void Codec_InGainAdj(I2C_HandleTypeDef* hi2c, uint16_t gain)
{
    // 使用寄存器 00：左线路输入，并设置标志以同时调整两个通道
    Codec_WriteRegister(hi2c, W8731_LEFT_LINE_IN, gain | W8731_LINE_IN_LRBOTH);
}

/**
 * @brief Sets the Codec WM8371 line input gain for both audio in channels
 * @param gain in range of [0-255]
 */
void Codec_LineInGainAdj(uint8_t gain)
{
    Codec_InGainAdj(CODEC_ANA_I2C, gain);
}

/**
 * @brief Sets the Codec WM8371 line input gain for IQ in (both channels)
 * @param gain in range of [0-255]
 */
void Codec_IQInGainAdj(uint8_t gain)
{
    Codec_InGainAdj(CODEC_IQ_I2C, gain);
}

/**
 * @brief Checks if all codec resources are available for switching
 * It basically checks if the I2C is currently in use
 * This function must be called before changing the oscillator in interrupts
 * otherwise deadlocks may happen
 * @return true if it is safe to call codec functions in an interrupt
 */
bool Codec_ReadyForIrqCall()
{
    return (CODEC_ANA_I2C->Lock == HAL_UNLOCKED) && (CODEC_IQ_I2C->Lock == HAL_UNLOCKED);
}
