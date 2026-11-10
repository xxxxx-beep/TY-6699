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

/* 防止递归包含 ------------------------------------------------------------- */
#ifndef __AUDIO_DRIVER_H
#define __AUDIO_DRIVER_H

#include "uhsdr_board_config.h"
#include "uhsdr_types.h"
#include "arm_math.h"
#include "softdds.h"
#include "audio_filter.h"

#define IQ_SAMPLE_RATE_F ((float32_t)IQ_SAMPLE_RATE)

#define AUDIO_SAMPLE_RATE_F ((float32_t)AUDIO_SAMPLE_RATE)



#if  defined(USE_32_IQ_BITS)
    typedef int32_t iq_data_t;
#else
    typedef int16_t iq_data_t;
#endif

#if defined(USE_32_AUDIO_BITS)
    typedef int32_t audio_data_t;
#else
    typedef int16_t audio_data_t;
#endif


typedef struct {
    __packed audio_data_t l;
    __packed audio_data_t r;
} AudioSample_t;

typedef struct {
    __packed iq_data_t l;
    __packed iq_data_t r;
} IqSample_t;

#ifdef USE_CONVOLUTION
typedef struct {
   COMP samples[SAMPLE_BUFFER_SIZE];
}  Sample_Buffer;
#endif

// -----------------------------
// FFT 缓冲区大小是频谱显示和瀑布图所用 FFT 长度的两倍
#ifdef USE_FFT_1024
	#define FFT_IQ_BUFF_LEN		1024
#else
	#define FFT_IQ_BUFF_LEN		512
#endif
#define SPEC_BUFF_LEN (FFT_IQ_BUFF_LEN/2)

// 每个 I/Q 块缓冲区中的采样数是总 DMA 缓冲区的一半（每次中断取得总 DMA 缓冲区的一半）
// 因此这里使用两倍的采样数
#define	IQ_BUFSZ 	(2*IQ_BLOCK_SIZE)
#define AUDIO_BUFSZ    (2*AUDIO_BLOCK_SIZE)

// 音频滤波器
#define FIR_RXAUDIO_BLOCK_SIZE		IQ_BLOCK_SIZE
#define FIR_RXAUDIO_NUM_TAPS		16 // 抽取和插值 FIR 滤波器的最大抽头数
#define IIR_RXAUDIO_BLOCK_SIZE		IQ_BLOCK_SIZE
#define IIR_RXAUDIO_NUM_STAGES_MAX	12 // 当前最多使用 10 个级，因此预留 12 个以确保安全
//
#define CODEC_DEFAULT_GAIN		0x1F	// 线路输入的初始增益
#define	ADC_CLIP_WARN_THRESHOLD	4096	// 至少比 A/D 转换器自身的削波阈值低 12 dB
//
//
//
#define SCALING_FACTOR_IQ_PHASE_ADJUST 2000.0
#define SCALING_FACTOR_IQ_AMPLITUDE_ADJUST 2731.0

#define SAM_PLL_HILBERT_STAGES 7


#ifdef USE_TWO_CHANNEL_AUDIO
    #define NUM_AUDIO_CHANNELS 2
#else
    #define NUM_AUDIO_CHANNELS 1
#endif

typedef struct
{

// 用于 SAM 解调
// DX 调整：zeta = 0.15，omegaN = 100.0
// 非常稳定，但锁定速度较慢
    // 标准设置：zeta = 1.0，omegaN = 250.0
    // 用户或许可以在慢速（DX）、中速和快速 SAM PLL 之间选择
    // zeta / omegaN
    // DX = 0.2，70
    // 中速 0.6，200
    // 快速 1.2，500


      // 锁相环
    float32_t               omega_min; // (2.0 * 3.141592653589793f * pll_fmin * DF / IQ_SAMPLE_RATE_F);
    float32_t               omega_max; //(2.0 * 3.141592653589793f * pll_fmax * DF / IQ_SAMPLE_RATE_F);
    float32_t               g1; //(1.0 - exp(-2.0 * omegaN * zeta * DF / IQ_SAMPLE_RATE_F));
    float32_t               g2; //(- g1 + 2.0 * (1 - exp(- omegaN * zeta * DF / IQ_SAMPLE_RATE_F)
        //  * cosf(omegaN * DF / IQ_SAMPLE_RATE_F * sqrtf(1.0 - zeta * zeta))));

      // 衰减均衡器
    float32_t               mtauR; //(exp(- DF / (IQ_SAMPLE_RATE_F * tauR))); //0.99948;
    float32_t               onem_mtauR;
    float32_t               mtauI; //(exp(- DF / (IQ_SAMPLE_RATE_F * tauI))); //0.99999255955;
    float32_t               onem_mtauI;
} demod_sam_param_t;

