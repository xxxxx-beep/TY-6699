/*---------------------------------------------------------------------------*\

  FILE........: version.h
  AUTHOR......: Tomas Härdin
  DATE CREATED: 03 November 2017

  Codec 2 版本号 #define 定义

\*---------------------------------------------------------------------------*/

/*
  版权所有 (C) 2017 Tomas Härdin

  保留所有权利。

  本程序是自由软件；您可以按照自由软件基金会发布的
  GNU 宽通用公共许可证 2.1 版的条款重新分发和/或修改它。
  分发本程序是希望它有用，但没有任何担保；甚至没有对
  适销性或特定用途适用性的默示担保。有关更多详细信息，
  请参阅 GNU 通用公共许可证。

  您应该已随本程序收到一份 GNU 宽通用公共许可证副本；
  如果没有，请参阅 <http://www.gnu.org/licenses/>。
*/

//此宏既用作头文件保护（include guard），也充当典型的 HAVE 宏
#ifndef CODEC2_HAVE_VERSION
#define CODEC2_HAVE_VERSION

#define CODEC2_VERSION_MAJOR 0
#define CODEC2_VERSION_MINOR 8
/* #undef CODEC2_VERSION_PATCH */
#define CODEC2_VERSION "0.8"

#endif //CODEC2_HAVE_VERSION
