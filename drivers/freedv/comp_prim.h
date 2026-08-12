/*---------------------------------------------------------------------------*\

  FILE........: comp_prim.h
  AUTHOR......: David Rowe
  DATE CREATED: Marh 2015

  复数运算基本函数。

\*---------------------------------------------------------------------------*/

/*
  版权所有 (C) 2015 David Rowe

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  分发本程序是希望它有用，但没有任何担保；甚至没有对
  适销性或特定用途适用性的默示担保。有关更多详细信息，
  请参阅 GNU 通用公共许可证。

  您应该已随本程序收到一份 GNU 宽通用公共许可证副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#ifndef __COMP_PRIM__
#define __COMP_PRIM__

/*---------------------------------------------------------------------------*\

                                 函数

\*---------------------------------------------------------------------------*/

/**
 * @brief 复数取负
 * @param a 输入复数
 * @return 取负后的复数 (-a)
 */
inline static COMP cneg(COMP a)
{
    COMP res;

    res.real = -a.real;
    res.imag = -a.imag;

    return res;
}

/**
 * @brief 复数共轭
 * @param a 输入复数
 * @return 共轭复数 (虚部取负)
 */
inline static COMP cconj(COMP a)
{
    COMP res;

    res.real = a.real;
    res.imag = -a.imag;

    return res;
}

/**
 * @brief 复数乘法
 * @param a 第一个复数操作数
 * @param b 第二个复数操作数
 * @return 两复数之积 a*b
 */
inline static COMP cmult(COMP a, COMP b)
{
    COMP res;

    res.real = a.real*b.real - a.imag*b.imag;
    res.imag = a.real*b.imag + a.imag*b.real;

    return res;
}

/**
 * @brief 实数与复数相乘
 * @param a 实数标量因子
 * @param b 复数操作数
 * @return 标量乘法结果 a*b
 */
inline static COMP fcmult(float a, COMP b)
{
    COMP res;

    res.real = a*b.real;
    res.imag = a*b.imag;

    return res;
}

/**
 * @brief 复数加法
 * @param a 第一个复数操作数
 * @param b 第二个复数操作数
 * @return 两复数之和 a+b
 */
inline static COMP cadd(COMP a, COMP b)
{
    COMP res;

    res.real = a.real + b.real;
    res.imag = a.imag + b.imag;

    return res;
}

/**
 * @brief 计算复数的模（绝对值）
 * @param a 输入复数
 * @return 复数的模 sqrt(real^2 + imag^2)
 */
inline static float cabsolute(COMP a)
{
    return sqrtf((a.real * a.real) + (a.imag * a.imag) );
}

/*
 * 用便捷的函数实现欧拉公式
 */
/**
 * @brief 计算复指数 e^(j*phi)（欧拉公式）
 * @param phi 相位角（弧度）
 * @return 复指数结果 cos(phi) + j*sin(phi)
 */
inline static COMP comp_exp_j(float phi){
    COMP res;
    res.real = cosf(phi);
    res.imag = sinf(phi);
    return res;
}

/*
 * 快速获取复数零
 */
/**
 * @brief 构造复数零 (0 + j*0)
 * @return 值为零的复数
 */
inline static COMP comp0(){
    COMP res;
    res.real = 0;
    res.imag = 0;
    return res;
}

/*
 * 快速便捷的复数减法
 */
/**
 * @brief 复数减法
 * @param a 被减数复数
 * @param b 减数复数
 * @return 两复数之差 a-b
 */
inline static COMP csub(COMP a, COMP b){
    COMP res;
    res.real = a.real-b.real;
    res.imag = a.imag-b.imag;
    return res;
}

/*
 * 比较 a 和 b 的模。若 |a|>|b| 则返回真，否则返回假。
 * 无需计算平方根
 */
/**
 * @brief 比较两个复数的模大小
 * @param a 第一个复数
 * @param b 第二个复数
 * @return 若 |a| > |b| 返回非零值，否则返回 0
 */
inline static int comp_mag_gt(COMP a,COMP b){
    return ((a.real*a.real)+(a.imag*a.imag)) > ((b.real*b.real)+(b.imag*b.imag));
}

/*
 * 将复数的模归一化为 1
 */
/**
 * @brief 复数归一化（模归一化为 1）
 * @param a 输入复数
 * @return 归一化后的复数
 */
inline static COMP comp_normalize(COMP a){
    COMP b;
    float av = cabsolute(a);
    b.real = a.real/av;
    b.imag = a.imag/av;
    return b;
}

#endif