typedef struct
{
    float32_t               teta1;
    float32_t               teta2;
    float32_t               teta3;
    float32_t               teta1_old;
    float32_t               teta2_old;
    float32_t               teta3_old;
    float32_t               M_c1;
    float32_t               M_c2;
} iq_correction_data_t;

typedef  float32_t audio_block_t[AUDIO_BLOCK_SIZE];
typedef  float32_t iq_block_t[IQ_BLOCK_SIZE];

typedef struct
{
    iq_block_t               i_buffer;
    iq_block_t               q_buffer;
} iq_buffer_t;


typedef struct
{
    // 立体声缓冲区
    iq_buffer_t     iq_buf;
    float32_t       agc_valbuf[IQ_BLOCK_SIZE];   // 保存“运行中的”AGC 值

    audio_block_t   a_buffer[2];

    demod_sam_param_t sam;
    iq_correction_data_t iq_corr;
} AudioDriverBuffer;


typedef struct
{
    float       sql_avg;         // 平均静噪电平（FM）
    bool        squelched;       // 若为 TRUE，则抑制 FM 接收音频

    float       subaudible_tone_gen_freq;    // 当前选择的亚音生成频率，单位 Hz
    soft_dds_t  subaudible_tone_dds;

    soft_dds_t  tone_burst_dds;
    bool        tone_burst_active;       // 若为 TRUE，则正在生成音频突发
    //
    float       subaudible_tone_det_freq;    // 当前选择的亚音检测频率，单位 Hz
    bool        subaudible_tone_detected;    // 若为 TRUE，则已检测到亚音

    Goertzel goertzel[3];
    #define FM_HIGH 0
    #define FM_LOW  1
    #define FM_CTR  2

} fm_conf_t;

typedef enum
{
  SAM_SIDEBAND_BOTH = 0,
  SAM_SIDEBAND_LSB,
  SAM_SIDEBAND_USB,
#ifdef USE_TWO_CHANNEL_AUDIO
  SAM_SIDEBAND_STEREO,
#endif
  SAM_SIDEBAND_MAX
} sam_sideband_t;


typedef struct
{
#define DSP_NR_ENABLE           0x01    // DSP 降噪模式已开启（| 1）
#define DSP_NR_POSTAGC_ENABLE   0x02    // DSP 降噪在 AGC 之后执行（| 2）
#define DSP_NOTCH_ENABLE        0x04    // DSP 陷波模式已开启（| 4）
#define DSP_NB_ENABLE           0x08    // 屏幕显示 DSP，而不是噪声抑制器（| 8）
#define DSP_MNOTCH_ENABLE       0x10    // 手动陷波已启用
#define DSP_MPEAK_ENABLE        0x20    // 手动峰值已启用

    uint8_t active;                 // 保存 DSP 模式选择的各个状态
    uint8_t mode;                   // 保存 DSP 中选定的模式
    uint16_t mode_mask;             // 保存 DSP 模式掩码（由虚拟 DSP 键盘选择）
    uint8_t active_toggle;          // 按住 G2 按钮时用于记住先前设置
    uint8_t nr_strength;            // DSP 降噪“强度”，将转换为 Mu 因子
#if defined (USE_LMS_AUTONOTCH)
    uint8_t notch_numtaps;
    uint8_t notch_mu;
    // DSP LMS 陷波的 mu 调节
    uint8_t notch_delaybuf_len;     // DSP 陷波延迟缓冲区大小
#endif
    uint8_t inhibit;                // 若不为 0，则禁止 DSP（降噪、陷波）功能；用于上电和切换期间
    uint8_t nb_setting;
    ulong   notch_frequency;        // 手动陷波滤波器的频率
    ulong   peak_frequency;         // 手动峰值滤波器的频率

    int     bass_gain;              // 低架式均衡器滤波器增益
    int     treble_gain;            // 高架式均衡器滤波器增益
    int     tx_bass_gain;           // 发射低架式均衡器滤波器增益
    int     tx_treble_gain;         // 发射高架式均衡器滤波器增益

} dsp_params_t;

