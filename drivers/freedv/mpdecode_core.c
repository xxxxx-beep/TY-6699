/*
  FILE...: mpdecode_core.c
  AUTHOR.: Matthew C. Valenti, Rohit Iyer Seshadri, David Rowe
  CREATED: Sep 2016

  从 MpDecode.c 中移出的可在 C 中调用的核心函数，这样它们
  既可用于 Octave，也可用于 C 程序。
*/

#include <math.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <assert.h>
#include "mpdecode_core.h"
#ifndef USE_ORIGINAL_PHI0
#include "phi0.h"
#endif

#include "debug_alloc.h"

#ifdef __EMBEDDED__
#include "machdep.h"
#endif

#define QPSK_CONSTELLATION_SIZE 4
#define QPSK_BITS_PER_SYMBOL    2


/* 用于符号似然计算的 QPSK 星座图 */

static COMP S_matrix[] = {
    { 1.0f,  0.0f},
    { 0.0f,  1.0f},
    { 0.0f, -1.0f},
    {-1.0f,  0.0f}
};

// c_nodes 是一个包含 NumberParityBits 个 struct c_node 的数组
// 每个 c_node 包含一个由 <degree> 个 c_sub_node 元素组成的数组
// 这种结构减少了 SumProduct() 中的索引计算量

struct c_sub_node { // 此处成员顺序很重要，以保持总尺寸较小。
  uint16_t index;   // 来自 H_rows 的值（最后 2 项除外）
  uint16_t socket;  // 在 v_node 处的插口号
  float    message; // 在运行过程中会被修改！
};

struct c_node {
  int degree;       // 下列数组中的元素个数
  struct c_sub_node *subs;
};

// v_nodes 是一个包含 CodeLength 个 struct v_node 的数组

struct v_sub_node {
  uint16_t index;  //    所连接的 c_node 的索引
                   //    用 H_cols 中的值填充（最后 2 项除外）
  uint16_t socket; //    在 c_node 处的插口号
  float message;   //    加载输入数据
                   //    在运行过程中会被修改！
  uint8_t sign;    //    输入为负时为 1
                   //    在运行过程中会被修改！
};

struct v_node {
  int degree;       // 计数 ???
  float initial_value;
  struct v_sub_node *subs;
};

/**
 * @brief 根据 H_rows 描述的 LDPC 码结构，对信息比特执行 LDPC 编码
 *        生成校验比特。
 * @param ldpc  LDPC 编解码器参数结构体
 * @param ibits 输入信息比特数组
 * @param pbits 输出校验比特数组
 */
void encode(struct LDPC *ldpc, unsigned char ibits[], unsigned char pbits[]) {
    unsigned int p, i, tmp, par, prev=0;
    int          ind;
    uint16_t     *H_rows = ldpc->H_rows;

    for (p=0; p<ldpc->NumberParityBits; p++) {
        par = 0;

        for (i=0; i<ldpc->max_row_weight; i++) {
            ind = H_rows[p + i*ldpc->NumberParityBits];
            par = par + ibits[ind-1];
        }

        tmp = par + prev;

        tmp &= 1;    // 只保留最低有效位
        prev = tmp;
        pbits[p] = tmp;
    }
}

#ifdef USE_ORIGINAL_PHI0
/**
 * @brief Phi 函数：phi0(x) = log((exp(x)+1)/(exp(x)-1))，
 *        使用分段常数近似以加快计算速度。
 * @param x 输入值（非负）
 * @return phi0(x) 的近似值
 */
static float phi0(
                  float x )
{
  float z;

  if (x>10)
    return( 0 );
  else if (x< 9.08e-5 )
    return( 10 );
  else if (x > 9)
    return( 1.6881e-4 );
  /* return( 1.4970e-004 ); */
  else if (x > 8)
    return( 4.5887e-4 );
  /* return( 4.0694e-004 ); */
  else if (x > 7)
    return( 1.2473e-3 );
  /* return( 1.1062e-003 ); */
  else if (x > 6)
    return( 3.3906e-3 );
  /* return( 3.0069e-003 ); */
  else if (x > 5)
    return( 9.2168e-3 );
  /* return( 8.1736e-003 ); */
  else {
    z = (float) exp(x);
    return( (float) log( (z+1)/(z-1) ) );
  }
}
#endif


