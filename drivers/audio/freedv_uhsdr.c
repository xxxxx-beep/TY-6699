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
 **  Licence:       GNU GPLv3                                                      **
 ************************************************************************************/
#include "ui_driver.h"
#include "freedv_uhsdr.h"
#include "ui_lcd_layouts.h"
#include "profiling.h"
#include "ui_lcd_hy28.h"
#include "radio_management.h"
#include <sys/_intsup.h>

#if defined(USE_FREEDV) || defined(USE_ALTERNATE_NR)

MultiModeBuffer_t __MCHF_SPECIALMEM mmb;
#endif

#ifdef USE_FREEDV

#include "freedv_api.h"

freedv_conf_t freedv_conf;

struct freedv *f_FREEDV;


RingBuffer_DefineExtMem(fdv_demod_rb,sizeof(mmb.fdv_demod_buff)/sizeof(fdv_demod_rb_item_t), mmb.fdv_demod_buff)
RingBuffer_DefineExtMem(fdv_iq_rb,sizeof(mmb.fdv_iq_buff)/sizeof(fdv_iq_rb_item_t), mmb.fdv_iq_buff)

#define FDV_AUDIO_MEM_SIZE ((FDV_BUFFER_SIZE*2)+IQ_BLOCK_SIZE)
__MCHF_SPECIALMEM fdv_audio_rb_item_t fdv_audio_rb_mem[FDV_AUDIO_MEM_SIZE];
RingBuffer_DefineExtMem(fdv_audio_rb, FDV_AUDIO_MEM_SIZE, fdv_audio_rb_mem)

typedef struct {
    int32_t start;
    int32_t offset;
    int32_t count;
} flex_buffer;

static uint16_t freedv_display_x_offset;

/**
 * 获取内部 UHSDR 配置值，返回可供显示并传给 freedv_api 的范围值。
 * @param freedv_conf_p FreeDV 配置指针
 * @return 范围为 -100 至 99 的信噪比
 */

int32_t FreeDV_Get_Squelch_SNR(freedv_conf_t* freedv_conf_p)
{
    return (int32_t)(freedv_conf_p->squelch_snr_thresh) + FDV_SQUELCH_OFFSET;
}

/**
 * 将内部 UHSDR 配置值设置为允许范围内的值。
 * @param freedv_conf_p FreeDV 配置指针
 * @param squelch_snr 范围为 -100 至 99 的信噪比，-100 表示关闭
 */
void FreeDV_Set_Squelch_SNR(freedv_conf_t* freedv_conf_p, int8_t squelch_snr)
{
    int32_t internal_snr = squelch_snr - FDV_SQUELCH_OFFSET;
    if (internal_snr > FDV_SQUELCH_MAX)
    {
        internal_snr = FDV_SQUELCH_MAX;
    }
    else if (internal_snr < FDV_SQUELCH_OFF)
    {
        internal_snr = FDV_SQUELCH_OFF;
    }

    freedv_conf_p->squelch_snr_thresh = internal_snr;
}
/** 返回 FreeDV 静噪是否启用。 */
int FreeDV_Is_Squelch_Enable(freedv_conf_t* freedv_conf_p)
{
    return freedv_conf_p->squelch_snr_thresh != FDV_SQUELCH_OFF;
}

