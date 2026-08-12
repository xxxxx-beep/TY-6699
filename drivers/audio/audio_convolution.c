/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                **
 **                                        UHSDR                                   **
 **               a powerful firmware for STM32 based SDR transceivers             **
 **                                                                                **
 **--------------------------------------------------------------------------------**
 **                                                                                **
 **  Description:   Code for fast convolution filtering, DD4WH 2018_08_19          **
 **  Licence:		GNU GPLv3                                                      **
 ************************************************************************************/

#include "audio_convolution.h"
#include "audio_driver.h"
#include "arm_const_structs.h"
#include "filters.h"

// 不能与 FreeDV 共用缓冲区结构，因为卷积滤波与 FreeDV 缓冲区需要同时使用；
// 切换到数字语音模式时，FreeDV 用户代码仍需使用这些缓冲区。

#ifdef USE_CONVOLUTION
__IO int32_t Sample_in_head = 0;
__IO int32_t Sample_in_tail = 0;
__IO int32_t Sample_out_head = 0;
__IO int32_t Sample_out_tail = 0;

Sample_Buffer* Sample_in_buffers[SAMPLE_BUFFER_FIFO_SIZE];
Sample_Buffer* Sample_out_buffers[SAMPLE_BUFFER_FIFO_SIZE];

/**
 * @brief 查看输入采样缓冲区队首元素。
 * @param c_ptr 输出队首缓冲区指针。
 * @return 非空数据数量（0 或 1）。
 */
int Sample_in_buffer_peek(Sample_Buffer** c_ptr)
{
    int ret = 0;

    if (Sample_in_head != Sample_in_tail)
    {
        Sample_Buffer* c = Sample_in_buffers[Sample_in_tail];
        *c_ptr = c;
        ret++;
    }
    return ret;
}


/**
 * @brief 移除并返回输入采样缓冲区队首元素。
 * @param c_ptr 输出被移除的缓冲区指针。
 * @return 是否成功移除（0 或 1）。
 */
int Sample_in_buffer_remove(Sample_Buffer** c_ptr)
{
    int ret = 0;

    if (Sample_in_head != Sample_in_tail)
    {
        Sample_Buffer* c = Sample_in_buffers[Sample_in_tail];
        Sample_in_tail = (Sample_in_tail + 1) % SAMPLE_BUFFER_FIFO_SIZE;
        *c_ptr = c;
        ret++;
    }
    return ret;
}

/* 缓冲区无剩余空间时返回 0 */
/**
 * @brief 向输入采样环形队列追加缓冲区。
 * @param c 待追加的缓冲区。
 * @return 队列未满时返回 1，否则返回 0。
 */
int Sample_in_buffer_add(NR_Buffer* c)
{
    int ret = 0;
    int32_t next_head = (Sample_in_head + 1) % SAMPLE_BUFFER_FIFO_SIZE;

    if (next_head != Sample_in_tail)
    {
        /* 有可用空间 */
        Sample_in_buffers[Sample_in_head] = c;
        Sample_in_head = next_head;
        ret ++;
    }
    return ret;
}

/**
 * @brief 重置输入采样缓冲区队列。
 */
void Sample_in_buffer_reset()
{
    Sample_in_tail = Sample_in_head;
}

/**
 * @brief 获取输入队列中的数据数量。
 * @return 当前数据数量。
 */
int8_t Sample_in_has_data()
{
    int32_t len = Sample_in_head - Sample_in_tail;
    return len < 0?len+SAMPLE_BUFFER_FIFO_SIZE:len;
}

/**
 * @brief 获取输入队列剩余空间。
 * @return 可用槽位数量。
 */
int32_t Sample_in_has_room()
{
    // FIXME: 由于环形缓冲区不能完全填满，必须提前一个元素报告已满
    return SAMPLE_BUFFER_FIFO_SIZE - 1 - Sample_in_has_data();
}


//*********Out Buffer handling

/**
 * @brief 查看输出采样缓冲区队首元素。
 * @param c_ptr 输出队首缓冲区指针。
 * @return 非空数据数量（0 或 1）。
 */
int Sample_out_buffer_peek(Sample_Buffer** c_ptr)
{
    int ret = 0;

    if (Sample_out_head != Sample_out_tail)
    {
        Sample_Buffer* c = Sample_out_buffers[Sample_out_tail];
        *c_ptr = c;
        ret++;
    }
    return ret;
}


/**
 * @brief 移除并返回输出采样缓冲区队首元素。
 * @param c_ptr 输出被移除的缓冲区指针。
 * @return 是否成功移除（0 或 1）。
 */
int Sample_out_buffer_remove(NR_Buffer** c_ptr)
{
    int ret = 0;

    if (Sample_out_head != Sample_out_tail)
    {
        Sample_Buffer* c = Sample_out_buffers[Sample_out_tail];
        Sample_out_tail = (Sample_out_tail + 1) % SAMPLE_BUFFER_FIFO_SIZE;
        *c_ptr = c;
        ret++;
    }
    return ret;
}

/* 缓冲区无剩余空间时返回 0 */
/**
 * @brief 向输出采样环形队列追加缓冲区。
 * @param c 待追加的缓冲区。
 * @return 队列未满时返回 1，否则返回 0。
 */
int Sample_out_buffer_add(Sample_Buffer* c)
{
    int ret = 0;
    int32_t next_head = (Sample_out_head + 1) % SAMPLE_BUFFER_FIFO_SIZE;

    if (next_head != Sample_out_tail)
    {
        /* 有可用空间 */
        Sample_out_buffers[Sample_out_head] = c;
        Sample_out_head = next_head;
        ret ++;
    }
    return ret;
}

/**
 * @brief 重置输出采样缓冲区队列。
 */
void Sample_out_buffer_reset()
{
    Sample_out_tail = Sample_out_head;
}

/**
 * @brief 获取输出队列中的数据数量。
 * @return 当前数据数量。
 */
