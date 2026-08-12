/*---------------------------------------------------------------------------*\

  FILE........: quantise.h
  AUTHOR......: David Rowe
  DATE CREATED: 31/5/92

  正弦模型语音编码器的参数量化函数。

\*---------------------------------------------------------------------------*/

/*
  版权所有。

  本程序为自由软件；您可以在自由软件基金会发布的 GNU 宽
  通用公共许可证（LGPL）2.1 版的条款下重新分发和/或修改
  本程序。本程序的发布旨在有所帮助，但无任何担保；甚至不
  包含对适销性或特定用途适用性的隐含担保。详情请参阅 GNU
  通用公共许可证。

  您应当随本程序收到一份 GNU 宽通用公共许可证的副本；
  如果没有，请参见 <http://www.gnu.org/licenses/>。
*/

#ifndef __QUANTISE__
#define __QUANTISE__

#include "codec2_fft.h"
#include "comp.h"

#define WO_BITS     7
#define WO_LEVELS   (1<<WO_BITS)
#define WO_DT_BITS  3

#define E_BITS      5
#define E_LEVELS    (1<<E_BITS)
#define E_MIN_DB   -10.0
#define E_MAX_DB    40.0

#define LSP_SCALAR_INDEXES    10
#define LSPD_SCALAR_INDEXES    10
#define LSP_PRED_VQ_INDEXES    3
#define LSP_DIFF_FREQ_INDEXES  5
#define LSP_DIFF_TIME_BITS     7

#define LSPDT_ALL   0
#define LSPDT_LOW   1
#define LSPDT_HIGH  2

#define WO_E_BITS   8

#define LPCPF_GAMMA 0.5
#define LPCPF_BETA  0.2

/**
 * @brief 加载由多个矢量量化器（码本）组成的 LSP 量化器（初始化）。
 */
void quantise_init(void);

/**
 * @brief 对一帧加窗时域语音做 LPC 分析，得到模型谐波幅度。
 * @param Sn    输入时域语音帧
 * @param w     时域分析窗
 * @param model 正弦模型参数（输出谐波幅度）
 * @param order LPC 阶数
 * @param lsp   非零时以 LSP 形式输出（此处实际决定 LPC 求解方式）
 * @param ak    输出 LPC 系数
 * @return 本帧 LPC 激励能量 E
 */
float lpc_model_amplitudes(float Sn[], float w[], MODEL *model, int order,
			   int lsp,float ak[]);

/**
 * @brief 将 LPC 系数转换为谐波幅度采样值（含可选的 LPC 后滤波）。
 * @param fftr_fwd_cfg FFT 实数前向变换配置
 * @param ak        LPC 系数
 * @param order     LPC 阶数
 * @param model     本帧正弦模型参数（输入输出谐波幅度）
 * @param E         能量项
 * @param snr       输出本帧信噪比（dB）
 * @param dump      非零时将数据写入 dump 文件
 * @param sim_pf    非零时模拟后滤波效果
 * @param pf        非零时启用实际的 LPC 后滤波
 * @param bass_boost 非零时启用 0-1kHz 低频 3dB 提升
 * @param beta      LPC 后滤波器参数
 * @param gamma     LPC 后滤波器参数
 * @param Aw        输出频谱
 */
void aks_to_M2(codec2_fftr_cfg fftr_fwd_cfg, float ak[], int order, MODEL *model,
	       float E, float *snr, int dump, int sim_pf,
               int pf, int bass_boost, float beta, float gamma, COMP Aw[]);

/**
 * @brief 使用 WO_LEVELS 量化器对基频 Wo 编码。
 * @param c2const Codec 2 常量集合
 * @param Wo      待编码的基频
 * @param bits    量化比特数
 * @return 量化索引
 */
int   encode_Wo(C2CONST *c2const, float Wo, int bits);

/**
 * @brief 使用 WO_LEVELS 量化器对基频 Wo 解码。
 * @param c2const Codec 2 常量集合
 * @param index   量化索引
 * @param bits    量化比特数
 * @return 解码得到的基频 Wo
 */
