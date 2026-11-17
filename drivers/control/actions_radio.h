/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/** @file actions_radio.h  (自动生成:ui_driver 拆分后的 drivers/control/actions_radio.c 对外接口) */
#ifndef MODULE_ACTIONS_RADIO_H
#define MODULE_ACTIONS_RADIO_H

void UiAction_CopyVfoAB();
void UiAction_ToggleVfoAB();
/** 控制层 API:CAT 等非界面调用方使用。 */
void Control_ToggleVfoAB(void);
void UiAction_ChangeFrequencyToNextKhz();
/** PC13 短按:SDR ↔ CB 模式切换。 */
void UiAction_ToggleAppMode();
void UiAction_ChangeDemodMode();
void UiAction_ChangeDemodModeToAlternativeMode();
void UiAction_ChangePowerLevel();
void UiAction_ChangeAudioSource();
void UiAction_ChangeBandDownOrUp();
void UiAction_ChangeBandUpOrDown();
void UiAction_ChangeDigitalMode();
void UiAction_ChangeDynamicTuning();
void UiAction_ChangeTuningStepDownOrUp();
void UiAction_ChangeTuningStepUpOrDown();
void UiAction_ToggleTxDisable();
void UiAction_ToggleVfoMem();
void UiAction_ToggleTuneMode();
void UiAction_ToggleTxRx();
void UiAction_ToggleSplitModeOrToggleMemMode();
void UiAction_BandMinusHold();
/** CB:BND 长按连跳信道的周期任务,每 10 ms 调用一次。 */
void UiAction_CbBandRepeatTick();
void UiAction_BandPlusHold();
void UiAction_PowerHold();
void UiAction_StepMinusHold();
void UiAction_StepPlusHold();

#endif /* MODULE_ACTIONS_RADIO_H */
