/* 宿主机预览桩:机型名与 HAL_Delay。机型名和 hardware/board_configs/UHSDR_UI_mchf_config.h 保持一致。 */
#ifndef PREVIEW_UHSDR_BOARD_H
#define PREVIEW_UHSDR_BOARD_H

#include <stdint.h>

#define TRX_NAME        "HF SDR "
#define TRX_MODEL_NAME  "6699 SDR"

void HAL_Delay(uint32_t ms);

#endif
