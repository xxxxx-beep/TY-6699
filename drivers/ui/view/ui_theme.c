/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file ui_theme.c
 * @brief 视图层的通用控件构造与调色板。见 ui_theme.h。
 *
 * 开机画面也用这些构造函数
 * —— UI 打开时 BOOT 一定是开的。
 */

#include "ui_theme.h"


#include <string.h>

/* ---------------------------------------------------------------- 调色板 */

/*
 * 暗色:原来的配色,一个值没改。所有颜色已对齐到 RGB565 可精确表示的值。
 * 彩色实底上的字用屏幕底色(深色)。
 * 写成宏是因为 ui_pal 的初值也要用它(C 里全局变量不能拿另一个 const 对象初始化)。
 */
#define PAL_DARK_INIT                                                       \
{                                                                           \
    .bg           = 0x081018,   /* 565 (1,4,3)   */                         \
    .panel        = 0x102031,   /* 565 (2,8,6)   */                         \
    .raised       = 0x182C42,   /* 565 (3,11,8)  */                         \
    .line         = 0x293852,   /* 565 (5,14,10) */                         \
    .dim          = 0x5A6984,                                               \
    .muted        = 0x94A6BD,                                               \
    .text         = 0xEFF3FF,                                               \
                                                                            \
    .mode         = 0x4A92FF,                                               \
    .band         = 0xA579FF,                                               \
    .dsp          = 0x18AE6B,                                               \
    .audio        = 0xEF8A29,                                               \
    .vfo          = 0x10B6D6,                                               \
    .tx           = 0xF7595A,                                               \
    .adj          = 0xFFB221,                                               \
    .good         = 0x39DF84,                                               \
    .offband      = 0xFFE339,   /* 亮黄,字用深色  565 (31,56,7) */          \
                                                                            \
    .on_fill_text = 0x081018,   /* = bg */                                  \
                                                                            \
    .focus_bg     = 0x103852,                                               \
    .focus_text   = 0x7BE3FF,                                               \
    .hold_cyan    = 0x1B6A8A,   /* 比徽章底亮一档,字的对比度约 3~4 : 1 */   \
    .hold_dark    = 0x0E5A73,                                               \
    .hold_amber   = 0xB87400,                                               \
                                                                            \
    /* 类别色按 0.40 压暗:"暗底 + 高饱和亮字"两头表达一族一色 */           \
    .audio_soft   = 0x633410,                                               \
    .dsp_soft     = 0x084529,                                               \
    .vfo_soft     = 0x004952,                                               \
    .mode_soft    = 0x183863,                                               \
                                                                            \
    .cb_app       = 0xEF5DAD,                                               \
    .seg_ghost    = 0x18283A,                                               \
    .seg_on_vfo   = 0x10B6D6,   /* = vfo */                                 \
    .seg_on_tx    = 0xF7595A,   /* = tx  */                                 \
                                                                            \
    .sp_bg        = 0x060A0F,                                               \
    .sp_grid      = 0x142230,                                               \
    .sp_div       = 0x1C3448,                                               \
    .sp_mark      = 0xEFF3FF,   /* = text */                                \
    .sp_label     = 0x5A6984,   /* = dim  */                                \
}

static const ui_palette_t k_pal_dark = PAL_DARK_INIT;

/*
 * 浅色:给强光下用。屏幕亮度有限时,深字浅底比亮字暗底更经得起环境光冲淡。
 *
 * - 中性色阶整体翻转:面板接近白,主文字接近黑;
 * - 类别色同色相压暗到能在白底上当字色读(对白底约 4.5 : 1 以上),
 *   同时也当激活徽章的实底,上面的字改用白色;
 * - 低饱和填充改成同色相的浅色调,缩写仍用同族类别色;
 * - 长按进度条的填充比所在徽章的底色深一档(暗色主题里是亮一档);
 * - 频谱 / 瀑布:曲线和信号用深色,色阶从浅底往深色走(信号越强越深)。
 *
 * 对比度是按 WCAG 公式算过的:正文字 ≥ 4.5 : 1;只做装饰的残影 / 网格允许更低。
 */