int8_t Sample_out_has_data()
{
    int32_t len = Sample_out_head - Sample_out_tail;
    return len < 0?len+SAMPLE_BUFFER_FIFO_SIZE:len;
}

/**
 * @brief 获取输出队列剩余空间。
 * @return 可用槽位数量。
 */
int32_t Sample_out_has_room()
{
    // FIXME: 由于环形缓冲区不能完全填满，必须提前一个元素报告已满
    return SAMPLE_BUFFER_FIFO_SIZE - 1 - Sample_out_has_data();
}
#endif

#ifdef USE_CONVOLUTION

static ConvolutionBuffers cob;
ConvolutionBuffersShared cbs;

/**
 * @brief 计算分块卷积滤波器系数。
 * @param N 系数长度。
 * @param f_low 下截止频率。
 * @param f_high 上截止频率。
 * @param samplerate 采样率。
 * @param wintype 窗函数类型。
 * @param rtype 响应类型。
 * @param scale 缩放因子。
 */
void AudioDriver_CalcConvolutionFilterCoeffs (int N, float32_t f_low, float32_t f_high, float32_t samplerate, int wintype, int rtype, float32_t scale)
{
	/****************************************************************
	 * 改编自 wdsp 库的分块卷积代码
	 * (c) Warren Pratt，遵循 GNU GPLv3 许可
	 ****************************************************************/

	// TODO: 如何定义包含函数的数组？
	//float32_t *c_impulse = (float32_t *) malloc0 (N * sizeof (complex));
	//float32_t c_impulse[CONVOLUTION_MAX_NO_OF_COEFFS * 2];
	float32_t ft = (f_high - f_low) / (2.0 * samplerate);
	float32_t ft_rad = 2.0 * PI * ft;
	float32_t w_osc = PI * (f_high + f_low) / samplerate;
  int i, j;
  float32_t m = 0.5 * (float32_t)(N - 1);
  float32_t delta = PI / m;
  float32_t cosphi;
  float32_t posi, posj;
  float32_t sinc, window, coef;

  if (N & 1)
  {
    switch (rtype)
    {
    case 0:
      cbs.impulse[N >> 1] = scale * 2.0 * ft;
      break;
    case 1:
      cbs.impulse[N - 1] = scale * 2.0 * ft;
      cbs.impulse[  N  ] = 0.0;
      break;
    }
  }
  for (i = (N + 1) / 2, j = N / 2 - 1; i < N; i++, j--)
  {
    posi = (float32_t)i - m;
    posj = (float32_t)j - m;
    sinc = sinf (ft_rad * posi) / (PI * posi);
    switch (wintype)
    {
    case 0: // Blackman-Harris 4-term
      cosphi = cosf (delta * i);
      window  =             + 0.21747
          + cosphi *  ( - 0.45325
          + cosphi *  ( + 0.28256
          + cosphi *  ( - 0.04672 )));
      break;
    case 1: // Blackman-Harris 7-term
      cosphi = cosf (delta * i);
      window  =       + 6.3964424114390378e-02
          + cosphi *  ( - 2.3993864599352804e-01
          + cosphi *  ( + 3.5015956323820469e-01
          + cosphi *  ( - 2.4774111897080783e-01
          + cosphi *  ( + 8.5438256055858031e-02
          + cosphi *  ( - 1.2320203369293225e-02
          + cosphi *  ( + 4.3778825791773474e-04 ))))));
      break;
    }
    coef = scale * sinc * window;
    switch (rtype)
    {
    case 0:
      cbs.impulse[i] = + coef * cosf (posi * w_osc);
      cbs.impulse[j] = + coef * cosf (posj * w_osc);
      break;
    case 1:
      cbs.impulse[2 * i + 0] = + coef * cosf (posi * w_osc);
      cbs.impulse[2 * i + 1] = - coef * sinf (posi * w_osc);
      cbs.impulse[2 * j + 0] = + coef * cosf (posj * w_osc);
      cbs.impulse[2 * j + 1] = - coef * sinf (posj * w_osc);
      break;
    }
  }
  //return c_impulse;
}
#endif


#ifdef USE_CONVOLUTION
/**
 * @brief 设置复数带通卷积滤波器。
 * @param nc 卷积系数长度。
 * @param f_low 下截止频率。
 * @param f_high 上截止频率。
 * @param samplerate 采样率。
 * @param wintype 窗函数类型。
 * @param gain 增益。
 */
void AudioDriver_SetConvolutionFilter (int nc, float32_t f_low, float32_t f_high, float32_t samplerate, int wintype, float32_t gain)
{
	/****************************************************************
	 * 改编自 wdsp 库的分块卷积代码
	 * (c) Warren Pratt，遵循 GNU GPLv3 许可
	 ****************************************************************/

  int i;
  // 计算复数带通滤波器的脉冲响应（即系数）
  // 必须使用复数形式以支持 SSB 解调
  // 将计算出的系数写入 adb.impulse 数组
  AudioDriver_CalcConvolutionFilterCoeffs (nc, f_low, f_high, samplerate, wintype, 1, gain);
  cbs.buffidx = 0;
  for (i = 0; i < cbs.nfor; i++)
  {
    // I right-justified the impulse response => take output from left side of output buff, discard right side
    // Be careful about flipping an asymmetrical impulse response.
    // DD4WH: unsure how to interpret that, maybe like this:
    // maskgen is of size: 2 * FFT_size * sizeof(complex)
    // maskgen: left half is filled with zeros!? (starts to be filled from maskgen[2 * FFT_size], which is the centre of the array)
    // right half of maskgen: is filled with the relevant part of the impulse response
    // next round takes the next part of the impulse response
    // ???the right half of impulse is not being used (discarded), because 2 * FFT_size * (nfor-1) is maximum of pointer
    for(int idx = 0; idx < cbs.size * 2; idx++)
    {
    	cbs.maskgen[idx] = 0;
    	cbs.maskgen[idx + cbs.size * 2] = cbs.impulse[idx + i * cbs.size * 2];
    }
    //memcpy (&(a->maskgen[2 * a->size]), &(impulse[2 * a->size * i]), a->size * sizeof(complex));

    // 执行 FFT
    arm_cfft_f32(&arm_cfft_sR_f32_len256, cbs.maskgen, 0, 1);
    // 从 maskgen 读取输入并将输出写入 fmask
    for(int idx = 0; idx < cbs.size * 4; idx++)
    {
    	cob.fmask[i][idx] = cbs.maskgen[idx];
    }

    //fftw_execute (a->maskplan[i]);
  }
  // 循环结束后，fmask[nfor][FFT_size * 2] 保存分块滤波器响应的 FFT 输出

}
#endif

