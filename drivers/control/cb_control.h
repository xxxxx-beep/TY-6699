/**
 * @file cb_control.h
 * @brief CB 模式的切信道 / 切制式动作,以及 BND 键长按时的连续跳信道。
 *
 * 只改状态并下发给收发信机(df.tune_new、解调模式、功率),不画任何东西。
 * 信道号按编号顺序走(不是按频率):CEPT 的 ch23/24/25 频率是倒置的,这是该编号本身的特点。
 */

#ifndef CB_CONTROL_H
#define CB_CONTROL_H

#include <stdbool.h>
#include <stdint.h>

#include "cb_state.h"

#ifdef __cplusplus
extern "C" {
#endif

/** 把当前寄存器切到指定信道。发射中/TUNE/锁频时不动,返回 false;信道无效也返回 false。 */
bool CbControl_SetChannel(uint8_t ch);

/**
 * 当前寄存器信道 += delta,在 1..信道数 内回绕(delta 可为负、可大于信道数)。
 * 发射中/TUNE/锁频时不动。返回是否真的换了信道。
 */
bool CbControl_StepChannel(int32_t delta);

/** 制式 += dir(回绕)。换制式后信道、模式按新制式纠正,并重新下发频率与功率。发射中不动。 */
bool CbControl_StepRegion(int8_t dir);

/**
 * SDR ↔ CB 模式切换(PC13 短按)。只在接收、非 TUNE、菜单关闭时执行。
 * 进入 CB 前暂存 SDR 的频率、解调模式和 SPLIT 状态,回到 SDR 时原样恢复;
 * CB 期间 SDR 的这些状态不会丢,也不会被 CB 的频率覆盖。返回是否切换了。
 */
bool CbControl_ToggleAppMode(void);

/** 开机后调用一次(配置已载入、界面启动之前):上次关机在 CB 就直接进入 CB。 */
void CbControl_BootRestore(void);

/**
 * 存档前后调用:CB 模式下 df/ts 里放的是 CB 的频率与模式,保存配置时必须写入 SDR 自己的值,
 * 否则下次进 SDR 会落在 27 MHz。SwapIn 把暂存的 SDR 值换回 df/ts,SwapOut 换回 CB 的。
 * 不在 CB 模式时两个函数都是空操作。
 */
void CbControl_SdrStateSwapIn(void);
void CbControl_SdrStateSwapOut(void);

/**
 * CB 模式下是否允许发射:当前频率必须正好是当前信道的频率,且当前解调模式被该制式/信道许可。
 * 不在 CB 模式时恒为 true(SDR 的发射许可不受影响)。
 */
bool CbControl_TxAllowed(void);

/** F3:收藏/取消收藏当前信道。F4:切信道寄存器 A/B。F4 长按:把当前信道复制到另一个寄存器。 */
void CbControl_ToggleFavorite(void);
void CbControl_ToggleRegister(void);
void CbControl_CopyRegister(void);

/**
 * F5 软件 PTT(按住发射,松开接收)。on=true:CB、接收、菜单关闭、信道/调制许可发射、未被禁用时
 * 发出发射请求并置位软件 PTT 标志,否则忽略;on=false:清标志并请求回到接收(标志没置位时无操作)。
 * 标志置位期间 RadioManagement_HandlePttOnOff() 不会因为硬件 PTT 线没按下而自动回 RX(和 CAT PTT 一样)。
 */
void CbControl_PttSet(bool on);
bool CbControl_SoftPttActive(void);

/** 长按 BND 键:开始按 dir(±1)连续跳信道。 */
void CbControl_RepeatStart(int8_t dir);
void CbControl_RepeatStop(void);
bool CbControl_RepeatActive(void);
/** 每 10 ms 调用一次。先慢后快:前 1.5 s 约 10 信道/秒,之后约 25 信道/秒。 */
void CbControl_RepeatTick(void);

#ifdef __cplusplus
}
#endif

#endif /* CB_CONTROL_H */
