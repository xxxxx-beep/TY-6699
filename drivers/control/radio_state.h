/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file radio_state.h
 * @brief 与界面无关的电台调谐状态(df)。
 *
 * DialFrequency 原来定义在 drivers/ui/radio_management.h,导致核心层
 * (频谱、CAT、控制)为了读 df 不得不包含界面头。这里只放类型和 extern,
 * 不含任何界面声明。
 */
#ifndef RADIO_STATE_H
#define RADIO_STATE_H

#include "uhsdr_types.h"

/** 拨盘频率与调谐步进状态。 */
typedef struct DialFrequency
{
    ulong   tune_old;           // 当前值
    ulong   tune_new;           // 请求值

    ulong   tuning_step;        // 用户选择的步进
    ulong   selected_idx;       // 步进索引
    ulong   step_new;           // 以太网驱动请求的步进

    ulong   update_skip;

    // TCXO 例程系数/标志
    int     temp_factor;
    bool    temp_factor_changed;
    uchar   temp_enabled;
#define TCXO_MODE_MASK 0x0f
#define TCXO_UNIT_MASK 0x10
#define TCXO_UNIT_C 0x00
#define TCXO_UNIT_F 0x10

} DialFrequency;

extern DialFrequency df;

/** 数字模式编号。必须与保存的配置/CAT 编号保持稳定。 */
typedef enum
{
    DigitalMode_None = 0,
    /* 占位:这个编号曾经是 FreeDV。保留空位是为了让已保存的配置和
     * CAT 命令里的数字模式编号保持不变(RTTY 仍是 2、BPSK 仍是 3)。
     * 该项在 digimodes[] 里 enabled=false,界面上不会被选中。 */
    DigitalMode_Reserved_FreeDV,
    DigitalMode_RTTY,
    DigitalMode_BPSK,
    DigitalMode_Num_Modes
} digital_modes_t;

#endif /* RADIO_STATE_H */