/** 将当前静噪配置应用到 FreeDV 调制解调器。 */
void FreeDV_Squelch_Update(freedv_conf_t* freedv_conf_p)
{
    UNUSED(freedv_conf_p);
    freedv_set_squelch_en(f_FREEDV, FreeDV_Is_Squelch_Enable(&freedv_conf));
    freedv_set_snr_squelch_thresh(f_FREEDV, FreeDV_Get_Squelch_SNR(&freedv_conf));
}
/** 显示当前 FreeDV 误码率。 */
static void FreeDv_DisplayBer()
{
    int ber = 0;
    char ber_string[12];



    ber = 1000*freedv_get_total_bit_errors(f_FREEDV)/freedv_get_total_bits(f_FREEDV);
    snprintf(ber_string,12,"0.%03d",ber);  //计算并显示误码率
    UiLcdHy28_PrintText(ts.Layout->FREEDV_BER.x + freedv_display_x_offset,ts.Layout->FREEDV_BER.y, ber_string,Yellow,Black, ts.Layout->FREEDV_FONT);

}
/** 显示当前 FreeDV 信噪比。 */
static void FreeDv_DisplaySnr()
{
    static float SNR = 1;
    float SNR_est;
    char SNR_string[12];
    int sync;

    freedv_get_modem_stats(f_FREEDV,&sync,&SNR_est);

    SNR = 0.95*SNR + 0.05 * SNR_est; //进行平均以使显示更平稳
    long SNR_Int = roundf(SNR);

    if (SNR_Int > 99)
    {
        SNR_Int = 99;
    }
    else if (SNR_Int < -99)
    {
        SNR_Int = -99;
    }

    uint32_t clr_fg;
    if (FreeDV_Is_Squelch_Enable(&freedv_conf))
    {
        clr_fg = SNR_Int >= FreeDV_Get_Squelch_SNR(&freedv_conf)? Green:Red;
    }
    else
    {
        clr_fg = Yellow;
    }

    snprintf(SNR_string,12,"%-2ld",SNR_Int);  //显示当前信噪比并向上取整到下一个整数
    UiLcdHy28_PrintText(ts.Layout->FREEDV_SNR.x + freedv_display_x_offset, ts.Layout->FREEDV_SNR.y ,SNR_string,clr_fg,Black, ts.Layout->FREEDV_FONT);
}
/** 清除 FreeDV 状态显示。 */
void FreeDv_DisplayClear()
{
//    UiLcdHy28_PrintText(ts.Layout->FREEDV_SNR.x, ts.Layout->FREEDV_SNR.y,"            ",Yellow,Black,ts.Layout->FREEDV_FONT);
//   UiLcdHy28_PrintText(ts.Layout->FREEDV_BER.x, ts.Layout->FREEDV_BER.y,"            ",Yellow,Black,ts.Layout->FREEDV_FONT);
    UiLcdHy28_PrintText(ts.Layout->FREEDV_SNR.x, ts.Layout->FREEDV_SNR.y,"         ",Yellow,Black,ts.Layout->FREEDV_FONT);        //SNR=00
    UiLcdHy28_PrintText(ts.Layout->FREEDV_BER.x, ts.Layout->FREEDV_BER.y,"         ",Yellow,Black,ts.Layout->FREEDV_FONT);        //BER=0.000（最多 9 个字符）
    UiDriver_TextMsgClear();
}
/** 准备 FreeDV 状态显示。 */
void FreeDv_DisplayPrepare()
{
	UiDriver_TextMsgClear();
	freedv_display_x_offset = UiLcdHy28_TextWidth("SNR=", ts.Layout->FREEDV_FONT);
    UiLcdHy28_PrintText(ts.Layout->FREEDV_SNR.x, ts.Layout->FREEDV_SNR.y,"SNR=",Yellow,Black, ts.Layout->FREEDV_FONT);
    UiLcdHy28_PrintText(ts.Layout->FREEDV_BER.x, ts.Layout->FREEDV_BER.y,"BER=",Yellow,Black, ts.Layout->FREEDV_FONT);
}
/** 更新 FreeDV 状态显示。 */
void FreeDv_DisplayUpdate()
{
    FreeDv_DisplayBer();
    FreeDv_DisplaySnr();
    UiDriver_TextMsgDisplay();
}