float decode_Wo(C2CONST *c2const, int index, int bits);

/**
 * @brief 使用 WO_LEVELS 量化器在对数域对基频 Wo 编码。
 * @param c2const Codec 2 常量集合
 * @param Wo      待编码的基频
 * @param bits    量化比特数
 * @return 量化索引
 */
int   encode_log_Wo(C2CONST *c2const, float Wo, int bits);

/**
 * @brief 使用 WO_LEVELS 量化器在对数域对基频 Wo 解码。
 * @param c2const Codec 2 常量集合
 * @param index   量化索引
 * @param bits    量化比特数
 * @return 解码得到的基频 Wo
 */
float decode_log_Wo(C2CONST *c2const, int index, int bits);
#if 0
int   encode_Wo_dt(C2CONST *c2const, float Wo, float prev_Wo);
float decode_Wo_dt(C2CONST *c2const, int index, float prev_Wo);
#endif

/**
 * @brief 36 比特标量 LSP 量化器：从未量化的浮点 LSP 矢量得到
 *        量化索引。
 * @param indexes 输出量化索引数组
 * @param lsp     输入 LSP 矢量（弧度）
 * @param order   LSP 阶数
 */
void  encode_lsps_scalar(int indexes[], float lsp[], int order);

/**
 * @brief 根据量化索引恢复量化后的浮点 LSP 矢量。
 * @param lsp     输出 LSP 矢量（弧度）
 * @param indexes 输入量化索引数组
 * @param order   LSP 阶数
 */
void  decode_lsps_scalar(float lsp[], int indexes[], int order);

/**
 * @brief 标量/矢量 LSP 差值（相邻频率间）量化器编码。
 * @param indexes 输出量化索引数组
 * @param lsp     输入 LSP 矢量（弧度）
 * @param order   LSP 阶数
 */
void  encode_lspds_scalar(int indexes[], float lsp[], int order);

/**
 * @brief 标量/矢量 LSP 差值（相邻频率间）量化器解码。
 * @param lsp_    输出量化后的 LSP 矢量（弧度）
 * @param indexes 输入量化索引数组
 * @param order   LSP 阶数
 */
void  decode_lspds_scalar(float lsp[], int indexes[], int order);

/**
 * @brief 25 比特 LSP 量化器编码：LSP1-4 用标量频率差值量化，
 *        LSP5-10 用矢量量化。
 * @param indexes 输出量化索引数组
 * @param lsp     输入 LSP 矢量（弧度）
 * @param order   LSP 阶数
 */
void  encode_lsps_diff_freq_vq(int indexes[], float lsp[], int order);

/**
 * @brief 25 比特 LSP 量化器解码：根据量化索引恢复量化后的
 *        浮点 LSP。
 * @param lsp_    输出量化后的 LSP 矢量（弧度）
 * @param indexes 输入量化索引数组
 * @param order   LSP 阶数
 */
void  decode_lsps_diff_freq_vq(float lsp_[], int indexes[], int order);

/**
 * @brief 使用 3,3,2,2,2,2,1,1,1,1 标量量化器（共 18 比特）对
 *        与上一帧 LSP 的时间差值进行编码。
 * @param indexes    输出量化索引数组
 * @param lsp        输入本帧 LSP 矢量（弧度）
 * @param lsp__prev  上一帧 LSP 矢量（弧度）
 * @param order      LSP 阶数
 */
void  encode_lsps_diff_time(int indexes[],
			    float lsp[],
			    float lsp__prev[],
			    int order);

/**
 * @brief 根据量化索引恢复基于时间差值量化后的浮点 LSP。
 * @param lsp_       输出量化后的 LSP 矢量（弧度）
 * @param indexes    输入量化索引数组
 * @param lsp__prev  上一帧 LSP 矢量（弧度）
 * @param order      LSP 阶数
 */
void decode_lsps_diff_time(float lsp_[],
			   int indexes[],
			   float lsp__prev[],
			   int order);

