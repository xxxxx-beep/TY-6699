/*---------------------------------------------------------------------------*\

  FILE........: golay23.c
  AUTHOR......: Tomas Härdin & David Rowe
  DATE CREATED: 3 March 2013

  Golay (23,12) forward-error-correction codec implementation.

  Test:

     src$ gcc golay23.c -o golay23 -Wall -O3 -DGOLAY23_UNITTEST                   && ./golay23
     src$ gcc golay23.c -o golay23 -Wall -O3 -DGOLAY23_UNITTEST -DRUN_TIME_TABLES && ./golay23

  Generate lookup tables:
     src$ gcc golay23.c -o golay23 -Wall -O3 -DGOLAY23_MAKETABLES                 && ./golay23

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2016 Tomas Härdin & David Rowe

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

#ifdef GOLAY23_MAKETABLES
#define RUN_TIME_TABLES
#endif

#ifndef NO_TABLES
#ifdef RUN_TIME_TABLES
int static encoding_table[4096];
int static decoding_table[2048];
static int inited = 0;
#else
// Use precomputed lookup tables by default
#include "golayenctable.h"
#include "golaydectable.h"
#endif
#endif

// syndrome() avoids bit reversal by using the bit-reversed generator polynomial
#define GOLAY_POLYNOMIAL    0xC75   // bit-reversed result of AE3

/**
 * @brief 计算 Golay (23,12) 码字的伴随式（校验子）
 *
 * @param c 待计算的 23 位码字
 * @return int 11 位伴随式结果
 */
int golay23_syndrome(int c) {
    // This could perhaps be implemented more elegantly, but the current implementation works.
    int x;
    for (x = 11; x >= 0; x--) {
        if (c & ((1<<11) << x)) {
            c ^= GOLAY_POLYNOMIAL << x;
        }
    }
    return c;
}

#ifdef __GNUC__
#define popcount __builtin_popcount
#elif defined(__MSC_VER)
#include <intrin.h>
#define popcount __popcnt
#else
/**
 * @brief 统计无符号整数中置位比特的个数（人口计数）
 *
 * @param c 待统计的无符号整数
 * @return int 置位比特的数量
 */
static int popcount(unsigned int c) {
    int ret = 0;
    while (c) {
        if (c & 1) {
            ret++;
        }
        c >>= 1;
    }
    return ret;
}
#endif

#if defined(NO_TABLES) || defined(RUN_TIME_TABLES)
/**
 * @brief 不使用查找表的 Golay (23,12) 编码
 *
 * @param c 12 位输入数据
 * @return int 23 位编码后的码字
 */
static int golay23_encode_no_tables(int c) {
    c <<= 11;
    return golay23_syndrome(c) | c;
}
#endif

#ifdef NO_TABLES
/**
 * @brief 将 23 位码字循环左移 x 位
 *
 * @param c 待移位的 23 位码字
 * @param x 左移位数
 * @return int 循环移位后的结果
 */
static int unrotate(unsigned int c, int x) {
    return ((c << x) & 0x7FFFFF) | (c >> (23 - x));
}

/**
 * @brief 不使用查找表的 Golay (23,12) 解码（纠错）
 *
 * @param c 接收到的 23 位码字
 * @return int 纠错后的 12 位数据（左移 11 位存储于低 12 位之上，调用方需右移 11 位）
 */
static int golay23_decode_no_tables(int c) {
    //TODO: 优化？
    int x;
    c = unrotate(c, 12);

    for (x = 0; x < 23; x++) {
        int t;
        int s = golay23_syndrome(c);

        if (popcount(s) <= 3) {
            return unrotate(c ^ s, x) & 0xFFF;
        }

        for (t = 0; t < 23; t++) {
            int c2 = c ^ (1 << t);
            int s = golay23_syndrome(c2);

            if (popcount(s) <= 2) {
                return unrotate(c2 ^ s, x) & 0xFFF;
            }
        }

        //循环移位
        c = (c >> 1) | ((c & 1) << 22);
    }

    //不应执行到这里..
    assert("Something is wrong with golay23_decode_no_tables()..");
    return c & 0xFFF;
}
#endif

/**
 * @brief 初始化 Golay (23,12) 编解码器
 *
 * 在 RUN_TIME_TABLES 模式下于运行时生成编码表和译码表。
 *
 * @return void
 */
void golay23_init(void) {
#ifdef RUN_TIME_TABLES
    int x, y, z;
    inited = 1;
    for (x = 0; x < 4096; x++) {
        encoding_table[x] = golay23_encode_no_tables(x);
    }

    decoding_table[0] = 0;
    //1 比特错误
    for (x = 0; x < 23; x++) {
        int d = 1<<x;
        decoding_table[golay23_syndrome(d)] = d;
    }
    //2 比特错误
    for (x = 0; x < 22; x++) {
        for (y = x+1; y < 23; y++) {
            int d = (1<<x) | (1<<y);
            decoding_table[golay23_syndrome(d)] = d;
        }
    }
    //3 比特错误
    for (x = 0; x < 21; x++) {
        for (y = x+1; y < 22; y++) {
            for (z = y+1; z < 23; z++) {
                int d = (1<<x) | (1<<y) | (1<<z);
                decoding_table[golay23_syndrome(d)] = d;
            }
        }
    }
#endif
}