// 音频驱动公共状态
typedef struct AudioDriverState
{
    //
    // 锁定音频滤波器标志
    //
    volatile uint8_t				af_disabled;			// 嵌套计数器：非 0 则禁用音频滤波（用于改变滤波器带宽等）。原为 bool，但代码以 ++/-- 嵌套计数使用，bool 下多次嵌套会破坏计数
    volatile uint8_t				tx_filter_adjusting;	// 嵌套计数器：非 0 则在相位调整期间禁用发射 I/Q 滤波器。原为 bool，但代码以 ++/-- 嵌套计数使用（TxProcessor_Set 与 AudioFilter_SetTxHilbertFIR 会嵌套），bool 下嵌套后会导致滤波被永久禁用

    float					codec_gain_calc;    // 频谱增益值

    bool					adc_clip;           // 用于在 S 表上显示警告
    bool					adc_half_clip;      // 用于控制输入增益和频谱增益
    bool					adc_quarter_clip;   // 用于控制输入增益和频谱增益
    float					peak_audio;			// 用于音频计量以检测峰值音频电平

    float					alc_val;			// 发射机“实时”ALC 值
    float					alc_decay;			// ALC 衰减速率（速度）

    uchar					decimation_rate;		// 当前抽取/插值率
    uint32_t                decimated_freq;        // 结果抽取采样频率（用于 IQ 和音频处理）

    fm_conf_t               fm_conf;       // FM 解调器的配置参数

    soft_dds_t              beep;				// 当前使用的无线电蜂鸣发生器 DDS 音调字
    float					beep_loudness_factor;	// 用于设置蜂鸣响度

    /* SAM */
    // SAM 相关输出变量
    int                     carrier_freq_offset;

    // SAM 相关配置参数，存储在配置内存中
    int                     pll_fmax_int;
    int                     zeta_int; // zeta * 100
    int                     omegaN_int;
    uint8_t                 fade_leveler; // 布尔值
    // SAM 相关运行参数，不存储在配置内存中
    sam_sideband_t          sam_sideband; // 0 = 双边，1 = LSB，2 = USB

    /* IQ 平衡 */
    float32_t               iq_phase_balance_rx;
    float32_t               iq_phase_balance_tx[IQ_TRANS_NUM];

    ulong snap_carrier_freq; // 用于在 SNAP 模式下将估计的载波频率传递给 UI_Driver 的打印例程
    bool CW_signal; // 若启用 CW 解码器并需要载波捕获，则表示何时收到脉冲
    // 仅在这种情况下估计载波频率并刷新显示
} AudioDriverState;

void AudioManagement_CalcIQPhaseAdjust(uint32_t freq);

// S 表公共接口
typedef struct SMeter
{
    // 可配置的 ALPHA = 1 - e^(-T/Tau)
    // alpha 配置值按 100 缩放，即 100 => alpha = 1.00
    // 此结构允许两者共用单一配置存储
    // 看起来较复杂，但这是确保类型安全检查正常工作的必要条件
    union {
        uint16_t alphaCombined;
        struct
        {
            uint8_t DecayAlpha;
            uint8_t AttackAlpha;
        } alphaSplit;
    } config;

// 高/低 8 位分别为 AttackAlpha 和 DecayAlpha
#define SMETER_ALPHA_ATTACK_DEFAULT 50
#define SMETER_ALPHA_DECAY_DEFAULT   5
#define SMETER_ALPHA_MIN             1 // 用于两个 alpha
#define SMETER_ALPHA_MAX           100 // 用于两个 alpha

    // 用于显示的平均值
    float32_t dbm;
    float32_t dbmhz;

    // 用于平均的当前测量值
    float32_t dbm_cur;
    float32_t dbmhz_cur;

    // dbm 低通计算的内部变量
    float32_t AttackAvedbm;
    float32_t DecayAvedbm;
    float32_t AttackAvedbmhz;
    float32_t DecayAvedbmhz;

    uint32_t s_count; // S 步数，用于显示和 CAT 电平
} SMeter;