static const ui_palette_t k_pal_light =
{
    .bg           = 0xEFF3F7,
    .panel        = 0xFFFFFF,
    .raised       = 0xDEE7EF,
    .line         = 0xB5BECA,
    .dim          = 0x535E6D,   /* 原 0x7B8594 在格子底上只有 4.4 : 1,压暗到 ≥ 4.5 */
    .muted        = 0x4A5563,
    .text         = 0x080C10,

    .mode         = 0x1A55C0,
    .band         = 0x6B3FC9,
    .dsp          = 0x066538,
    .audio        = 0x9A4300,
    .vfo          = 0x006A82,
    .tx           = 0xB81C1C,
    .adj          = 0x9A5A00,
    .good         = 0x066B35,
    .offband      = 0x8C6E00,   /* 深芥黄:白字要读得清,只能往暗处走 */

    .on_fill_text = 0xFFFFFF,

    .focus_bg     = 0xCDE6F0,
    .focus_text   = 0x005A70,
    .hold_cyan    = 0x9CCFE0,
    .hold_dark    = 0xB8D6E0,
    .hold_amber   = 0x7A4600,

    /* 淡底比原来更浅,让同族的深色缩写有足够对比 */
    .audio_soft   = 0xFBE9DA,
    .dsp_soft     = 0xD9F2E4,
    .vfo_soft     = 0xD4EEF4,
    .mode_soft    = 0xDCE8FA,

    .cb_app       = 0xC2307E,
    /* 七段:亮段要一眼读得出数字;不亮段只留一点残影,别和亮段混在一起 */
    .seg_ghost    = 0xCBD3DE,
    .seg_on_vfo   = 0x006A82,
    .seg_on_tx    = 0xB81C1C,

    .sp_bg        = 0xF7F9FC,
    .sp_grid      = 0xC6CFD6,
    .sp_div       = 0x9CAABD,
    .sp_mark      = 0x080C10,
    .sp_label     = 0x4A5563,
};

ui_palette_t ui_pal = PAL_DARK_INIT;

static uint8_t pal_active = UI_THEME_DARK;

bool UiTheme_Select(uint8_t theme)
{
    if (theme >= UI_THEME_COUNT)
    {
        theme = UI_THEME_DARK;
    }
    if (theme == pal_active)
    {
        return false;
    }

    ui_pal     = (theme == UI_THEME_LIGHT) ? k_pal_light : k_pal_dark;
    pal_active = theme;
    return true;
}

uint8_t UiTheme_Active(void)
{
    return pal_active;
}