/* 线性近似的取值（DecoderType=5） */

#define AJIAN -0.24904163195436
#define TJIAN 2.50681740420944

/**
 * @brief 线性 log-MAP 算法：max_star0(delta1, delta2) 近似计算
 *        log(exp(delta1)+exp(delta2))。
 * @param delta1 第一个度量值
 * @param delta2 第二个度量值
 * @return 近似计算结果
 */
static float max_star0(
                       float delta1,
                       float delta2 )
{
    register float diff;

    diff = delta2 - delta1;

    if ( diff > TJIAN )
        return( delta2 );
    else if ( diff < -TJIAN )
        return( delta1 );
    else if ( diff > 0 )
        return( delta2 + AJIAN*(diff-TJIAN) );
    else
        return( delta1 - AJIAN*(diff+TJIAN) );
}

/**
 * @brief 根据 H 矩阵初始化 c_node（校验节点）与 v_node（变量节点）
 *        的连接结构、度数及初始消息。
 * @param c_nodes          校验节点数组（长度为 NumberParityBits）
 * @param shift            H1 编码结构产生的移位量
 * @param NumberParityBits 校验比特数
 * @param max_row_weight   H 矩阵最大行重
 * @param H_rows           按行存储的 H 矩阵非零元素索引
 * @param H1               非零表示使用 H1 结构（系统卷积式校验链）
 * @param CodeLength       整个码字长度
 * @param v_nodes          变量节点数组（长度为 CodeLength）
 * @param NumberRowsHcols  H_cols 的行数
 * @param H_cols           按列存储的 H 矩阵非零元素索引
 * @param max_col_weight   H 矩阵最大列重
 * @param dec_type         解码器类型（1 表示直接使用 LLR）
 * @param input            接收到的 LLR 输入数组
 */
