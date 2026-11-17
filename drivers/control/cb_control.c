/**
 * @file cb_control.c
 * @brief CB 切信道 / 切制式。见 cb_control.h。
 */

#include "cb_control.h"

#include "uhsdr_board.h"
#include "radio_state.h"
#include "control_band.h"
#include "control_mode.h"

#define REPEAT_SLOW_TICKS   10      /* 10 ms × 10 = 100 ms / 信道 */
#define REPEAT_FAST_TICKS   4       /* 40 ms / 信道 */
#define REPEAT_SLOW_COUNT   15      /* 慢速段的步数,约 1.5 s */

/** 进入 CB 时暂存的 SDR 状态。 */
static struct
{
    bool     valid;
    uint32_t freq;
    uint8_t  mode;
    bool     split;
} sdr;

/** SwapIn 期间暂存的 CB 状态。 */
static struct
{
    bool             swapped;
    uint32_t         freq;
    uint8_t          mode;
    const BandInfo*  band;
} cb_hold;

static int8_t   repeat_dir;
static uint8_t  repeat_wait;
static uint8_t  repeat_steps;

static bool CbControl_CanChange(void)
{
    return g_app_mode == APP_MODE_CB
            && ts.txrx_mode == TRX_MODE_RX
            && !ts.tune
            && !ts.frequency_lock;
}

/**
 * 把 cb 里当前寄存器的信道/模式下发给收发信机:频率、解调模式(需要时先纠正为该信道许可的模式)、功率。
 * @param boot true = 开机阶段:只改 ts.dmod_mode,不调 UiDriver_SetDemodMode(编解码器此时还没起来,
 *             开机流程随后会按 ts.dmod_mode 统一设置),也不下发功率(频段确定后会自动下发)。
 */
static void CbControl_Apply(bool boot)
{
    const uint8_t reg = cb.reg_b ? CB_REG_B : CB_REG_A;
    const cb_region_t region = (cb_region_t)cb.region;
    const uint8_t ch = cb.channel[reg];

    const uint32_t hz = CbBand_ChannelToHz(region, ch);
    if (hz == 0)
    {
        return;
    }

    uint8_t mode = cb.dmod_mode[reg];
    if (!CbBand_DemodAllowed(region, ch, mode))
    {
        mode = CbBand_NextDemod(region, ch, mode);     /* 不许可时落到该信道的下一个合法类别 */
        cb.dmod_mode[reg] = mode;
    }

    df.tune_new = hz;
    ts.lcd_activity = true;

    if (boot)
    {
        ts.dmod_mode = mode;
        return;
    }
    if (ts.dmod_mode != mode)
    {
        UiDriver_SetDemodMode(mode);
    }
    /* 功率上限随信道、模式变化,重新下发 */
    UiDriver_HandlePowerLevelChange(ts.band_effective, ts.power_level);
}

static void CbControl_ApplyActive(void)
{
    CbControl_Apply(false);
}

bool CbControl_SetChannel(uint8_t ch)
{
    if (!CbControl_CanChange())
    {
        return false;
    }
    if (ch < 1 || ch > CbBand_ChannelCount((cb_region_t)cb.region))
    {
        return false;
    }
    cb.channel[cb.reg_b ? CB_REG_B : CB_REG_A] = ch;
    CbControl_ApplyActive();
    return true;
}

bool CbControl_StepChannel(int32_t delta)
{
    const int32_t count = CbBand_ChannelCount((cb_region_t)cb.region);
    if (count <= 0 || delta == 0 || !CbControl_CanChange())
    {
        return false;
    }
    const int32_t cur = cb.channel[cb.reg_b ? CB_REG_B : CB_REG_A];
    const int32_t idx = ((cur - 1 + delta) % count + count) % count;    /* 0..count-1,负数也正确回绕 */
    return CbControl_SetChannel((uint8_t)(idx + 1));
}

bool CbControl_StepRegion(int8_t dir)
{
    if (!CbControl_CanChange())
    {
        return false;
    }
    int32_t r = (int32_t)cb.region + (dir < 0 ? -1 : 1);
    if (r < 0)
    {
        r = CB_REGION_COUNT - 1;
    }
    else if (r >= CB_REGION_COUNT)
    {
        r = 0;
    }
    cb.region = (uint8_t)r;
    CbState_Sanitize();     /* 信道超出新制式范围则复位,模式纠正为许可的,清掉越界收藏位 */
    CbControl_ApplyActive();
    return true;
}

void CbControl_RepeatStart(int8_t dir)
{
    repeat_dir = dir < 0 ? -1 : 1;
    repeat_wait = 0;
    repeat_steps = 0;
    (void)CbControl_StepChannel(repeat_dir);    /* 长按一到就先跳一格,不用等第一个间隔 */
}

void CbControl_RepeatStop(void)
{
    repeat_dir = 0;
}

bool CbControl_RepeatActive(void)
{
    return repeat_dir != 0;
}