/* 暗底上信号越强越亮,浅底上信号越强越深。 */
static const ui_spectrum_colors_t spectrum_colors[UI_SP_PALETTE_COUNT][UI_THEME_COUNT] = {
    [UI_SP_PALETTE_THEME] = {
        [UI_THEME_DARK] = {
            .pass = 0x0B2131, .pass_grid = 0x173246,
            .fill = { 0x0A2F3E, 0x0D4152 },
            .halo = { 0x11657C, 0x1A8FAA },
            .trace = { 0x10B6D6, 0x7BE3FF },
            .waterfall = { 0x060A0F, 0x0A2A38, 0x11657C, 0x10B6D6, 0x7BE3FF, 0xF0FCFF },
        },
        [UI_THEME_LIGHT] = {
            .pass = 0xD6E7F7, .pass_grid = 0xAEBFD0,
            .fill = { 0xBFDDEA, 0x9ECFE0 },
            .halo = { 0x6FA9C0, 0x2F86A0 },
            .trace = { 0x00657A, 0x003A4D },
            .waterfall = { 0xF7F9FC, 0xB5D7E7, 0x6FA9C0, 0x1B6F88, 0x0A4357, 0x021A26 },
        },
    },
    [UI_SP_PALETTE_PHOSPHOR] = {
        [UI_THEME_DARK] = {
            .pass = 0x102A20, .pass_grid = 0x234739,
            .fill = { 0x103422, 0x185035 },
            .halo = { 0x23784A, 0x3A9E5D },
            .trace = { 0x54DB84, 0xB0F6AD },
            .waterfall = { 0x060A0F, 0x102C1F, 0x20613A, 0x38AC63, 0x83E991, 0xEBFFDA },
        },
        [UI_THEME_LIGHT] = {
            .pass = 0xE2F2E8, .pass_grid = 0xBCD3C5,
            .fill = { 0xB9E3C7, 0x94D4AC },
            .halo = { 0x65B888, 0x388F61 },
            .trace = { 0x00643A, 0x004022 },
            .waterfall = { 0xF7F9FC, 0xCBE9D6, 0x73B992, 0x287D53, 0x104A30, 0x051F13 },
        },
    },
    [UI_SP_PALETTE_VIOLET] = {
        [UI_THEME_DARK] = {
            .pass = 0x1A1D38, .pass_grid = 0x323551,
            .fill = { 0x202742, 0x33335D },
            .halo = { 0x435A91, 0x665CB2 },
            .trace = { 0x839FFF, 0xD1B9FF },
            .waterfall = { 0x060A0F, 0x1B2241, 0x394780, 0x7468CB, 0xB09BF6, 0xF5EDFF },
        },
        [UI_THEME_LIGHT] = {
            .pass = 0xEAE7F7, .pass_grid = 0xCCC7DF,
            .fill = { 0xCED8F8, 0xC1B7EA },
            .halo = { 0x859DDC, 0x886FC8 },
            .trace = { 0x364D94, 0x512879 },
            .waterfall = { 0xF7F9FC, 0xDDE3F7, 0x9EADE4, 0x6755A8, 0x472E75, 0x211333 },
        },
    },
    [UI_SP_PALETTE_RED] = {
        [UI_THEME_DARK] = {
            .pass = 0x2B1420, .pass_grid = 0x4B2936,
            .fill = { 0x37131E, 0x541928 },
            .halo = { 0x812434, 0xAA3545 },
            .trace = { 0xFA5B66, 0xFFADB3 },
            .waterfall = { 0x060A0F, 0x33141D, 0x7E2736, 0xE84353, 0xFF8F99, 0xFFE6E8 },
        },
        [UI_THEME_LIGHT] = {
            .pass = 0xF9DEE2, .pass_grid = 0xC8AFB4,
            .fill = { 0xF4BCC3, 0xE9929D },
            .halo = { 0xD46574, 0xB94353 },
            .trace = { 0xA32036, 0x720E21 },
            .waterfall = { 0xF7F9FC, 0xF3C8CE, 0xDE7A88, 0xB9364D, 0x781C31, 0x340A16 },
        },
    },
    [UI_SP_PALETTE_AMBER] = {
        [UI_THEME_DARK] = {
            .pass = 0x2B2110, .pass_grid = 0x48391E,
            .fill = { 0x342409, 0x51340D },
            .halo = { 0x7D5417, 0xAA7420 },
            .trace = { 0xF5AD32, 0xFFD582 },
            .waterfall = { 0x060A0F, 0x32230D, 0x77501A, 0xCB8A24, 0xFFC358, 0xFFF2D3 },
        },
        [UI_THEME_LIGHT] = {
            .pass = 0xF3E5C6, .pass_grid = 0xC5B69A,
            .fill = { 0xEFDBA8, 0xE6C57E },
            .halo = { 0xCBA04F, 0xA8782D },
            .trace = { 0x825000, 0x573500 },
            .waterfall = { 0xF7F9FC, 0xEFDAAC, 0xD7AD60, 0xA96F24, 0x724411, 0x342105 },
        },
    },
    [UI_SP_PALETTE_BLUE] = {
        [UI_THEME_DARK] = {
            .pass = 0x132240, .pass_grid = 0x233B61,
            .fill = { 0x13274D, 0x1A3568 },
            .halo = { 0x274D96, 0x396CC4 },
            .trace = { 0x539DFF, 0x9DC8FF },
            .waterfall = { 0x060A0F, 0x12254B, 0x224C94, 0x347BE0, 0x80B4FF, 0xE8F2FF },
        },
        [UI_THEME_LIGHT] = {
            .pass = 0xDDE8FA, .pass_grid = 0xACBBD2,
            .fill = { 0xBCCFF3, 0x99B9EF },
            .halo = { 0x6899DE, 0x386DC1 },
            .trace = { 0x194FA9, 0x142F70 },
            .waterfall = { 0xF7F9FC, 0xC6D8F5, 0x80A9E8, 0x3A73C7, 0x204788, 0x101E44 },
        },
    },
    [UI_SP_PALETTE_THERMAL] = {
        [UI_THEME_DARK] = {
            .pass = 0x27182A, .pass_grid = 0x4A2C46,
            .fill = { 0x39192E, 0x5A262F }, .halo = { 0x823E49, 0xB95449 },
            .trace = { 0xFB8069, 0xFFC590 },
            .waterfall = { 0x060A0F, 0x24113C, 0x72275B, 0xC55445, 0xF3A842, 0xFFF1C1 },
        },
        [UI_THEME_LIGHT] = {
            .pass = 0xF5E1DE, .pass_grid = 0xC9B2B8,
            .fill = { 0xF6C8AF, 0xEDAF8E }, .halo = { 0xD57E65, 0xBF5749 },
            .trace = { 0xAA3E34, 0x741F2F },
            .waterfall = { 0xF7F9FC, 0xF7D7AD, 0xF5AE68, 0xD66B43, 0x8B344D, 0x360F34 },
        },
    },
    [UI_SP_PALETTE_GRAY] = {
        [UI_THEME_DARK] = {
            .pass = 0x232323, .pass_grid = 0x383838,
            .fill = { 0x292929, 0x414141 }, .halo = { 0x646464, 0x858585 },
            .trace = { 0xC5C5C5, 0xF4F4F4 },
            .waterfall = { 0x080808, 0x2C2C2C, 0x585858, 0x989898, 0xD0D0D0, 0xFFFFFF },
        },
        [UI_THEME_LIGHT] = {
            .pass = 0xE6E6E6, .pass_grid = 0xBBBBBB,
            .fill = { 0xD0D0D0, 0xAFAFAF }, .halo = { 0x888888, 0x6A6A6A },
            .trace = { 0x404040, 0x202020 },
            .waterfall = { 0xF8F8F8, 0xD8D8D8, 0xA8A8A8, 0x707070, 0x404040, 0x181818 },
        },
    },
    [UI_SP_PALETTE_ORANGE] = {
        [UI_THEME_DARK] = {
            .pass = 0x291B15, .pass_grid = 0x492B1B,
            .fill = { 0x382218, 0x5B331E }, .halo = { 0x7E4425, 0xA8592C },
            .trace = { 0xFF833C, 0xFFBD98 },
            .waterfall = { 0x060A0F, 0x2E1D16, 0x764023, 0xD26D34, 0xFFA877, 0xFFE9DC },
        },
        [UI_THEME_LIGHT] = {
            .pass = 0xEDE1DC, .pass_grid = 0xE0BFAF,
            .fill = { 0xE5CEC2, 0xDBB29E }, .halo = { 0xD0977A, 0xC2774F },
            .trace = { 0xB4521F, 0x6C2E10 },
            .waterfall = { 0xF7F9FC, 0xEAD8D1, 0xDBB4A1, 0xC88360, 0xB4521F, 0x311A14 },
        },
    },
    [UI_SP_PALETTE_GOLD] = {
        [UI_THEME_DARK] = {
            .pass = 0x262917, .pass_grid = 0x44461F,
            .fill = { 0x34361B, 0x555523 }, .halo = { 0x75742B, 0x9C9A35 },
            .trace = { 0xEDE74A, 0xF5F29F },
            .waterfall = { 0x060A0F, 0x2B2D18, 0x6E6D2A, 0xC3BF3F, 0xF2EE80, 0xFCFBDE },
        },
        [UI_THEME_LIGHT] = {
            .pass = 0xE5E6DB, .pass_grid = 0xCDCBAE,
            .fill = { 0xD8D6C1, 0xC4C19D }, .halo = { 0xB1AB78, 0x99914C },
            .trace = { 0x7F751C, 0x4A440E },
            .waterfall = { 0xF7F9FC, 0xE0DFD0, 0xC6C29F, 0xA39B5D, 0x7F751C, 0x232313 },
        },
    },
    [UI_SP_PALETTE_LIME] = {
        [UI_THEME_DARK] = {
            .pass = 0x1D2B16, .pass_grid = 0x31491D,
            .fill = { 0x263919, 0x3D5A20 }, .halo = { 0x537A27, 0x6FA230 },
            .trace = { 0xA7F441, 0xD0F99A },
            .waterfall = { 0x060A0F, 0x202F17, 0x4E7326, 0x8ACA38, 0xC1F77A, 0xEFFDDD },
        },
        [UI_THEME_LIGHT] = {
            .pass = 0xE0E7DB, .pass_grid = 0xC0CEAE,
            .fill = { 0xCED9C2, 0xB4C59D }, .halo = { 0x9AB179, 0x7B994D },
            .trace = { 0x597E1C, 0x314A0E },
            .waterfall = { 0xF7F9FC, 0xD8E1D0, 0xB6C6A0, 0x87A25E, 0x597E1C, 0x192513 },
        },
    },
    [UI_SP_PALETTE_TEAL] = {
        [UI_THEME_DARK] = {
            .pass = 0x0D2927, .pass_grid = 0x13463C,
            .fill = { 0x103631, 0x175548 }, .halo = { 0x1E7560, 0x269A7C },
            .trace = { 0x37E8B7, 0x95F3D9 },
            .waterfall = { 0x060A0F, 0x0E2E2A, 0x1C6E5B, 0x2EC099, 0x73EFCD, 0xDBFBF2 },
        },
        [UI_THEME_LIGHT] = {
            .pass = 0xD6E6E4, .pass_grid = 0xA8CBC3,
            .fill = { 0xBCD6D2, 0x97C1B7 }, .halo = { 0x72AB9C, 0x45917D },
            .trace = { 0x147559, 0x044436 },
            .waterfall = { 0xF7F9FC, 0xCBDFDC, 0x99C2B9, 0x569B89, 0x147559, 0x072323 },
        },
    },
    [UI_SP_PALETTE_SKY] = {
        [UI_THEME_DARK] = {
            .pass = 0x112530, .pass_grid = 0x1B3F50,
            .fill = { 0x16313F, 0x214C60 }, .halo = { 0x2B6882, 0x3989AA },
            .trace = { 0x54CDFE, 0xA4E5FE },
            .waterfall = { 0x060A0F, 0x122935, 0x29627B, 0x46AAD3, 0x87DCFE, 0xE0F6FF },
        },
        [UI_THEME_LIGHT] = {
            .pass = 0xD6E5ED, .pass_grid = 0xAACAD9,
            .fill = { 0xBDD5E2, 0x99BFD1 }, .halo = { 0x75A9C1, 0x498EAE },
            .trace = { 0x197198, 0x07425F },
            .waterfall = { 0xF7F9FC, 0xCCDEE8, 0x9BC1D3, 0x5A99B5, 0x197198, 0x082233 },
        },
    },
    [UI_SP_PALETTE_INDIGO] = {
        [UI_THEME_DARK] = {
            .pass = 0x171A31, .pass_grid = 0x262950,
            .fill = { 0x1E213F, 0x2E3061 }, .halo = { 0x3F4082, 0x5353AB },
            .trace = { 0x7D7BFF, 0xBAB9FF },
            .waterfall = { 0x060A0F, 0x191C35, 0x3C3D7B, 0x6867D4, 0xA4A3FF, 0xE8E7FF },
        },
        [UI_THEME_LIGHT] = {
            .pass = 0xDDDDEF, .pass_grid = 0xBAB6DC,
            .fill = { 0xC9C7E4, 0xADA8D5 }, .halo = { 0x9089C7, 0x6D63B5 },
            .trace = { 0x473AA1, 0x251E65 },
            .waterfall = { 0xF7F9FC, 0xD5D4EA, 0xAEAAD6, 0x7B72BC, 0x473AA1, 0x141435 },
        },
    },
    [UI_SP_PALETTE_MAGENTA] = {
        [UI_THEME_DARK] = {
            .pass = 0x26162D, .pass_grid = 0x44224A,
            .fill = { 0x341C3A, 0x552859 }, .halo = { 0x753477, 0x9C439C },
            .trace = { 0xED62E8, 0xF5ACF3 },
            .waterfall = { 0x060A0F, 0x2B1832, 0x6E3271, 0xC352C1, 0xF291EF, 0xFCE3FB },
        },
        [UI_THEME_LIGHT] = {
            .pass = 0xE8DAEB, .pass_grid = 0xD3B0D4,
            .fill = { 0xDCC3DE, 0xCBA0CB }, .halo = { 0xBB7EB9, 0xA656A2 },
            .trace = { 0x902889, 0x551255 },
            .waterfall = { 0xF7F9FC, 0xE3D0E6, 0xCCA3CD, 0xAE65AB, 0x902889, 0x270F2F },
        },
    },
    [UI_SP_PALETTE_PINK] = {
        [UI_THEME_DARK] = {
            .pass = 0x281C28, .pass_grid = 0x482C3F,
            .fill = { 0x372332, 0x59354B }, .halo = { 0x7C4764, 0xA55D82 },
            .trace = { 0xFB89C0, 0xFDC0DE },
            .waterfall = { 0x060A0F, 0x2D1E2B, 0x74435F, 0xCF72A0, 0xFCACD3, 0xFEEAF4 },
        },
        [UI_THEME_LIGHT] = {
            .pass = 0xECDEE8, .pass_grid = 0xDCB9CD,
            .fill = { 0xE3C9D9, 0xD7ABC3 }, .halo = { 0xCA8EAD, 0xBB6A92 },
            .trace = { 0xAB4275, 0x662348 },
            .waterfall = { 0xF7F9FC, 0xE8D5E2, 0xD7ADC4, 0xC1789C, 0xAB4275, 0x2E162A },
        },
    },
};