void init_c_v_nodes(struct c_node *c_nodes,
                    int     shift,
                    int     NumberParityBits,
                    int     max_row_weight,
                    uint16_t *H_rows,
                    int     H1,
                    int     CodeLength,
                    struct v_node *v_nodes,
                    int     NumberRowsHcols,
                    uint16_t *H_cols,
                    int     max_col_weight,
                    int     dec_type,
                    float  *input)
{
    int i, j, k, count, cnt, c_index, v_index;

    /* 首先确定每个 c-node 的度数 */

    if (shift ==0){
        for (i=0;i<NumberParityBits;i++) {
            count = 0;
            for (j=0;j<max_row_weight;j++) {
                if ( H_rows[i+j*NumberParityBits] > 0 ) {
                    count++;
                }
            }
            c_nodes[i].degree = count;
            if (H1){
                if (i==0){
                    c_nodes[i].degree=count+1;
                }
                else{
                    c_nodes[i].degree=count+2;
                }
            }
        }
    }
    else{
        cnt=0;
        for (i=0;i<(NumberParityBits/shift);i++) {
            for (k=0;k<shift;k++){
                count = 0;
                for (j=0;j<max_row_weight;j++) {
                    if ( H_rows[cnt+j*NumberParityBits] > 0 ) {
                        count++;
                    }
                }
                c_nodes[cnt].degree = count;
                if ((i==0)||(i==(NumberParityBits/shift)-1)){
                    c_nodes[cnt].degree=count+1;
                }
                else{
                    c_nodes[cnt].degree=count+2;
                }
                cnt++;
            }
        }
    }

    if (H1){

        if (shift ==0){
            for (i=0;i<NumberParityBits;i++) {

                // 分配子节点
                c_nodes[i].subs = CALLOC(c_nodes[i].degree, sizeof(struct c_sub_node));
                assert(c_nodes[i].subs);

	        // 填充子节点
                for (j=0;j<c_nodes[i].degree-2;j++) {
                    c_nodes[i].subs[j].index = (H_rows[i+j*NumberParityBits] - 1);
                }
                j=c_nodes[i].degree-2;

                if (i==0){
                    c_nodes[i].subs[j].index = (H_rows[i+j*NumberParityBits] - 1);
                }
                else {
                    c_nodes[i].subs[j].index = (CodeLength-NumberParityBits)+i-1;
                }

                j=c_nodes[i].degree-1;
                c_nodes[i].subs[j].index = (CodeLength-NumberParityBits)+i;

            }
        }
        if (shift >0){
            cnt=0;
            for (i=0;i<(NumberParityBits/shift);i++){

                for (k =0;k<shift;k++){

                    // 分配子节点
                    c_nodes[cnt].subs = CALLOC(c_nodes[cnt].degree, sizeof(struct c_sub_node));
                    assert(c_nodes[cnt].subs);

	            // 填充子节点
                    for (j=0;j<c_nodes[cnt].degree-2;j++) {
                        c_nodes[cnt].subs[j].index = (H_rows[cnt+j*NumberParityBits] - 1);
                    }
                    j=c_nodes[cnt].degree-2;
                    if ((i ==0)||(i==(NumberParityBits/shift-1))){
                        c_nodes[cnt].subs[j].index = (H_rows[cnt+j*NumberParityBits] - 1);
                    }
                    else{
                        c_nodes[cnt].subs[j].index = (CodeLength-NumberParityBits)+k+shift*(i);
                    }
                    j=c_nodes[cnt].degree-1;
                    c_nodes[cnt].subs[j].index = (CodeLength-NumberParityBits)+k+shift*(i+1);
                    if (i== (NumberParityBits/shift-1))
                        {
                            c_nodes[cnt].subs[j].index = (CodeLength-NumberParityBits)+k+shift*(i);
                        }
                    cnt++;
                }
            }
        }

    } else {
        for (i=0;i<NumberParityBits;i++) {
            // 分配子节点
            c_nodes[i].subs = CALLOC(c_nodes[i].degree, sizeof(struct c_sub_node));
            assert(c_nodes[i].subs);

	    // 填充子节点
            for (j=0;j<c_nodes[i].degree;j++){
                c_nodes[i].subs[j].index = (H_rows[i+j*NumberParityBits] - 1);
            }
        }
    }


    /* 确定每个 v-node 的度数 */

    for(i=0;i<(CodeLength-NumberParityBits+shift);i++){
        count=0;
        for (j=0;j<max_col_weight;j++) {
            if ( H_cols[i+j*NumberRowsHcols] > 0 ) {
                count++;
            }
        }
        v_nodes[i].degree = count;
    }

    for(i=CodeLength-NumberParityBits+shift;i<CodeLength;i++){
        count=0;
        if (H1){
            if(i!=CodeLength-1){
                v_nodes[i].degree=2;
            }  else{
                v_nodes[i].degree=1;
            }

        } else{
            for (j=0;j<max_col_weight;j++) {
                if ( H_cols[i+j*NumberRowsHcols] > 0 ) {
                    count++;
                }
            }
            v_nodes[i].degree = count;
        }
    }

    if (shift>0){
        v_nodes[CodeLength-1].degree =v_nodes[CodeLength-1].degree+1;
    }


    /* 建立 v_nodes */

    for (i=0;i<CodeLength;i++) {
        // 分配子节点
        v_nodes[i].subs = CALLOC(v_nodes[i].degree, sizeof(struct v_sub_node));
        assert(v_nodes[i].subs);

	// 填充子节点

        /* index 表示该 v-node 连接到哪些 c-node */
        v_nodes[i].initial_value = input[i];
        count=0;

        for (j=0;j<v_nodes[i].degree;j++) {
            if ((H1)&& (i>=CodeLength-NumberParityBits+shift)){
                v_nodes[i].subs[j].index=i-(CodeLength-NumberParityBits+shift)+count;
                if (shift ==0){
                    count=count+1;
                }
                else{
                    count=count+shift;
                }
            } else  {
                v_nodes[i].subs[j].index = (H_cols[i+j*NumberRowsHcols] - 1);
            }

            /* 在连接的 c-node 中查找对应的消息值 */
            for (c_index=0;c_index<c_nodes[ v_nodes[i].subs[j].index ].degree;c_index++)
                if ( c_nodes[ v_nodes[i].subs[j].index ].subs[c_index].index == i ) {
                    v_nodes[i].subs[j].socket = c_index;
                    break;
                }
            /* 用接收到的 LLR 初始化 v-node */
            if ( dec_type == 1)
                v_nodes[i].subs[j].message = fabs(input[i]);
            else
                v_nodes[i].subs[j].message = phi0( fabs(input[i]) );

            if (input[i] < 0)
                v_nodes[i].subs[j].sign = 1;
        }

    }



    /* 现在完成 c_nodes 的建立 */
    for (i=0;i<NumberParityBits;i++) {
        /* index 表示该 c-node 连接到哪些 v-node */
        for (j=0;j<c_nodes[i].degree;j++) {
            /* 在连接的 v-node 中查找对应的消息值 */
            for (v_index=0;v_index<v_nodes[ c_nodes[i].subs[j].index ].degree;v_index++)
                if (v_nodes[ c_nodes[i].subs[j].index ].subs[v_index].index == i ) {
                    c_nodes[i].subs[j].socket = v_index;
                    break;
                }
        }
    }

}


