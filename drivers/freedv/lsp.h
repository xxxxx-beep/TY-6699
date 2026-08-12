/*---------------------------------------------------------------------------*\

  文件名称: lsp.h
  作    者: David Rowe
  创建日期: 24/2/93

  本文件包含 LPC 与 LSP 之间相互转换的函数。注意 LSP 系数
  并非以弧度为单位，而是以单位圆的 x 坐标（余弦）形式表示。

\*---------------------------------------------------------------------------*/

/*
  Copyright (C) 2009 David Rowe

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

#ifndef __LSP__
#define __LSP__

/**
 * @brief 将 LPC 系数转换为 LSP（线谱对）频率。
 * @param a       输入 LPC 系数数组，长度为 lpcrdr
 * @param lpcrdr  LPC 阶数
 * @param freq    输出 LSP 频率数组（单位圆 x 坐标形式），长度为 lpcrdr
 * @param nb      多项式根搜索时的网格细化次数（精度控制）
 * @param delta   根搜索的初始网格间隔
 * @return        成功转换返回 1，若不满足最小相位条件则返回 0
 */
int lpc_to_lsp (float *a, int lpcrdr, float *freq, int nb, float delta);
/**
 * @brief 将 LSP（线谱对）频率转换回 LPC 系数。
 * @param freq    输入 LSP 频率数组（单位圆 x 坐标形式），长度为 lpcrdr
 * @param ak      输出 LPC 系数数组，长度为 lpcrdr
 * @param lpcrdr  LPC 阶数
 */
void lsp_to_lpc(float *freq, float *ak, int lpcrdr);

#endif