#define MAX_BASS 		 	20
#define MIN_BASS 			-20
#define MAX_TREBLE 			20
#define MIN_TREBLE			-20
#define MAX_TX_BASS		 	5
#define MIN_TX_BASS			-20
#define MAX_TX_TREBLE 		5
#define MIN_TX_TREBLE		-20

#define MIN_PEAK_NOTCH_FREQ 200
//
// AGC 时间常数
// C. Turner，KA7OEI
//
#define	AGC_KNEE	1000//4000	// ADC“拐点”阈值，用于触发 AGC 动作
//
#define	AGC_KNEE_REF		1000
#define	AGC_VAL_MAX_REF		131072//4096
#define	POST_AGC_GAIN_SCALING_REF	1.333

#define	AGC_ATTACK		0.033	// AGC 攻击时间乘数
//
#define AGC_FAST_DECAY	0.0002	//“快速”AGC 的衰减速率乘数
#define AGC_MED_DECAY	0.00006	//“中速”AGC 的衰减速率乘数
#define AGC_SLOW_DECAY	0.00001 //“慢速”AGC 的衰减速率乘数
//
#define	AGC_ATTACK_FM	0.0033	// FM 攻击时间（仅用于 S 表读数）
#define	AGC_DECAY_FM	0.0333	// FM 衰减时间（仅用于 S 表读数）
//

#define	AGC_VAL_MIN		0.02	// AGC 最小增益乘数（例如降低 34 dB 增益）
//#define AGC_VAL_MAX		4096//1024	// AGC 最大增益乘数（例如增加 60 dB 增益）

#define	AGC_PREFILTER_MAXGAIN	5 	// RF 增益调节缩放因子
#define AGC_PREFILTER_MINGAIN	0.5	// 最小“RFG”增益乘数（例如降低 6 dB 增益）
//
#define AGC_PREFILTER_HISIG_THRESHOLD	0.1	// 触发 RFGAIN（预滤波器）增益调节的阈值
#define AGC_PREFILTER_LOWSIG_THRESHOLD	1.0	// 触发 RFGAIN（预滤波器）增益调节的阈值
#define AGC_PREFILTER_ATTACK_RATE		0.0002	// RFG 降低的攻击速率
#define AGC_PREFILTER_DECAY_RATE		0.000002	// RFG 增益恢复的衰减速率
//
#define AGC_PREFILTER_MAX_SIGNAL	1		// 预滤波信号的最大电平
//
#define POST_AGC_GAIN_SCALING	1.333//0.333	// 将滤波后音频电平重新缩放到适合编解码器的值，设定线路输出电平
// 约为 1000 mV 峰峰值。
//
#define	POST_AGC_GAIN_SCALING_DECIMATE_4	3.46	// 将四倍抽取/插值处理的音频缩放（基于抽取因子的平方根）
//
#define	POST_AGC_GAIN_SCALING_DECIMATE_2	(POST_AGC_GAIN_SCALING_DECIMATE_4 * 0.6)	// 缩放二倍抽取/插值处理的音频
//
#define	AM_SCALING		1.0		// 原为 2.0 // 应用于音频和 AGC 的增益乘数，使恢复效果等同于 SSB
#define	AM_AUDIO_SCALING	1.4	// 原为 1.4 // 应用于音频解调的附加校正因子，使振幅等同于 SSB 解调
//#define	AGC_GAIN_CAL	155000.0//22440		// multiplier value (linear, not DB) to calibrate the S-Meter reading to the AGC value
//
#define	AUTO_RFG_DECREASE_LOCKOUT	1
#define	AUTO_RFG_INCREASE_TIMER		5//10
//
//#define	AGC_SLOW			0		// Mode setting for slow AGC
//#define	AGC_MED				1		// Mode setting for medium AGC
//#define	AGC_FAST			2		// Mode setting for fast AGC
//#define	AGC_CUSTOM			3		// Mode setting for custom AGC
//#define	AGC_OFF				4		// Mode setting for AGC off
//#define	AGC_MAX_MODE		4		// Maximum for mode setting for AGC
//#define	AGC_DEFAULT			AGC_MED	// Default!
//
//#define	AGC_CUSTOM_MAX		30		// Maximum (slowest) setting for custom AGC
//#define	AGC_CUSTOM_DEFAULT	12		// Default custom AGC setting (approx. equal to "medium")
//#define AGC_CUSTOM_FAST_WARNING	2	// Value at or below which setting the custom AGC is likely to degrade audio
//
//
#define	MAX_RF_GAIN_MAX		30		//“最大 RF 增益”的最大设置值
#define	MAX_RF_GAIN_DEFAULT	10