#ifdef USE_CONVOLUTION
/**
 * @brief 处理一个分块卷积音频块。
 */
void convolution_handle()
{
	// 将 128 个采样就绪时需要执行的全部处理放入此函数
	/****************************************************************
	 *
	 *  Partitioned Convolution code adapted from wdsp library
	 *
	 *  (c) by Warren Pratt under GNU GPLv3
	 *
	 *  thanks, Warren!
	 *
	 ****************************************************************/


	            // input file: cob.i_buffer_convolution
	            // IIIIIIIIIIIIIIII
	            // <- cbs.size   ->
	            //
	            // input file: cob.q_buffer_convolution
	            // QQQQQQQQQQQQQQQQ
	            // <- cbs.size   ->
	            //

	            // NEW AUDIO SAMPLES: the two files interleaved
	            // IQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQ
	            // <-      2 * cbs.size          ->
	            //

	            // fill new samples into SECOND HALF of fftin
	            // first half is filled with the old audio samples
	            //				| OLD  |					| NEW |
	            // IQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQ
	            // <-      2 * cbs.size          -><-      2 * cbs.size          ->

	            // FFT of fftin
	            // FFT 输出复制到 fftout[buffidx]
	            // IQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQ
	            // <-      2 * cbs.size          -><-      2 * cbs.size          ->
	            // FFT 输出缓冲区数量等于卷积块数量

	            // 将最近 nfor 轮的 FFT 输出执行复数乘加

	            // 执行逆 FFT of the accumulated complex multiply outputs
	            // IQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQ
	            // <-      2 * cbs.size          -><-      2 * cbs.size          ->
	            // 执行逆 FFT result is in accum

	            // 丢弃逆 FFT 输出的前半部分，并将 I/Q 分离到独立缓冲区
	            // XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQIQ
	            // <-      2 * cbs.size          -><-      2 * cbs.size          ->
	            //
	            // i_buffer_convolution
	            // IIIIIIIIIIIIIIII
	            // <- cbs.size   ->
	            // --> this is the filtered audio of I

	            // q_buffer_convolution
	            // QQQQQQQQQQQQQQQQ
	            // <- cbs.size   ->
	            // 这是 Q 路滤波音频

	 /*
	  * partitioned block overlap-and-save algorithm
	  */
	            	int fft_conv_size = cbs.size * 2;
	                int i, j, k;
	                // 将输入缓冲区复制到 FFT 输入缓冲区的右半部分
	                // 左半部分已包含上一轮数据
	                for(int idx=0; idx < cbs.size; idx++)
	                {
	                	cob.fftin[fft_conv_size + 2 * idx + 0] = cob.i_buffer_convolution[idx];
	                  	cob.fftin[fft_conv_size + 2 * idx + 1] = cob.q_buffer_convolution[idx];
	                }

	                // fftin --> one input buffer
	                // fftout[nfor] --> changing output buffers !
	                // FFT performed on fftin inplace
	                arm_cfft_f32(&arm_cfft_sR_f32_len256, cob.fftin, 0, 1);
	                // 将 fftin 输出复制到当前 fftout 缓冲区
	                for (int idx = 0; idx < fft_conv_size * 2; idx++)
	                {
	                	cob.fftout[cbs.buffidx][idx] = cob.fftin[idx];
	                }
	                //fftw_execute (a->pcfor[a->buffidx]);

	                k = cbs.buffidx;
	                // 将 accum 数组清零
	                for (int idx = 0; idx < fft_conv_size * 2; idx++)
	                {
	                	cob.accum[idx] = 0;
	                }
	                //memset (a->accum, 0, 2 * a->size * sizeof (complex));


	                for (j = 0; j < cbs.nfor; j++)
	                {
	                  for (i = 0; i < fft_conv_size; i++)
	                  {
	                    // this sums up the complex multiply results for real and imaginary components
	                    // stored in accum
	                    cob.accum[2 * i + 0] += cob.fftout[k][2 * i + 0] * cob.fmask[j][2 * i + 0]
				                              - cob.fftout[k][2 * i + 1] * cob.fmask[j][2 * i + 1];
	                    cob.accum[2 * i + 1] += cob.fftout[k][2 * i + 0] * cob.fmask[j][2 * i + 1]
											  + cob.fftout[k][2 * i + 1] * cob.fmask[j][2 * i + 0];
	                  }
	                  // k points to the next relevant fftout result
	                  // it must flip over when 0 is reached
	                  k = k -1;
	                  if(k < 0)
	                  {
	                	  k = cbs.nfor - 1;
	                  }
	                  //k = (k + a->idxmask) & a->idxmask;
	                }
	                cbs.buffidx +=1;
	                if(cbs.buffidx >= cbs.nfor)
	                {
	                	cbs.buffidx = 0;
	                }
	                // a->buffidx = (a->buffidx + 1) & a->idxmask;
	                // 执行逆 FFT
	                // input: accum
	                // audio is in right half of the output buffer accum
	                arm_cfft_f32(&arm_cfft_sR_f32_len256, cob.accum, 1, 1);
	                // fftw_execute (a->crev);
	                // 将 FFT 输入缓冲区复制到左半部分，供下一轮使用
	                // --> 50% 重叠
	                for(int idx=0; idx < cbs.size; idx++)
	                {
	                	cob.fftin[2 * idx + 0] = cob.fftin[fft_conv_size + 2 * idx + 0];
	                	cob.fftin[2 * idx + 1] = cob.fftin[fft_conv_size + 2 * idx + 1];
	                }
	                //memcpy (a->fftin, &(a->fftin[2 * a->size]), a->size * sizeof(complex));
	                // 将 I/Q 逆 FFT 结果（accum 的后半部分）复制到对应缓冲区
	                for(int idx = 0; idx < cbs.size; idx++)
	                {
	                	cob.i_buffer_convolution[idx] = cob.accum[fft_conv_size + 2 * idx + 0];
	                	cob.q_buffer_convolution[idx] = cob.accum[fft_conv_size + 2 * idx + 1];
	                }
	                // 这些缓冲区现在包含带通滤波后的音频
	                // which already has suppressed opposite sideband (if cutoff-frequencies have been set correctly for the BP filter)
	                // so no further "demodulation" is necessary for SSB / CW

	////////////////////////////////////////////////////////////////////////////////////////////////////////////



	/* ************************************************
	 *  AGC
	 * ************************************************/
	            // 对 I 和 Q 执行 AGC
	                // we need the stereo version of the AGC
	    AudioDriver_RxAgcWdsp(cbs.size, cob.i_buffer_convolution, cob.q_buffer_convolution);

	            /*
	             *  TODO: deal with Digimodes and FM
	             *
	             */

	/* ************************************************
	 *  DEMODULATION
	 * ************************************************/


	    // for first test, we assume USB demodulation (hard coded filter passband +250Hz to +2700Hz in AudioDriver_SetRxAudioProcessing)
	    // for LSB, you would use -2700Hz to -250Hz

	    // very easy: in SSB, the real part of the (second half of the) iFFT output is the demodulated audio!
	    // switching between sidebands is only done by selecting the passband cutoff frequencies (coefficients) of the bandpass filter

	    // that means, that the cob.i_buffer_convolution already contains the demodulated audio for SSB and CW mode!

	    // i_buffer_convolution
	    // IIIIIIIIIIIIIIII
	    // <- cbs.size   ->
	    // --> this is the demodulated audio of size -> cob.size)
}

