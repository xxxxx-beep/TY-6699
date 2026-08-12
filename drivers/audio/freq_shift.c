/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/************************************************************************************
 **                                                                                 **
 **                               UHSDR FIRMWARE                                    **
 **                                                                                 **
 **---------------------------------------------------------------------------------**
 **  Licence:        GNU GPLv3, see LICENSE.md                                                      **
 ************************************************************************************/

#include <assert.h>
#include "freq_shift.h"
#include "audio_driver.h" // 仅用于 IQ_BLOCK_SIZE 和 IQ_SAMPLE_RATE_F
#include <math.h>
#include <stdlib.h>

// 以下内容涉及接收和发射中完成的软件频率转换/搬移,用于将信号从
// "DC" 中频处移开


typedef struct {
    float32_t Osc_Cos;
    float32_t Osc_Sin;
    float32_t Osc_Vect_Q;
    float32_t Osc_Vect_I;
} fs_nco_approx_t;

/**
 * @brief 为指定的搬移频率准备配置
 * @param confptr 存储搬移算法的全部配置和运行数据
 * @param nco_freq 搬移频率,单位为 Hz(请注意,此处不考虑搬移方向,即正/负号!)
 * @param sample_rate 输入数据的采样率,单位为 Hz
 */
static void FreqShift_Approx_Prepare(fs_nco_approx_t* confptr, float32_t nco_freq, float32_t sample_rate)
{
    // 为频率搬移功能配置 NCO

    /*
     *  实验表明,此处使用 double 能得到更高精度的结果,
     *  而且只在改变频率时才使用,因此没有多大坏处
     */
    double rate = (2 * M_PI * nco_freq) / sample_rate;
    confptr->Osc_Cos = cos(rate);
    confptr->Osc_Sin = sin(rate);
    confptr->Osc_Vect_I = 0;
    confptr->Osc_Vect_Q = 1;
}

/**
 * @brief 使用低开销算法进行频率搬移,采用(简单的)复数运算和增益控制近似算法
 * @param confptr 存储搬移算法的全部配置和运行数据。必须事先用 FreqShift_Approx_Prepare 配置好!
 * @param I_buffer 输入的 I 数据
 * @param Q_buffer 输入的 Q 数据
 * @param blockSize 要处理的数据量
 * @param dir dir == FREQ_SHIFT_UP 将接收频率在频谱上向右移动,FREQ_SHIFT_DOWN 则方向相反
 */
static void FreqShift_Approx(fs_nco_approx_t* confptr, float32_t* I_buffer, float32_t* Q_buffer, const size_t blockSize, freq_shift_dir_t dir)
{
    // KA7OEI: 以下是频率变换器的"即时"版本,实时生成振荡器(NCO),可以是任意
    // 频率
    // NCO 的数值在函数 "FreqShift_Approx_Prepare" 中配置。

    /*
     * 算法相关信息的 URL:
     *     https://dsp.stackexchange.com/questions/124/how-to-implement-a-digital-oscillator (提示:只需偶尔重新计算增益)
     *     https://dspguru.com/dsp/howtos/how-to-create-oscillators-in-software/ (参见复数振荡器)
     */

    /*
     *      *
     * 下搬移 (shift == 1) => i = Q, q = I
     * [在频谱显示上将接收频率向右移动]
     *
     * 上搬移   (shift == 0) => q = I, q = Q
     * [在频谱显示上将接收频率向右移动]
     *
     */

    float32_t* i_buffer = dir == FREQ_SHIFT_UP? I_buffer : Q_buffer;
    float32_t* q_buffer = dir == FREQ_SHIFT_UP? Q_buffer : I_buffer;

    for(int i = 0; i < blockSize; i++)  {
        // 实时生成本机振荡器:这会消耗大量处理器时间!
        float32_t Osc_Q = (confptr->Osc_Vect_Q * confptr->Osc_Cos) - (confptr->Osc_Vect_I * confptr->Osc_Sin);    // 振荡器的 Q 通道
        float32_t Osc_I = (confptr->Osc_Vect_I * confptr->Osc_Cos) + (confptr->Osc_Vect_Q * confptr->Osc_Sin);    // 振荡器的 I 通道

        // 执行实际的频率转换
        float32_t q_temp = q_buffer[i];
        float32_t i_temp = i_buffer[i];   // 保存数据的临时副本
        q_buffer[i] = (q_temp * Osc_Q) - (i_temp * Osc_I);
        i_buffer[i] = (i_temp * Osc_Q) + (q_temp * Osc_I);  // 将 I/Q 数据乘以正弦/余弦数据完成搬移
        confptr->Osc_Vect_Q = Osc_Q;
        confptr->Osc_Vect_I = Osc_I;
    }

    float32_t Osc_Gain = (3 - ((confptr->Osc_Vect_Q * confptr->Osc_Vect_Q) + (confptr->Osc_Vect_I * confptr->Osc_Vect_I)))/2;  // 振荡器的幅度控制
    // 在保持振荡器幅度恒定的同时旋转向量
    confptr->Osc_Vect_Q = Osc_Gain * confptr->Osc_Vect_Q;
    confptr->Osc_Vect_I = Osc_Gain * confptr->Osc_Vect_I;

}