/** 处理 FreeDV 的发送和接收流程。 */
void FreeDv_HandleFreeDv()
{

    // FreeDV DL2FW
    // static FDV_Out_Buffer FDV_TX_out_im_buff;
    static bool tx_was_here = false;
    static bool rx_was_here = true;


     // 此函数始终被调用，因此检查 FreeDV 是否处于活动状态
    if (ts.digital_mode == DigitalMode_FreeDV)
    {
        if ((ts.txrx_mode == TRX_MODE_TX)
                && RingBuffer_GetData(&fdv_audio_rb) >= freedv_get_n_speech_samples(f_FREEDV)
                && RingBuffer_GetRoom(&fdv_iq_rb) >= freedv_get_n_nom_modem_samples(f_FREEDV))
        {
            // ……并且正在发送，且 dv_tx_processor 的采样已准备就绪
            if (tx_was_here == false)
            {
                RingBuffer_ClearGetTail(&fdv_audio_rb);
                RingBuffer_ClearPutHead(&fdv_iq_rb);
                tx_was_here = true;
                rx_was_here = false;
            }
            COMP    iq_buffer[freedv_get_n_nom_modem_samples(f_FREEDV)];
            int16_t audio_buffer[freedv_get_n_speech_samples(f_FREEDV)];

            RingBuffer_GetSamples(&fdv_audio_rb, &audio_buffer, freedv_get_n_speech_samples(f_FREEDV));

            profileTimedEventStart(7);
            freedv_comptx(f_FREEDV,
                    iq_buffer,
                    audio_buffer); //开始编码处理
            profileTimedEventStop(7);

            for (int idx = 0; idx < freedv_get_n_nom_modem_samples(f_FREEDV); idx++)
            {
                fdv_iq_rb_item_t sample;
                sample.real = iq_buffer[idx].real;
                sample.imag = iq_buffer[idx].imag;

                RingBuffer_PutSamples(&fdv_iq_rb, &sample, 1);
            }

        }
        else if (ts.txrx_mode == TRX_MODE_RX)
        {


            if (rx_was_here == false)
            {
                RingBuffer_ClearGetTail(&fdv_demod_rb);
                RingBuffer_ClearPutHead(&fdv_audio_rb);

                freedv_set_total_bit_errors(f_FREEDV,0);  //从发送状态返回后重置误码率计算
                freedv_set_total_bits(f_FREEDV,0);

                rx_was_here = true; //用于切换到发送状态时清空缓冲区
                tx_was_here = false;
            }

            // 这些缓冲区足够容纳 freedv_comprx 请求或提供的数据量
            // 它们大于 FDV_BUFFER_SIZE，因为可能会请求更多字节
#ifdef USE_SIMPLE_FREEDV_FILTERS
            #define     input_rb fdv_iq_rb
            #define     input_rb_item_t fdv_iq_rb_item_t
            #define     FREEDV_RX_FUNC freedv_comprx
            #define     FREEDV_RX_INPUT_T COMP
#else
            #define     input_rb fdv_demod_rb
            #define     input_rb_item_t fdv_demod_rb_item_t
            #define     FREEDV_RX_FUNC freedv_rx
            #define     FREEDV_RX_INPUT_T int16_t
#endif
            FREEDV_RX_INPUT_T input_buffer[freedv_get_n_max_modem_samples(f_FREEDV)];
            int16_t audio_buffer[freedv_get_n_max_modem_samples(f_FREEDV)];

            // while 使此处理具有最高优先级
            // if 可提高响应性，但可能导致接收中断
            while (RingBuffer_GetData(&input_rb) >= freedv_nin(f_FREEDV)
                    && RingBuffer_GetRoom(&fdv_audio_rb) >= freedv_nin(f_FREEDV))
            {
                // MchfBoard_GreenLed(LED_STATE_OFF);
                 // 如果执行到这里，说明 rx_buffer 已有足够数据，现在将被消费
#ifdef USE_SIMPLE_FREEDV_FILTERS
                for (int idx = 0; idx < freedv_nin(f_FREEDV); idx++ )
                {
                    input_rb_item_t sample;
                    RingBuffer_GetSamples(&input_rb, &sample, 1);
                    input_buffer[idx].real = sample.real;
                    input_buffer[idx].imag = sample.imag;
                }
#else
                RingBuffer_GetSamples(&input_rb, &input_buffer, freedv_nin(f_FREEDV));
#endif

                int count = FREEDV_RX_FUNC(f_FREEDV, audio_buffer, input_buffer); //运行解码处理

                if (freedv_get_sync(f_FREEDV) != 0)
                {
                    RingBuffer_PutSamples(&fdv_audio_rb, &audio_buffer, count);
                }
            }
        }
    }
    else
    {
        if (tx_was_here == true || rx_was_here == true)
        {
            tx_was_here = false;
            rx_was_here = false;
            RingBuffer_ClearGetTail(&fdv_iq_rb);
            RingBuffer_ClearGetTail(&fdv_audio_rb);
        }
    }
}


// FreeDV 文本测试——后续将移除
typedef struct {
    char  tx_str[80];
    char *ptx_str;
} my_callback_state_t;

static my_callback_state_t  my_cb_state;

/** 获取下一个待发送的 FreeDV 字符。 */
static char my_get_next_tx_char(void *callback_state) {
    my_callback_state_t* pstate = (my_callback_state_t*)callback_state;

    char  c = *pstate->ptx_str++;

    if (*pstate->ptx_str == 0) {
        pstate->ptx_str = pstate->tx_str;
    }

    return c;
}

/** 接收下一个 FreeDV 字符并显示。 */
static void my_put_next_rx_char(void *callback_state, char ch)
{
    UNUSED(callback_state);
    UiDriver_TextMsgPutChar(ch);
}

