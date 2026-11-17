/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file input_keys.h  (自动生成:ui_driver 拆分后的 drivers/input/input_keys.c 对外接口) */
#ifndef MODULE_INPUT_KEYS_H
#define MODULE_INPUT_KEYS_H
#include "uhsdr_types.h"

typedef struct
{
    uint32_t key_code;
    void (*press_func)(); // 检测到按键短按时执行
    void (*hold_func)();  // 检测到按键按住(长按)时执行
} keyaction_descr_t;

typedef struct
{
    const keyaction_descr_t* actions;
    int32_t size;
} keyaction_list_descr_t;


bool UiDriver_ProcessKeyActions(const keyaction_list_descr_t* kld);
bool UiDriver_IsButtonPressed(ulong button_num);
void UiDriver_KeyboardProcessOldClicks();
void UiDriver_HandleKeyboard();
void UiDriver_CbPttTick();
void UiDriver_HandleUSB_Keyboard();

#endif /* MODULE_INPUT_KEYS_H */