void CbControl_RepeatTick(void)
{
    if (repeat_dir == 0)
    {
        return;
    }
    if (!CbControl_CanChange())
    {
        repeat_dir = 0;     /* 切到 SDR、开始发射等都立即停 */
        return;
    }
    const uint8_t interval = (repeat_steps < REPEAT_SLOW_COUNT) ? REPEAT_SLOW_TICKS : REPEAT_FAST_TICKS;
    if (++repeat_wait >= interval)
    {
        repeat_wait = 0;
        (void)CbControl_StepChannel(repeat_dir);
        if (repeat_steps < 255)
        {
            repeat_steps++;
        }
    }
}

/* ---------------------------------------------------------------- 模式切换 */

bool CbControl_ToggleAppMode(void)
{
    if (ts.txrx_mode != TRX_MODE_RX || ts.tune || ts.menu_mode)
    {
        return false;
    }

    CbControl_RepeatStop();
    CbControl_PttSet(false);    /* 软件 PTT 标志不能带进 SDR */

    if (g_app_mode == APP_MODE_SDR)
    {
        sdr.valid = true;
        sdr.freq = df.tune_new;
        sdr.mode = ts.dmod_mode;
        sdr.split = is_splitmode();
        if (sdr.split)
        {
            Control_SetSplit(false);    /* CB 没有异频;发射频率必须就是信道频率 */
        }
        g_app_mode = APP_MODE_CB;
        CbState_Sanitize();
        CbControl_Apply(false);
    }
    else
    {
        g_app_mode = APP_MODE_SDR;
        if (sdr.valid)
        {
            df.tune_new = sdr.freq;
            if (ts.dmod_mode != sdr.mode)
            {
                UiDriver_SetDemodMode(sdr.mode);
            }
            if (sdr.split)
            {
                Control_SetSplit(true);
            }
        }
        /* ts.band_effective 还停在 CB 时的 Gen(27 MHz 不在业余波段),按它下发会把 SDR 功率压成带外的 5 mW;按恢复后的频率取波段 */
        UiDriver_HandlePowerLevelChange(RadioManagement_GetBand(df.tune_new), ts.power_level);
    }
    ts.lcd_activity = true;
    return true;
}

void CbControl_BootRestore(void)
{
    if (g_app_mode != APP_MODE_CB)
    {
        return;
    }
    sdr.valid = true;
    sdr.freq = df.tune_new;
    sdr.mode = ts.dmod_mode;
    sdr.split = false;      /* 开机时 SPLIT 总是关的 */
    CbState_Sanitize();
    CbControl_Apply(true);
}

void CbControl_SdrStateSwapIn(void)
{
    if (g_app_mode != APP_MODE_CB || !sdr.valid || cb_hold.swapped)
    {
        return;
    }
    cb_hold.swapped = true;
    cb_hold.freq = df.tune_new;
    cb_hold.mode = ts.dmod_mode;
    cb_hold.band = ts.band;

    df.tune_new = sdr.freq;
    ts.dmod_mode = sdr.mode;
    ts.band = RadioManagement_GetClosestBand(sdr.freq);
}

void CbControl_SdrStateSwapOut(void)
{
    if (!cb_hold.swapped)
    {
        return;
    }
    df.tune_new = cb_hold.freq;
    ts.dmod_mode = cb_hold.mode;
    ts.band = cb_hold.band;
    cb_hold.swapped = false;
}

bool CbControl_TxAllowed(void)
{
    if (g_app_mode != APP_MODE_CB)
    {
        return true;
    }
    const cb_region_t region = (cb_region_t)cb.region;
    const uint8_t ch = CbState_ActiveChannel();
    return df.tune_new == CbBand_ChannelToHz(region, ch)
            && CbBand_DemodAllowed(region, ch, ts.dmod_mode);
}

/* ---------------------------------------------------------------- F5 PTT */

static bool soft_ptt;

bool CbControl_SoftPttActive(void)
{
    return soft_ptt;
}

void CbControl_PttSet(bool on)
{
    if (on)
    {
        if (soft_ptt || g_app_mode != APP_MODE_CB || ts.txrx_mode != TRX_MODE_RX
                || ts.tune || ts.menu_mode || RadioManagement_IsTxDisabled()
                || !CbControl_TxAllowed())
        {
            return;
        }
        CbControl_RepeatStop();
        soft_ptt = true;
        RadioManagement_Request_TxOn();
    }
    else if (soft_ptt)
    {
        soft_ptt = false;               /* 先清标志,否则 HandlePttOnOff 不处理停止请求 */
        RadioManagement_Request_TxOff();
    }
}

/* ---------------------------------------------------------------- F 键 */

void CbControl_ToggleFavorite(void)
{
    const uint8_t ch = CbState_ActiveChannel();
    CbState_SetFavorite(ch, !CbState_IsFavorite(ch));
    ts.lcd_activity = true;
}

void CbControl_ToggleRegister(void)
{
    if (!CbControl_CanChange())
    {
        return;
    }
    cb.reg_b = cb.reg_b ? CB_REG_A : CB_REG_B;
    CbControl_ApplyActive();
}

void CbControl_CopyRegister(void)
{
    const uint8_t from = cb.reg_b ? CB_REG_B : CB_REG_A;
    const uint8_t to = (from == CB_REG_A) ? CB_REG_B : CB_REG_A;
    cb.channel[to] = cb.channel[from];
    cb.dmod_mode[to] = cb.dmod_mode[from];
    ts.lcd_activity = true;
}
