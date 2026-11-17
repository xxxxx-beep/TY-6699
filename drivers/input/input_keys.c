/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file input_keys.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "input_keys.h"
#include "actions_dsp.h"
#include "actions_keyer.h"
#include "actions_menu.h"
#include "actions_radio.h"
#include "input_encoders.h"
#include "decode_text.h"
#include "cb_control.h"

bool UiDriver_ProcessKeyActions(const keyaction_list_descr_t* kld);
bool UiDriver_IsButtonPressed(ulong button_num);
void UiDriver_KeyboardProcessOldClicks();
void UiDriver_HandleKeyboard();
void UiDriver_HandleUSB_Keyboard();

#define KEYACTION_NOP    (NULL)				// 按下按键对应的该操作被视为已执行,但实际为空操作

#define KEYACTION_PASS ((void(*)())-1)		// 按下按键对应的该操作被视为不存在,即不上报按键事件已被处理

bool UiDriver_ProcessKeyActions(const keyaction_list_descr_t* kld)
{
	bool retval = false;
	if (kld != NULL)
	{
		for (uint32_t idx = 0; idx < kld->size; idx++)
		{
			if (kld->actions[idx].key_code == ks.button_id)
			{
				void (*func_ptr)() =  ks.press_hold == true ? kld->actions[idx].hold_func:kld->actions[idx].press_func;
				if (func_ptr != KEYACTION_NOP && func_ptr != KEYACTION_PASS)
				{
					(*func_ptr)();
				}
				retval = func_ptr != KEYACTION_PASS;
				break;
			}
		}
	}

	return retval;
}

bool UiDriver_IsButtonPressed(ulong button_num)
{
	// FIXME: 这段代码很脆弱,因为它依赖于在短时间(ms 级)内被多次调用。
	// 由于会定期查询按键矩阵,这种方式是可行的。
	return Keypad_IsKeyPressed(button_num);
}

