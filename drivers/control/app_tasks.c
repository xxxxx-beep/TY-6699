/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file app_tasks.c
 * @brief 从 UiDriver_TaskHandler_HighPrioTasks() 搬出的核心高优先级任务。
 *
 * 这些任务原本定义在 drivers/ui/ui_driver.c,但内容与界面无关:
 *  - 音频降噪(AudioNr_HandleNoiseReduction)
 *  - PTT 收发切换(RadioManagement_HandlePttOnOff)
 * 现在由 PendSV 直接调用,界面不再参与中断路径。
 */
#include "app_tasks.h"

#include "uhsdr_board.h"
#include "audio_driver.h"
#include "audio_nr.h"
#include "radio_management.h"

void AppTasks_HighPrio(void)
{
    if (ads.af_disabled == 0)
    {
        // 仅当接收数据处理处于活动状态时,才处理这些音频事务
        const bool nb_active = (ts.dsp.active & DSP_NB_ENABLE) != 0 && ts.dsp.nb_setting > 0;
        const bool nr_active = (ts.dsp.active & DSP_NR_ENABLE) != 0;

        if ((nb_active || nr_active) && (ads.decimated_freq == 12000))
        {
            AudioNr_HandleNoiseReduction();
        }
    }

    if (RadioManagement_SwitchTxRx_Possible())
    {
        RadioManagement_HandlePttOnOff();
    }
}