const ui_spectrum_colors_t* UiTheme_SpectrumColors(uint8_t palette, uint8_t theme)
{
    if (palette >= UI_SP_PALETTE_COUNT)
    {
        palette = UI_SP_PALETTE_THEME;
    }
    return &spectrum_colors[palette][theme == UI_THEME_LIGHT ? UI_THEME_LIGHT : UI_THEME_DARK];
}

uint8_t UiTheme_WaterfallSpectrumPalette(uint8_t palette, uint8_t spectrum_palette)
{
    static const uint8_t palettes[UI_WF_PALETTE_COUNT] = {
        [UI_WF_PALETTE_THEME]    = UI_SP_PALETTE_THEME,
        [UI_WF_PALETTE_PHOSPHOR] = UI_SP_PALETTE_PHOSPHOR,
        [UI_WF_PALETTE_VIOLET]   = UI_SP_PALETTE_VIOLET,
        [UI_WF_PALETTE_THERMAL]  = UI_SP_PALETTE_THERMAL,
        [UI_WF_PALETTE_GRAY]     = UI_SP_PALETTE_GRAY,
        [UI_WF_PALETTE_RED]      = UI_SP_PALETTE_RED,
        [UI_WF_PALETTE_AMBER]    = UI_SP_PALETTE_AMBER,
        [UI_WF_PALETTE_BLUE]     = UI_SP_PALETTE_BLUE,
        [UI_WF_PALETTE_ORANGE]   = UI_SP_PALETTE_ORANGE,
        [UI_WF_PALETTE_GOLD]     = UI_SP_PALETTE_GOLD,
        [UI_WF_PALETTE_LIME]     = UI_SP_PALETTE_LIME,
        [UI_WF_PALETTE_TEAL]     = UI_SP_PALETTE_TEAL,
        [UI_WF_PALETTE_SKY]      = UI_SP_PALETTE_SKY,
        [UI_WF_PALETTE_INDIGO]   = UI_SP_PALETTE_INDIGO,
        [UI_WF_PALETTE_MAGENTA]  = UI_SP_PALETTE_MAGENTA,
        [UI_WF_PALETTE_PINK]     = UI_SP_PALETTE_PINK,
    };
    if (palette != UI_WF_PALETTE_FOLLOW && palette < UI_WF_PALETTE_COUNT)
    {
        return palettes[palette];
    }
    return spectrum_palette < UI_SP_PALETTE_COUNT ? spectrum_palette : UI_SP_PALETTE_THEME;
}