///////////////////////////////////////
/**
 * @brief 执行 MP（消息传递/乘积和）解码的函数。
 * @param parityCheckCount 输出每轮满足的校验方程数
 * @param DecodedBits      解码输出的比特数组
 * @param c_nodes          校验节点数组
 * @param v_nodes          变量节点数组
 * @param CodeLength       整个码字长度
 * @param NumberParityBits 校验比特数
 * @param max_iter         最大迭代次数
 * @param r_scale_factor   r 消息缩放因子
 * @param q_scale_factor   q 消息缩放因子
 * @param data             参考信息比特（用于统计误比特）
 * @return 实际使用的迭代次数
 */
int SumProduct( int       *parityCheckCount,
                char     DecodedBits[],
                struct c_node c_nodes[],
                struct v_node v_nodes[],
                int       CodeLength,
                int       NumberParityBits,
                int       max_iter,
                float    r_scale_factor,
                float    q_scale_factor,
                int      data[] )
{
  int result;
  int bitErrors;
  int i,j, iter;
  float phi_sum;
  int sign;
  float temp_sum;
  float Qi;
  int   ssum;


  result = max_iter;
  for (iter=0;iter<max_iter;iter++) {

    for(i=0; i<CodeLength; i++) DecodedBits[i] = 0; // 每轮都要清零！
    bitErrors = 0;

    /* 更新 r */
    ssum = 0;
    for (j=0;j<NumberParityBits;j++) {
      sign = v_nodes[ c_nodes[j].subs[0].index ].subs[ c_nodes[j].subs[0].socket ].sign;
      phi_sum = v_nodes[ c_nodes[j].subs[0].index ].subs[ c_nodes[j].subs[0].socket ].message;

      for (i=1;i<c_nodes[j].degree;i++) {
        // 编译器应当会优化这段代码，但我们先尽量写出最优形式。
        struct c_sub_node *cp = &c_nodes[j].subs[i];
        struct v_sub_node *vp = &v_nodes[ cp->index ].subs[ cp->socket ];
	    phi_sum += vp->message;
	    sign ^= vp->sign;
      }

      if (sign==0) ssum++;

      for (i=0;i<c_nodes[j].degree;i++) {
        struct c_sub_node *cp = &c_nodes[j].subs[i];
        struct v_sub_node *vp = &v_nodes[ cp->index ].subs[ cp->socket ];
	    if ( sign ^ vp->sign ) {
	      cp->message = -phi0( phi_sum - vp->message ); // *r_scale_factor;
        } else
	      cp->message =  phi0( phi_sum - vp->message ); // *r_scale_factor;
      }
    }

    /* 更新 q */
    for (i=0;i<CodeLength;i++) {

      /* 首先计算 LLR */
      Qi = v_nodes[i].initial_value;
      for (j=0;j<v_nodes[i].degree;j++) {
        struct v_sub_node *vp = &v_nodes[i].subs[j];
	    Qi += c_nodes[ vp->index ].subs[ vp->socket ].message;
      }

      /* 做硬判决 */
      if (Qi < 0) {
            DecodedBits[i] = 1;
      }

      /* 现在相减得到外信息 */
      for (j=0;j<v_nodes[i].degree;j++) {
        struct v_sub_node *vp = &v_nodes[i].subs[j];
	    temp_sum = Qi - c_nodes[ vp->index ].subs[ vp->socket ].message;

	    vp->message = phi0( fabs( temp_sum ) ); // *q_scale_factor;
        if (temp_sum > 0)
	      vp->sign = 0;
        else
	      vp->sign = 1;
      }
    }

    /* 假设码是系统码，统计数据比特误比特数 */
    for (i=0;i<CodeLength-NumberParityBits;i++)
      if ( DecodedBits[i] != data[i] )
            bitErrors++;


    /* 若误比特为零则停止 */
    if (bitErrors == 0) {
      result = iter + 1;
      break;
    }

    // 统计满足的校验方程数，若全部满足则退出
    *parityCheckCount = ssum;
    if (ssum==NumberParityBits)  {
      result = iter + 1;
      break;
    }


  }

return(result);
}


