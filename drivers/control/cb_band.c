/**
 * @file cb_band.c
 * @brief CB 27 MHz 信道表实现。数据以 docs/cb-27mhz-bandplan.md §3 为准。
 *
 * 每个制式一张完整的信道→频率表(不做"CEPT 减 5 kHz"之类的推导),表可以直接对照文档
 * 逐行核对。一个制式由若干"信道段"组成,每段是一组连续编号的信道、指向表中对应位置的
 * 指针和该段的调制许可;DE 80 的 1–40 与 41–80 许可不同,所以分两段。
 *
 * 英国:27/81 段是本文件的 CB_REGION_UK;UK 的 CEPT 段频率与 CEPT 完全相同
 * (AM/FM/SSB 都允许),直接选 CB_REGION_CEPT 即可。
 */

#include "cb_band.h"

#include "uhsdr_board.h"    /* DEMOD_* */

typedef struct
{
    uint8_t         first_ch;   /**< 本段第一个信道号 */
    uint8_t         count;      /**< 本段信道数 */
    const uint32_t* hz;         /**< hz[i] = 第 first_ch+i 号信道的频率(Hz) */
    uint8_t         modes;      /**< CB_MOD_* 位或 */
} cb_segment_t;

typedef struct
{
    const char*         name;
    const cb_segment_t* seg;
    uint8_t             seg_count;
    uint8_t             ch_count;   /**< 信道总数,等于各段 count 之和 */
} cb_region_def_t;

/* CEPT:ch1..40。45 个 10 kHz 槽位跳过 5 个 ISM/遥控频点,最后三个编号倒置(ch23 = 27.255)。 */
static const uint32_t kCeptHz[40] =
{
    26965000, 26975000, 26985000, 27005000, 27015000,   /*  1.. 5 */
    27025000, 27035000, 27055000, 27065000, 27075000,   /*  6..10 */
    27085000, 27105000, 27115000, 27125000, 27135000,   /* 11..15 */
    27155000, 27165000, 27175000, 27185000, 27205000,   /* 16..20 */
    27215000, 27225000, 27255000, 27235000, 27245000,   /* 21..25 */
    27265000, 27275000, 27285000, 27295000, 27305000,   /* 26..30 */
    27315000, 27325000, 27335000, 27345000, 27355000,   /* 31..35 */
    27365000, 27375000, 27385000, 27395000, 27405000,   /* 36..40 */
};

/* FCC:与 CEPT 同频(同样的编号规则),单独一张表。 */
static const uint32_t kFccHz[40] =
{
    26965000, 26975000, 26985000, 27005000, 27015000,   /*  1.. 5 */
    27025000, 27035000, 27055000, 27065000, 27075000,   /*  6..10 */
    27085000, 27105000, 27115000, 27125000, 27135000,   /* 11..15 */
    27155000, 27165000, 27175000, 27185000, 27205000,   /* 16..20 */
    27215000, 27225000, 27255000, 27235000, 27245000,   /* 21..25 */
    27265000, 27275000, 27285000, 27295000, 27305000,   /* 26..30 */
    27315000, 27325000, 27335000, 27345000, 27355000,   /* 31..35 */
    27365000, 27375000, 27385000, 27395000, 27405000,   /* 36..40 */
};

/* DE 80:1–40 与 CEPT 相同,41–80 为 26.565–26.955 MHz,10 kHz 连续。 */
static const uint32_t kDeHz[80] =
{
    26965000, 26975000, 26985000, 27005000, 27015000,   /*  1.. 5 */
    27025000, 27035000, 27055000, 27065000, 27075000,   /*  6..10 */
    27085000, 27105000, 27115000, 27125000, 27135000,   /* 11..15 */
    27155000, 27165000, 27175000, 27185000, 27205000,   /* 16..20 */
    27215000, 27225000, 27255000, 27235000, 27245000,   /* 21..25 */
    27265000, 27275000, 27285000, 27295000, 27305000,   /* 26..30 */
    27315000, 27325000, 27335000, 27345000, 27355000,   /* 31..35 */
    27365000, 27375000, 27385000, 27395000, 27405000,   /* 36..40 */
    26565000, 26575000, 26585000, 26595000, 26605000,   /* 41..45 */
    26615000, 26625000, 26635000, 26645000, 26655000,   /* 46..50 */
    26665000, 26675000, 26685000, 26695000, 26705000,   /* 51..55 */
    26715000, 26725000, 26735000, 26745000, 26755000,   /* 56..60 */
    26765000, 26775000, 26785000, 26795000, 26805000,   /* 61..65 */
    26815000, 26825000, 26835000, 26845000, 26855000,   /* 66..70 */
    26865000, 26875000, 26885000, 26895000, 26905000,   /* 71..75 */
    26915000, 26925000, 26935000, 26945000, 26955000,   /* 76..80 */
};

