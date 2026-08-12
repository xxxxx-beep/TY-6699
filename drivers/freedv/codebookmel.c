/* 这是一个自动生成的文件。请修改 generate_codebook.c 及其输入文件以重新生成 */

/*
 * 本中间文件以及用于生成它的文件均遵循
 * LGPL 许可协议。详见 COPYING 文件。
 */

#include "defines.h"

  /* 码本来源: /home/danilo/MCHF/my-sw/codec2-dev/src/codebook/mel1.txt */
static const float codes0[] = {
  550,
  600,
  650,
  700,
  750,
  800,
  850,
  900
};
  /* 码本来源: /home/danilo/MCHF/my-sw/codec2-dev/src/codebook/mel2.txt */
static const float codes1[] = {
  50,
  100,
  200,
  300
};
  /* 码本来源: /home/danilo/MCHF/my-sw/codec2-dev/src/codebook/mel3.txt */
static const float codes2[] = {
  800,
  850,
  900,
  950,
  1000,
  1050,
  1100,
  1150,
  1200,
  1250,
  1300,
  1350,
  1400,
  1450,
  1500,
  1650
};
  /* 码本来源: /home/danilo/MCHF/my-sw/codec2-dev/src/codebook/mel4.txt */
static const float codes3[] = {
  25,
  50,
  75,
  100,
  125,
  150,
  175,
  250
};
  /* 码本来源: /home/danilo/MCHF/my-sw/codec2-dev/src/codebook/mel5.txt */
static const float codes4[] = {
  1350,
  1400,
  1450,
  1500,
  1550,
  1600,
  1650,
  1700
};
  /* 码本来源: /home/danilo/MCHF/my-sw/codec2-dev/src/codebook/mel6.txt */
static const float codes5[] = {
  25,
  50,
  100,
  150
};

const struct lsp_codebook mel_cb[] = {
  /* 码本来源: /home/danilo/MCHF/my-sw/codec2-dev/src/codebook/mel1.txt */
  {
    1,
    3,
    8,
    codes0
  },
  /* 码本来源: /home/danilo/MCHF/my-sw/codec2-dev/src/codebook/mel2.txt */
  {
    1,
    2,
    4,
    codes1
  },
  /* 码本来源: /home/danilo/MCHF/my-sw/codec2-dev/src/codebook/mel3.txt */
  {
    1,
    4,
    16,
    codes2
  },
  /* 码本来源: /home/danilo/MCHF/my-sw/codec2-dev/src/codebook/mel4.txt */
  {
    1,
    3,
    8,
    codes3
  },
  /* 码本来源: /home/danilo/MCHF/my-sw/codec2-dev/src/codebook/mel5.txt */
  {
    1,
    3,
    8,
    codes4
  },
  /* 码本来源: /home/danilo/MCHF/my-sw/codec2-dev/src/codebook/mel6.txt */
  {
    1,
    2,
    4,
    codes5
  },
  { 0, 0, 0, 0 }
};