void UiDriver_KeyboardProcessOldClicks()
{
    static uchar press_hold_release_delay = 0;

    Keypad_Scan(); // 更新所有按键状态

    // 状态机 - 处理旧的单击
    if(ks.button_processed == false)
    {
        /*
         * 正在跟踪的按钮(含长按期间)每轮都清它的"按下沿"标记。
         * 沿是按下约 3 ms 后才由 ISR 消抖置位的,晚于状态机首次看到按下,
         * 只在首次检测时清一次会漏掉它,松开后被补成第二次单击。
         */
        if(ks.button_pressed)
        {
            Keypad_ButtonLatchConsume((uint32_t)ks.button_id);
        }

        // 状态机 - 单击或释放(去抖滤波)
        if(ks.button_pressed == false)
        {
            bool seen_now = false;

            // 扫描逻辑按键输入(硬件按键扫描的结果),
            // 该算法优先选择编号最小的被按下按键
            for(int i = 0; i < BUTTON_NUM; i++)
            {
                if(UiDriver_IsButtonPressed(i))
                {
                    // 将状态更改为已单击
                    ks.button_id      = i;
                    ks.button_pressed = true;
                    ks.button_released    = 0;
                    ks.button_just_pressed    = 0;
                    ks.debounce_time  = 0;
                    ks.debounce_check_complete    = 0;
                    ks.press_hold         = 0;
                    seen_now = true;
                    Keypad_ButtonLatchConsume((uint32_t)i);
                    //printf("button_pressed %02x\n\r",ks.button_id);
                    // 退出；每次仅处理一次点击
                    break;
                }
            }

            /*
             * 一次重绘能让主循环停上百毫秒,几十毫秒的短按可能整个落在两次采样之间:
             * 状态机看不到"按下",这次按键就丢了。这里用扫描层留下的"按下的边沿"
             * 补一次短按 —— 只补单击(长按需要持续按住,必然会被看到),不进消抖流程。
             * 还按着的按钮不算(它们会走正常路径),否则同一次按键会被认成两次。
             */
            if(seen_now == false)
            {
                const uint32_t latch = Keypad_ButtonLatch() & ~Keypad_ButtonStates();

                if(latch != 0u)
                {
                    for(int i = 0; i < BUTTON_NUM; i++)
                    {
                        if((latch & (1u << i)) != 0u)
                        {
                            ks.button_id      = i;
                            ks.button_pressed = false;
                            ks.button_released = 0;
                            ks.button_just_pressed = 0;
                            ks.press_hold     = 0;
                            ks.debounce_time  = 0;
                            ks.button_processed = 1;      // 直接当作一次完成的单击
                            Keypad_ButtonLatchConsume((uint32_t)i);
                            break;
                        }
                    }
                }
            }
        }
        else if((ks.debounce_time >= BUTTON_PRESS_DEBOUNCE) && (!ks.debounce_check_complete))
        {
            if(UiDriver_IsButtonPressed(ks.button_id))        // 按键仍被按下?
            {
                ks.button_just_pressed = 1; // 是!
                ks.debounce_check_complete = 1; // 指示去抖检查已完成
            }
            else
            {
                ks.button_pressed = false;          // 去抖未完成,按键已释放 - 取消检测
            }
        }
        else if((ks.debounce_time >= BUTTON_HOLD_TIME) && (!ks.press_hold))     // 按住(长按)处理
        {
            ks.button_processed = 1;                      // 指示按键已被处理
            ks.button_just_pressed = 0;                   // 清除此标志,使下面的释放不会被检测到
            ks.press_hold = 1;
            press_hold_release_delay = PRESS_HOLD_RELEASE_DELAY_TIME; // 为按住释放后设置一点延时
        }
        else if(ks.press_hold && (!UiDriver_IsButtonPressed(ks.button_id)))     // 曾经按住且现在按键已释放?
        {
            if(press_hold_release_delay)                  // 按住延时已到期?
            {
                press_hold_release_delay--;                 // 否 - 在取消"按住"模式之前继续倒计时
            }
            else                              // 按住模式的延时已到!
            {
                ks.button_pressed = 0;          // 复位并退出按住模式,以防使用多个按键时出现多余的按键按下
                ks.button_released = 0;
                ks.press_hold = 0;
                ks.button_just_pressed = 0;
            }
        }
        else if(!UiDriver_IsButtonPressed(ks.button_id) && (!ks.press_hold))        // 按键已释放且已完成去抖?
        {
            // 如果按键已被充分按住,则将状态从单击改为已释放,并置位处理标志
            ks.button_pressed     = 0;
            ks.button_released    = 1;
            ks.button_processed   = 1;
            ks.button_just_pressed = 0;
            //printf("button_released %02x\n\r",ks.button_id);
        }
        //
        // 处理按住调谐步进调整
        //
        if((ts.tune_step != STEP_PRESS_OFF) && (!ks.press_hold))     // 我们处于按住步进模式且按键已被释放?
        {
            ts.tune_step = STEP_PRESS_OFF;                        // 是,取消偏移
            df.selected_idx = ts.tune_step_idx_holder;            // 恢复先前的设置
            df.tuning_step    = tune_steps[df.selected_idx];
        }
    }
}

/**
 * CB 的 F5 = PTT:按住发射,松开接收。每 10 ms 调用一次(紧跟 KeyboardProcessOldClicks)。
 * 不走 press/hold 动作表:那两个动作要等松开或按满长按时间才触发,做不了"按住期间发射"。
 * 起发要等状态机消抖完成;松开用实时按键状态,不等状态机的长按释放延时。
 */
void UiDriver_CbPttTick()
{
	static bool armed = true;		// 松开过一次才允许再起发,避免被拒后按住期间反复重试

	if (g_app_mode != APP_MODE_CB)
	{
		CbControl_PttSet(false);
		armed = true;
		return;
	}

	if (UiDriver_IsButtonPressed(BUTTON_F5_PRESSED) == false)
	{
		CbControl_PttSet(false);
		armed = true;
	}
	else if (armed && ks.button_pressed && ks.button_id == BUTTON_F5_PRESSED && ks.debounce_check_complete)
	{
		armed = false;
		CbControl_PttSet(true);
	}
}