/**
 * @brief Golay (23,12) 编码
 *
 * @param c 12 位输入数据（0x000-0xFFF）
 * @return int 23 位编码后的码字
 */
int  golay23_encode(int c) {
    assert(c >= 0 && c <= 0xFFF);
#ifdef RUN_TIME_TABLES
    assert(inited);
#endif

#ifdef NO_TABLES
    return golay23_encode_no_tables(c);
#else
    return encoding_table[c];
#endif
}

/**
 * @brief Golay (23,12) 解码并纠错
 *
 * @param c 接收到的 23 位码字
 * @return int 纠错后的结果；消息位在返回值中左移了 11 位（需右移 11 位得到原始数据）
 */
int  golay23_decode(int c) {
    assert(c >= 0 && c <= 0x7FFFFF);
#ifdef RUN_TIME_TABLES
    assert(inited);
#endif

#ifdef NO_TABLES
    //复现旧版 golay23_decode() 的移位行为
    return unrotate(golay23_decode_no_tables(c), 11);
#else
    //返回值中的消息位被左移了 11 位
    return c ^ decoding_table[golay23_syndrome(c)];
#endif
}

/**
 * @brief 统计接收码字与纠错后码字之间的比特错误数
 *
 * @param recd_codeword 接收到的码字
 * @param corrected_codeword 纠错后的码字
 * @return int 两个码字之间不同的比特数
 */
int  golay23_count_errors(int recd_codeword, int corrected_codeword) {
    return popcount(recd_codeword ^ corrected_codeword);
}

/**
 * 以下为查找表生成与测试代码
 */

#ifdef GOLAY23_MAKETABLES
#include <stdio.h>

/**
 * @brief 查找表生成程序入口：生成并输出编码表和译码头文件
 *
 * @return int 程序退出状态
 */
int main() {
    int x;
    //生成并转储查找表
    golay23_init();

    FILE *enc = fopen("golayenctable.h", "w");
    FILE *dec = fopen("golaydectable.h", "w");

    fprintf(enc, "/* Generated by golay23.c -DGOLAY23_MAKETABLE */\n\
\n\
const int static encoding_table[]={\n");
    for (x = 0; x < 4096; x++) {
        fprintf(enc, x < 4095 ? "  0x%x,\n" : "  0x%x\n", encoding_table[x]);
    }
    fprintf(enc, "};\n");

    fprintf(dec, "/* Generated by golay23.c -DGOLAY23_MAKETABLE */\n\
\n\
const int static decoding_table[]={\n");
    for (x = 0; x < 2048; x++) {
        fprintf(dec, x < 2047 ? "  0x%x,\n" : "  0x%x\n", decoding_table[x]);
    }
    fprintf(dec, "};\n");

    fclose(enc);
    fclose(dec);

    return 0;
}

#elif defined(GOLAY23_UNITTEST)
#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

/**
 * @brief 单元测试程序入口：穷举验证编解码器对所有码字的纠错能力
 *
 * @return int 程序退出状态
 */
int main() {
    int c;

    golay23_init();

    //记录每一个码字是否都已被验证
    char *checkmask = malloc(1<<23);
    memset(checkmask, 0, 1<<23);

    //遍历所有可能的消息
    for (c = 0; c < (1<<12); c++) {
        int g23 = golay23_encode(c);
        int x,y,z;
        checkmask[g23] = 1;
        int c2 = golay23_decode(g23) >> 11;

        printf("%03x -> %06x %03x\n", c, g23, c2);

        if (c != c2) {
            printf("Bad!\n");
            exit(1);
        }

        //通过翻转一个、两个和三个比特的所有组合来测试该编码
        for (x = 0; x < 23; x++) {
            int flipped = g23 ^ (1<<x);
            checkmask[flipped] = 1;
            int c2 = golay23_decode(flipped) >> 11;
            if (c != c2) {
                printf("Bad!\n");
                
                exit(1);
            }
        }
        
        for (x = 0; x < 22; x++) {
            for (y = x+1; y < 23; y++) {
                int flipped = g23 ^ (1<<x) ^ (1<<y);
                checkmask[flipped] = 1;
                int c2 = golay23_decode(flipped) >> 11;
                if (c != c2) {
                    printf("Bad!\n");
                    
                    exit(1);
                }
            }
        }
        
        for (x = 0; x < 21; x++) {
            for (y = x+1; y < 22; y++) {
                for (z = y+1; z < 23; z++) {
                    int flipped = g23 ^ (1<<x) ^ (1<<y) ^ (1<<z);
                    checkmask[flipped] = 1;
                    int c2 = golay23_decode(flipped) >> 11;
                    if (c != c2) {
                        printf("Bad!\n");
                        exit(1);
                    }
                }
            }
        }
    }

    //是否已检查每一个码字？
    for (c = 0; c < (1<<23); c++) {
        if (checkmask[c] != 1) {
            printf("%06x unchecked!\n", c);
            exit(1);
        }
    }

    printf("Everything checks out\n");
    free(checkmask);
    return 0;
}
#endif
