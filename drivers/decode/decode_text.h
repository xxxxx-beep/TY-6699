/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file decode_text.h
 * @brief 解码文字行(CW/RTTY/PSK 与键盘输入)的中立通道。
 *
 * 依赖方向:核心层(解码器、输入/控制)写;界面层只读。界面不得反向写。
 *
 * 并发约定:
 *  - 生产者:音频中断里的解码器,以及主循环里的键盘/动作。两条上下文都可能写。
 *  - 消费者:主循环里的 UiModel_Tick()。
 *  - 缓冲区读写都在 __disable_irq()/PRIMASK 临界区内完成,单次操作最多
 *    44 字节,不会影响音频中断的实时性。
 *
 * 本模块不依赖任何界面头,缓冲大小是模块自己的常量;界面读取时按自己的
 * 控件宽度截断。
 */
#ifndef DECODE_TEXT_H
#define DECODE_TEXT_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** 文本行最大字符数(与旧 LcdLayout.TextMsg_buffer_max 一致)。 */
#define DECODE_TEXT_LEN 44

/** 清空文本行。 */
void DecodeText_Clear(void);

/** 追加一个字符;'\n'/'\r' 表示换行(清空当前行)。 */
void DecodeText_PutChar(char ch);

/** 追加 "<xy>" 形式的提示,例如解码器状态。 */
void DecodeText_PutSign(const char *s);

/**
 * @brief 取一份文本行快照。
 *
 * @param dst      目标缓冲,允许为 NULL(此时只返回长度)。
 * @param dst_size 目标缓冲大小,函数保证以 '\0' 结尾。
 * @return 实际写入的字符数(不含结尾 '\0')。
 */
size_t DecodeText_Get(char *dst, size_t dst_size);

#ifdef __cplusplus
}
#endif

#endif /* DECODE_TEXT_H */
