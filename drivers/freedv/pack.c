/*
  Copyright (C) 2010 Perens LLC <bruce@perens.com>

  版权所有。

  本程序是自由软件；您可以按照自由软件基金会发布的 GNU 宽通用
  公共许可证 2.1 版的条款重新分发和/或修改它。本程序的分发是希望
  它能有用，但没有任何担保；甚至没有对适销性或特定用途适用性的
  默示担保。有关更多详细信息，请参阅 GNU 通用公共许可证。

  您应该已经随本程序收到了一份 GNU 宽通用公共许可证的副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

#include "defines.h"
#include "quantise.h"
#include <stdio.h>

/* 编译时常量 */
/* unsigned char 的大小（以位为单位）。假设每个字符为 8 位。 */
static const unsigned int	WordSize = 8;

/* 用于从 bitIndex 中取出位分量的掩码。 */
static const unsigned int	IndexMask = 0x7;

/* 用于从 bitIndex 中取出字（字节）分量。 */
static const unsigned int	ShiftRight = 3;

/** 将一个位字段打包进位串，并以格雷码对该字段进行编码。
 *
 * @brief 将位字段以格雷码编码打包进位串
 *
 * 输出是一个 unsigned char 数据数组。各字段被高效地打包进位串中。
 * 格雷码编码是一种降低单比特错误影响的朴素尝试，我们期望随着编解码器
 * 的发展能做得更好。
 *
 * 如果这段代码只是逐位地设置位串中的每一位，会更简单一些，
 * 但会更频繁地命中同一条缓存行。我不确定这种复杂度在这里能带来什么好处。
 *
 * 尽管 field 目前为了与代码其余部分兼容而采用 int 类型而非无符号类型，
 * 但始终期望索引 >= 0。
 *
 * @param bitArray 输出位串。
 * @param bitIndex 指向位串的索引，单位是位（BIT）而不是字节。
 * @param field 要打包的位字段。
 * @param fieldWidth 字段的宽度，单位是位（BIT）而不是字节。
 */
void
pack(
 unsigned char *	bitArray, /* 输出位串。 */
 unsigned int *		bitIndex, /* 指向位串的索引，单位是位（BIT）而不是字节。 */
 int			field,	  /* 要打包的位字段。 */
 unsigned int		fieldWidth/* 字段的宽度，单位是位（BIT）而不是字节。 */
 )
{
    pack_natural_or_gray(bitArray, bitIndex, field, fieldWidth, 1);
}

/** @brief 将一个位字段打包进位串，可选择自然码或格雷码编码
 *
 * @param bitArray 输出位串。
 * @param bitIndex 指向位串的索引，单位是位（BIT）而不是字节。
 * @param field 要打包的位字段。
 * @param fieldWidth 字段的宽度，单位是位（BIT）而不是字节。
 * @param gray 非零表示使用格雷码编码
 */
void
pack_natural_or_gray(
 unsigned char *	bitArray,  /* 输出位串。 */
 unsigned int *		bitIndex,  /* 指向位串的索引，单位是位（BIT）而不是字节。 */
 int			field,	   /* 要打包的位字段。 */
 unsigned int		fieldWidth,/* 字段的宽度，单位是位（BIT）而不是字节。 */
 unsigned int           gray       /* 非零表示使用格雷码编码 */
 )
{
  if (gray) {
    /* 将字段转换为格雷码 */
    field = (field >> 1) ^ field;
  }

  do {
    unsigned int  	bI = *bitIndex;
    unsigned int	bitsLeft = WordSize - (bI & IndexMask);
    unsigned int	sliceWidth =
			 bitsLeft < fieldWidth ? bitsLeft : fieldWidth;
    unsigned int	wordIndex = bI >> ShiftRight;

    bitArray[wordIndex] |=
     ((unsigned char)((field >> (fieldWidth - sliceWidth))
     << (bitsLeft - sliceWidth)));

    *bitIndex = bI + sliceWidth;
    fieldWidth -= sliceWidth;
  } while ( fieldWidth != 0 );
}

/** 从位串中解包一个字段，并从格雷码转换为二进制。
 *
 * @brief 从位串中解包一个字段，并将格雷码转换为二进制
 *
 * @param bitArray 输入位串。
 * @param bitIndex 指向位串的索引，单位是位（BIT）而不是字节。
 * @param fieldWidth 字段的宽度，单位是位（BIT）而不是字节。
 * @return 解包出的字段值（二进制）
 */
int
unpack(
 const unsigned char *	bitArray, /* 输入位串。 */
 unsigned int *		bitIndex, /* 指向位串的索引，单位是位（BIT）而不是字节。 */
 unsigned int		fieldWidth/* 字段的宽度，单位是位（BIT）而不是字节。 */
 )
{
    return unpack_natural_or_gray(bitArray, bitIndex, fieldWidth, 1);
}

/** 从位串中解包一个字段，转换为二进制，可选择使用
 * 自然码或格雷码。
 *
 * @brief 从位串中解包一个字段为二进制，可选择自然码或格雷码
 *
 * @param bitArray 输入位串。
 * @param bitIndex 指向位串的索引，单位是位（BIT）而不是字节。
 * @param fieldWidth 字段的宽度，单位是位（BIT）而不是字节。
 * @param gray 非零表示使用格雷码编码
 * @return 解包出的字段值（二进制）
 */
int
unpack_natural_or_gray(
 const unsigned char *	bitArray,  /* 输入位串。 */
 unsigned int *		bitIndex,  /* 指向位串的索引，单位是位（BIT）而不是字节。 */
 unsigned int		fieldWidth,/* 字段的宽度，单位是位（BIT）而不是字节。 */
 unsigned int           gray       /* 非零表示使用格雷码编码 */
 )
{
  unsigned int	field = 0;
  unsigned int	t;

  do {
    unsigned int  	bI = *bitIndex;
    unsigned int	bitsLeft = WordSize - (bI & IndexMask);
    unsigned int	sliceWidth =
			 bitsLeft < fieldWidth ? bitsLeft : fieldWidth;

    field |= (((bitArray[bI >> ShiftRight] >> (bitsLeft - sliceWidth)) & ((1 << sliceWidth) - 1)) << (fieldWidth - sliceWidth));

    *bitIndex = bI + sliceWidth;
    fieldWidth -= sliceWidth;
  } while ( fieldWidth != 0 );

  if (gray) {
    /* 从格雷码转换为二进制。最多适用于 8 位字段。 */
    t = field ^ (field >> 8);
    t ^= (t >> 4);
    t ^= (t >> 2);
    t ^= (t >> 1);
  }
  else {
    t = field;
  }

  return t;
}