/*
 * 下面的振荡器实现简单明了,基于使用标准库函数计算 sin 和 cos,
 * 然后使用 arm 库执行相应的复数数学运算。
 * 它支持两种模式:一种是连续重新计算 sin/cos 系数,适用于所有搬移频率;
 * 它还支持一种针对 2 的幂次频率的特殊模式,此时系数只计算一次,因为系数
 * 在 blocksize 长度后本来就会重复。
 *
 * 缺点是内存占用取决于最大 blockSize(我们需要 6 x IQ_BLOCK_SIZE x sizeof(float32_t) 作为缓冲区),
 * 而且连续模式由于不断计算 sin/cos 而负载很高。
 */
typedef struct
{
    float32_t Osc_Sin_buffer[IQ_BLOCK_SIZE];
    float32_t Osc_Cos_buffer[IQ_BLOCK_SIZE];

    // 连续模式下此处必须使用 double,
    // 否则累加误差增长过快
    // 对单次计算模式无妨,因为只运行一次
    double rad_calc;
    double rad_increment;
    bool single_osc_calc;
} fs_nco_sincos_t;

/**
 * @brief 为搬移计算计算 sin/cos 值
 * @param confptr 存储搬移算法的全部配置和运行数据。必须事先用 FreqShift_SinCos_Prepare 配置好!
 * @param blockSize 要处理的数据量
 */
static void FreqShift_SinCos_Coeffs(fs_nco_sincos_t* confptr, size_t blockSize)
{
    for(int i = 0; i < blockSize; i++)          // 现在,开始计算!
    {
        confptr->rad_calc += confptr->rad_increment;
        if (confptr->rad_calc > 2*M_PI)
        {
            confptr->rad_calc -= 2*M_PI;
        }
        sincosf(confptr->rad_calc, &confptr->Osc_Sin_buffer[i], &confptr->Osc_Cos_buffer[i]);
    }
}

/**
 * @brief 为指定的搬移频率准备配置
 * @param confptr 存储搬移算法的全部配置和运行数据
 * @param nco_freq 搬移频率,单位为 Hz(请注意,此处不考虑搬移方向,即正/负号!)
 * @param sample_rate 输入数据的采样率,单位为 Hz
 * @param single_osc_calc true == 使用预先计算的值,要求频率是采样率的整数分之一;false == 任意搬移频率
 * @param blockSize 要处理的数据量
 */
static void FreqShift_SinCos_Prepare(fs_nco_sincos_t* confptr, float32_t nco_freq, float32_t sample_rate, bool single_osc_calc, size_t blockSize)
{
    double rate = (2 * M_PI * nco_freq) / sample_rate;
    confptr->rad_increment = rate;
    confptr->single_osc_calc = single_osc_calc;
    if (single_osc_calc)
    {
        confptr->rad_calc = 0;
        FreqShift_SinCos_Coeffs(confptr, blockSize);
    }

}

