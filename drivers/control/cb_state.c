/**
 * @file cb_state.c
 * @brief CB 状态的默认值、合法性纠正与收藏位图。见 cb_state.h。
 */

#include "cb_state.h"

#include "uhsdr_board.h"    /* DEMOD_* */

uint8_t g_app_mode = APP_MODE_SDR;
CbState cb;

void CbState_SetDefaults(void)
{
    cb.region = CB_REGION_CEPT;
    cb.reg_b = CB_REG_A;
    cb.channel[CB_REG_A] = CB_CH_DEFAULT_A;
    cb.channel[CB_REG_B] = CB_CH_DEFAULT_B;
    cb.dmod_mode[CB_REG_A] = DEMOD_AM;
    cb.dmod_mode[CB_REG_B] = DEMOD_AM;
    cb.squelch = CB_SQUELCH_DEFAULT;
    cb.power_high = 0;
    cb.audio_gain = CB_AUDIO_GAIN_DEFAULT;
    cb.flags = 0;
    cb.clarifier_hz = 0;
    for (uint8_t i = 0; i < CB_FAV_WORDS; i++)
    {
        cb.fav[i] = 0;
    }
}

/** 在该信道找一个被许可的模式:先保留原模式,不行再按 AM、FM、USB、LSB 顺序找。 */
static uint8_t pick_allowed_demod(cb_region_t region, uint8_t ch, uint8_t wanted)
{
    static const uint8_t order[] = { DEMOD_AM, DEMOD_FM, DEMOD_USB, DEMOD_LSB };

    if (CbBand_DemodAllowed(region, ch, wanted))
    {
        return wanted;
    }
    for (uint8_t i = 0; i < sizeof(order); i++)
    {
        if (CbBand_DemodAllowed(region, ch, order[i]))
        {
            return order[i];
        }
    }
    return DEMOD_AM;    /* 信道本身无效时的兜底,调用方已保证信道有效,这里不会到达 */
}

void CbState_Sanitize(void)
{
    if (cb.region >= CB_REGION_COUNT)
    {
        cb.region = CB_REGION_CEPT;
    }
    const cb_region_t region = (cb_region_t)cb.region;
    const uint8_t count = CbBand_ChannelCount(region);

    for (uint8_t r = 0; r < CB_REG_COUNT; r++)
    {
        if (cb.channel[r] < 1 || cb.channel[r] > count)
        {
            cb.channel[r] = (r == CB_REG_A) ? CB_CH_DEFAULT_A : CB_CH_DEFAULT_B;
        }
        cb.dmod_mode[r] = pick_allowed_demod(region, cb.channel[r], cb.dmod_mode[r]);
    }

    cb.reg_b = cb.reg_b ? CB_REG_B : CB_REG_A;
    if (cb.squelch > CB_SQUELCH_MAX)
    {
        cb.squelch = CB_SQUELCH_DEFAULT;
    }
    cb.power_high = cb.power_high ? 1 : 0;
    if (cb.audio_gain > CB_AUDIO_GAIN_MAX)
    {
        cb.audio_gain = CB_AUDIO_GAIN_DEFAULT;
    }
    cb.flags &= CB_FLAGS_MASK;
    if (cb.clarifier_hz < -CB_CLARIFIER_MAX_HZ || cb.clarifier_hz > CB_CLARIFIER_MAX_HZ)
    {
        cb.clarifier_hz = 0;
    }
    /* 收藏位图里超出信道数的位直接清掉,换制式后不会残留指向不存在信道的收藏。 */
    for (uint8_t ch = (uint8_t)(count + 1); ch <= CB_MAX_CHANNELS; ch++)
    {
        cb.fav[(ch - 1) / 16] &= (uint16_t)~(1u << ((ch - 1) % 16));
    }
}

bool CbState_IsFavorite(uint8_t ch)
{
    if (ch < 1 || ch > CB_MAX_CHANNELS)
    {
        return false;
    }
    return (cb.fav[(ch - 1) / 16] >> ((ch - 1) % 16)) & 1u;
}

void CbState_SetFavorite(uint8_t ch, bool on)
{
    if (ch < 1 || ch > CB_MAX_CHANNELS)
    {
        return;
    }
    const uint16_t bit = (uint16_t)(1u << ((ch - 1) % 16));
    if (on)
    {
        cb.fav[(ch - 1) / 16] |= bit;
    }
    else
    {
        cb.fav[(ch - 1) / 16] &= (uint16_t)~bit;
    }
}

uint32_t CbPower_FullMw(void)
{
    return (CbState_ActiveDemod() == DEMOD_FM) ? CB_PA_FULL_FM_MW : CB_PA_FULL_OTHER_MW;
}

uint32_t CbPower_TargetMw(void)
{
    const uint8_t dmod = CbState_ActiveDemod();
    uint32_t cap = CbBand_MaxPowerMw((cb_region_t)cb.region, CbState_ActiveChannel(), dmod);
    if (cap == 0)
    {
        return CB_POWER_BLOCKED_MW;
    }
    if (dmod == DEMOD_AM)
    {
        cap *= 4u;      /* 法规写的是载波功率;峰值表读的是调制峰值,100% 调制时是载波的 4 倍 */
    }
    if (cb.power_high)
    {
        return (cap >= CbPower_FullMw()) ? 0u : cap;
    }
    return (cap < CB_POWER_LOW_MW) ? cap : CB_POWER_LOW_MW;
}