const uint32_t* UiTheme_WaterfallColors(uint8_t palette, uint8_t spectrum_palette, uint8_t theme)
{
    return UiTheme_SpectrumColors(UiTheme_WaterfallSpectrumPalette(palette, spectrum_palette), theme)->waterfall;
}

/* 控制点位置递增，首尾为 0 和 255。 */
static void build_color_lut(uint16_t lut[256], const uint32_t colors[UI_SP_WF_STOPS],
                            const uint8_t stop_at[UI_SP_WF_STOPS])
{
    uint32_t s = 0;
    for (uint32_t i = 0; i < 256; i++)
    {
        if (i > stop_at[s + 1])
        {
            s++;
        }
        const int32_t span = stop_at[s + 1] - stop_at[s];
        const int32_t t = (int32_t)i - stop_at[s];
        int32_t ch[3];
        for (int k = 0; k < 3; k++)
        {
            const int32_t ca = (int32_t)((colors[s] >> (16 - 8 * k)) & 0xFF);
            const int32_t cb = (int32_t)((colors[s + 1] >> (16 - 8 * k)) & 0xFF);
            ch[k] = ca + ((cb - ca) * t) / span;
        }
        lut[i] = (uint16_t)(((ch[0] >> 3) << 11) | ((ch[1] >> 2) << 5) | (ch[2] >> 3));
    }
}

