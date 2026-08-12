/*---------------------------------------------------------------------------*\

  文件........: mbest.c
  作者........: David Rowe
  创建日期....: 2017年1月

  多级矢量量化器搜索算法，在每一级中保留多个候选结果。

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

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mbest.h"

/**
 * @brief 创建一个MBEST（多最佳候选）列表结构
 * @param entries 列表中条目的数量
 * @return 指向已分配的MBEST结构的指针
 */
struct MBEST *mbest_create(int entries) {
    int           i,j;
    struct MBEST *mbest;

    assert(entries > 0);
    mbest = (struct MBEST *)malloc(sizeof(struct MBEST));
    assert(mbest != NULL);

    mbest->entries = entries;
    mbest->list = (struct MBEST_LIST *)malloc(entries*sizeof(struct MBEST_LIST));
    assert(mbest->list != NULL);

    for(i=0; i<mbest->entries; i++) {
	for(j=0; j<MBEST_STAGES; j++)
	    mbest->list[i].index[j] = 0;
	mbest->list[i].error = 1E32;
    }

    return mbest;
}

/**
 * @brief 销毁MBEST结构并释放其内存
 * @param mbest 指向要销毁的MBEST结构的指针
 */

void mbest_destroy(struct MBEST *mbest) {
    assert(mbest != NULL);
    free(mbest->list);
    free(mbest);
}


/*---------------------------------------------------------------------------*\

  mbest_insert

  将矢量与码本条目比较的结果插入列表。列表按误差大小排序，
  因此误差最小的条目将位于列表的最前面。

\*---------------------------------------------------------------------------*/

/**
 * @brief 将一个候选结果插入到MBEST列表中（按误差排序）
 * @param mbest 指向MBEST结构的指针
 * @param index 各级索引数组
 * @param error 该候选结果的误差值
 */
void mbest_insert(struct MBEST *mbest, int index[], float error) {
    int                i, j, found;
    struct MBEST_LIST *list    = mbest->list;
    int                entries = mbest->entries;

    found = 0;
    for(i=0; i<entries && !found; i++)
	if (error < list[i].error) {
	    found = 1;
	    for(j=entries-1; j>i; j--)
		list[j] = list[j-1];
	    for(j=0; j<MBEST_STAGES; j++)
		list[i].index[j] = index[j];
	    list[i].error = error;
	}
}


#ifdef MBEST_PRINT_OUT
/**
 * @brief 打印MBEST列表的内容（用于调试）
 * @param title 打印输出的标题字符串
 * @param mbest 指向MBEST结构的指针
 */
static void mbest_print(char title[], struct MBEST *mbest) {
    int i,j;

    fprintf(stderr, "%s\n", title);
    for(i=0; i<mbest->entries; i++) {
	for(j=0; j<MBEST_STAGES; j++)
	    fprintf(stderr, "  %4d ", mbest->list[i].index[j]);
	fprintf(stderr, " %f\n", mbest->list[i].error);
    }
}
#endif


/*---------------------------------------------------------------------------*\

  mbest_search

  在矢量码本中搜索vec[]，并维护一个包含mbest个最接近匹配项的列表。

\*---------------------------------------------------------------------------*/

/**
 * @brief 在VQ码本中搜索目标矢量的最近匹配
 * @param cb 要搜索的VQ码本
 * @param vec 目标矢量
 * @param w 加权矢量
 * @param k 矢量的维度
 * @param m 码本中的条目数量
 * @param mbest 最接近匹配项的列表
 * @param index 引导到当前搜索位置的各级索引
 */
void mbest_search(
		  const float  *cb,     /* 要搜索的VQ码本         */
		  float         vec[],  /* 目标矢量                 */
		  float         w[],    /* 加权矢量                 */
		  int           k,      /* 矢量的维度               */
		  int           m,      /* 码本中的条目数量         */
		  struct MBEST *mbest,  /* 最接近匹配项的列表       */
		  int           index[] /* 引导到此处的各级索引     */
)
{
   float   e;
   int     i,j;
   float   diff;

   for(j=0; j<m; j++) {
	e = 0.0;
	for(i=0; i<k; i++) {
	    diff = cb[j*k+i]-vec[i];
	    e += diff*w[i]*diff*w[i];
	}
	index[0] = j;
	mbest_insert(mbest, index, e);
   }
}


/*---------------------------------------------------------------------------*\

  mbest_search450

  在矢量码本中搜索vec[]，并维护一个包含mbest个最接近匹配项的列表。
  仅搜索前NewAmp2_K个矢量。

  \*---------------------------------------------------------------------------*/

/**
 * @brief 在VQ码本中搜索目标矢量（仅搜索前shorterK维）
 * @param cb 要搜索的VQ码本
 * @param vec 目标矢量
 * @param w 加权矢量
 * @param k 矢量的维度
 * @param shorterK 实际参与搜索的维度数（前shorterK维）
 * @param m 码本中的条目数量
 * @param mbest 最接近匹配项的列表
 * @param index 引导到当前搜索位置的各级索引
 */
void mbest_search450(const float  *cb, float vec[], float w[], int k,int shorterK, int m, struct MBEST *mbest, int index[])

{
    float   e;
    int     i,j;
    float   diff;

    for(j=0; j<m; j++) {
	e = 0.0;
	for(i=0; i<k; i++) {
            //仅搜索前NEWAMP2_K个矢量
            if(i<shorterK){
                diff = cb[j*k+i]-vec[i];
                e += diff*w[i] * diff*w[i];
            }
	}
	index[0] = j;
	mbest_insert(mbest, index, e);
    }
}
   