// 噪声抑制器常量
#define	MAX_NB_SETTING		15
#define	NB_WARNING1_SETTING	7		// 大于等于此设置值时显示噪声抑制器警告 1（黄色）
#define	NB_WARNING2_SETTING	12		// 大于等于此设置值时显示噪声抑制器警告 2（橙色）
#define	NB_WARNING3_SETTING	15		// 大于等于此设置值时显示噪声抑制器警告 3（红色）

//“自定义”AGC 设置使用的值
#define	LINE_OUT_SCALING_FACTOR	10 // 固定线路输出电平的音频乘数（标称 1 Vpp）
//
#define	LINE_IN_GAIN_RESCALE	20		// 线路输入增益乘数
#define	MIC_GAIN_RESCALE	2	// 麦克风增益设置除数


// 发射机 ALC（自动电平控制）常量
#define	ALC_VAL_MAX			1		// ALC 最大值为 1（例如绝不会放大）
#define	ALC_VAL_MIN			0.001	// ALC 最小值，可提供最高 60 dB 衰减
#define	ALC_ATTACK			0.1//0.033	// ALC 增益控制的攻击时间
#define	ALC_KNEE			30000	// ALC 运行的音频值阈值

// ALC/音频压缩器的衰减（释放）时间
#define	ALC_DECAY_MAX		20		// ALC 衰减的最大（最慢）设置
#define	ALC_DECAY_DEFAULT	10		// 自定义 ALC 默认设置（约等于 AGC“中速”）

// 音频后滤波器（ALC 前）增益调节，实际设定最小/最大压缩电平。
#define	ALC_POSTFILT_GAIN_MIN	1
#define	ALC_POSTFILT_GAIN_MAX	25
#define	ALC_POSTFILT_GAIN_DEFAULT	1
//
#define	SSB_ALC_GAIN_CORRECTION	1.00			// 缩放 ALC 输出，使 SSB 发射达到 100% 调制
//
#define	SSB_GAIN_COMP		1.133				// 补偿 SSB 算法增益处理的细微差异（经验所得）
//
#define	AM_GAIN_COMP		1.133				// 补偿 AM 算法增益处理的细微差异（经验所得）
//
// 以下为 AM（发射机）调制的校准常量，已仔细调整 D/A 缩放，以设置
// 可能达到的最大 95–100% AM 调制深度。
//
#define	AM_ALC_GAIN_CORRECTION	0.23			// 缩放 ALC 输出，使相对于载波电平达到 100% 调制
#define	AM_CARRIER_LEVEL		5100			// 以 DAC 单位设置 AM 载波电平，并按 ALC 和 100% 调制正确缩放
//
// 除非确切知道自己在做什么，否则不要更改以上内容！若修改这些数值，必将破坏
// AM 调制！（不是开玩笑！）

// FM 发射/接收
#define NUM_SUBAUDIBLE_TONES 56
#define FM_SUBAUDIBLE_TONE_OFF  0

// FM 发射

#define FM_TONE_BURST_MAX   2
extern uint32_t fm_tone_burst_freq[FM_TONE_BURST_MAX+1];

#define FM_TONE_BURST_OFF   0

#define FM_TONE_BURST_DURATION  100         // 音频突发持续时间，单位为百分之一秒

// FM 接收
#define FM_SQUELCH_MAX      20              // FM 静噪最大设置值
#define FM_SQUELCH_DEFAULT  12              // FM 静噪默认设置值
#define FM_SUBAUDIBLE_GOERTZEL_WINDOW   400             // 设置 Goertzel 解码窗口涉及的总采样数（该值乘以“size/2”）