#endif

#ifdef USE_CONVOLUTION
//
//*----------------------------------------------------------------------------
//* Function Name       : Convolution-based audio_rx_processor
//* Object              :
//* Object              : audio sample processor based on partitioned block convolution, DD4WH 2018_08_18
//* Input Parameters    :
//* Output Parameters   :
//* Functions called    :
//*----------------------------------------------------------------------------
/**
 * @brief 处理接收音频并执行卷积滤波、解调及输出缩放。
 * @param src 输入音频块。
 * @param dst 输出音频块。
 * @param blockSize 音频块采样数。
 */
void AudioDriver_RxProcessorConvolution(AudioSample_t * const src, AudioSample_t * const dst, const uint16_t blockSize)
{
    // 这是主要的接收音频函数
	// 复数缓冲区每次包含 32 个采样，即 32 个 I 采样和 32 个 Q 采样
	// 因此 blockSize 为 32，DD4WH 2018_02_06

	//	const int16_t blockSizeDecim = blockSize/(int16_t)ads.decimation_rate;
	const int16_t blockSizeDecim = blockSize/(int16_t)cbs.DF;
    // we copy volatile variables which are used multiple times to local consts to let the compiler to its optimization magic
    // since we are in an interrupt, no one will change these anyway
    // shaved off a few bytes of code
    const uint8_t dmod_mode = ts.dmod_mode;
    const uint8_t tx_audio_source = ts.tx_audio_source;
    const uint8_t iq_freq_mode = ts.iq_freq_mode;
    const uint8_t  dsp_active = ts.dsp_active;
#ifdef USE_TWO_CHANNEL_AUDIO
    const bool use_stereo = ((dmod_mode == DEMOD_IQ || dmod_mode == DEMOD_SSBSTEREO || (dmod_mode == DEMOD_SAM && ads.sam_sideband == SAM_SIDEBAND_STEREO)) && ts.stereo_enable);
#endif
    float post_agc_gain_scaling;

    if (tx_audio_source == TX_AUDIO_DIGIQ)
    {

        for(uint32_t i = 0; i < blockSize; i++)
        {
            // 16 bit format - convert to float and increment
            // we collect our I/Q samples for USB transmission if TX_AUDIO_DIGIQ
            audio_in_put_buffer(src[i].l);
            audio_in_put_buffer(src[i].r);
        }
    }

    if (ads.af_disabled == 0 )
    {
        // Split stereo channels
        for(uint32_t i = 0; i < blockSize; i++)
        {
            if(src[i].l > ADC_CLIP_WARN_THRESHOLD/4)            // This is the release threshold for the auto RF gain
            {
                ads.adc_quarter_clip = 1;
                if(src[i].l > ADC_CLIP_WARN_THRESHOLD/2)            // This is the trigger threshold for the auto RF gain
                {
                    ads.adc_half_clip = 1;
                    if(src[i].l > ADC_CLIP_WARN_THRESHOLD)          // This is the threshold for the red clip indicator on S-meter
                    {
                        ads.adc_clip = 1;
                    }
                }
            }
            adb.i_buffer[i] = (float32_t)src[i].l;
            adb.q_buffer[i] = (float32_t)src[i].r;
        }

        // 人为制造幅度不平衡以测试自动 IQ 不平衡校正
        //    arm_scale_f32 (adb.i_buffer, 0.6, adb.i_buffer, blockSize);


        AudioDriver_RxHandleIqCorrection(blockSize);


        // 收集频谱显示采样（magnify == 0）
        AudioDriver_SpectrumNoZoomProcessSamples(blockSize);

        if(iq_freq_mode)            // 是否执行接收频率转换？
        {
            AudioDriver_FreqConversion(adb.i_buffer, adb.q_buffer, blockSize, iq_freq_mode == FREQ_IQ_CONV_P6KHZ || iq_freq_mode == FREQ_IQ_CONV_P12KHZ);
        }

        // 收集频谱显示采样（magnify != 0）
        AudioDriver_SpectrumZoomProcessSamples(blockSize);

        //  Demodulation, optimized using fast ARM math functions as much as possible

        bool dvmode_signal = false;

#ifdef USE_FREEDV
        if (ts.dvmode == true && ts.digital_mode == DigitalMode_FreeDV)
        {
            dvmode_signal = AudioDriver_RxProcessorDigital(src, adb.a_buffer[1], blockSize);
        }
#endif

	// Convolution Filtering DD4WH 2018_08_18

	//      1. decimation
	//		2. collect samples until we have 128 samples to deal within the convolution
	//		3. Convolution Filtering
	//		4. AGC working on both I & Q independently
	//		5. demodulation (LSB, USB, AM, SAM)
	//		6. LPC-based noise blanker
	//		7. spectral noise reduction
	//		8. scaling
	//		9. auto-notch LMS filter
	//		10. biquad filter (manual notch, peak, bass adjustment)
	//      11. RTTY/BPSK/CW decoding
	//		12. interpolation
	//		13. biquad treble filter
	//		14. mute/scale for lineout, beep etc.
	//		15. account for 128 output samples
//

        if (dvmode_signal == false)
        {
        	//
        	if(cbs.DF != 1)
        	{
        	//      1. decimation
        	// I & Q are decimated in place the same buffer
        		arm_fir_decimate_f32(&DECIMATE_RX_I, adb.i_buffer, adb.i_buffer, blockSize);
        		arm_fir_decimate_f32(&DECIMATE_RX_Q, adb.q_buffer, adb.q_buffer, blockSize);
        	}
/********************************************************************************************************************/
        	//		2. collect samples until we have 128 samples to deal within the convolution
            // put those samples into a new buffer cob.i_buffer_convolution and cob.q_buffer_convolution

            // when 128 samples are ready, continue HERE:
            // BTW, please use cbs.size instead of hard coded 128, because that could change.
            // TODO: I will set cbs.size in the function AudioDriver_SetRxAudioProcessing

                const uint8_t  dsp_active = ts.dsp_active;
                static int trans_count_in=0;
                static int outbuff_count=0;
                static int Sample_fill_in_pt=0;
                static Sample_Buffer* out_buffer = NULL;
                //
                // attention -> change no of samples according to decimation factor!

                for (int k = 0; k < blockSizeDecim; k++) //transfer our noisy audio to our NR-input buffer
                {
                	// 为 I/Q 使用新缓冲区，因为不能使用 FreeDV 缓冲区
                	cob.i_buffer_convolution[Sample_fill_in_pt][trans_count_in] = adb.i_buffer[k];
                	cob.q_buffer_convolution[Sample_fill_in_pt][trans_count_in] = adb.q_buffer[k];

                    //mmb.nr_audio_buff[Sample_fill_in_pt].samples[trans_count_in].real=inout_buffer[k];
                    //mmb.nr_audio_buff[Sample_fill_in_pt].samples[trans_count_in].imag=inout_buffer[k+1];
                    //trans_count_in++;
                    trans_count_in++; // 累计采样数，直到达到 FFT 大小
                }

                if (trans_count_in >= (cbs.size * 2)) // FFT size is always (input block size * 2)
                    //FFT_SIZE has to be an integer mult. of blockSizeDecim!!!
                {
                	// I do not understand the next line? Where is that saved?
                	// makes no sense to me to call a function with a return value, where the return value is not used
                    //Sample_in_buffer_add(&mmb.nr_audio_buff[Sample_fill_in_pt]); // save pointer to full buffer
                    Sample_in_buffer_add(&mmb.nr_audio_buff[Sample_fill_in_pt]); // save pointer to full buffer
                    trans_count_in=0;                              // set counter to 0
                    Sample_fill_in_pt++;                               // increase pointer index
                    Sample_fill_in_pt %= SAMPLE_BUFFER_NUM;            // make sure, that index stays in range

                    //at this point we have transfered one complete block of 128 (?) samples to one buffer
                }

                //**********************************************************************************
                //don't worry!  in the mean time the noise reduction routine is (hopefully) doing it's job within ui
                //as soon as "fdv_audio_has_data" we can start harvesting the output
                //**********************************************************************************

                if (out_buffer == NULL && SAMPLE_out_has_data() > 1)
                {
                    Sample_out_buffer_peek(&out_buffer);
                }

                float32_t Sample_dec_buffer[blockSizeDecim];

                if (out_buffer != NULL)  // Convolution-routine has finished it's job
                {
                    for (int j=0; j < blockSizeDecim; j=j+2) // transfer filtered data back to our buffer
                    {
                    	//                        NR_dec_buffer[j]   = out_buffer->samples[outbuff_count+NR_FFT_SIZE].real; //here add the offset in the buffer
                    	//                        NR_dec_buffer[j+1] = out_buffer->samples[outbuff_count+NR_FFT_SIZE].imag; //here add the offset in the buffer
                    	// totally unclear to me, what ->samples means . . .
                    	// why offset?
                    	Sample_dec_buffer[j]   = out_buffer->samples[outbuff_count+NR_FFT_SIZE].real; //here add the offset in the buffer
                    	Sample_dec_buffer[j+1] = out_buffer->samples[outbuff_count+NR_FFT_SIZE].imag; //here add the offset in the buffer
                        outbuff_count++;
                    }

                    if (outbuff_count >= (cbs.size * 2)) // we reached the end of the buffer coming from NR
                    {
                        outbuff_count = 0;
                        Sample_out_buffer_remove(&out_buffer);
                        out_buffer = NULL;
                        Sample_out_buffer_peek(&out_buffer);
                    }
                }

                {
                    arm_copy_f32(NR_dec_buffer, inout_buffer, blockSizeDecim);
                }


/********************************************************************************************************************/

/*
 *
 *  FROM HERE: OLD CODE!!!!
 *  TODO: work on this
 *
 */

#if 0
            switch(dmod_mode)
            {
            case DEMOD_LSB:
                arm_sub_f32(adb.i_buffer, adb.q_buffer, adb.a_buffer[0], blockSizeIQ);   // difference of I and Q - LSB
                break;
            case DEMOD_CW:
                if(!ts.cw_lsb)  // is this USB RX mode?  (LSB of mode byte was zero)
                {
                    arm_add_f32(adb.i_buffer, adb.q_buffer, adb.a_buffer[0], blockSizeIQ);   // sum of I and Q - USB
                }
                else    // No, it is LSB RX mode
                {
                    arm_sub_f32(adb.i_buffer, adb.q_buffer, adb.a_buffer[0], blockSizeIQ);   // difference of I and Q - LSB
                }
                break;

            case DEMOD_AM:
            case DEMOD_SAM:
                AudioDriver_DemodSAM(blockSize); // lowpass filtering, decimation, and SAM demodulation
                // TODO: the above is "real" SAM, old SAM mode (below) could be renamed and implemented as DSB (double sideband mode)
                // if anybody needs that

                //            arm_sub_f32(adb.i_buffer, adb.q_buffer, adb.f_buffer, blockSize);   // difference of I and Q - LSB
                //            arm_add_f32(adb.i_buffer, adb.q_buffer, adb.e_buffer, blockSize);   // sum of I and Q - USB
                //            arm_add_f32(adb.e_buffer, adb.f_buffer, adb.a_buffer[0], blockSize);   // sum of LSB & USB = DSB

                break;
            case DEMOD_FM:
                AudioDriver_DemodFM(blockSize);
                break;
            case DEMOD_DIGI:
                // if we are here, the digital codec (e.g. because of no signal) asked to decode
                // using analog demodulation in the respective sideband
                if (ts.digi_lsb)
                {
                    arm_sub_f32(adb.i_buffer, adb.q_buffer, adb.a_buffer[0], blockSizeIQ);   // difference of I and Q - LSB
                }
                else
                {
                    arm_add_f32(adb.i_buffer, adb.q_buffer, adb.a_buffer[0], blockSizeIQ);   // sum of I and Q - USB
                }
                break;
#ifdef USE_TWO_CHANNEL_AUDIO
            case DEMOD_IQ:	// leave I & Q as they are!
            	arm_copy_f32(adb.i_buffer, adb.a_buffer[0], blockSizeIQ);
            	arm_copy_f32(adb.q_buffer, adb.a_buffer[1], blockSizeIQ);
            	break;
            case DEMOD_SSBSTEREO: // LSB-left, USB-right
            	arm_add_f32(adb.i_buffer, adb.q_buffer, adb.a_buffer[0], blockSizeIQ);   // sum of I and Q - USB
                arm_sub_f32(adb.i_buffer, adb.q_buffer, adb.a_buffer[1], blockSizeIQ);   // difference of I and Q - LSB
            	break;
#endif
            case DEMOD_USB:
            default:
                arm_add_f32(adb.i_buffer, adb.q_buffer, adb.a_buffer[0], blockSizeIQ);   // sum of I and Q - USB
                break;
            }

            if(dmod_mode != DEMOD_FM)       // are we NOT in FM mode?  If we are not, do decimation, filtering, DSP notch/noise reduction, etc.
            {
                // Do decimation down to lower rate to reduce processor load
                if (    DECIMATE_RX_I.numTaps > 0
                        && use_decimatedIQ == false // we did not already decimate the input earlier
                        && dmod_mode != DEMOD_SAM
                        && dmod_mode != DEMOD_AM) // in AM/SAM mode, the decimation has been done in both I & Q path --> AudioDriver_Demod_SAM
                {
                    // TODO HILBERT
                    arm_fir_decimate_f32(&DECIMATE_RX_I, adb.a_buffer[0], adb.a_buffer[0], blockSizeIQ);      // LPF built into decimation (Yes, you can decimate-in-place!)
#ifdef USE_TWO_CHANNEL_AUDIO
                    if(use_stereo)
                    {
                        arm_fir_decimate_f32(&DECIMATE_RX_Q, adb.a_buffer[1], adb.a_buffer[1], blockSizeIQ);      // LPF built into decimation (Yes, you can decimate-in-place!)
                    }
#endif
                }

                if (ts.dsp_inhibit == false)
                {
                    if((dsp_active & DSP_NOTCH_ENABLE) && (dmod_mode != DEMOD_CW) && !(dmod_mode == DEMOD_SAM && (FilterPathInfo[ts.filter_path].sample_rate_dec) == RX_DECIMATION_RATE_24KHZ))       // No notch in CW
                    {
                        {
//#ifdef OBSOLETE_NR
#ifdef USE_LMS_AUTONOTCH
                        	AudioDriver_NotchFilter(blockSizeDecim, adb.a_buffer[0]);     // Do notch filter
#endif
                        }
                    }

                }

                // 应用音频带通滤波器
                if ((IIR_PreFilter[0].numStages > 0))   // yes, we want an audio IIR filter
                {
                    arm_iir_lattice_f32(&IIR_PreFilter[0], adb.a_buffer[0], adb.a_buffer[0], blockSizeDecim);
#ifdef USE_TWO_CHANNEL_AUDIO
                    if(use_stereo && !ads.af_disabled)
                    {
                         arm_iir_lattice_f32(&IIR_PreFilter[1], adb.a_buffer[1], adb.a_buffer[1], blockSizeDecim);
                    }
#endif
                }

                // 处理采样并执行接收机 AGC
#ifdef USE_TWO_CHANNEL_AUDIO
                    AudioDriver_RxAgcWdsp(blockSizeDecim, adb.a_buffer[0], adb.a_buffer[1]);
#else
                    AudioDriver_RxAgcWdsp(blockSizeDecim, adb.a_buffer[0]);
#endif

                if (ts.nb_setting > 0 || (dsp_active & DSP_NR_ENABLE)) //start of new nb or new noise reduction
                {
                    // NR_in and _out buffers are using the same physical space than the freedv_iq_buffer in a
                    // shared MultiModeBuffer union.
                    // for NR reduction we use a maximum of 256 real samples
                    // so we use the freedv_iq buffers in a way, that we use the first half of each array for the input
                    // and the second half for the output
                    // .real and .imag are loosing there meaning here as they represent consecutive real samples

                    if (ads.decimation_rate == 4)   //  to make sure, that we are at 12Ksamples
                    {
                        AudioDriver_RxProcessorNoiseReduction(blockSizeDecim, adb.a_buffer[0]);

                    }
                } // end of new nb

                // Calculate scaling based on decimation rate since this affects the audio gain
                if ((FilterPathInfo[ts.filter_path].sample_rate_dec) == RX_DECIMATION_RATE_12KHZ)
                {
                    post_agc_gain_scaling = POST_AGC_GAIN_SCALING_DECIMATE_4;
                }
                else
                {
                    post_agc_gain_scaling = POST_AGC_GAIN_SCALING_DECIMATE_2;
                }

                // Scale audio according to AGC setting, demodulation mode and required fixed levels and scaling
                float32_t scale_gain;
                if(dmod_mode == DEMOD_AM || dmod_mode == DEMOD_SAM)
                {
                        scale_gain = post_agc_gain_scaling * 0.5; // ignore ts.max_rf_gain  --> has no meaning with WDSP AGC; and take into account AM scaling factor
                }
                else        // Not AM
                {
                        scale_gain = post_agc_gain_scaling * 0.333; // ignore ts.max_rf_gain --> has no meaning with WDSP AGC
                }
                arm_scale_f32(adb.a_buffer[0],scale_gain, adb.a_buffer[0], blockSizeDecim); // apply fixed amount of audio gain scaling to make the audio levels correct along with AGC
#ifdef USE_TWO_CHANNEL_AUDIO
                if(use_stereo)
                {
                    arm_scale_f32(adb.a_buffer[1],scale_gain, adb.a_buffer[1], blockSizeDecim); // apply fixed amount of audio gain scaling to make the audio levels correct along with AGC
                }
#endif
                // this is the biquad filter, a notch, peak, and lowshelf filter
                arm_biquad_cascade_df1_f32 (&IIR_biquad_1[0], adb.a_buffer[0],adb.a_buffer[0], blockSizeDecim);
#ifdef USE_TWO_CHANNEL_AUDIO
                if(use_stereo)
                {
                    arm_biquad_cascade_df1_f32 (&IIR_biquad_1[1], adb.a_buffer[1],adb.a_buffer[1], blockSizeDecim);
                }
#endif
#ifdef USE_RTTY_PROCESSOR
                if (is_demod_rtty() && blockSizeDecim == 8) // only works when decimation rate is 4 --> sample rate == 12ksps
                {
                    AudioDriver_RxProcessor_Rtty(adb.a_buffer[0], blockSizeDecim);
                }
#endif
                if (is_demod_psk() && blockSizeDecim == 8) // only works when decimation rate is 4 --> sample rate == 12ksps
                {
                    AudioDriver_RxProcessor_Bpsk(adb.a_buffer[0], blockSizeDecim);
                }
//                if(blockSizeDecim ==8 && dmod_mode == DEMOD_CW)
//                if(ts.cw_decoder_enable && blockSizeDecim ==8 && (dmod_mode == DEMOD_CW || dmod_mode == DEMOD_AM || dmod_mode == DEMOD_SAM))
                if(blockSizeDecim ==8 && (dmod_mode == DEMOD_CW || dmod_mode == DEMOD_AM || dmod_mode == DEMOD_SAM))
// switch to use TUNE HELPER in AM/SAM
                {
                	CwDecode_RxProcessor(adb.a_buffer[0], blockSizeDecim);
                }

                // resample back to original sample rate while doing low-pass filtering to minimize audible aliasing effects
                if (INTERPOLATE_RX[0].phaseLength > 0)
                {
#ifdef USE_TWO_CHANNEL_AUDIO
                    float32_t temp_buffer[IQ_BLOCK_SIZE];
                    if(use_stereo)
                    {
                        arm_fir_interpolate_f32(&INTERPOLATE_RX[1], adb.a_buffer[1], temp_buffer, blockSizeDecim);
                    }
#endif
                    arm_fir_interpolate_f32(&INTERPOLATE_RX[0], adb.a_buffer[0], adb.a_buffer[1], blockSizeDecim);

#ifdef USE_TWO_CHANNEL_AUDIO
                    if(use_stereo)
                    {
                        arm_copy_f32(temp_buffer,adb.a_buffer[0],blockSize);
                    }
#endif

                }
                // 特定带宽的附加抗混叠滤波器
                // IIR ARMA-type lattice filter
                if (IIR_AntiAlias[0].numStages > 0)   // yes, we want an interpolation IIR filter
                {
                    arm_iir_lattice_f32(&IIR_AntiAlias[0], adb.a_buffer[1], adb.a_buffer[1], blockSize);
#ifdef USE_TWO_CHANNEL_AUDIO
                    if(use_stereo)
                    {
                        arm_iir_lattice_f32(&IIR_AntiAlias[1], adb.a_buffer[0], adb.a_buffer[0], blockSize);
                    }
#endif
                }

            } // end NOT in FM mode
            else if(dmod_mode == DEMOD_FM)           // it is FM - we don't do any decimation, interpolation, filtering or any other processing - just rescale audio amplitude
            {
                arm_scale_f32(
                        adb.a_buffer[0],
                        RadioManagement_FmDevIs5khz() ? FM_RX_SCALING_5K : FM_RX_SCALING_2K5,
                                adb.a_buffer[1],
                                blockSizeDecim);  // apply fixed amount of audio gain scaling to make the audio levels correct along with AGC
#ifdef USE_TWO_CHANNEL_AUDIO
                    AudioDriver_RxAgcWdsp(blockSizeDecim, adb.a_buffer[0], adb.a_buffer[1]);
#else
                    AudioDriver_RxAgcWdsp(blockSizeDecim, adb.a_buffer[0]);
#endif
            }

            // this is the biquad filter, a highshelf filter
            arm_biquad_cascade_df1_f32 (&IIR_biquad_2[0], adb.a_buffer[1],adb.a_buffer[1], blockSize);
#ifdef USE_TWO_CHANNEL_AUDIO
            if(use_stereo)
            {
                arm_biquad_cascade_df1_f32 (&IIR_biquad_2[1], adb.a_buffer[0],adb.a_buffer[0], blockSize);
            }
#endif

#endif // of temporary #if 0
        } // end of if (dvmode_signal == false)

    } // end of     if (ads.af_disabled == 0 )

    // interpolation

// TODO: at this point we have 128 real audio samples filtered and AGC�ed in the variable 	 (for mono modes)
    // for stereo modes (not yet implemented), the other channel is in cob.q_buffer_convolution

    // now we have to make blocks of 32 samples out of that for further processing
    // and put these into adb.a_buffer[0] and adb.a_buffer[1]
    // (the latter is only different from adb.a_buffer[0] for stereo modes, not yet implemented)



    bool do_mute_output =
            ts.audio_dac_muting_flag
            || ts.audio_dac_muting_buffer_count > 0
            || (ads.af_disabled)
            || ((dmod_mode == DEMOD_FM) && ads.fm_squelched);
    // 该标志在收发切换期间置位，此时将输出静音到 I2S 编解码器

    if (do_mute_output)
        // fill audio buffers with zeroes if we are to mute the receiver completely while still processing data OR it is in FM and squelched
        // or when filters are switched
    {
        arm_fill_f32(0, adb.a_buffer[0], blockSize);
        arm_fill_f32(0, adb.a_buffer[1], blockSize);
        if (ts.audio_dac_muting_buffer_count > 0)
        {
            ts.audio_dac_muting_buffer_count--;
        }
    }
    else
    {
#ifdef USE_TWO_CHANNEL_AUDIO
        // BOTH CHANNELS "FIXED" GAIN as input for audio amp and headphones/lineout
        // each output path has its own gain control.
    	// 对 LINE OUT 音频执行固定缩放
    	arm_scale_f32(adb.a_buffer[1], LINE_OUT_SCALING_FACTOR, adb.a_buffer[1], blockSize);
    	if (use_stereo)
    	{
    		arm_scale_f32(adb.a_buffer[0], LINE_OUT_SCALING_FACTOR, adb.a_buffer[0], blockSize);
    	}
    	else
    	{
    		// 直接复制另一通道的数据
    		arm_copy_f32(adb.a_buffer[1], adb.a_buffer[0], blockSize);
    	}
#else
        // VARIABLE LEVEL FOR SPEAKER
        // LINE OUT (constant level)
    	arm_scale_f32(adb.a_buffer[1], LINE_OUT_SCALING_FACTOR, adb.a_buffer[0], blockSize);       // 对 LINE OUT 音频执行固定缩放 and copy to "a" buffer in one operation
#endif
    	//
        // AF gain in "ts.audio_gain-active"
        //  0 - 16: via codec command
        // 17 - 20: soft gain after decoder
        //
#ifdef UI_BRD_MCHF
        if(ts.rx_gain[RX_AUDIO_SPKR].value > CODEC_SPEAKER_MAX_VOLUME)    // 音量控制是否高于硬件最高设置？
        {
            arm_scale_f32(adb.a_buffer[1], (float32_t)ts.rx_gain[RX_AUDIO_SPKR].active_value, adb.a_buffer[1], blockSize);    // 是：对 b 缓冲区执行软件音量调节
        }
#endif
    }



    float32_t usb_audio_gain = ts.rx_gain[RX_AUDIO_DIG].value/31.0;

    // 将处理后的音频传输到 DMA 缓冲区
    for(int i=0; i < blockSize; i++)                            // transfer to DMA buffer and do conversion to INT
    {
        // TODO: move to softdds ...
        if((ts.beep_active) && (ads.beep.step))         // 蜂鸣声是否有效？
        {
            // 是：计算下一个采样
            // shift accumulator to index sine table
            adb.a_buffer[1][i] += (float32_t)softdds_nextSample(&ads.beep) * ads.beep_loudness_factor; // load indexed sine wave value, adding it to audio, scaling the amplitude and putting it on "b" - speaker (ONLY)
        }
        else                    // beep not active - force reset of accumulator to start at zero to minimize "click" caused by an abrupt voltage transition at startup
        {
            ads.beep.acc = 0;
        }

        if (do_mute_output)
        {
            dst[i].l = 0;
            dst[i].r = 0;
        }
        else
        {
        	dst[i].l = adb.a_buffer[1][i];
        	dst[i].r = adb.a_buffer[0][i];
        }
        // 除 DIGITAL I/Q 模式外，发送处理后的音频
        if (tx_audio_source != TX_AUDIO_DIGIQ)
        {
        	int16_t vals[2];

#ifdef USE_TWO_CHANNEL_AUDIO
        	vals[0] = adb.a_buffer[0][i] * usb_audio_gain;
        	vals[1] = adb.a_buffer[1][i] * usb_audio_gain;
#else
        	vals[0] = vals[1] = adb.a_buffer[0][i] * usb_audio_gain;
#endif

        	audio_in_put_buffer(vals[0]);
            audio_in_put_buffer(vals[1]);
        }

    }

}



#endif

