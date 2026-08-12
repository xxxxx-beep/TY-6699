/*---------------------------------------------------------------------------*\

  FILE........: gp_interleaver.c
  AUTHOR......: David Rowe
  DATE CREATED: April 2018

  Gold prime interleaver. This is my interpretation and implementation of equation (5) from Xie et al., "On the Analysis and
  Design of Good Algebraic Interleavers".

  See also octave/gp_interleaver.m

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2018 David Rowe

  版权所有。

  本程序是自由软件；您可以根据自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  本程序的发布是希望它有用，但不提供任何担保；
  甚至没有对适销性或特定用途适用性的默示担保。
  有关更多详细信息，请参阅 GNU 通用公共许可证。

  您应已随本程序收到 GNU 宽通用公共许可证的副本；
  如果没有，请参见 <http://www.gnu.org/licenses/>。
*/

#include <assert.h>
#include <stdio.h>
#include "gp_interleaver.h"

/*
  Select parameter b for the gold prime interleaver. b is chosen as the integer closest to the golden-section point of N
  that is relatively prime to N.

  For convenience, the C implementation uses a lookup table; the Octave version is more complete. For additional values,
  refer to the Octave choose_interleaver_b() function.
*/

int b_table[] = {
  112,71,
  210,131,
  224,139,
  252,157,
  420,263,
  448,277,
  504,313,
  672,419,
  896,557,
  1120,701,
  1344,839,
  1568,971,
  1792,1109,
  2016,1249,
  2240,1399,
  2464,1523,
  2688,1663,
  2912,1801,
  3136,1949,
  3360,2081,
  3584,2213
};

/**
 * @brief 根据帧比特数 Nbits 从查找表中选择交织参数 b
 *
 * @param Nbits 帧的比特数
 * @return int 对应的交织参数 b；若查找表中不存在该 Nbits 则触发断言失败
 */
int choose_interleaver_b(int Nbits)
{
    int i;

    for(i=0; i<sizeof(b_table)/(2*sizeof(int)); i+=2) {
        if (b_table[i] == Nbits) {
            return b_table[i+1];
        }
    }

    /* Reaching here means Nbits was not found in the lookup table; terminate. */
    
    fprintf(stderr, "Nbits: %d, b not found!\n", Nbits);
    assert(0);
    while(1);
}


/**
 * @brief 对复数帧执行黄金素数交织
 *
 * @param interleaved_frame 输出的交织后帧
 * @param frame 输入的原始帧
 * @param Nbits 帧长度（元素个数）
 * @return void
 */
void gp_interleave_comp(COMP interleaved_frame[], COMP frame[], int Nbits) {
  int b = choose_interleaver_b(Nbits);
  int i,j;
  for (i=0; i<Nbits; i++) {
    j = (b*i) % Nbits;
    interleaved_frame[j] = frame[i];
  }
}

/**
 * @brief 对复数帧执行黄金素数解交织
 *
 * @param frame 输出的解交织后帧
 * @param interleaved_frame 输入的交织后帧
 * @param Nbits 帧长度（元素个数）
 * @return void
 */
void gp_deinterleave_comp(COMP frame[], COMP interleaved_frame[], int Nbits) {
  int b = choose_interleaver_b(Nbits);
  int i,j;
  for (i=0; i<Nbits; i++) {
    j = (b*i) % Nbits;
    frame[i] =  interleaved_frame[j];
  }
}

/**
 * @brief 对浮点数帧执行黄金素数交织
 *
 * @param interleaved_frame 输出的交织后帧
 * @param frame 输入的原始帧
 * @param Nbits 帧长度（元素个数）
 * @return void
 */
void gp_interleave_float(float interleaved_frame[], float frame[], int Nbits) {
  int b = choose_interleaver_b(Nbits);
  int i,j;
   
  for (i=0; i<Nbits; i++) {
    j = (b*i) % Nbits;
    interleaved_frame[j] = frame[i];
  }
}

/**
 * @brief 对浮点数帧执行黄金素数解交织
 *
 * @param frame 输出的解交织后帧
 * @param interleaved_frame 输入的交织后帧
 * @param Nbits 帧长度（元素个数）
 * @return void
 */
void gp_deinterleave_float(float frame[], float interleaved_frame[], int Nbits) {
  int b = choose_interleaver_b(Nbits);
  int i,j;
   
  for (i=0; i<Nbits; i++) {
    j = (b*i) % Nbits;
    frame[i] = interleaved_frame[j];
  }
}