/**
 * @brief Jean-Marc Valin 开发的多级矢量 LSP 量化器编码。
 * @param indexes 输出量化索引数组（3 个）
 * @param x       输入 LSP 矢量
 * @param xq      输出量化后的 LSP 矢量
 * @param order   LSP 阶数
 */
void encode_lsps_vq(int *indexes, float *x, float *xq, int order);

/**
 * @brief Jean-Marc Valin 开发的多级矢量 LSP 量化器解码。
 * @param indexes 输入量化索引数组
 * @param xq      输出量化后的 LSP 矢量
 * @param order   LSP 阶数
 * @param stages  使用的量化级数（1 或 3）
 */
void decode_lsps_vq(int *indexes, float *xq, int order, int stages);

/**
 * @brief 在码本 cb 中选择与 vec 最近的矢量进行量化，返回该矢量
 *        的索引；量化矢量的加权平方误差累加到 se。
 * @param cb 输入矢量量化码本
 * @param vec 待量化的矢量
 * @param w   加权矢量
 * @param k   矢量维数
 * @param m   码本大小
 * @param se  累积平方误差（累加输出）
 * @return 最佳码本矢量索引
 */
long quantise(const float * cb, float vec[], float w[], int k, int m, float *se);

/**
 * @brief 矢量 LSP 量化器。
 * @param lsp   输入 LSP 矢量
 * @param lsp_  输出量化后的 LSP 矢量
 * @param order LSP 阶数
 */
void lspvq_quantise(float lsp[], float lsp_[], int order);

/**
 * @brief 实验性 JND LSP 量化器。
 * @param lsps  输入 LSP 矢量
 * @param lsps_ 输出量化后的 LSP 矢量
 * @param order LSP 阶数
 */
void lspjnd_quantise(float lsp[], float lsp_[], int order);

/**
 * @brief LSP 时间差值量化器（分裂 VQ，LSP1-4 与 LSP5-10 分别量化）。
 * @param lsps      输入本帧 LSP 矢量
 * @param lsps_     输出量化后的 LSP 矢量
 * @param lsps__prev 上一帧 LSP 矢量
 * @param mode      LSPDT_ALL/LSPDT_LOW/LSPDT_HIGH 模式
 */
void lspdt_quantise(float lsps[], float lsps_[], float lsps__prev[], int mode);

/**
 * @brief Jean-Marc Valin 设计的 3 级分裂 LSP 矢量量化器（编码）。
 * @param lsps  输入 LSP 矢量
 * @param lsps_ 输出量化后的 LSP 矢量
 * @param order LSP 阶数
 */
void lspjvm_quantise(float lsps[], float lsps_[], int order);

/**
 * @brief Anssi（OH3GDD）设计的 MEL 域 LSP 矢量量化器编码
 *        （mbest 搜索）。
 * @param lsps         输入 LSP 矢量
 * @param lsps_        输出量化后的 LSP 矢量
 * @param order        LSP 阶数
 * @param mbest_entries mbest 搜索保留的最佳候选数
 */
void lspanssi_quantise(float lsps[], float lsps_[], int order, int mbest_entries);

/**
 * @brief 简单（非 mbest）6 阶 LSP MEL VQ 量化器编码。
 * @param x     输入 LSP 矢量
 * @param xq    输出量化后的 LSP 矢量
 * @param order LSP 阶数
 * @return 量化结果的均方误差（MSE）
 */
float lspmelvq_quantise(float *x, float *xq, int order);

/**
 * @brief 使用 mbest 搜索的 3 级 VQ LSP 量化器编码（Anssi 设计）。
 * @param indexes       输出量化索引数组（3 个）
 * @param x             输入 LSP 矢量
 * @param xq            输出量化后的 LSP 矢量
 * @param ndim          矢量维数
 * @param mbest_entries mbest 搜索保留的最佳候选数
 * @return 量化结果的均方误差（MSE）
 */
float lspmelvq_mbest_encode(int *indexes, float *x, float *xq, int ndim, int mbest_entries);

