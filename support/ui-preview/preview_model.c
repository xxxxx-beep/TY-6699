/**
 * @file preview_model.c
 * @brief 宿主机预览用的假模型:视图只认 ui_model.h,这里给它一份手填的快照。
 *
 * 名字/类别表直接链接固件的 ui_model_e4.c;只有"当前值"需要假数据。
 */

#include <stdio.h>
#include <string.h>

#include "ui_model.h"

ui_model_t preview_model;

/** 每一项的示例值,下标与 ui_model_e4.c 的按族重排平表一致。 */
static const char* preview_e4_values[UI_E4_ITEM_COUNT] =
{
    /* 音频与增益 0..6 */
    "12", "5", "4", "-2", "+3", "8", "MIC",
    /* DSP 与滤波 7..14 */
    "35", "3", "5", "800", "750", "ON", "NR", "2.4k",
    /* 调谐 / VFO 15..16 */
    "+000", "OFF",
    /* 模式与键控 17..23 */
    "20", "45", "170", "31", "OFF", "IAMB", "FT8",
};

static char preview_e4_override[UI_E4_ITEM_COUNT][12];

void Preview_SetE4Value(uint8_t index, const char* value)
{
    if (index < UI_E4_ITEM_COUNT)
    {
        snprintf(preview_e4_override[index], sizeof(preview_e4_override[index]), "%s", value);
    }
}

void UiModel_E4ItemValue(uint8_t index, char* buf, uint32_t len)
{
    if (buf == NULL || len == 0)
    {
        return;
    }

    if (index >= UI_E4_ITEM_COUNT)
    {
        buf[0] = '\0';
        return;
    }

    const char* v = (preview_e4_override[index][0] != '\0')
                    ? preview_e4_override[index] : preview_e4_values[index];
    snprintf(buf, len, "%s", v);
}

const ui_model_t* UiModel_Current(void)
{
    return &preview_model;
}