static const keyaction_descr_t keyactions_normal[] =
{		{ BUTTON_F1_PRESSED, 	UiAction_ToggleMenuMode, 					UiAction_SaveConfigurationToMemory },
		{ BUTTON_F2_PRESSED, 	UiAction_ChangeLowerMeterDownOrSnap, 		UiAction_ChangeLowerMeterUp },
		{ BUTTON_F3_PRESSED, 	UiAction_ToggleSplitModeOrToggleMemMode, 	UiAction_ToggleVfoMem },
		{ BUTTON_F4_PRESSED, 	UiAction_ToggleVfoAB, 						UiAction_CopyVfoAB },
		{ BUTTON_F5_PRESSED, 	UiAction_ToggleTuneMode,					UiAction_ToggleTxDisable },
		{ BUTTON_G1_PRESSED, 	UiAction_ChangeDemodMode,					UiAction_ChangeDemodModeToAlternativeMode },
		{ BUTTON_G2_PRESSED, 	UiAction_ChangeToNextDspMode,				UiAction_ToggleDspEnable },
		{ BUTTON_G3_PRESSED, 	UiAction_ChangePowerLevel,					KEYACTION_NOP },
		{ BUTTON_G4_PRESSED, 	UiAction_ChangeFilterBW,					UiAction_ChangeRxFilterOrFmToneBurst },
		{ BUTTON_M1_PRESSED, 	UiDriver_ChangeEncoderOneMode,				UiAction_ToggleKeyerMode },
		{ BUTTON_M2_PRESSED, 	UiDriver_ChangeEncoderTwoMode,				UiAction_ToggleNoiseblanker },
		{ BUTTON_M3_PRESSED, 	UiDriver_ChangeEncoderThreeMode,			UiAction_ChangeAudioSource },
		{ BUTTON_E4_SWITCH_PRESSED, UiDriver_E4HandleShortPress,			UiDriver_E4HandleLongPress },
		{ BUTTON_STEPP_PRESSED, UiAction_ChangeTuningStepUpOrDown,			UiAction_StepPlusHold },
		{ BUTTON_BNDM_PRESSED, 	UiAction_ChangeBandDownOrUp,				UiAction_BandMinusHold },
		{ BUTTON_BNDP_PRESSED,  UiAction_ChangeBandUpOrDown,				UiAction_BandPlusHold },
		{ BUTTON_PWR_PRESSED, UiAction_ToggleAppMode,						UiAction_PowerHold },
};

#define E4_MENU_LONG_PRESS  UiDriver_E4MenuBack


static const keyaction_descr_t keyactions_menu[] =
{
		{ BUTTON_E4_SWITCH_PRESSED, UiDriver_E4HandleShortPress,			E4_MENU_LONG_PRESS },
		{ BUTTON_F2_PRESSED, 	UiAction_MenuRenderPrevScreen, 		UiMenu_RenderFirstScreen },
		{ BUTTON_F3_PRESSED, 	UiAction_MenuRenderNextScreen, 		UiMenu_RenderLastScreen },
		{ BUTTON_F4_PRESSED, 	UiAction_MenuSetDefaultValue,				KEYACTION_NOP },
};

static const keyaction_descr_t keyactions_keyer[] =
{
		{ BUTTON_F2_PRESSED, 	UiAction_PlayKeyerBtn2, 		UiAction_RecordKeyerBtn2 },
		{ BUTTON_F3_PRESSED, 	UiAction_PlayKeyerBtn3, 		UiAction_RecordKeyerBtn3 },
		{ BUTTON_F4_PRESSED, 	KEYACTION_NOP, 		KEYACTION_NOP },
		{ BUTTON_F5_PRESSED, 	UiAction_ToggleTxRx,		UiAction_ToggleBufferedTXMode },
};

static const keyaction_list_descr_t key_sets[] =
{
		// 注意：此大小计算仅适用于真正的数组，不适用于指针！
		{ keyactions_normal, sizeof(keyactions_normal)/sizeof(*keyactions_normal) },
		{ keyactions_menu, sizeof(keyactions_menu)/sizeof(*keyactions_menu) },
		{ keyactions_keyer, sizeof(keyactions_keyer)/sizeof(*keyactions_keyer) },
};

void UiDriver_HandleKeyboard()
{
	if(ks.button_processed)
	{
		ts.lcd_activity = true;
		AudioManagement_KeyBeep();  // 若已启用则发出键盘提示音

		bool keyIsProcessed = false;
		if (ts.keyer_mode.active == true)
		{
			keyIsProcessed = UiDriver_ProcessKeyActions(&key_sets[2]);
		}
		if (keyIsProcessed == false && ts.menu_mode == true)
		{
			keyIsProcessed = UiDriver_ProcessKeyActions(&key_sets[1]);
		}
		if (keyIsProcessed == false)
		{
			keyIsProcessed = UiDriver_ProcessKeyActions(&key_sets[0]);
		}
		// 重置标志，允许检查其他按键
		ks.button_processed = 0;
		ks.debounce_time	= 0;
	}
}

