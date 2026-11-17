/**
 * @file cb_state.h
 * @brief CB 模式自己的运行状态,以及"当前处于 SDR 还是 CB"的模式选择。
 *
 * 与 SDR 的 ts / df / vfo 完全分开:CB 的信道、制式、静噪、功率等只存在这里,
 * 并且在非易失存储里占独立的一段地址(见 ui_configuration.h 的 EEPROM_CB_*),
 * 因此两种模式的配置互不覆盖,也可以单独恢复默认值。
 *
 * 不依赖界面层;持久化的读写在 drivers/ui/ui_configuration.c。
 */

#ifndef CB_STATE_H
#define CB_STATE_H

#include <stdbool.h>
#include <stdint.h>

#include "cb_band.h"

#ifdef __cplusplus
extern "C" {
#endif

/** 收发信机的两种平行模式。数值会被存档,不要改。 */
enum
{
    APP_MODE_SDR = 0,
    APP_MODE_CB  = 1,
    APP_MODE_COUNT
};

/** 当前模式(开机时由存档恢复,默认 SDR)。 */
extern uint8_t g_app_mode;

/** 信道寄存器 A / B,对应 SDR 的 VFO A / B。 */
enum { CB_REG_A = 0, CB_REG_B = 1, CB_REG_COUNT };

/** cb.flags 位。 */
enum
{
    CB_FLAG_ROGER      = 0x0001,    /**< 尾音 */
    CB_FLAG_DUAL_WATCH = 0x0002,    /**< 双守 A/B */
};
#define CB_FLAGS_MASK           (CB_FLAG_ROGER | CB_FLAG_DUAL_WATCH)

#define CB_SQUELCH_MAX          30      /**< 与界面 S 表段数一致;0 = 静噪关 */
#define CB_SQUELCH_DEFAULT      6
#define CB_AUDIO_GAIN_MAX       30
#define CB_AUDIO_GAIN_DEFAULT   15
#define CB_CLARIFIER_MAX_HZ     2000    /**< 微调 ±2 kHz */
#define CB_MAX_CHANNELS         80      /**< 所有制式中信道数的最大值 */
#define CB_FAV_WORDS            ((CB_MAX_CHANNELS + 15) / 16)

#define CB_CH_DEFAULT_A         19      /**< 公路信道 */
#define CB_CH_DEFAULT_B         9       /**< 紧急信道 */

/** CB 的持久化状态。字段类型与存档项一一对应,不要随意改宽度。 */
typedef struct
{
    uint8_t  region;                    /**< cb_region_t */
    uint8_t  reg_b;                     /**< 当前使用的寄存器:0 = A,1 = B */
    uint8_t  channel[CB_REG_COUNT];     /**< 每个寄存器的信道号 */
    uint8_t  dmod_mode[CB_REG_COUNT];   /**< 每个寄存器的解调模式(DEMOD_AM/FM/USB/LSB) */
    uint8_t  squelch;                   /**< 0..CB_SQUELCH_MAX */
    uint8_t  power_high;                /**< 0 = 低功率,1 = 高功率(不得超过制式上限) */
    uint8_t  audio_gain;                /**< 0..CB_AUDIO_GAIN_MAX */
    uint16_t flags;                     /**< CB_FLAG_* */
    int16_t  clarifier_hz;              /**< 接收微调 */
    uint16_t fav[CB_FAV_WORDS];         /**< 收藏位图:信道 n 对应第 (n-1) 位 */
} CbState;

extern CbState cb;

/** 把 cb 恢复为出厂默认值(不碰存档,也不碰 SDR 的任何状态)。 */
void CbState_SetDefaults(void);

/**
 * 载入存档后调用:把越界/互相矛盾的值纠正为合法值。
 * 例如制式非法、信道超出该制式范围、模式在该信道不被许可(FCC 的 FM、DE 41–80 的 AM)。
 */
void CbState_Sanitize(void);

/**
 * mcHF PA 在 27 MHz、FULL 时各调制的实测输出(峰值表 PEP,2026-11 射频管更换后实测)。
 * 目标功率低于它就在 FULL 的功率系数上按 sqrt(目标/实测) 缩小;不低于就直接发 FULL。
 * PA 或校准变了要重测,改这两个值。
 */
#define CB_PA_FULL_FM_MW        7000u
#define CB_PA_FULL_OTHER_MW     6000u   /* AM / SSB */
/** L 档功率(峰值表读数)。 */
#define CB_POWER_LOW_MW         1000u
/** 不许发射时给 PA 的功率(与带外发射的 5 mW 一致)。注意:0 在固件里表示 FULL,绝不能当"禁止"。 */
#define CB_POWER_BLOCKED_MW     5u

/**
 * 当前信道、模式、H/L 档下应设的发射功率(mW,峰值表基准)。0 = FULL(固件的"最大功率")。
 *  - H:取法规上限与 PA 的 FULL 输出中较小者;法规上限不低于 FULL 输出时返回 0(AM 的 4 W 是载波功率,
 *    按峰值折算为 4 倍;SSB 为 12 W PEP;这两种在本 PA 上都够不到,所以发 FULL)。
 *  - L:CB_POWER_LOW_MW。
 *  - 不许发射:CB_POWER_BLOCKED_MW。
 */
uint32_t CbPower_TargetMw(void);

/** 当前寄存器调制在 FULL 时的实测输出(mW),供功率系数换算。 */
uint32_t CbPower_FullMw(void);

/** 当前寄存器的信道号 / 模式。 */
static inline uint8_t CbState_ActiveChannel(void)  { return cb.channel[cb.reg_b ? CB_REG_B : CB_REG_A]; }
static inline uint8_t CbState_ActiveDemod(void)    { return cb.dmod_mode[cb.reg_b ? CB_REG_B : CB_REG_A]; }

bool CbState_IsFavorite(uint8_t ch);
void CbState_SetFavorite(uint8_t ch, bool on);

#ifdef __cplusplus
}
#endif

#endif /* CB_STATE_H */