/**
 * @brief 从 C 程序中调用 LDPC 解码器的便捷函数。
 * @param ldpc             LDPC 编解码器参数结构体
 * @param out_char         解码输出的比特数组（长度为码字长度）
 * @param input            接收到的 LLR 软信息数组
 * @param parityCheckCount 输出满足的校验方程数目
 * @return 实际使用的迭代次数
 */
int run_ldpc_decoder(struct LDPC *ldpc, uint8_t out_char[], float input[], int *parityCheckCount) {
    int         max_iter, dec_type;
    float       q_scale_factor, r_scale_factor;
    int         max_row_weight, max_col_weight;
    int         CodeLength, NumberParityBits, NumberRowsHcols, shift, H1;
    int         i;
    struct c_node *c_nodes;
    struct v_node *v_nodes;

    /* 默认值 */

    max_iter  = ldpc->max_iter;
    dec_type  = ldpc->dec_type;
    q_scale_factor = ldpc->q_scale_factor;
    r_scale_factor = ldpc->r_scale_factor;

    CodeLength = ldpc->CodeLength;                    /* 整个码字长度 */
    NumberParityBits = ldpc->NumberParityBits;
    NumberRowsHcols = ldpc->NumberRowsHcols;

    char *DecodedBits = CALLOC( CodeLength, sizeof( char ) );
    assert(DecodedBits);

    /* 推导一些参数 */

    shift = (NumberParityBits + NumberRowsHcols) - CodeLength;
    if (NumberRowsHcols == CodeLength) {
        H1=0;
        shift=0;
    } else {
        H1=1;
    }

    max_row_weight = ldpc->max_row_weight;
    max_col_weight = ldpc->max_col_weight;

    /* 初始化 c-node 和 v-node 结构 */

    c_nodes = CALLOC( NumberParityBits, sizeof( struct c_node ) );
    assert(c_nodes);
    v_nodes = CALLOC( CodeLength, sizeof( struct v_node));
    assert(v_nodes);

    init_c_v_nodes(c_nodes, shift, NumberParityBits, max_row_weight, ldpc->H_rows, H1, CodeLength,
                   v_nodes, NumberRowsHcols, ldpc->H_cols, max_col_weight, dec_type, input);

    int DataLength = CodeLength - NumberParityBits;
    int *data_int = CALLOC( DataLength, sizeof(int) );

    /* 每次调用时都需要清零 */

    for(i=0; i<CodeLength; i++) DecodedBits[i] = 0;

    /* 调用执行实际解码的函数 */
    int iter = SumProduct( parityCheckCount, DecodedBits, c_nodes, v_nodes, 
                           CodeLength, NumberParityBits, max_iter, 
                           r_scale_factor, q_scale_factor, data_int );

    for (i=0; i<CodeLength; i++) out_char[i] = DecodedBits[i];

    /* 释放内存 */

    FREE(DecodedBits);
    FREE( data_int );

    for (i=0;i<NumberParityBits;i++) FREE( c_nodes[i].subs );
    FREE( c_nodes );

    for (i=0;i<CodeLength;i++) FREE( v_nodes[i].subs);
    FREE( v_nodes );

    return iter;
}