void UiTheme_BuildWaterfallLut(uint16_t lut[256], const uint32_t colors[UI_SP_WF_STOPS])
{
    static const uint8_t stop_at[UI_SP_WF_STOPS] = { 0, 70, 130, 185, 225, 255 };
    build_color_lut(lut, colors, stop_at);
}

static void build_custom_heatmap(uint16_t lut[256], lv_color_t cold, lv_color_t hot)
{
    static const uint8_t stop_at[UI_SP_WF_STOPS] = { 0, 48, 96, 144, 192, 255 };
    lv_color_hsv_t a = lv_color_to_hsv(cold);
    lv_color_hsv_t b = lv_color_to_hsv(hot);
    /* 灰色端点沿用另一端的色相，其余沿色相环最短路径过渡。 */
    if (a.s == 0)
    {
        a.h = b.h;
    }
    if (b.s == 0)
    {
        b.h = a.h;
    }
    const int32_t dh = ((int32_t)b.h - a.h + 540) % 360 - 180;
    uint32_t stops[UI_SP_WF_STOPS] = { lv_color_to_int(cold) };
    for (int32_t i = 1; i < UI_SP_WF_STOPS - 1; i++)
    {
        /* 首尾电平段主要变化明暗，色相在中段完成过渡。 */
        const int32_t hue_step = i - 1;
        const int32_t hue_steps = UI_SP_WF_STOPS - 3;
        const int32_t h = (a.h + dh * hue_step / hue_steps + 360) % 360;
        const int32_t s = a.s + (b.s - a.s) * stop_at[i] / 255;
        const int32_t v = a.v + (b.v - a.v) * stop_at[i] / 255;
        stops[i] = lv_color_to_int(lv_color_hsv_to_rgb((uint16_t)h, (uint8_t)s, (uint8_t)v));
    }
    stops[UI_SP_WF_STOPS - 1] = lv_color_to_int(hot);
    build_color_lut(lut, stops, stop_at);
}