/**
 * @brief 3 级 VQ LSP 量化器解码。
 * @param indexes 输入量化索引数组（3 个）
 * @param xq      输出量化后的 LSP 矢量
 * @param ndim    矢量维数
 */
void lspmelvq_decode(int *indexes, float *xq, int ndim);

/**
 * @brief 低比特率 MEL 系数标量量化器编码。
 * @param mel_indexes 输出量化索引数组
 * @param mels        输入 MEL 系数矢量
 * @param order       MEL 系数阶数
 */
void encode_mels_scalar(int mel_indexes[], float mels[], int order);

/**
 * @brief 根据量化索引恢复量化后的浮点 MEL 系数。
 * @param mels        输出 MEL 系数矢量
 * @param mel_indexes 输入量化索引数组
 * @param order       MEL 系数阶数
 */
void decode_mels_scalar(float mels[], int mel_indexes[], int order);

/**
 * @brief Jean-Marc Valin 与 David Rowe 开发的 Wo 与 LPC 能量
 *        联合矢量量化器（量化并更新状态）。
 * @param c2const Codec 2 常量集合
 * @param model   正弦模型参数（Wo 输入，量化后的 Wo/L 输出）
 * @param e       输入输出 LPC 能量
 * @param xq      量化器状态矢量（输入输出）
 */
void quantise_WoE(C2CONST *c2const, MODEL *model, float *e, float xq[]);

/**
 * @brief Wo 与 LPC 能量联合矢量量化器编码，返回码本索引并
 *        更新状态 xq[]。
 * @param model 正弦模型参数（输入 Wo）
 * @param e     LPC 能量
 * @param xq    量化器状态矢量（输入输出）
 * @return 码本索引
 */
int  encode_WoE(MODEL *model, float e, float xq[]);

/**
 * @brief Wo 与 LPC 能量联合矢量量化器解码，根据索引与状态 xq[]
 *        恢复 Wo 与 E，并更新状态。
 * @param c2const Codec 2 常量集合
 * @param model   正弦模型参数（输出 Wo/L）
 * @param e       输出 LPC 能量
 * @param xq      量化器状态矢量（输入输出）
 * @param n1      码本索引
 */
void decode_WoE(C2CONST *c2const, MODEL *model, float *e, float xq[], int n1);

/**
 * @brief 使用 E_LEVELS 量化器对 LPC 能量编码。
 * @param e    LPC 能量（线性）
 * @param bits 量化比特数
 * @return 量化索引
 */
int encode_energy(float e, int bits);

/**
 * @brief 使用 E_LEVELS 量化器对能量解码。
 * @param index 量化索引
 * @param bits  量化比特数
 * @return 解码得到的能量（线性）
 */
float decode_energy(int index, int bits);

/**
 * @brief 将索引按自然序打包进比特流。
 * @param bits       比特流缓冲区
 * @param nbit       当前比特位置（打包后更新）
 * @param index      待打包的索引
 * @param index_bits 索引占用的比特数
 */
void pack(unsigned char * bits, unsigned int *nbit, int index, unsigned int index_bits);

/**
 * @brief 将索引按自然序或格雷序打包进比特流。
 * @param bits       比特流缓冲区
 * @param nbit       当前比特位置（打包后更新）
 * @param index      待打包的索引
 * @param index_bits 索引占用的比特数
 * @param gray       非零时使用格雷码
 */
void pack_natural_or_gray(unsigned char * bits, unsigned int *nbit, int index, unsigned int index_bits, unsigned int gray);

/**
 * @brief 从比特流中按自然序解包一个索引。
 * @param bits       比特流缓冲区
 * @param nbit       当前比特位置（解包后更新）
 * @param index_bits 索引占用的比特数
 * @return 解包得到的索引
 */
int  unpack(const unsigned char * bits, unsigned int *nbit, unsigned int index_bits);

/**
 * @brief 从比特流中按自然序或格雷序解包一个索引。
 * @param bits       比特流缓冲区
 * @param nbit       当前比特位置（解包后更新）
 * @param index_bits 索引占用的比特数
 * @param gray       非零时使用格雷码
 * @return 解包得到的索引
 */
