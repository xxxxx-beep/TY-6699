// ==========================================================================
// 名称:            varicode.h
// 用途:            Varicode 可变长度编码与解码函数
// 创建日期:        2012 年 11 月 24 日
// 作者:            David Rowe
//
// 测试方法：
//          $ gcc varicode.c -o varicode -DVARICODE_UNITTEST -Wall
//          $ ./varicode
//
// 许可证：
//
//  本程序是自由软件；您可以根据自由软件基金会发布的
//  GNU 通用公共许可证 2.1 版的条款重新分发和/或修改它。
//  本程序的发布是希望它有用，但不提供任何担保；
//  甚至没有对适销性或特定用途适用性的默示担保。
//  有关更多详细信息，请参阅 GNU 通用公共许可证。
//
//  您应已随本程序收到 GNU 通用公共许可证的副本；
//  如果没有，请参见 <http://www.gnu.org/licenses/>。
//
// ==========================================================================

#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "varicode.h"
#include "varicode_table.h"

#include "debug_alloc.h"


/*
  输出是一个最大长度为 max_out 的未打包（按位展开）比特数组。
  注意未打包数组更适合作为调制器的输入形式。

  编码表 1 覆盖整个 ASCII 字符集。
*/

/**
 * @brief 使用编码表 1（完整 ASCII 字符集）将 ASCII 字符编码为 Varicode 比特流
 *
 * @param varicode_out 输出的 Varicode 比特数组（未打包，每元素一个比特）
 * @param ascii_in 输入的 ASCII 字符数组
 * @param max_out 输出缓冲区的最大容量（比特数）
 * @param n_in 输入字符个数
 * @return int 实际输出的 Varicode 比特数
 */
int varicode_encode1(short varicode_out[], char ascii_in[], int max_out, int n_in) {
    int            n_out, index, n_zeros, v_len;
    unsigned short byte1, byte2, packed;
    char           c;
    
    n_out = 0;

    while(n_in && (n_out < max_out)) {

        c = *ascii_in;
        if ((unsigned int)c >= 128) {
            c = ' ';
        }

        index = 2*(unsigned int)(c);
        assert(index <= 254);
        byte1 = varicode_table1[index];
        byte2 = varicode_table1[index+1];
        packed = (byte1 << 8) + byte2;

        //printf("n_in: %d ascii_in: %c index: %d packed 0x%x\n", n_in, *ascii_in, index, packed);
        ascii_in++;

        n_zeros = 0;
        v_len = 0;
        while ((n_zeros < 2) && (n_out < max_out) && (v_len <= VARICODE_MAX_BITS)) {
            if (packed & 0x8000) {
                *varicode_out = 1;
                n_zeros = 0;
            }
            else {
                *varicode_out = 0;
                n_zeros++;
            }
            //printf("packed: 0x%x *varicode_out: %d n_zeros: %d v_len: %d\n", packed, *varicode_out, n_zeros,v_len );
            packed <<= 1;
            varicode_out++;
            n_out++;
            v_len++;
        }
        assert(v_len <= VARICODE_MAX_BITS);

        n_in--;
    }

    return n_out;
}


/*
  编码表 2 只覆盖一个子集，但比编码表 1 更高效（单元测试中
  为 282 比特，而编码表 1 为 1315 比特）。不支持的字符
  会被替换为空格。编码/解码每次处理两个比特。
*/

/**
 * @brief 使用编码表 2（字符子集，更高效）将 ASCII 字符编码为 Varicode 比特流
 *
 * @param varicode_out 输出的 Varicode 比特数组（未打包，每元素一个比特）
 * @param ascii_in 输入的 ASCII 字符数组
 * @param max_out 输出缓冲区的最大容量（比特数）
 * @param n_in 输入字符个数
 * @return int 实际输出的 Varicode 比特数（总是偶数）
 */