const uint16_t* UiTheme_HeatmapLut(uint8_t theme, uint8_t cold, uint8_t hot)
{
    static const uint8_t stop_at[UI_SP_WF_STOPS] = { 0, 52, 105, 152, 190, 255 };
    static const uint32_t colors[UI_THEME_COUNT][UI_SP_WF_STOPS] = {
        [UI_THEME_DARK]  = { 0x203884, 0x2065E5, 0x22CEB2, 0xF6CD49, 0xFD5A28, 0xFF3549 },
        [UI_THEME_LIGHT] = { 0x6788E8, 0x2356C8, 0x088A73, 0xB77808, 0xD34324, 0xAA1028 },
    };
    static uint16_t lut[256];
    static uint8_t cached_theme = UINT8_MAX;
    static uint8_t cached_cold;
    static uint8_t cached_hot;
    theme = (theme == UI_THEME_LIGHT) ? UI_THEME_LIGHT : UI_THEME_DARK;
    cold = (cold < UI_SP_PALETTE_COUNT) ? cold : UI_HEATMAP_COLD_DEFAULT;
    hot = (hot < UI_SP_PALETTE_COUNT) ? hot : UI_HEATMAP_HOT_DEFAULT;
    if (cached_theme == theme && cached_cold == cold && cached_hot == hot)
    {
        return lut;
    }
    if (cold == UI_HEATMAP_COLD_DEFAULT && hot == UI_HEATMAP_HOT_DEFAULT)
    {
        build_color_lut(lut, colors[theme], stop_at);
    }
    else
    {
        const bool light = theme == UI_THEME_LIGHT;
        lv_color_t cold_color = lv_color_hex(colors[theme][0]);
        if (cold != UI_HEATMAP_COLD_DEFAULT)
        {
            const lv_color_t bg = lv_color_hex(light ? k_pal_light.sp_bg : k_pal_dark.sp_bg);
            cold_color = lv_color_mix(lv_color_hex(spectrum_colors[cold][theme].trace[0]), bg,
                                      light ? LV_OPA_50 : LV_OPA_40);
        }
        const uint32_t hot_rgb = (hot == UI_HEATMAP_HOT_DEFAULT)
            ? colors[theme][UI_SP_WF_STOPS - 1] : spectrum_colors[hot][theme].trace[0];
        build_custom_heatmap(lut, cold_color, lv_color_hex(hot_rgb));
    }
    cached_theme = theme;
    cached_cold = cold;
    cached_hot = hot;
    return lut;
}