/**
 * @brief 将接收到的软判决（SD）样本转换为 LLR 软信息：
 *        先估计信号均值与噪声方差，再按估计的 Es/N0 计算 LLR。
 * @param llr 输出的 LLR 数组
 * @param sd  输入的软判决样本数组
 * @param n   样本个数
 */
void sd_to_llr(float llr[], double sd[], int n) {
    double sum, mean, sign, sumsq, estvar, estEsN0, x;
    int i;

    /* 将 SD 样本转换为 LLR -------------------------------*/

    sum = 0.0;
    for(i=0; i<n; i++)
        sum += fabs(sd[i]);
    mean = sum/n;

    /* 由 +/-1 符号位置估计方差 */

    sum = sumsq = 0.0;
    for(i=0; i<n; i++) {
        sign = (sd[i] > 0.0L) - (sd[i] < 0.0L);
        x = (sd[i]/mean - sign);
        sum += x;
        sumsq += x*x;
    }
    estvar = (n * sumsq - sum * sum) / (n * (n - 1));
    //fprintf(stderr, "mean: %f var: %f\n", mean, estvar);

    estEsN0 = 1.0/(2.0L * estvar + 1E-3);
    for(i=0; i<n; i++)
        llr[i] = 4.0L * estEsN0 * sd[i];
}


/**
 * @brief 根据接收到的 QPSK 符号计算符号似然值。
 *
 * 说明：
 *
 * 1) 此处假设 fading[] 为实数；也支持使用复数衰落进行计算，
 *    参见 CML 库的 Demod2D.c 源代码。
 * 2) 针对 stm32 使用 float 而不是 double。
 *    测试表明使用 float 也能获得良好的误码率。
 *
 * @param symbol_likelihood 输出符号似然值数组，大小为 M*number_symbols
 * @param r                 接收到的 QPSK 符号，共 number_symbols 个
 * @param S_matrix          大小为 M 的星座图
 * @param EsNo              符号能量与噪声功率之比
 * @param fading            实数衰落值数组，共 number_symbols 个
 * @param mean_amp          平均幅度（用于归一化）
 * @param number_symbols    符号个数
 */
void Demod2D(float   symbol_likelihood[],       /* 输出，M*number_symbols              */
             COMP    r[],                       /* 接收到的 QPSK 符号，number_symbols  */
             COMP    S_matrix[],                /* 大小为 M 的星座图                    */
             float   EsNo,
             float   fading[],                  /* 实数衰落值，number_symbols          */
             float   mean_amp,
             int     number_symbols)
{
    int     M=QPSK_CONSTELLATION_SIZE;
    int     i,j;
    float  tempsr, tempsi, Er, Ei;

    /* 确定输出 */

    for (i=0;i<number_symbols;i++) {                /* 遍历每个接收符号 */
        for (j=0;j<M;j++) {                         /* 每个候选符号     */
            tempsr = fading[i]*S_matrix[j].real/mean_amp;
            tempsi = fading[i]*S_matrix[j].imag/mean_amp;
            Er = r[i].real/mean_amp - tempsr;
            Ei = r[i].imag/mean_amp - tempsi;
            symbol_likelihood[i*M+j] = -EsNo*(Er*Er+Ei*Ei);
            //printf("symbol_likelihood[%d][%d] = %f\n", i,j,symbol_likelihood[i*M+j]);
        }
        //exit(0);
    }

}


/**
 * @brief 由符号似然值计算比特似然值（基于线性 log-MAP 算法）。
 * @param bit_likelihood    输出比特似然值数组，大小为 bps*number_symbols
 * @param symbol_likelihood 输入符号似然值数组，大小为 M*number_symbols
 * @param number_symbols    符号个数
 */