int varicode_encode2(short varicode_out[], char ascii_in[], int max_out, int n_in) {
    int            n_out, n_zeros, v_len, i;
    unsigned short packed;

    n_out = 0;

    while(n_in && (n_out < max_out)) {

        packed = varicode_table2[0]; // 若找不到该字符则默认使用空格

        // 检查该字符是否存在于编码表中
        for(i=0; i<sizeof(varicode_table2); i+=2) {
            if (varicode_table2[i] == *ascii_in)
                packed = (unsigned short)varicode_table2[i+1] << 8;
        }

        //printf("n_in: %d ascii_in: %c index: %d packed 0x%x\n", n_in, *ascii_in, index, packed);
        ascii_in++;

        n_zeros = 0;
        v_len = 0;
        while ((n_zeros < 2) && (n_out < max_out) && (v_len <= VARICODE_MAX_BITS)) {
            if (packed & 0x8000)
                varicode_out[0] = 1;
            else
                varicode_out[0] = 0;

            if (packed & 0x4000)
                varicode_out[1] = 1;
            else
                varicode_out[1] = 0;

            if (packed & 0xc000)
                n_zeros = 0;
            else
                n_zeros += 2;

            //printf("packed: 0x%x *varicode_out: %d n_zeros: %d v_len: %d\n", packed, *varicode_out, n_zeros,v_len );
            packed <<= 2;
            varicode_out +=2;
            n_out += 2;
            v_len += 2;
        }
        assert(v_len <= VARICODE_MAX_BITS);

        n_in--;
    }

    assert((n_out % 2) == 0);  /* 每次输出两个比特 */

    return n_out;
}


/**
 * @brief 将 ASCII 字符编码为 Varicode 比特流（根据编码表编号分派）
 *
 * @param varicode_out 输出的 Varicode 比特数组（未打包，每元素一个比特）
 * @param ascii_in 输入的 ASCII 字符数组
 * @param max_out 输出缓冲区的最大容量（比特数）
 * @param n_in 输入字符个数
 * @param code_num 编码表编号（1 = 完整 ASCII，2 = 高效子集）
 * @return int 实际输出的 Varicode 比特数
 */
int varicode_encode(short varicode_out[], char ascii_in[], int max_out, int n_in, int code_num) {

    assert((code_num ==1) || (code_num ==2));

    if (code_num == 1)
        return varicode_encode1(varicode_out, ascii_in, max_out, n_in);
    else
       return  varicode_encode2(varicode_out, ascii_in, max_out, n_in);
}


/**
 * @brief 初始化 Varicode 解码器状态
 *
 * @param dec_states 解码器状态结构体指针
 * @param code_num 编码表编号（1 或 2）
 * @return void
 */
void varicode_decode_init(struct VARICODE_DEC *dec_states, int code_num)
{
    assert((code_num ==1) || (code_num == 2));

    dec_states->state = 0;
    dec_states->n_zeros = 0;
    dec_states->v_len = 0;
    dec_states->packed = 0;
    dec_states->code_num = code_num;
    dec_states->n_in = 0;
    dec_states->in[0] = dec_states->in[1] = 0;
}


/**
 * @brief 设置解码器使用的编码表编号
 *
 * @param dec_states 解码器状态结构体指针
 * @param code_num 编码表编号（1 或 2）
 * @return void
 */
void varicode_set_code_num(struct VARICODE_DEC *dec_states, int code_num)
{
    assert((code_num == 1) || (code_num == 2));
    dec_states->code_num = code_num;
}


/* 编码表 1 的解码函数，每次接收一个比特 */

/**
 * @brief 处理一个输入比特并推进编码表 1 的解码状态机
 *
 * @param s 解码器状态结构体指针
 * @param single_ascii 解码成功时输出的单个 ASCII 字符
 * @param varicode_in 当前输入比特
 * @param long_code 长码标志（保留参数）
 * @return int 若成功解码出一个字符返回 1，否则返回 0
 */