#define	MIN_BEEP_FREQUENCY	200			// 蜂鸣频率最小值，单位 Hz
#define	MAX_BEEP_FREQUENCY	3000		// 蜂鸣频率最大值，单位 Hz
#define	DEFAULT_BEEP_FREQUENCY	1000	// 蜂鸣频率默认值

#define	BEEP_DURATION		2			// 蜂鸣持续时间，单位为百分之一秒

#define MAX_BEEP_LOUDNESS		21		// 蜂鸣响度最大设置值
#define DEFAULT_BEEP_LOUDNESS	15		// 键盘蜂鸣默认响度 (RS-918: beep vol 15)

// 音频压缩器调节限制所用的因子
//
#define	TX_AUDIO_COMPRESSION_MIN		-1	// -1 = 关闭
#define TX_AUDIO_COMPRESSION_MAX        13  // 0 = 最低压缩，12 = 最高压缩，13 = EEPROM 值（“CUS”= 自定义），由用户选择
#define	TX_AUDIO_COMPRESSION_SV			13
#define	TX_AUDIO_COMPRESSION_DEFAULT	10	// RS-918: 发射音频压缩默认 10
//
//
#define RX_DECIMATION_RATE_8KHZ			6		// 接收函数在 8 kHz 采样率下的抽取/插值率
#define	RX_DECIMATION_RATE_12KHZ		4		// 接收函数在 12 kHz 采样率下的抽取/插值率
#define	RX_DECIMATION_RATE_24KHZ		2		// 接收函数在 24 kHz 采样率下的抽取/插值率
#define RX_DECIMATION_RATE_48KHZ		1		// 接收函数在 48 kHz 采样率下的抽取/插值率（例如不抽取）

#define DSP_NR_STRENGTH_MIN		1
#define	DSP_NR_STRENGTH_MAX		200	// DSP“强度”的最大菜单设置值
#define DSP_NR_STRENGTH_STEP	5
#define	DSP_NR_STRENGTH_DEFAULT	160	// 默认设置值

#ifdef USE_LMS_AUTONOTCH
//
// 自动陷波滤波器
//
#define	LMS_NOTCH_DELAYBUF_SIZE_MAX	512
//
#define	DSP_NOTCH_NUMTAPS_MAX		64//128
#define	DSP_NOTCH_NUMTAPS_MIN		64
#define	DSP_NOTCH_NUMTAPS_DEFAULT	64//96
//
#define	DSP_NOTCH_BUFLEN_MIN		128//64//48		// 陷波 FIR 滤波器去相关缓冲区的最小长度
#define	DSP_NOTCH_BUFLEN_MAX		128//192	// 陷波 FIR 滤波器去相关缓冲区的最大长度
#define	DSP_NOTCH_DELAYBUF_DEFAULT	128//104	// 陷波 FIR 滤波器去相关缓冲区的默认长度
//
#define	DSP_NOTCH_MU_MAX			40//40		// 陷波强度（收敛）最大设置值
#define	DSP_NOTCH_MU_DEFAULT		10//25		// 陷波默认收敛设置值
#endif

typedef enum
{
    DSP_SWITCH_OFF			=	0,
    DSP_SWITCH_NR,
    DSP_SWITCH_NOTCH,
    DSP_SWITCH_NR_AND_NOTCH,
    DSP_SWITCH_NOTCH_MANUAL,
    DSP_SWITCH_PEAK_FILTER,
    DSP_SWITCH_MAX,				// 此处不使用低音和高音
    DSP_SWITCH_BASS          =   98,
    DSP_SWITCH_TREBLE        =   99,
} dsp_mode_t;

#define DSP_SWITCH_MODEMASK_ENABLE_MASK             ((1<<DSP_SWITCH_MAX)-1)
#define DSP_SWITCH_MODEMASK_ENABLE_DEFAULT              ((1<<DSP_SWITCH_MAX)-1)
#define DSP_SWITCH_MODEMASK_ENABLE_DSPOFF           (1<<DSP_SWITCH_OFF)