/* PL:比 CEPT 低 5 kHz(俗称“零”信道)。 */
static const uint32_t kPlHz[40] =
{
    26960000, 26970000, 26980000, 27000000, 27010000,   /*  1.. 5 */
    27020000, 27030000, 27050000, 27060000, 27070000,   /*  6..10 */
    27080000, 27100000, 27110000, 27120000, 27130000,   /* 11..15 */
    27150000, 27160000, 27170000, 27180000, 27200000,   /* 16..20 */
    27210000, 27220000, 27250000, 27230000, 27240000,   /* 21..25 */
    27260000, 27270000, 27280000, 27290000, 27300000,   /* 26..30 */
    27310000, 27320000, 27330000, 27340000, 27350000,   /* 31..35 */
    27360000, 27370000, 27380000, 27390000, 27400000,   /* 36..40 */
};

/* UK 27/81:27.60125 MHz 起,10 kHz 连续,含 1.25 kHz 偏移(所以必须用 Hz 存)。 */
static const uint32_t kUkHz[40] =
{
    27601250, 27611250, 27621250, 27631250, 27641250,   /*  1.. 5 */
    27651250, 27661250, 27671250, 27681250, 27691250,   /*  6..10 */
    27701250, 27711250, 27721250, 27731250, 27741250,   /* 11..15 */
    27751250, 27761250, 27771250, 27781250, 27791250,   /* 16..20 */
    27801250, 27811250, 27821250, 27831250, 27841250,   /* 21..25 */
    27851250, 27861250, 27871250, 27881250, 27891250,   /* 26..30 */
    27901250, 27911250, 27921250, 27931250, 27941250,   /* 31..35 */
    27951250, 27961250, 27971250, 27981250, 27991250,   /* 36..40 */
};

#define MOD_ALL   (CB_MOD_AM | CB_MOD_FM | CB_MOD_SSB)

static const cb_segment_t kSegCept[] = { { 1, 40, kCeptHz, MOD_ALL } };
static const cb_segment_t kSegFcc[]  = { { 1, 40, kFccHz,  CB_MOD_AM | CB_MOD_SSB } };      /* 不允许 FM */
static const cb_segment_t kSegDe[]   =
{
    {  1, 40, kDeHz,      MOD_ALL },        /* 1–40:AM/FM/SSB */
    { 41, 40, kDeHz + 40, CB_MOD_FM },      /* 41–80:仅 FM */
};
static const cb_segment_t kSegPl[]   = { { 1, 40, kPlHz,   MOD_ALL } };
static const cb_segment_t kSegUk[]   = { { 1, 40, kUkHz,   CB_MOD_FM } };               /* 27/81 段仅 FM */

#define SEG_COUNT(a) ((uint8_t)(sizeof(a) / sizeof((a)[0])))

/* 下标必须与 cb_region_t 的数值一致。 */
static const cb_region_def_t kRegions[CB_REGION_COUNT] =
{
    [CB_REGION_CEPT] = { "CEPT 40",  kSegCept, SEG_COUNT(kSegCept), 40 },
    [CB_REGION_FCC]  = { "FCC 40",   kSegFcc,  SEG_COUNT(kSegFcc),  40 },
    [CB_REGION_DE]   = { "DE 80",    kSegDe,   SEG_COUNT(kSegDe),   80 },
    [CB_REGION_PL]   = { "PL 40",    kSegPl,   SEG_COUNT(kSegPl),   40 },
    [CB_REGION_UK]   = { "UK 27/81", kSegUk,   SEG_COUNT(kSegUk),   40 },
};

static const cb_segment_t* find_segment(cb_region_t region, uint8_t ch)
{
    if ((unsigned)region >= CB_REGION_COUNT)
    {
        return 0;
    }
    const cb_region_def_t* r = &kRegions[region];
    for (uint8_t i = 0; i < r->seg_count; i++)
    {
        const cb_segment_t* s = &r->seg[i];
        if (ch >= s->first_ch && (uint8_t)(ch - s->first_ch) < s->count)
        {
            return s;
        }
    }
    return 0;
}

uint8_t CbBand_ChannelCount(cb_region_t region)
{
    return ((unsigned)region < CB_REGION_COUNT) ? kRegions[region].ch_count : 0;
}