/**
 * @brief 使用三角函数数学进行频率搬移。单次系数计算模式性能良好,连续模式则差一些
 * @param confptr 存储搬移算法的全部配置和运行数据。必须事先用 FreqShift_SinCos_Prepare 配置好!
 * @param I_buffer 输入的 I 数据
 * @param Q_buffer 输入的 Q 数据
 * @param blockSize 要处理的数据量
 * @param dir dir == SHIFT_UP 将接收频率在频谱上向右移动,SHIFT_DOWN 则方向相反
 */
static void FreqShift_SinCos(fs_nco_sincos_t* confptr, float32_t* I_buffer, float32_t* Q_buffer, size_t blockSize, uint16_t dir)
{

    /*
     * I 通道: cos(i) + sin(q)
     * Q 通道: cos(q) - sin(i)
     *
     * 下搬移 (shift == 1) => i = Q, q = I
     * [在频谱显示上将接收频率向右移动]
     *
     * 上搬移   (shift == 0) => q = I, q = Q
     * [在频谱显示上将接收频率向右移动]
     *
     */

    float32_t* i_buffer = dir == FREQ_SHIFT_UP? I_buffer : Q_buffer;
    float32_t* q_buffer = dir == FREQ_SHIFT_UP? Q_buffer : I_buffer;

    float32_t q_cos_buffer[blockSize];
    float32_t i_sin_buffer[blockSize];
    float32_t q_sin_buffer[blockSize];
    float32_t i_cos_buffer[blockSize];

    if (confptr->single_osc_calc == false)
    {
        FreqShift_SinCos_Coeffs(confptr, blockSize);
    }

    // 使用优化的 ARM 数学函数进行频率转换 [KA7OEI]
    arm_mult_f32(q_buffer, confptr->Osc_Cos_buffer, q_cos_buffer, blockSize); // 转换后 I 通道的乘积
    arm_mult_f32(i_buffer, confptr->Osc_Sin_buffer, i_sin_buffer, blockSize);
    arm_mult_f32(q_buffer, confptr->Osc_Sin_buffer, q_sin_buffer, blockSize);
    arm_mult_f32(i_buffer, confptr->Osc_Cos_buffer, i_cos_buffer, blockSize);    // 转换后 Q 通道的乘积

    arm_add_f32(i_cos_buffer, q_sin_buffer, i_buffer, blockSize);   // I 通道:cos(I) + sin(Q)
    arm_sub_f32(q_cos_buffer, i_sin_buffer, q_buffer, blockSize);   // Q 通道:cos(Q) - sin(I)
}

/**
 * @brief 仅使用复数加法和减法进行频率搬移。搬移量为采样频率的四分之一。性能最佳,单一搬移频率
 * @param I_buffer 输入的 I 数据
 * @param Q_buffer 输入的 Q 数据
 * @param blockSize 要处理的数据量
 * @param dir dir == FREQ_SHIFT_UP 将接收频率在频谱上向右移动,FREQ_SHIFT_DOWN 则方向相反
 */
static void FreqShift_QuarterFs(float32_t* I_buffer, float32_t* Q_buffer, int16_t blockSize, int16_t dir)
{
    /**********************************************************************************
     *  无需乘法的 Fs/4 频率搬移
     *  Lyons (2011): 第 13.1.2 节,第 646 页
     *  据称这比使用预计算正弦波的标准正交振荡器
     *  效率要高得多
     *  感谢 Clint 引起我对这种方法的兴趣!,DD4WH 2016_12_28
     **********************************************************************************/

    /*
     *
     * 下搬移 (shift == 1) => i = Q, q = I      *
     * [在频谱显示上将接收频率向右移动]
     *
     * 上搬移   (shift == 0) => q = I, q = Q
     * [在频谱显示上将接收频率向右移动]
     *
     */

    float32_t* i_buffer = dir == FREQ_SHIFT_UP? I_buffer : Q_buffer;
    float32_t* q_buffer = dir == FREQ_SHIFT_UP? Q_buffer : I_buffer;


    for(int i = 0; i < blockSize; i += 4)
    {   // xnew(0) =  xreal(0) + jximag(0)
        // 保持原样!
        // xnew(1) =  ximag(1) - jxreal(1)
        float32_t hh1 = q_buffer[i + 1];
        float32_t hh2 = - i_buffer[i + 1];
        i_buffer[i + 1] = hh1;
        q_buffer[i + 1] = hh2;
        // xnew(2) = -xreal(2) - jximag(2)
        hh1 = - i_buffer[i + 2];
        hh2 = - q_buffer[i + 2];
        i_buffer[i + 2] = hh1;
        q_buffer[i + 2] = hh2;
        // xnew(3) = -ximag(3) + jxreal(3)
        hh1 = - q_buffer[i + 3];
        hh2 = i_buffer[i + 3];
        i_buffer[i + 3] = hh1;
        q_buffer[i + 3] = hh2;
    }
}

