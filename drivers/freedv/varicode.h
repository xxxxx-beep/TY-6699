// ==========================================================================
// 名称:            varicode.h
// 用途:            Varicode 可变长度编码与解码函数
// 创建日期:        2012 年 11 月 24 日
// 作者:            David Rowe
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

#ifndef __VARICODE__
#define __VARICODE__

#ifdef __cplusplus
extern "C" {

#endif

#define VARICODE_MAX_BITS (10+2) /* 每个 ASCII 字符的最大 varicode 比特数 */
                                 /* 编码占 10 比特，外加 2 个 0 比特作为字符间间隔 */

struct VARICODE_DEC {
    int            state;
    int            n_zeros;
    int            v_len;
    unsigned short packed;
    int            code_num;
    int            n_in;
    int            in[2];
};

int varicode_encode(short varicode_out[], char ascii_in[], int max_out, int n_in, int code_num);
void varicode_decode_init(struct VARICODE_DEC *dec_states, int code_num);
int varicode_decode(struct VARICODE_DEC *dec_states, char ascii_out[], short varicode_in[], int max_out, int n_in);
void varicode_set_code_num(struct VARICODE_DEC *dec_states, int code_num);

#ifdef __cplusplus
}
#endif

#endif
