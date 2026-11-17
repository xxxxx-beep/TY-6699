/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file actions_keyer.c  (自动生成:由 ui_driver.c 按功能拆分,逐字搬运;改动见 git 历史) */

#include "ui_driver_internal.h"
#include "actions_keyer.h"
#include "decode_text.h"

static void UiAction_PlayKeyerBtnN(int8_t n);
void UiAction_PlayKeyerBtn1();
void UiAction_PlayKeyerBtn2();
void UiAction_PlayKeyerBtn3();
static void UiAction_RecordKeyerBtnN(int8_t n);
void UiAction_RecordKeyerBtn1();
void UiAction_RecordKeyerBtn2();
void UiAction_RecordKeyerBtn3();
void UiAction_ToggleBufferedTXMode();
void UiAction_ToggleKeyerMode();

static void UiAction_PlayKeyerBtnN(int8_t n)
{
	uint8_t* pmacro;
	uint16_t c = 0;

	if (ts.keyer_mode.button_recording == KEYER_BUTTON_NONE)
	{
		pmacro = ( uint8_t* )ts.keyer_mode.macro[n];
		if (*pmacro != '\0') // 若存在宏
		{
			while (*pmacro != '\0')
			{
				DigiModes_TxBufferPutChar( *pmacro++, UI );
			}
			if (ts.buffered_tx)
			{
			    DigiModes_TxBufferPutChar( 0x04, UI );
			    // 我们在缓冲区放入一个 EOT，告知相应的消费方
			    // 在发送此之前的所有字符后返回接收
			}

			if ((ts.dmod_mode == DEMOD_CW
			        && ts.cw_keyer_mode != CW_KEYER_MODE_STRAIGHT)
			        || is_demod_psk()
			        || is_demod_rtty())
			{
				RadioManagement_Request_TxOn();
			}
		}
		DecodeText_PutChar('>');
	}
	else if (ts.keyer_mode.button_recording == n)
	{
		ts.cw_text_entry = false; // FIXME 看起来可以移除 cw_text_entry
		pmacro = (uint8_t *)ts.keyer_mode.macro[n];
		c = 0;
		/*
		 * 算是个小技巧。若第一个条件为假则不会检查第二个条件，
		 * 因此它将指针保留在数组中最后一个可用元素处，
		 * 以便在那里放入终止符
		 */
		while (( ++c <= KEYER_MACRO_LEN - 1 ) && DigiModes_TxBufferRemove( pmacro, UI ))
		{
		    pmacro++;
		}
		*pmacro = '\0';

		// 去除行末的空格
		while(( pmacro != ts.keyer_mode.macro[n] ) && *--pmacro == ' ' )
		{
			*pmacro = '\0';
		}

		DecodeText_PutChar('<');
		ts.keyer_mode.button_recording = KEYER_BUTTON_NONE;

		// 恢复数字缓冲区先前的消费方
		// 由于 UI 优先级更高，我们可以确定
		// 它不会因切换模式而改变
		DigiModes_Restore_BufferConsumer();
	}
}

void UiAction_PlayKeyerBtn1()
{
	UiAction_PlayKeyerBtnN(KEYER_BUTTON_1);
}

void UiAction_PlayKeyerBtn2()
{
	UiAction_PlayKeyerBtnN(KEYER_BUTTON_2);
}

void UiAction_PlayKeyerBtn3()
{
	UiAction_PlayKeyerBtnN(KEYER_BUTTON_3);
}

static void UiAction_RecordKeyerBtnN(int8_t n)
{
	if (ts.keyer_mode.button_recording == KEYER_BUTTON_NONE
	        && ts.txrx_mode == TRX_MODE_RX
	        && !ts.cw_text_entry
	        && ( ts.dmod_mode == DEMOD_CW
	        || is_demod_psk()
	        || is_demod_rtty()))
	{
		ts.cw_text_entry = true; // FIXME 日后可移除

		ts.keyer_mode.button_recording = n;
		DigiModes_Set_BufferConsumer( UI );
		DigiModes_TxBufferReset();
		DecodeText_PutChar(':');
	}
}

void UiAction_RecordKeyerBtn1()
{
	UiAction_RecordKeyerBtnN(KEYER_BUTTON_1);
}

void UiAction_RecordKeyerBtn2()
{
	UiAction_RecordKeyerBtnN(KEYER_BUTTON_2);
}

void UiAction_RecordKeyerBtn3()
{
	UiAction_RecordKeyerBtnN(KEYER_BUTTON_3);
}

void UiAction_ToggleBufferedTXMode()
{
	ts.buffered_tx = ! ts.buffered_tx;
}

void UiAction_ToggleKeyerMode()
{
	ts.keyer_mode.active = !ts.keyer_mode.active;
}