freedv_mode_desc_t freedv_modes[] =
{
        { "1600", "FD1600", FREEDV_MODE_1600 },
#ifdef USE_FREEDV_700D
        { "700D", "FD700D", FREEDV_MODE_700D },
#endif
};

const uint8_t freedv_modes_num = sizeof(freedv_modes)/sizeof(freedv_modes[0]);


/** 初始化 FreeDV 调制解调器及相关缓冲区。 */
void  FreeDV_Init()
{
    // FreeDV 测试 DL2FW

     // 将此移至 ui_configuration；
     FreeDV_Set_Squelch_SNR(&freedv_conf,-2);
     freedv_conf.mode = 0; // 0 = 1600，1 = 700D

     FreeDV_SetMode(freedv_conf.mode, true);

}

/**
 * 设置 FreeDV 模式。
 * @param fdv_mode 要设置的 FreeDV 模式
 * @param firstTime 是否为首次初始化
 * @return 模式是否已激活；false 表示仍使用旧模式
 */
int32_t FreeDV_SetMode(uint8_t fdv_mode, int32_t firstTime)
{
    bool retval = true;

    // 关闭接收音频处理，以便禁用并重新启用 FreeDV 处理
    ads.af_disabled++;

    // 常规初始化开始
    if (fdv_mode >= freedv_modes_num)
    {
        fdv_mode = 0;
    }

    // 如果当前正在发送，则不切换模式
    if (firstTime == false)
    {
        retval = (ts.txrx_mode == TRX_MODE_RX);
        if (retval == true && f_FREEDV != NULL && freedv_conf.mode != fdv_mode)
        {
            freedv_close(f_FREEDV);
            f_FREEDV = NULL;
        }
    }

    // 仅当一切正常且模式尚未初始化时运行该模式；
    // 因此设置相同模式时不会发生任何操作
    if (retval && f_FREEDV == NULL)
    {
        f_FREEDV = freedv_open(freedv_modes[fdv_mode].freedv_id);

        retval = f_FREEDV != NULL;
        if (retval)
        {
            sprintf(my_cb_state.tx_str, ts.special_functions_enabled == 1 ? FREEDV_TX_DF8OE_MESSAGE : FREEDV_TX_MESSAGE);

            my_cb_state.ptx_str = my_cb_state.tx_str;
            freedv_set_callback_txt(f_FREEDV, &my_put_next_rx_char, &my_get_next_tx_char, &my_cb_state);

            if (FreeDV_Is_Squelch_Enable(&freedv_conf))
            {
                freedv_set_squelch_en(f_FREEDV,1);
                freedv_set_snr_squelch_thresh(f_FREEDV, FreeDV_Get_Squelch_SNR(&freedv_conf));
            }
            else
            {
                freedv_set_squelch_en(f_FREEDV,0);
            }

            freedv_set_tx_bpf(f_FREEDV, 0);
        }
    }

    if (retval)
    {
        freedv_conf.mode = fdv_mode;
    }

    // 打开接收音频处理，FreeDV 已准备工作
    if (ads.af_disabled) { ads.af_disabled--; }

    return retval;
}
/** 返回调制解调器 IQ 帧的采样长度。 */
int32_t FreeDV_Iq_Get_FrameLen()
{
    return freedv_get_n_nom_modem_samples(f_FREEDV);
}
/** 返回 FreeDV 音频帧的采样长度。 */
int32_t FreeDV_Audio_Get_FrameLen()
{
    return freedv_get_n_speech_samples(f_FREEDV);
}


#ifdef DEBUG_FREEDV
/** 运行 FreeDV 调试测试。 */
void FreeDV_Test()
{
    ts.digital_mode = DigitalMode_FreeDV;
    ts.txrx_mode = TRX_MODE_RX;
    while (1)
    {
        for (int idx = 0; idx < FREEDV_TEST_BUFFER_FRAME_SIZE*FREEDV_TEST_BUFFER_FRAME_COUNT; idx++)
        {
            int16_t sample[2];
            sample[0] = test_buffer[idx].real;
            sample[1] = test_buffer[idx].imag;

            RingBuffer_PutSamples(&fdv_iq_rb,&sample,2);
            FreeDv_HandleFreeDv();
            RingBuffer_GetSamples(&fdv_audio_rb,sample,1);
        }
    }

}
#endif

#endif