/* ---------------------------------------------------------------- 控件 */

lv_obj_t* UiTheme_Box(lv_obj_t* parent, int x, int y, int w, int h, uint32_t color)
{
    lv_obj_t* o = lv_obj_create(parent);

    lv_obj_remove_style_all(o);
    lv_obj_set_scrollable(o, false);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), 0);

    return o;
}

lv_obj_t* UiTheme_Panel(lv_obj_t* parent, int x, int y, int w, int h, uint32_t color, int radius)
{
    lv_obj_t* o = UiTheme_Box(parent, x, y, w, h, color);
    lv_obj_set_style_radius(o, radius, 0);
    return o;
}

lv_obj_t* UiTheme_Label(lv_obj_t* parent, int x, int y, int w, uint32_t color)
{
    lv_obj_t* l = lv_label_create(parent);

    lv_obj_remove_style_all(l);
    lv_obj_set_pos(l, x, y);
    lv_obj_set_size(l, w, LV_SIZE_CONTENT);
    lv_obj_set_style_text_font(l, UI_FONT_SMALL, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
    /* 界面里全是单行文字:放不下就裁掉,绝不折行压到下一行的控件上 */
    if (w != LV_SIZE_CONTENT)
    {
        lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
    }

    return l;
}

lv_obj_t* UiTheme_Badge(lv_obj_t* parent, int x, int y, int w)
{
    lv_obj_t* b = lv_label_create(parent);

    lv_obj_remove_style_all(b);
    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, (w > 0) ? w : LV_SIZE_CONTENT, UI_BADGE_H);
    lv_obj_set_style_text_font(b, UI_FONT_TINY, 0);
    lv_obj_set_style_text_align(b, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_radius(b, UI_RADIUS_CHIP, 0);
    /* 定宽徽章不要水平内边距(文字居中,内边距只会挤掉字);随文字的才要 */
    lv_obj_set_style_pad_hor(b, (w > 0) ? 0 : UI_BADGE_PAD, 0);
    lv_label_set_long_mode(b, LV_LABEL_LONG_CLIP);
    lv_obj_set_style_pad_top(b, 1, 0);     /* Montserrat 12 行高 15,16 高的框里下压 1 px 才居中 */
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(b, lv_color_hex(UI_C_RAISED), 0);
    lv_obj_set_style_text_color(b, lv_color_hex(UI_C_DIM), 0);
    lv_label_set_text(b, "");

    return b;
}

void UiTheme_LabelSet(lv_obj_t* label, const char* text)
{
    if (label == NULL || text == NULL)
    {
        return;
    }

    const char* cur = lv_label_get_text(label);
    if (cur != NULL && strcmp(cur, text) == 0)
    {
        return;
    }

    lv_label_set_text(label, text);
}

void UiTheme_LabelColor(lv_obj_t* label, uint32_t color)
{
    if (label == NULL)
    {
        return;
    }

    const lv_color_t want = lv_color_hex(color);
    if (lv_color_eq(lv_obj_get_style_text_color(label, 0), want) == false)
    {
        lv_obj_set_style_text_color(label, want, 0);
    }
}

void UiTheme_BgColor(lv_obj_t* obj, uint32_t color)
{
    if (obj == NULL)
    {
        return;
    }

    const lv_color_t want = lv_color_hex(color);
    if (lv_color_eq(lv_obj_get_style_bg_color(obj, 0), want) == false)
    {
        lv_obj_set_style_bg_color(obj, want, 0);
    }
}

void UiTheme_SetHidden(lv_obj_t* obj, bool hidden)
{
    if (obj == NULL || lv_obj_is_hidden(obj) == hidden)
    {
        return;
    }

    lv_obj_set_hidden(obj, hidden);
}

void UiTheme_BadgeSet(lv_obj_t* badge, const char* text, uint32_t bg, uint32_t fg)
{
    UiTheme_LabelSet(badge, text);
    UiTheme_BgColor(badge, bg);
    UiTheme_LabelColor(badge, fg);
}