#ifdef USE_USBHOST
extern USBH_HandleTypeDef hUsbHostHS;
#endif

void UiDriver_HandleUSB_Keyboard()
{
#ifdef USE_USBKEYBOARD
    if(USBH_HID_GetDeviceType(&hUsbHostHS) == HID_KEYBOARD)
    {
        HID_KEYBD_Info_TypeDef *k_pinfo = USBH_HID_GetKeybdInfo(&hUsbHostHS);

        const uint32_t kb_buffer_size = (sizeof(k_pinfo->keys)/sizeof(k_pinfo->keys[0]));
        static uint8_t keys_buffer[sizeof(k_pinfo->keys)/sizeof(k_pinfo->keys[0])] = { 0 };

        /*
         * 参见 -> https://www.usb.org/sites/default/files/documents/hid1_11.pdf 第 72 页。
         *
         * 数组字段中键码的顺序没有意义。顺序的判定
         * 由主机软件将上一次报告的内容与
         * 当前报告进行比较来完成。若一次报告中包含两个或更多按键，其顺序是
         * 不确定的。键盘可能会缓存那些原本会
         * 在单次报告中产生多个事件的事件。
         *
         * 因此，下方代码保留了键盘上一次的报告以便比较，
         * 并滤除多次按下的按键。日后这可用于
         * 判定长按或按住时的重复按键，例如：
         *
         * 若 F5 按住 2 秒，则开始录制 F1 按键……
         */
        if(k_pinfo != NULL)
        {
            /*
             * 下方代码的相关讨论见
             * -> https://github.com/df8oe/UHSDR/pull/1702
             */
            for( uint32_t idx = 0; idx < kb_buffer_size; idx++ )
            {
                bool is_exist_in_buffer = false;
                for( uint32_t i = 0; i < kb_buffer_size; i++ )
                {
                    /*
                     * 通过遍历本数组，在上一次的数组中查找相同符号。
                     */
                    if ( keys_buffer[i] == k_pinfo->keys[idx])
                    {
                        /*
                         * 若某符号同时出现在两个数组中，则意味着
                         * 它已被处理，需要忽略。
                         */
                        is_exist_in_buffer = true;
                        break;
                    }
                }
                if ( is_exist_in_buffer == true )
                {
                    /*
                     * 在上一次报告中找到了相同字符，
                     * 因此忽略本次
                     */
                    continue;
                }
                else
                {
                    switch(k_pinfo->keys[idx])
                    {
                    case KEY_ESCAPE:
                      DigiModes_TxBufferReset();
                      break;
                    case KEY_BACKSPACE:
                        DecodeText_Clear();
                      break;
                    case KEY_F1:
                      RadioManagement_Request_TxOn();
                      break;
                    case KEY_F2:
                      RadioManagement_Request_TxOff();
                      break;
                    case KEY_F5:
                        if (k_pinfo->lshift)
                        {
                            UiAction_RecordKeyerBtn1();
                        }
                        else
                        {
                            UiAction_PlayKeyerBtn1();
                        }
                        break;
                    case KEY_F6:
                        if (k_pinfo->lshift)
                        {
                            UiAction_RecordKeyerBtn2();
                        }
                        else
                        {
                            UiAction_PlayKeyerBtn2();
                        }
                        break;
                    case KEY_F7:
                        if (k_pinfo->lshift)
                        {
                            UiAction_RecordKeyerBtn3();
                        }
                        else
                        {
                            UiAction_PlayKeyerBtn3();
                        }
                        break;
                    case KEY_F8:
                        if (k_pinfo->lshift)
                        {
                            UiAction_ToggleBufferedTXMode();
                        }
                        else
                        {
                            UiAction_ToggleKeyerMode();
                        }
                      break;

                    }

                    uint8_t kbdChar = USBH_HID_GetASCIICode( k_pinfo, idx );
                    if (kbdChar != '\0')
                    {
                      // FIXME 似乎只能压入 Digi_buffer……
                      if (is_demod_rtty() || is_demod_psk() || ts.dmod_mode == DEMOD_CW)
                      {
                          DigiModes_TxBufferPutChar( kbdChar, KeyBoard );
                      }
                      else
                      {
                          DecodeText_PutChar( kbdChar );
                      }
                    }
                }
            }
            memcpy( keys_buffer, k_pinfo->keys, sizeof(k_pinfo->keys));
        }
    }
#endif // USE_USBKEYBOARD
}