static int decode_one_bit(struct VARICODE_DEC *s, char *single_ascii, short varicode_in, int long_code)
{
    int            found=0, i;
    unsigned short byte1, byte2;

    //printf("decode_one_bit : state: %d varicode_in: %d packed: 0x%x n_zeros: %d\n",
    //       s->state, varicode_in, s->packed, s->n_zeros);

    if (s->state == 0) {
        if (!varicode_in)
            return 0;
        else
            s->state = 1;
    }

    if (s->state == 1) {
        if (varicode_in) {
            s->packed |= (0x8000 >> s->v_len);
            s->n_zeros = 0;
        }
        else {
            s->n_zeros++;
        }
        s->v_len++;
        found = 0;

        /* 字符编码结束 */

        if (s->n_zeros == 2) {
            if (s->v_len) {
                /* 遍历查找表，但注意存在比特错误时可能实际上找不到匹配项 */

                byte1 = s->packed >> 8;
                //printf("looking for byte1 : 0x%x ... ", byte1);
                byte2 = s->packed & 0xff;

                for(i=0; i<128; i++) {
                    if ((byte1 == varicode_table1[2*i]) && (byte2 == varicode_table1[2*i+1])) {
                        found = 1;
                        *single_ascii = i;
                    }
                }
            }
            varicode_decode_init(s, s->code_num);
        }

        /* 若存在比特错误，编码可能超长 */

        if (s->v_len > VARICODE_MAX_BITS)
            varicode_decode_init(s, s->code_num);
    }

    return found;
}


/* 编码表 2 的解码函数，每次接收两个比特 */

/**
 * @brief 处理两个输入比特并推进编码表 2 的解码状态机
 *
 * @param s 解码器状态结构体指针
 * @param single_ascii 解码成功时输出的单个 ASCII 字符
 * @param varicode_in1 第一个输入比特
 * @param varicode_in2 第二个输入比特
 * @return int 若成功解码出一个字符返回 1，否则返回 0
 */
static int decode_two_bits(struct VARICODE_DEC *s, char *single_ascii, short varicode_in1, short varicode_in2)
{
    int            found=0, i;
    unsigned short byte1;

    if (s->state == 0) {
        if (!(varicode_in1 || varicode_in2))
            return 0;
        else
            s->state = 1;
    }

    if (s->state == 1) {
        if (varicode_in1)
            s->packed |= (0x8000 >> s->v_len);
        if (varicode_in2)
            s->packed |= (0x4000 >> s->v_len);
        if (varicode_in1 || varicode_in2)
            s->n_zeros = 0;
        else
            s->n_zeros+=2;

        s->v_len+=2;

        found = 0;

        /* 字符编码结束 */

        if (s->n_zeros == 2) {
            if (s->v_len) {
                /* 遍历查找表，但注意存在比特错误时可能实际上找不到匹配项 */

                byte1 = s->packed >> 8;
                //printf("looking for byte1 : 0x%x ... ", byte1);
                for(i=0; i<sizeof(varicode_table2); i+=2) {
                    //printf("byte1: 0x%x 0x%x\n", byte1, (unsigned char)varicode_table2[i+1]);
                    if (byte1 == (unsigned char)varicode_table2[i+1]) {
                        found = 1;
                        *single_ascii = varicode_table2[i];
                        //printf("found: %d i=%d char=%c ", found, i, *single_ascii);
                    }
                }
            }
            varicode_decode_init(s, s->code_num);
        }

        /* 若存在比特错误，编码可能超长 */

        if (s->v_len > VARICODE_MAX_BITS)
            varicode_decode_init(s, s->code_num);
    }

    return found;
}


/**
 * @brief 使用编码表 1 解码 Varicode 比特流为 ASCII 字符
 *
 * @param dec_states 解码器状态结构体指针
 * @param ascii_out 输出的 ASCII 字符数组
 * @param varicode_in 输入的 Varicode 比特数组（未打包）
 * @param max_out 输出缓冲区的最大容量（字符数）
 * @param n_in 输入比特个数
 * @return int 实际输出的字符数
 */
