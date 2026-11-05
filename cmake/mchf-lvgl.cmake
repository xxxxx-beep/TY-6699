# LVGL v9.6 静态库(STM32F407 固件用)。
#
# 源码是 vendored 的,放在 third_party/lvgl(裁剪清单见
# third_party/lvgl/VENDORED.md),不引 submodule,保证离线可构建。
#
# 几个刻意的决定:
#  * 这个库**不参与 LTO**。LVGL 有约 480 个编译单元,走 LTO 会让每次全量
#    构建多花好几分钟,而对体积几乎没有帮助 —— 用不到的代码本来就会被
#    --gc-sections 剔掉。
#  * 用 -w 关掉第三方代码的告警,免得把我们自己的 -Wall 淹没。
#  * 配置走 lv_conf.h(LV_CONF_INCLUDE_SIMPLE),文件在
#    drivers/ui/lvgl_port/lv_conf.h。

file(GLOB_RECURSE MCHF_LVGL_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lvgl/src/*.c")

add_library(mchf_lvgl STATIC ${MCHF_LVGL_SOURCES})

target_include_directories(mchf_lvgl PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lvgl"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/lvgl/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/drivers/ui/lvgl_port")

target_compile_definitions(mchf_lvgl PRIVATE
    ${MCHF_F4_DEFINITIONS}
    LV_CONF_INCLUDE_SIMPLE)

target_compile_options(mchf_lvgl PRIVATE
    ${MCHF_F4_CPU_OPTIONS}
    -O2
    -ffunction-sections
    -fdata-sections
    -w
    $<$<COMPILE_LANGUAGE:C>:-std=gnu11>)
