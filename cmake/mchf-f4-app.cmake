add_library(mchf_f4_startup OBJECT ${MCHF_F4_STARTUP_SOURCE})
mchf_apply_app_options(mchf_f4_startup)

add_executable(fw-mchf
    $<TARGET_OBJECTS:mchf_f4_startup>
    ${MCHF_F4_APP_SOURCES})

mchf_apply_app_options(fw-mchf)

set_target_properties(fw-mchf PROPERTIES
    SUFFIX .elf
    LINKER_LANGUAGE CXX)

set_property(TARGET fw-mchf APPEND PROPERTY LINK_DEPENDS
    ${MCHF_F4_LINKER_SCRIPT}
    "${CMAKE_CURRENT_SOURCE_DIR}/linker/arm-gcc-link_f4_main.ld")

target_link_libraries(fw-mchf PRIVATE mchf_f4_dsp mchf_lvgl m)

# P0 阶段专用开关:打开后在启动画面前调用一次 LVGL 冒烟测试
# (lv_init/lv_deinit,不绘制任何像素),用来量出 LVGL 被链接进来后的
# 真实 flash/RAM 增量。默认关闭,关闭时该函数体不构成引用,
# --gc-sections 会把整个 LVGL 从镜像里剔除。
option(UHSDR_LVGL_P0 "Call the LVGL smoke test at boot (P0 measurement build)" OFF)
if(UHSDR_LVGL_P0)
    target_compile_definitions(fw-mchf PRIVATE UHSDR_LVGL_P0=1)
endif()

# P1 阶段专用开关:建 LVGL 显示、刷一张测试画面(彩条 + 耗时),约 2 秒后
# 返回并继续原有启动流程。用于验证零拷贝 flush 链路的正确性与速度。
option(UHSDR_LVGL_P1 "Enable the LVGL display port and boot test screen (P1)" OFF)
if(UHSDR_LVGL_P1)
    target_compile_definitions(fw-mchf PRIVATE UHSDR_LVGL_P1=1)
endif()

target_link_options(fw-mchf PRIVATE
    ${MCHF_F4_CPU_OPTIONS}
    -O2
    -ffunction-sections
    -fdata-sections
    -flto
    -Wall
    -g3
    -T${MCHF_F4_LINKER_SCRIPT}
    -L${CMAKE_CURRENT_SOURCE_DIR}/linker
    -Wl,--gc-sections
    -Wl,-Map,$<TARGET_FILE_DIR:fw-mchf>/fw-mchf.map
    --specs=nano.specs
    -u
    _printf_float
    --specs=nosys.specs)

add_custom_command(TARGET fw-mchf POST_BUILD
    COMMAND ${CMAKE_SIZE} --format=berkeley --totals $<TARGET_FILE:fw-mchf>
    COMMAND ${CMAKE_OBJCOPY} -O ihex
            $<TARGET_FILE:fw-mchf>
            $<TARGET_FILE_DIR:fw-mchf>/fw-mchf.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary
            $<TARGET_FILE:fw-mchf>
            $<TARGET_FILE_DIR:fw-mchf>/fw-mchf.bin
    COMMAND ${CMAKE_COMMAND} -E env
            PYTHONPATH=${CMAKE_CURRENT_SOURCE_DIR}/support/hex2dfu
            ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/support/hex2dfu/hex2dfu.py
            $<TARGET_FILE_DIR:fw-mchf>/fw-mchf.hex
            $<TARGET_FILE_DIR:fw-mchf>/fw-mchf.dfu
    COMMENT "Generating F4 1024KB firmware images")