int varicode_decode1(struct VARICODE_DEC *dec_states, char ascii_out[], short varicode_in[], int max_out, int n_in) {
    int            output, n_out;
    char           single_ascii = 0;

    n_out = 0;

    //printf("varicode_decode: n_in: %d\n", n_in);

    while(n_in && (n_out < max_out)) {
        output = decode_one_bit(dec_states, &single_ascii, varicode_in[0], 0);
        varicode_in++;
        n_in--;

        if (output) {
            *ascii_out++ = single_ascii;
            n_out++;
        }
    }

    return n_out;
}


/**
 * @brief 使用编码表 2 解码 Varicode 比特流为 ASCII 字符
 *
 * @param dec_states 解码器状态结构体指针
 * @param ascii_out 输出的 ASCII 字符数组
 * @param varicode_in 输入的 Varicode 比特数组（未打包）
 * @param max_out 输出缓冲区的最大容量（字符数）
 * @param n_in 输入比特个数
 * @return int 实际输出的字符数
 */
int varicode_decode2(struct VARICODE_DEC *dec_states, char ascii_out[], short varicode_in[], int max_out, int n_in) {
    int            output, n_out;
    char           single_ascii = 0;

    n_out = 0;

    //printf("varicode_decode2: n_in: %d varicode_in[0] %d dec_states->n_in: %d\n", n_in, varicode_in[0], dec_states->n_in);
    //printf("%d ", varicode_in[0]);
    while(n_in && (n_out < max_out)) {

        // 保持两个比特的缓冲区，以便每次处理两个比特

        dec_states->in[0] = dec_states->in[1];
        dec_states->in[1] = varicode_in[0];
        dec_states->n_in++;
        varicode_in++;
        n_in--;

        if (dec_states->n_in == 2) {
            output = decode_two_bits(dec_states, &single_ascii, dec_states->in[0], dec_states->in[1]);

            dec_states->n_in = 0;

            if (output) {
                //printf("  output: %d single_ascii: 0x%x %c\n", output, (int)single_ascii, single_ascii);
                *ascii_out++ = single_ascii;
                n_out++;
            }
        }
    }

    return n_out;
}


/**
 * @brief 解码 Varicode 比特流为 ASCII 字符（根据编码表编号分派）
 *
 * @param dec_states 解码器状态结构体指针
 * @param ascii_out 输出的 ASCII 字符数组
 * @param varicode_in 输入的 Varicode 比特数组（未打包）
 * @param max_out 输出缓冲区的最大容量（字符数）
 * @param n_in 输入比特个数
 * @return int 实际输出的字符数
 */
int varicode_decode(struct VARICODE_DEC *dec_states, char ascii_out[], short varicode_in[], int max_out, int n_in) {
    if (dec_states->code_num == 1)
        return varicode_decode1(dec_states, ascii_out, varicode_in, max_out, n_in);
    else
        return varicode_decode2(dec_states, ascii_out, varicode_in, max_out, n_in);
}


#ifdef VARICODE_UNITTEST
/**
 * @brief 针对指定编码表运行 Varicode 编解码单元测试
 *
 * @param code_num 编码表编号（1 或 2）
 * @return void
 */
