/*---------------------------------------------------------------------------*\
:
  文件........: golay23.h
  作者........: David Rowe
  创建日期....: 2013年3月3日
:
  Golay前向纠错编解码器头文件。
:
\*---------------------------------------------------------------------------*/
/*
  版权所有 (C) 2013 David Rowe
:
  保留所有权利。
:
  本程序为自由软件；您可以依据自由软件基金会发布的GNU较宽松通用公共许可证
  第2.1版的条款重新发布和/或修改本程序。
  发布本程序是希望它有用，但不提供任何担保；甚至不提供适销性或特定用途适用性的
  默示担保。详情请参阅GNU较宽松通用公共许可证。
:
  您应当已随本程序收到GNU较宽松通用公共许可证的副本；如果没有，请参见
  <http://www.gnu.org/licenses/>。
*/
#ifndef __GOLAY23__
#define __GOLAY23__

#ifdef __cplusplus
extern "C" {
#endif

/** 初始化Golay(23,12)编解码器。 */
void golay23_init(void);
/** 对12位数据编码为Golay码字。
 * @param data 待编码的数据。
 * @return 编码后的码字。
 */
int  golay23_encode(int data);
/** 解码接收到的Golay码字。
 * @param received_codeword 接收到的码字。
 * @return 解码后的数据。
 */
int  golay23_decode(int received_codeword);
/** 统计接收码字与纠正码字之间的错误数。
 * @param recd_codeword 接收到的码字。
 * @param corrected_codeword 纠正后的码字。
 * @return 错误数量。
 */
int  golay23_count_errors(int recd_codeword, int corrected_codeword);
/** 计算码字的综合。
 * @param c 待计算综合的码字。
 * @return 码字综合。
 */
int  golay23_syndrome(int c);

#ifdef __cplusplus
}
#endif

#endif
