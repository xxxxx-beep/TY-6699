/*  -*-  mode: c; tab-width: 4; indent-tabs-mode: t; c-basic-offset: 4; coding: utf-8  -*-  */
/**
 * @file ui_model_e4.c
 * @brief E4 平表:显示顺序、名字、类别、以及"位置 → 枚举"的映射。纯数据。
 *
 * 从 ui_model.c 拆出来是为了让宿主机上的界面预览(support/ui-preview)能直接
 * 链接同一份表 —— 预览里没有 ts / df,而 ui_model.c 的其余部分全靠它们。
 * 当前值(UiModel_E4ItemValue)要读收发信机状态,所以仍留在 ui_model.c。
 *
 * 平表按族连续排列(音频 / DSP / 调谐 / 模式),族内先参数项后快捷项。
 * 位置下标是"显示顺序",不等于 E4_ADJ_* / E4_QCK_* 的枚举值:id 字段负责
 * 换算。ui_driver.c 里所有取值、改值、适用性判断都必须走这个映射。
 */

#include "ui_model.h"

typedef struct
{
    const char*   short_name;   ///< 缩写(3~4 字符),选项条格子
    const char*   long_name;    ///< 全称,左上卡片
    ui_category_t cat;          ///< 类别 = 族,决定提示色
    bool          quick;        ///< true = 快捷功能(QCK),false = 可调参数(ADJ)
    uint8_t       id;           ///< E4_ADJ_* 或 E4_QCK_* 的枚举值
} UiE4Item;

/**
 * 25 项平表。注释里的旧下标是重排前的位置,方便对照旧面板/旧文档。
 *
 * 族区间:音频与增益 0..6、DSP 与滤波 7..14、调谐 VFO 15..17、
 *         模式与键控 18..24。
 */
static const UiE4Item ui_e4_items[UI_E4_ITEM_COUNT] =
{
    /* ---- 音频与增益族(橙) ---- */
    { "AFG", "Audio Gain",    UI_CAT_AUDIO, false, E4_ADJ_AF_GAIN    },  // 旧 0
    { "IN",  "Input Gain",    UI_CAT_AUDIO, false, E4_ADJ_INPUT_GAIN  },  // 旧 3
    { "CMP", "TX Compress",   UI_CAT_AUDIO, false, E4_ADJ_TX_COMP     },  // 旧 4
    { "BAS", "Bass Gain",     UI_CAT_AUDIO, false, E4_ADJ_BASS        },  // 旧 7
    { "TRB", "Treble Gain",   UI_CAT_AUDIO, false, E4_ADJ_TREBLE      },  // 旧 8
    { "STG", "Sidetone Gain", UI_CAT_AUDIO, false, E4_ADJ_SIDETONE    },  // 旧 12
    { "IN",  "TX Input",      UI_CAT_AUDIO, true,  E4_QCK_INPUT       },  // 旧 18

    /* ---- DSP 与滤波族(绿) ---- */
    { "AGC", "RF/SQL Gain",   UI_CAT_DSP,   false, E4_ADJ_RF_GAIN     },  // 旧 1
    { "NB",  "NB Strength",   UI_CAT_DSP,   false, E4_ADJ_NB_LEVEL    },  // 旧 5
    { "NR",  "NR Strength",   UI_CAT_DSP,   false, E4_ADJ_NR_LEVEL    },  // 旧 6
    { "MNT", "Notch Freq",    UI_CAT_DSP,   false, E4_ADJ_NOTCH_FREQ  },  // 旧 9
    { "PEK", "Peak Freq",     UI_CAT_DSP,   false, E4_ADJ_PEAK_FREQ   },  // 旧 10
    { "NB",  "Noise Blank",   UI_CAT_DSP,   true,  E4_QCK_NB          },  // 旧 16
    { "DSP", "DSP Mode",      UI_CAT_DSP,   true,  E4_QCK_DSP         },  // 旧 17
    { "FIL", "Filter",        UI_CAT_DSP,   true,  E4_QCK_FILTER      },  // 旧 22

    /* ---- 调谐 / VFO 族(青) ---- */
    { "RIT", "RIT Offset",    UI_CAT_VFO,   false, E4_ADJ_RIT         },  // 旧 2
    { "DYN", "Dynamic Tune",  UI_CAT_VFO,   true,  E4_QCK_DYNAMIC_TUNE }, // 旧 24
    { "REG", "CB Region",     UI_CAT_VFO,   false, E4_ADJ_CB_REGION   },  // 新增,仅 CB 模式可用

    /* ---- 模式与键控族(蓝) ---- */
    { "WPM", "CW Speed",      UI_CAT_MODE,  false, E4_ADJ_CW_SPEED     }, // 旧 11
    { "RTS", "RTTY Speed",    UI_CAT_MODE,  false, E4_ADJ_RTTY_SPEED   }, // 旧 13
    { "SFT", "RTTY Shift",    UI_CAT_MODE,  false, E4_ADJ_RTTY_SHIFT   }, // 旧 14
    { "PSK", "PSK Speed",     UI_CAT_MODE,  false, E4_ADJ_PSK_SPEED    }, // 旧 15
    { "MAC", "Macro Keys",    UI_CAT_MODE,  true,  E4_QCK_MACRO        }, // 旧 19
    { "KMD", "Keyer Mode",    UI_CAT_MODE,  true,  E4_QCK_KEYER_MODE   }, // 旧 20
    { "DIG", "Digital Mode",  UI_CAT_MODE,  true,  E4_QCK_DIGITAL_MODE }, // 旧 21
};

static const UiE4Item* ui_e4_item(uint8_t index)
{
    return (index < (uint8_t)UI_E4_ITEM_COUNT) ? &ui_e4_items[index] : NULL;
}

uint8_t UiModel_E4ItemCount(void)
{
    return (uint8_t)UI_E4_ITEM_COUNT;
}

bool UiModel_E4ItemIsQuick(uint8_t index)
{
    const UiE4Item* it = ui_e4_item(index);
    return (it != NULL) ? it->quick : false;
}

uint8_t UiModel_E4ItemId(uint8_t index)
{
    const UiE4Item* it = ui_e4_item(index);
    return (it != NULL) ? it->id : 0U;
}

const char* UiModel_E4ItemShort(uint8_t index)
{
    const UiE4Item* it = ui_e4_item(index);
    return (it != NULL) ? it->short_name : "";
}

const char* UiModel_E4ItemLong(uint8_t index)
{
    const UiE4Item* it = ui_e4_item(index);
    return (it != NULL) ? it->long_name : "";
}

ui_category_t UiModel_E4ItemCategory(uint8_t index)
{
    const UiE4Item* it = ui_e4_item(index);
    return (it != NULL) ? it->cat : UI_CAT_NONE;
}