void Somap(float  bit_likelihood[],      /* number_bits，即 bps*number_symbols */
           float  symbol_likelihood[],   /* M*number_symbols                   */
           int     number_symbols)
{
    int    M=QPSK_CONSTELLATION_SIZE, bps = QPSK_BITS_PER_SYMBOL;
    int    n,i,j,k,mask;
    float num[bps], den[bps];
    float metric;

    for (n=0; n<number_symbols; n++) { /* 遍历各符号 */
        for (k=0;k<bps;k++) {
            /* 初始化 */
            num[k] = -1000000;
            den[k] = -1000000;
        }

        for (i=0;i<M;i++) {
            metric =  symbol_likelihood[n*M+i]; /* 该符号的信道度量 */

            mask = 1 << (bps - 1);
            for (j=0;j<bps;j++) {
                mask = mask >> 1;
            }
            mask = 1 << (bps - 1);

            for (k=0;k<bps;k++) {       /* 遍历各比特 */
                if (mask&i) {
                    /* 该比特为 1 */
                    num[k] = max_star0( num[k], metric );
                } else {
                    /* 该比特为 0 */
                    den[k] = max_star0( den[k], metric );
                }
                mask = mask >> 1;
            }
        }
        for (k=0;k<bps;k++) {
            bit_likelihood[bps*n+k] = num[k] - den[k];
        }
    }
}


/**
 * @brief 将接收到的 QPSK 符号经过 Demod2D 和 Somap 转换为 LLR 值。
 * @param llr             输出 LLR 数组
 * @param rx_qpsk_symbols 接收到的 QPSK 符号数组
 * @param rx_amps         接收到的符号幅度数组
 * @param EsNo            符号能量与噪声功率之比
 * @param mean_amp        平均幅度（用于归一化）
 * @param nsyms           符号个数
 */
void symbols_to_llrs(float llr[], COMP rx_qpsk_symbols[], float rx_amps[], float EsNo, float mean_amp, int nsyms) {
    int i;

    float symbol_likelihood[nsyms*QPSK_CONSTELLATION_SIZE];
    float bit_likelihood[nsyms*QPSK_BITS_PER_SYMBOL];

    Demod2D(symbol_likelihood, rx_qpsk_symbols, S_matrix, EsNo, rx_amps, mean_amp, nsyms);
    Somap(bit_likelihood, symbol_likelihood, nsyms);
    for(i=0; i<nsyms*QPSK_BITS_PER_SYMBOL; i++) {
        llr[i] = -bit_likelihood[i];
    }
}

/**
 * @brief 打印 LDPC 编解码器的主要参数信息（调试用）。
 * @param ldpc LDPC 编解码器参数结构体
 */
void ldpc_print_info(struct LDPC *ldpc) {
fprintf(stderr, "ldpc->max_iter = %d\n", ldpc->max_iter);
fprintf(stderr, "ldpc->dec_type = %d\n", ldpc->dec_type);
fprintf(stderr, "ldpc->q_scale_factor = %d\n", ldpc->q_scale_factor);
fprintf(stderr, "ldpc->r_scale_factor = %d\n", ldpc->r_scale_factor);
fprintf(stderr, "ldpc->CodeLength = %d\n", ldpc->CodeLength);
fprintf(stderr, "ldpc->NumberParityBits = %d\n", ldpc->NumberParityBits);
fprintf(stderr, "ldpc->NumberRowsHcols = %d\n", ldpc->NumberRowsHcols);
fprintf(stderr, "ldpc->max_row_weight = %d\n", ldpc->max_row_weight);
fprintf(stderr, "ldpc->max_col_weight = %d\n", ldpc->max_col_weight);
fprintf(stderr, "ldpc->data_bits_per_frame = %d\n", ldpc->data_bits_per_frame);
fprintf(stderr, "ldpc->coded_bits_per_frame = %d\n", ldpc->coded_bits_per_frame);
fprintf(stderr, "ldpc->coded_syms_per_frame = %d\n", ldpc->coded_syms_per_frame);
}

/* vi:set ts=4 et sts=4: */