int  unpack_natural_or_gray(const unsigned char * bits, unsigned int *nbit, unsigned int index_bits, unsigned int gray);

/**
 * @brief 返回标量 LSP 量化器第 i 级码本索引的比特数。
 * @param i 量化器级数序号
 * @return 比特数
 */
int lsp_bits(int i);

/**
 * @brief 返回 LSP 差值标量量化器第 i 级码本索引的比特数。
 * @param i 量化器级数序号
 * @return 比特数
 */
int lspd_bits(int i);

/**
 * @brief 返回 LSP 时间差值量化器第 i 级码本索引的比特数。
 * @param i 量化器级数序号
 * @return 比特数
 */
int lspdt_bits(int i);

/**
 * @brief 返回预测 VQ LSP 量化器第 i 级码本索引的比特数。
 * @param i 量化器级数序号
 * @return 比特数
 */
int lsp_pred_vq_bits(int i);

/**
 * @brief 返回 MEL 标量量化器第 i 级码本索引的比特数。
 * @param i 量化器级数序号
 * @return 比特数
 */
int mel_bits(int i);

/**
 * @brief 返回 LSP MEL VQ 量化器第 i 级码本索引的比特数。
 * @param i 量化器级数序号
 * @return 比特数
 */
int lspmelvq_cb_bits(int i);

/**
 * @brief 在解码器上应用第一谐波 LPC 校正（改善低基频男声）。
 * @param model 正弦模型参数
 */
void apply_lpc_correction(MODEL *model);

/**
 * @brief 对一帧加窗时域语音进行分析，确定 LPC 系数并转换为
 *        待量化、待传输的 LSP。
 * @param lsp     输出 LSP 矢量（弧度）
 * @param ak      输出 LPC 系数
 * @param Sn      输入时域语音帧
 * @param w       时域分析窗
 * @param m_pitch 基音分析窗长度
 * @param order   LPC 阶数
 * @return 本帧 LPC 激励能量 E
 */
float speech_to_uq_lsps(float lsp[],
			float ak[],
		        float Sn[],
		        float w[],
		        int m_pitch,
                        int   order
			);

/**
 * @brief 检查 LSP 顺序，对顺序颠倒的 LSP 进行交换修正。
 * @param lsp   LSP 矢量（就地修正）
 * @param order LSP 阶数
 * @return 发生的交换次数
 */
int check_lsp_order(float lsp[], int lpc_order);

/**
 * @brief 对 LSP 矢量应用带宽扩展，防止量化后两个 LSP 靠得太近。
 * @param lsp          LSP 矢量（就地修正）
 * @param order        LSP 阶数
 * @param min_sep_low  低频部分最小间隔（Hz）
 * @param min_sep_high 高频部分最小间隔（Hz）
 */
void bw_expand_lsps(float lsp[], int order, float min_sep_low, float min_sep_high);

/**
 * @brief 带宽扩展的另一种固定参数实现（低频 100Hz、高频 200Hz
 *        最小间隔）。
 * @param lsp   LSP 矢量（就地修正）
 * @param order LSP 阶数
 */
void bw_expand_lsps2(float lsp[], int order);

/**
 * @brief 按 JND（恰可察觉差别）非线性步长定位 LSP（一种带宽
 *        扩展形式）。
 * @param lsps  LSP 矢量（就地修正）
 * @param order LSP 阶数（必须为 10）
 */
void locate_lsps_jnd_steps(float lsp[], int order);

/**
 * @brief 根据幅度量化索引恢复谐波幅度。
 * @param model         正弦模型参数（输出谐波幅度）
 * @param ak            输出 LPC 系数
 * @param lsp_indexes   输入 LSP 量化索引数组
 * @param energy_index  输入能量量化索引
 * @param lsps          输出 LSP 矢量
 * @param e             输出能量
 * @return 本帧信噪比（dB）
 */
float decode_amplitudes(MODEL *model,
			float  ak[],
		        int    lsp_indexes[],
		        int    energy_index,
			float  lsps[],
			float *e);

#endif