const char* CbBand_RegionName(cb_region_t region)
{
    return ((unsigned)region < CB_REGION_COUNT) ? kRegions[region].name : "?";
}

uint32_t CbBand_ChannelToHz(cb_region_t region, uint8_t ch)
{
    const cb_segment_t* s = find_segment(region, ch);
    return (s != 0) ? s->hz[ch - s->first_ch] : 0;
}

uint8_t CbBand_HzToChannel(cb_region_t region, uint32_t hz)
{
    if ((unsigned)region >= CB_REGION_COUNT)
    {
        return 0;
    }
    const cb_region_def_t* r = &kRegions[region];
    for (uint8_t i = 0; i < r->seg_count; i++)
    {
        const cb_segment_t* s = &r->seg[i];
        for (uint8_t k = 0; k < s->count; k++)
        {
            if (s->hz[k] == hz)
            {
                return (uint8_t)(s->first_ch + k);
            }
        }
    }
    return 0;
}

uint8_t CbBand_ModeMask(cb_region_t region, uint8_t ch)
{
    const cb_segment_t* s = find_segment(region, ch);
    return (s != 0) ? s->modes : 0;
}

bool CbBand_DemodAllowed(cb_region_t region, uint8_t ch, uint8_t dmod_mode)
{
    uint8_t need;
    switch (dmod_mode)
    {
    case DEMOD_AM:  need = CB_MOD_AM;  break;
    case DEMOD_FM:  need = CB_MOD_FM;  break;
    case DEMOD_USB:
    case DEMOD_LSB: need = CB_MOD_SSB; break;
    default:        return false;   /* SAM / CW / DIGI 不属于 CB 调制 */
    }
    return (CbBand_ModeMask(region, ch) & need) != 0;
}

/* 类别 → 代表性解调模式,顺序即 G1 的循环顺序。 */
static const uint8_t kFamilyDemod[3] = { DEMOD_FM, DEMOD_AM, DEMOD_USB };
static const uint8_t kFamilyMod[3]   = { CB_MOD_FM, CB_MOD_AM, CB_MOD_SSB };

static int family_of(uint8_t dmod_mode)
{
    switch (dmod_mode)
    {
    case DEMOD_FM:  return 0;
    case DEMOD_AM:  return 1;
    case DEMOD_USB:
    case DEMOD_LSB: return 2;
    default:        return -1;
    }
}

uint8_t CbBand_ModeList(cb_region_t region, uint8_t ch, uint8_t out[3])
{
    const uint8_t mask = CbBand_ModeMask(region, ch);
    uint8_t n = 0;
    for (int f = 0; f < 3; f++)
    {
        if (mask & kFamilyMod[f])
        {
            out[n++] = kFamilyDemod[f];
        }
    }
    return n;
}

uint8_t CbBand_NextDemod(cb_region_t region, uint8_t ch, uint8_t current)
{
    uint8_t list[3];
    const uint8_t n = CbBand_ModeList(region, ch, list);
    if (n == 0)
    {
        return current;
    }
    const int cur = family_of(current);
    /* 从当前类别的下一个开始找;当前类别不在列表里(cur 为 -1 或被禁)时,结果是列表第一项。 */
    for (int step = 1; step <= 3; step++)
    {
        const int f = (cur < 0) ? (step - 1) : ((cur + step) % 3);
        if (CbBand_ModeMask(region, ch) & kFamilyMod[f])
        {
            if (f == cur)
            {
                return current;     /* 绕了一圈只剩自己:保持原边带 */
            }
            return kFamilyDemod[f];
        }
    }
    return current;
}

uint8_t CbBand_AlternateDemod(cb_region_t region, uint8_t ch, uint8_t current)
{
    if ((current == DEMOD_USB || current == DEMOD_LSB) && (CbBand_ModeMask(region, ch) & CB_MOD_SSB))
    {
        return (current == DEMOD_USB) ? DEMOD_LSB : DEMOD_USB;
    }
    return current;
}

uint32_t CbBand_MaxPowerMw(cb_region_t region, uint8_t ch, uint8_t dmod_mode)
{
    if (!CbBand_DemodAllowed(region, ch, dmod_mode))
    {
        return 0;
    }
    /* 目前所有制式相同;以后某制式不同(如法国 AM 1 W)在这里按 region 分支。 */
    return (dmod_mode == DEMOD_USB || dmod_mode == DEMOD_LSB) ? 12000u : 4000u;
}