//
#define	AUDIO_DELAY_BUFSIZE		(IQ_BUFSZ)*5	// AGC 音频延迟缓冲区大小，必须是 IQ_BUFSZ 的倍数。
// 该值除以抽取率，以保持时间延迟恒定。
#define	FREQ_IQ_CONV_MODE_OFF		0	// 无频率转换
#define FREQ_IQ_CONV_P6KHZ		1	// RX 模式下 LO 高于接收频率 6 kHz
#define FREQ_IQ_CONV_M6KHZ		2	// RX 模式下 LO 低于接收频率 6 kHz
#define FREQ_IQ_CONV_P12KHZ		3	// RX 模式下 LO 高于接收频率 12 kHz
#define FREQ_IQ_CONV_M12KHZ		4	// RX 模式下 LO 低于接收频率 12 kHz
//
#define	FREQ_IQ_CONV_MODE_DEFAULT	FREQ_IQ_CONV_M12KHZ		//FREQ_IQ_CONV_MODE_OFF
#define	FREQ_IQ_CONV_MODE_MAX		4

// 音频公共接口
extern AudioDriverState	ads;
extern SMeter       sm;

extern AudioDriverBuffer adb;

typedef struct SnapCarrier
{
    bool	snap;
    int32_t  delta_hz;   // 最近一次估计:载波相对当前拨盘频率的偏差(Hz,已含 CW 侧音/PSK 偏移),正 = 载波偏高
    uint32_t update_ms;  // 估计更新时的 HAL_GetTick();0 = 从没估计过。只有检测到载波时才更新
} SnapCarrier;

extern SnapCarrier sc;




#ifdef USE_LEAKY_LMS
#define LEAKYLMSDLINE_SIZE 256 //512 // was 256 //2048   // dline_size
// 1024 funktioniert nicht
typedef struct
{// 自动降噪
	// 可变泄漏 LMS 算法
	// 取自 Warren Pratts 的 wdsp 库（2016）
	// GPLv3 许可
//	#define DLINE_SIZE 256 //512 //2048  // dline_size
	int16_t n_taps; // =     64; //64;                       // taps
	int16_t delay; // =    16; //16;                       // delay
	int dline_size; // = LEAKYLMSDLINE_SIZE;
	//int ANR_buff_size = FFT_length / 2.0;
	int position;// = 0;
	float32_t two_mu;// =   0.0001;   typical: 0.001 to 0.000001  = 1000 to 1 -> div by 1000000     // two_mu --> "gain"
	uint32_t two_mu_int;
	float32_t gamma;// =    0.1;      typical: 1.000 to 0.001  = 1000 to 1 -> div by 1000           // gamma --> "leakage"
	uint32_t gamma_int;
	float32_t lidx;// =     120.0;                      // lidx
	float32_t lidx_min;// = 0.0;                      // lidx_min
	float32_t lidx_max;// = 200.0;                      // lidx_max
	float32_t ngamma;// =   0.001;                      // ngamma
	float32_t den_mult;// = 6.25e-10;                   // den_mult
	float32_t lincr;// =    1.0;                      // lincr
	float32_t ldecr;// =    3.0;                     // ldecr
	//int ANR_mask = ANR_dline_size - 1;
	int mask;// = DLINE_SIZE - 1;
	int in_idx;// = 0;
	float32_t d [LEAKYLMSDLINE_SIZE];
	float32_t w [LEAKYLMSDLINE_SIZE];
	uint8_t on;// = 0;
	uint8_t notch;// = 0;
} lLMS;

extern lLMS leakyLMS;
#endif

// TODO：讨论是否放弃 16 位 I2S 支持。这将简化输入/输出数据处理。我们可以
// 按此相应地统一所有缩放，并且不必保留下面大部分难看的处理。
// FIXME：这很难看：STM32F4 从 SPI/I2S 等 16 位外设读取的是 32 位数据，
// 两个半字采用“混合端序”，而不是所需的“小端序”。数据手册对此有说明，
// 因此我们唯一能做的是交换半字。实际上这是一个 ror16 操作，
// 前提是编译器足够智能，能识别我们的意图。


// 以下常量用于调整 32 位整数采样，使其表示与 16 位整数采样相同的电平，
// 实质上是将其向下或向上“移位”。
// FIXME：切换到 16 位采样的 16 位扩展模式将消除这一需求，但代价是
// 使用相同的 DMA 内存（实际 16 位值所需内存的两倍；本例为 2*(2*(IQ_BLOCK_SIZE*2samples*2bytes) = 512 字节）
// 仅当 I2S 与 STM32F4 之间使用 32 位值时才需要交换它们
#ifdef USE_32_IQ_BITS
    #define IQ_BIT_SHIFT 16
    #define IQ_BIT_SCALE_DOWN (0.0000152587890625)