/**
 * @brief 使用当前可用的最佳算法进行频率搬移。可在运行中处理搬移频率的变化。这是
 * 所有搬移算法的前端。采样率固定为 IQ_SAMPLE_RATE,最大缓冲区为 IQ_BLOCK_SIZE。
 * 不能同时被调用两次(即不能用于可能相互中断的不同中断级别中运行的代码,
 * 也不能在普通代码和中断代码中混合使用)
 *
 * @param i_buffer 输入的 I 数据
 * @param q_buffer 输入的 Q 数据
 * @param blockSize 要处理的数据量
 * @param shift  > 0 SHIFT_UP 将接收频率在频谱上向右移动,SHIFT_DOWN 则方向相反
 */
void FreqShift(float32_t* i_buffer, float32_t* q_buffer, size_t blockSize, int32_t shift)
{
    // 保存为频率转换生成的数据
    static int32_t conversion_freq = 0;
    static bool single_osc_calc = false;
    static bool is_quarter_of_fs = false;

    static fs_nco_sincos_t nco_sincos;
    static fs_nco_approx_t nco_approx;


    assert(blockSize <= IQ_BLOCK_SIZE);

    int32_t new_conversion_freq = abs(shift);
    if (conversion_freq != new_conversion_freq || single_osc_calc == false)
    {
        if (conversion_freq != new_conversion_freq)
        {
            float32_t rate = new_conversion_freq / IQ_SAMPLE_RATE_F;

            single_osc_calc = (rate == 0.25 || rate == 0.125 || rate == 0.0625 || rate == 0.03125);
            // 如果得到搬移频率所用的采样频率分频系数是不大于
            // 振荡器缓冲区采样数的 2 的幂次,
            // 我们就可以避免连续重新计算 sin/cos 表,因为它在 blockSize 个条目后会重复

            is_quarter_of_fs = rate == 0.25;
            // 如果搬移频率等于采样频率的四分之一,我们可以使用高度优化的公式,见下文

            conversion_freq = new_conversion_freq;

            FreqShift_Approx_Prepare(&nco_approx, new_conversion_freq, IQ_SAMPLE_RATE_F);
            // 该算法始终可用,但耗时更多

            single_osc_calc = false;
            if (single_osc_calc == true)
            {

                // 为转换预先一次性计算正交正弦波
                FreqShift_SinCos_Prepare(&nco_sincos, new_conversion_freq, IQ_SAMPLE_RATE_F, single_osc_calc, blockSize);
            }
        }
    }

    bool dir = shift > 0;
    if (is_quarter_of_fs == true)
    {
        FreqShift_QuarterFs(i_buffer, q_buffer, blockSize, dir);
    }
    else if (single_osc_calc == true)  // 使用 sin/cos 的"不太优化"的频率搬移(+6kHz 或 -6kHz)
    {
        // 下面是使用"预计算"正弦波的频率搬移代码的调用——这意味着搬移必须按采样频率的
        // 约数进行。这种预计算消除了实时生成正弦波所需的处理器开销。
        // 它还大量使用优化的 ARM 向量指令来计算最终的 I/Q 向量
        FreqShift_SinCos(&nco_sincos, i_buffer, q_buffer, blockSize, dir);
    }
    else
    {
        FreqShift_Approx(&nco_approx, i_buffer, q_buffer, blockSize, dir);
    }
}
