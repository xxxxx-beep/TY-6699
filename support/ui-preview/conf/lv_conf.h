/**
 * @file lv_conf.h(宿主机预览专用的包装)
 *
 * 完全沿用固件的配置,只改两处:
 *  - 内存池加倍:宿主机是 64 位,指针 8 字节,LVGL 对象比 Cortex-M4 上大约 1.6 倍,
 *    固件的 32 KB 在这里会提前耗尽。实际余量以固件里 lv_mem_monitor() 为准;
 *  - PREVIEW_COMPLEX 可以在编译时覆盖 LV_DRAW_SW_COMPLEX,用来对比圆角的效果。
 */
#include "../../../drivers/ui/lvgl_port/lv_conf.h"

#undef  LV_MEM_SIZE
#define LV_MEM_SIZE (32768U * 2U)

#ifdef PREVIEW_COMPLEX
#undef  LV_DRAW_SW_COMPLEX
#define LV_DRAW_SW_COMPLEX PREVIEW_COMPLEX
#endif
