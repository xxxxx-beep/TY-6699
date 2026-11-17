/**
 * @file cb_band.h
 * @brief CB 27 MHz 信道表:信道号 ↔ 频率,以及每个信道允许的调制方式。
 *
 * 数据来源与口径见 docs/cb-27mhz-bandplan.md。纯数据层:不碰 ts / df,
 * 不依赖界面,发射许可以后由 CB 控制层按这里的结果判断(而不是全局
 * FLAGS1_TX_OUTSIDE_BANDS)。
 *
 * 制式:CEPT、FCC、DE 80、PL、UK 27/81,每个制式一张完整频率表。
 */

#ifndef CB_BAND_H
#define CB_BAND_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** CB 制式。新增制式时加在 CB_REGION_COUNT 之前,不要改已有数值(以后可能存配置)。 */
typedef enum
{
    CB_REGION_CEPT = 0,     /**< 欧洲 CEPT 40 信道 */
    CB_REGION_FCC  = 1,     /**< 美国 FCC 40 信道(不允许 FM) */
    CB_REGION_DE   = 2,     /**< 德国 DE 80:1–40 同 CEPT,41–80 仅 FM */
    CB_REGION_PL   = 3,     /**< 波兰 PL 40:比 CEPT 低 5 kHz */
    CB_REGION_UK   = 4,     /**< 英国 27/81 段,仅 FM(UK 的 CEPT 段请选 CB_REGION_CEPT) */
    CB_REGION_COUNT
} cb_region_t;

/** 调制方式许可位。SSB 同时包含 USB 与 LSB。 */
enum
{
    CB_MOD_AM  = 0x01,
    CB_MOD_FM  = 0x02,
    CB_MOD_SSB = 0x04,
};

/** 该制式的信道总数(信道号 1..N)。非法制式返回 0。 */
uint8_t CbBand_ChannelCount(cb_region_t region);

/** 制式显示名,如 "CEPT 40"。非法制式返回 "?"。 */
const char* CbBand_RegionName(cb_region_t region);

/** 信道号 → 频率(Hz)。信道不存在返回 0。 */
uint32_t CbBand_ChannelToHz(cb_region_t region, uint8_t ch);

/** 频率(Hz,须与信道中心完全一致)→ 信道号。不是信道频率返回 0。 */
uint8_t CbBand_HzToChannel(cb_region_t region, uint32_t hz);

/** 信道允许的调制方式(CB_MOD_* 位或)。信道不存在返回 0。 */
uint8_t CbBand_ModeMask(cb_region_t region, uint8_t ch);

/**
 * 解调模式(DEMOD_*,见 uhsdr_board.h)在该信道是否允许。
 * AM/FM/USB/LSB 按 CbBand_ModeMask 判断;SAM、CW、DIGI 等非 CB 调制一律 false。
 */
bool CbBand_DemodAllowed(cb_region_t region, uint8_t ch, uint8_t dmod_mode);

/**
 * G1(模式键)用的模式循环。CB 的合法调制只有三类:FM、AM、SSB,循环顺序固定为 FM → AM → SSB,
 * 该信道不被许可的类别直接跳过(例如 FCC 只有 AM → SSB,UK 27/81 只有 FM)。
 * SSB 在循环里算一项,进入时默认 USB;USB/LSB 之间用"备选"切换(对应 SDR 里 G1 长按)。
 */

/** 该信道允许的模式类别个数(0..3),out 里依次放 FM/AM/USB(SSB 用 USB 代表),out 至少 3 个。 */
uint8_t CbBand_ModeList(cb_region_t region, uint8_t ch, uint8_t out[3]);

/** G1 短按:当前模式 current 的下一个合法类别。当前模式不在列表里则返回列表第一项;无合法模式返回 current。 */
uint8_t CbBand_NextDemod(cb_region_t region, uint8_t ch, uint8_t current);

/** G1 长按:SSB 下 USB↔LSB;其他模式或该信道不许 SSB 时原样返回 current。 */
uint8_t CbBand_AlternateDemod(cb_region_t region, uint8_t ch, uint8_t current);

/**
 * 法规允许的最大发射功率(mW),按制式/信道/解调模式。AM、FM 为载波功率,SSB 为 PEP,
 * 口径见 docs/cb-27mhz-bandplan.md §4(各制式目前数值相同:AM/FM 4 W,SSB 12 W)。
 * 该信道不许可此模式(或信道无效)返回 0,调用方必须当作"不许发射",不能当作"满功率"。
 */
uint32_t CbBand_MaxPowerMw(cb_region_t region, uint8_t ch, uint8_t dmod_mode);

#ifdef __cplusplus
}
#endif

#endif /* CB_BAND_H */
