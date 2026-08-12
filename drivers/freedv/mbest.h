/*---------------------------------------------------------------------------*\

  FILE........: mbest.h
  AUTHOR......: David Rowe
  DATE CREATED: Jan 2017

  多级矢量量化器搜索算法，从每一级中保留多个候选项。

\*---------------------------------------------------------------------------*/

/*
  Copyright David Rowe 2017

  All rights reserved.

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU Lesser General Public License version 2.1, as
  published by the Free Software Foundation.  This program is
  distributed in the hope that it will be useful, but WITHOUT ANY
  WARRANTY; without even the implied warranty of MERCHANTABILITY or
  FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public
  License for more details.

  You should have received a copy of the GNU Lesser General Public License
  along with this program; if not, see <http://www.gnu.org/licenses/>.

*/

#ifndef __MBEST__
#define __MBEST__

#define MBEST_STAGES 4

struct MBEST_LIST {
    int   index[MBEST_STAGES];    /* 得到该误差时各级的索引 */
    float error;
};

struct MBEST {
    int                entries;   /* mbest 列表中的条目数 */
    struct MBEST_LIST *list;
};

/**
 *  @brief 创建 MBEST 搜索列表。
 *
 *  @param entries 列表条目数
 *  @return 成功时返回指向 struct MBEST 的指针，失败时返回 NULL
 */
struct MBEST *mbest_create(int entries);

/**
 *  @brief 销毁 MBEST 搜索列表并释放内存。
 *
 *  @param mbest  由 mbest_create 返回的 MBEST 对象
 */
void mbest_destroy(struct MBEST *mbest);

/**
 *  @brief 将一次矢量到码本条目的比较结果插入列表（按误差升序排序）。
 *
 *  @param mbest  MBEST 对象
 *  @param index  得到该误差时各级的索引
 *  @param error  该候选项的误差（加权平方误差）
 */
void mbest_insert(struct MBEST *mbest, int index[], float error);

/**
 *  @brief 在码本中搜索与目标矢量最接近的条目并更新 MBEST 列表。
 *
 *  @param cb     待搜索的 VQ 码本
 *  @param vec    目标矢量
 *  @param w      加权矢量
 *  @param k      矢量维数
 *  @param m      码本中的条目数
 *  @param mbest  最佳匹配项列表（输出）
 *  @param index  到达此处时各级的索引（函数更新 index[0]）
 */
void mbest_search(const float  *cb, float vec[], float w[], int k, int m, struct MBEST *mbest, int index[]);

/**
 *  @brief mbest_search 的变体，仅搜索码本的前 shorterK 维。
 *
 *  @param cb        待搜索的 VQ 码本
 *  @param vec       目标矢量
 *  @param w         加权矢量
 *  @param k         矢量维数
 *  @param shorterK  实际参与搜索的维数（NewAmp2_K）
 *  @param m         码本中的条目数
 *  @param mbest     最佳匹配项列表（输出）
 *  @param index     到达此处时各级的索引（函数更新 index[0]）
 */
void mbest_search450(const float  *cb, float vec[], float w[], int k,int shorterK, int m, struct MBEST *mbest, int index[]);


// #define MBEST_PRINT_OUT
#ifdef MBEST_PRINT_OUT
 #define MBEST_PRINT(a,b) mbest_print((a),(b))
#else
 #define MBEST_PRINT(a,b) 
#endif


#endif