void test_varicode(int code_num) {
    char *ascii_in;
    short *varicode;
    int  i, n_varicode_bits_out, n_ascii_chars_out, length, half, n_out, j, len;
    char *ascii_out;
    struct VARICODE_DEC dec_states;

    if (code_num == 1) {
        printf("long code:\n");
        length = sizeof(varicode_table1)/2;
    }
    else {
        printf("short code:\n");
        length = sizeof(varicode_table2)/2;
    }
    //length = 10;
    ascii_in = (char*)MALLOC(length);
    varicode = (short*)MALLOC(VARICODE_MAX_BITS*sizeof(short)*length);
    ascii_out = (char*)MALLOC(length);

    // 1. 测试所有 Varicode 编码 -------------------------------------------------------------

    if (code_num == 1) {
        for(i=0; i<length; i++)
            ascii_in[i] = (char)i;
    }
    else {
        for(i=0; i<length; i++)
            ascii_in[i] = varicode_table2[2*i];
    }
    //printf("  ascii_in: %s\n", ascii_in);
    n_varicode_bits_out = varicode_encode(varicode, ascii_in, VARICODE_MAX_BITS*length, length, code_num);

    printf("  n_varicode_bits_out: %d\n", n_varicode_bits_out);
    //for(i=0; i<n_varicode_bits_out; i++) {
    //    printf("%d \n", varicode[i]);
    //}

    // 将解码分成两半，以测试解码器如何在多次调用之间保持状态

    varicode_decode_init(&dec_states, code_num);
    half = n_varicode_bits_out/2;
    n_ascii_chars_out  = varicode_decode(&dec_states, ascii_out, varicode, length, half);
    // printf("  n_ascii_chars_out: %d\n", n_ascii_chars_out);

    n_ascii_chars_out += varicode_decode(&dec_states, &ascii_out[n_ascii_chars_out],
                                         &varicode[half], length-n_ascii_chars_out, n_varicode_bits_out - half);
    assert(n_ascii_chars_out == length);

    printf("  n_ascii_chars_out: %d\n", n_ascii_chars_out);
    printf("  average bits/character: %3.2f\n", (float)n_varicode_bits_out/n_ascii_chars_out);

    //printf("ascii_out: %s\n", ascii_out);

    if (memcmp(ascii_in, ascii_out, length) == 0)
        printf("  Test 1 Pass\n");
    else
        printf("  Test 1 Fail\n");

    // 2. 测试包含连续零比特的 ASCII 文本 -----------------------------------------------------

    sprintf(ascii_in, "CQ CQ CQ this is VK5DGR");

    assert(strlen(ascii_in) < length);
    if (code_num == 2)
        for(i=0; i<strlen(ascii_in); i++)
            ascii_in[i] = tolower(ascii_in[i]);

    for(i=0; i<3; i++) {
        n_varicode_bits_out = varicode_encode(varicode, ascii_in, VARICODE_MAX_BITS*length, strlen(ascii_in), code_num);
        n_ascii_chars_out   = varicode_decode(&dec_states, ascii_out, varicode, length, n_varicode_bits_out);
        ascii_out[n_ascii_chars_out] = 0;

        printf("  ascii_out: %s\n", ascii_out);
        if (strcmp(ascii_in, ascii_out) == 0)
            printf("  Test 2 Pass\n");
        else
            printf("  Test 2 Fail\n");

        memset(varicode, 0, sizeof(short)*20);
        n_ascii_chars_out = varicode_decode(&dec_states, ascii_out, varicode, length, 20);
        assert(n_ascii_chars_out == 0);
    }

    // 3. 测试每次接收一个比特的解码 -----------------------------------------------------

    sprintf(ascii_in, "s=vk5dgr qth=adelaide");
    len = strlen(ascii_in);
    ascii_in[len] = 13;
    ascii_in[len+1] = 0;

    assert(strlen(ascii_in) < length);
    if (code_num == 2)
        for(i=0; i<strlen(ascii_in); i++)
            ascii_in[i] = tolower(ascii_in[i]);

    for(i=0; i<3; i++) {
        n_varicode_bits_out = varicode_encode(varicode, ascii_in, VARICODE_MAX_BITS*length, strlen(ascii_in), code_num);
        printf("n_varicode_bits_out: %d\n", n_varicode_bits_out);

        n_ascii_chars_out = 0;
        for(j=0; j<n_varicode_bits_out; j++) {
            n_out = varicode_decode(&dec_states, &ascii_out[n_ascii_chars_out], &varicode[j], 1, 1);
            if (n_out)
                n_ascii_chars_out++;
        }
        ascii_out[n_ascii_chars_out] = 0;

        printf("  ascii_out: %s\n", ascii_out);
        if (strcmp(ascii_in, ascii_out) == 0)
            printf("  Test 3 Pass\n");
        else
            printf("  Test 3 Fail\n");
    }

    FREE(ascii_in);
    FREE(ascii_out);
    FREE(varicode);
}

/**
 * @brief 单元测试程序入口
 *
 * @return int 程序退出状态
 */
int main(void) {
    test_varicode(1);
    test_varicode(2);
    return 0;
}
#endif