#else
    #define IQ_BIT_SHIFT 0
    #define IQ_BIT_SCALE_DOWN (1.0)
#endif
#define IQ_BIT_SCALE_UP (1<<IQ_BIT_SHIFT)

#ifdef USE_32_AUDIO_BITS
    #define AUDIO_BIT_SHIFT 16
    #define AUDIO_BIT_SCALE_DOWN (0.0000152587890625)
#else
    #define AUDIO_BIT_SHIFT 0
    #define AUDIO_BIT_SCALE_DOWN (1.0)
#endif
#define AUDIO_BIT_SCALE_UP (1<<AUDIO_BIT_SHIFT)

// we have to swap them only if we are having 32bit values from/to I2S and an STM32F4
#if defined(STM32F4) && defined(USE_32_IQ_BITS)
    static inline int32_t I2S_correctHalfWord(const int32_t word)
    {
        uint32_t uWord = (uint32_t)word;
        return uWord >> 16 | uWord << 16;
    }

    static inline int16_t I2S_IqSample_2_Int16(const iq_data_t sample) { return (I2S_correctHalfWord(sample))  >> IQ_BIT_SHIFT; }
    static inline int16_t I2S_AudioSample_2_Int16(const iq_data_t sample) { return (I2S_correctHalfWord(sample))  >> IQ_BIT_SHIFT; }
    static inline iq_data_t I2S_Int16_2_IqSample(const int16_t sample) { return (I2S_correctHalfWord(sample  << IQ_BIT_SHIFT)); }
    static inline iq_data_t I2S_Int16_2_AudioSample(const int16_t sample) { return (I2S_correctHalfWord(sample  << IQ_BIT_SHIFT)); }

#else
    #define I2S_correctHalfWord(a) (a)

    #if defined(USE_32_IQ_BITS)
        static inline int16_t I2S_IqSample_2_Int16(const iq_data_t sample) { return sample  >> 16; }
        static inline iq_data_t I2S_Int16_2_IqSample(const int16_t sample) { return sample  << 16; }
    #else
        static inline int16_t I2S_IqSample_2_Int16(const iq_data_t sample) { return sample; }
        static inline iq_data_t I2S_Int16_2_IqSample(const int16_t sample) { return sample; }
    #endif
    #if defined(USE_32_AUDIO_BITS)
        static inline int16_t I2S_AudioSample_2_Int16(const iq_data_t sample) { return sample  >> 16; }
        static inline iq_data_t I2S_Int16_2_AudioSample(const int16_t sample) { return sample  << 16; }
    #else
        static inline int16_t I2S_AudioSample_2_Int16(const iq_data_t sample) { return sample; }
        static inline iq_data_t I2S_Int16_2_AudioSample(const int16_t sample) { return sample; }
     #endif
#endif


// 导出接口
void AudioDriver_Init(void);
void AudioDriver_SetProcessingChain(uint8_t dmod_mode, bool reset_dsp_nr);
int32_t AudioDriver_GetTranslateFreq(void);
void AudioDriver_SetSamPllParameters (void);

void AudioDriver_I2SCallback(AudioSample_t *audio, IqSample_t *iq, AudioSample_t *audioDst, int16_t size);


void AudioDriver_CalcLowShelf(float32_t coeffs[5], float32_t f0, float32_t S, float32_t gain, float32_t FS);
void AudioDriver_CalcHighShelf(float32_t coeffs[5], float32_t f0, float32_t S, float32_t gain, float32_t FS);
void AudioDriver_CalcBandpass(float32_t coeffs[5], float32_t f0, float32_t FS);
void AudioDriver_SetBiquadCoeffs(float32_t* coeffsTo,const float32_t* coeffsFrom);

void AudioDriver_IQPhaseAdjust(uint16_t txrx_mode, float32_t* i_buffer, float32_t* q_buffer, const uint16_t blockSize);
void AudioDriver_AgcWdsp_Set(void);

#endif
