# ---------------------------------------------------------------- 源文件裁剪
#
# 这一步必须发生在 add_executable 之前:MCHF_F4_APP_SOURCES 是在配置阶段
# 被展开成源文件列表的,建完目标再改就没意义了。

# 旧界面(drivers/ui/legacy)只作归档,不参与任何构建。
# 旧频谱引擎 ui_spectrum.c 随之移出;新界面的频谱在 drivers/ui/view + model 里。
list(FILTER MCHF_F4_APP_SOURCES EXCLUDE REGEX ".*/drivers/ui/legacy/.*")
list(FILTER MCHF_F4_APP_SOURCES EXCLUDE REGEX ".*/ui_spectrum\\.c$")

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

# LVGL 是唯一界面,不再有 LVGL 相关的编译开关(P0/P1/BOOT/UI/P1_TEST 已全部删除)。
# 旧界面代码在 drivers/ui/legacy/,仅作归档,不进构建。

# ui_startup.c 是从旧 ui_driver.c 里逐字搬出来的,里面还留着一批"只为旧屏幕
# 落笔而算"的局部变量。旧桌面归档、落笔变空操作之后,这些变量必然 unused /
# set-but-unused,属于过渡期噪声。只对这一个文件关掉这三条警告。
set_source_files_properties(
    ${CMAKE_CURRENT_SOURCE_DIR}/drivers/ui/ui_startup.c
    PROPERTIES COMPILE_OPTIONS
    "-Wno-unused-variable;-Wno-unused-but-set-variable;-Wno-unused-function")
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
